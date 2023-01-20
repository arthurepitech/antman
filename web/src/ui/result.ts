import type { CellState, Comparison } from "../core/compare";
import { TYPE_NAMES, type Model } from "../core/container";
import { formatBytes, formatCount, formatDuration, formatRatio } from "../core/format";
import type { RoundTrip } from "../core/round-trip";
import type { RunResult } from "../core/runner";
import { h } from "./dom";

export const MODEL_LABEL: Record<Model, string> = { general: "General model", image: "Image model", stored: "Stored as it is" };

const MODEL_TEXT: Record<Model, string> = {
  general: "repeats became references to earlier bytes, and every choice was coded with an adaptive probability.",
  image: "each pixel was compared with its neighbours and recent colours, or predicted; only the difference was coded.",
  stored: "no model made this file smaller, so it costs its 14 byte header and nothing more.",
};

const CELL_TEXT: Record<CellState, string> = {
  same: "identical",
  different: "different",
  missing: "missing",
  extra: "extra",
};

function commandLine(command: string, result: RunResult | null, note: string): HTMLElement {
  const status = result === null ? "not run" : `exit ${result.exitCode}, ${formatDuration(result.durationMs)}`;
  return h(
    "li",
    { class: "run__line" },
    h("code", { class: "run__command" }, h("span", { class: "run__prompt", "aria-hidden": "true" }, "$ "), command),
    h("span", { class: `run__status${result !== null && result.exitCode !== 0 ? " run__status--error" : ""}` }, status),
    note === "" ? null : h("span", { class: "run__note" }, note),
  );
}

function sizeBar(label: string, size: number, original: number, kind: string, detail: string): HTMLElement {
  const bar = h("span", { class: `bar__fill bar__fill--${kind}` });
  // CSSOM, not a style attribute: allowed by the page's Content Security Policy.
  bar.style.setProperty("--share", original === 0 ? "0%" : `${Math.min(100, (100 * size) / original)}%`);
  return h(
    "div",
    { class: "bar" },
    h("span", { class: "bar__label" }, label),
    h("span", { class: "bar__track", "aria-hidden": "true" }, bar),
    h("span", { class: "bar__value" }, h("strong", {}, formatBytes(size)), h("span", {}, detail)),
  );
}

function byteMap(comparison: Comparison): HTMLElement {
  const cells = comparison.cells.map((state) => h("span", { class: `map__cell map__cell--${state}` }));
  const counts = new Map<CellState, number>();
  for (const state of comparison.cells) counts.set(state, (counts.get(state) ?? 0) + 1);
  const summary = [...counts].map(([state, count]) => `${count} ${CELL_TEXT[state]}`).join(", ");
  return h(
    "figure",
    { class: "map" },
    h("div", { class: "map__cells", role: "img", "aria-label": `The file in ${comparison.cells.length} stretches: ${summary}` }, ...cells),
    h(
      "figcaption",
      { class: "map__legend" },
      h("span", { class: "map__key map__key--same" }, "same bytes"),
      h("span", { class: "map__key map__key--different" }, "a byte differs"),
      h("span", { class: "map__key map__key--missing" }, "missing or extra"),
    ),
  );
}

function digestLines(trip: RoundTrip): HTMLElement | null {
  if (trip.digests === null || trip.digests.original === null || trip.digests.result === null) return null;
  return h(
    "dl",
    { class: "digests" },
    h("dt", {}, "SHA-256 before"),
    h("dd", {}, trip.digests.original),
    h("dt", {}, "SHA-256 after"),
    h("dd", {}, trip.digests.result),
  );
}

function verdictOf(trip: RoundTrip): HTMLElement {
  const size = trip.file.bytes.length;
  if (trip.decompress === null)
    return h("div", { class: "verdict verdict--error" }, h("strong", {}, "antman refused the file"), h("p", {}, trip.compress.stderr.trim()));
  if (trip.decompress.exitCode !== 0) {
    const expected = trip.damagedAt !== null;
    return h(
      "div",
      { class: `verdict ${expected ? "verdict--refused" : "verdict--error"}` },
      h("strong", {}, expected ? "Refused, as it should be" : "giantman failed"),
      h("p", {}, expected ? `Byte ${formatCount(trip.damagedAt ?? 0)} of the compressed file was changed. giantman noticed and wrote nothing:` : "giantman stopped with this message:"),
      h("code", { class: "verdict__message" }, trip.decompress.stderr.trim()),
    );
  }
  const comparison = trip.comparison;
  if (comparison === null || !comparison.identical) {
    const at = comparison?.firstDifference ?? 0;
    return h("div", { class: "verdict verdict--error" }, h("strong", {}, "Different"), h("p", {}, `The first difference is at byte ${formatCount(at)}.`));
  }
  return h(
    "div",
    { class: "verdict verdict--same" },
    h("strong", {}, "Identical"),
    h("p", {}, size === 0 ? "The file was empty, and an empty file came back." : `All ${formatCount(size)} bytes came back, in the same order, and nothing else.`),
  );
}

/** One round trip: the two commands, the sizes, the model, and the byte by byte check. */
export class ResultPanel {
  readonly element: HTMLElement;
  private readonly body: HTMLElement;
  private readonly status: HTMLElement;

  constructor() {
    this.status = h("p", { class: "result__status", role: "status" });
    this.body = h("div", { class: "result__body" });
    this.element = h(
      "section",
      { class: "result", "aria-labelledby": "result-title" },
      h("div", { class: "result__head" }, h("h3", { id: "result-title" }, "Result"), this.status),
      this.body,
    );
    this.showIntro();
  }

  showIntro(): void {
    this.status.textContent = "";
    this.body.replaceChildren(h("p", { class: "result__empty" }, "Nothing compressed yet: choose a file, then Compress and check."));
  }

  showMessage(message: string): void {
    this.element.removeAttribute("aria-busy");
    this.status.textContent = message;
  }

  showBusy(name: string): void {
    this.element.setAttribute("aria-busy", "true");
    this.status.textContent = `Running antman and giantman on ${name}…`;
  }

  show(trip: RoundTrip): void {
    this.element.removeAttribute("aria-busy");
    const original = trip.file.bytes.length;
    const packed = trip.compress.stdout.length;
    const comparison = trip.comparison;
    this.status.textContent = comparison?.identical === true ? `${trip.file.name}: identical after the round trip.` : `${trip.file.name}: see the result below.`;
    const commands = h(
      "ol",
      { class: "run", "aria-label": "Commands run" },
      commandLine(`antman ${trip.file.name} ${trip.type} > ${trip.compressedName}`, trip.compress, `type ${trip.type}, ${TYPE_NAMES[trip.type]}`),
      commandLine(`giantman ${trip.compressedName} ${trip.type} > ${trip.file.name}.out`, trip.decompress, trip.damagedAt === null ? "" : "after changing one byte"),
    );
    const sizes = h(
      "div",
      { class: "sizes", role: "group", "aria-label": "Sizes" },
      sizeBar("Original", original, original, "original", "100 %"),
      sizeBar("antman", packed, original, "antman", formatRatio(packed, original)),
      trip.gzip === null
        ? h("p", { class: "sizes__note" }, "This browser has no built in gzip to compare with.")
        : sizeBar("Browser gzip", trip.gzip.size, original, "gzip", `${formatRatio(trip.gzip.size, original)}, ${formatDuration(trip.gzip.durationMs)}`),
    );
    const parts: (HTMLElement | null)[] = [
      commands,
      sizes,
      trip.header === null ? null : h("p", { class: "result__model" }, h("strong", {}, `${MODEL_LABEL[trip.header.model]}: `), MODEL_TEXT[trip.header.model]),
      verdictOf(trip),
      comparison === null ? null : byteMap(comparison),
      digestLines(trip),
    ];
    this.body.replaceChildren(...parts.filter((part): part is HTMLElement => part !== null));
  }
}
