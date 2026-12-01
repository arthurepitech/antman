import { TYPE_NAMES, type FileType } from "../core/container";
import type { DemoFile } from "../core/files";
import { formatBytes, formatRatio } from "../core/format";
import type { RoundTrip } from "../core/round-trip";
import { h } from "./dom";
import { MODEL_LABEL } from "./result";

export interface RunAllEntry {
  file: DemoFile;
  type: FileType;
}

function outcome(trip: RoundTrip): { text: string; ok: boolean } {
  if (trip.decompress === null) return { text: "antman failed", ok: false };
  if (trip.decompress.exitCode !== 0) return { text: "giantman failed", ok: false };
  if (trip.comparison?.identical !== true) return { text: "different", ok: false };
  return { text: "identical", ok: true };
}

/** Every sample through antman then giantman, compared byte by byte, live. */
export class RunAllPanel {
  readonly element: HTMLElement;
  private readonly button: HTMLButtonElement;
  private readonly rows: HTMLElement;
  private readonly summary: HTMLElement;

  constructor(
    private readonly entries: readonly RunAllEntry[],
    private readonly runOne: (entry: RunAllEntry) => Promise<RoundTrip>,
  ) {
    this.button = h("button", { class: "button button--primary", type: "button" }, "Run every sample");
    this.button.addEventListener("click", () => void this.run());
    this.summary = h("p", { class: "all__summary", role: "status" }, `${entries.length} samples, each compressed, decompressed and compared.`);
    this.rows = h("tbody", {});
    this.element = h(
      "section",
      { class: "all", "aria-labelledby": "all-title" },
      h("div", { class: "all__head" }, h("div", {}, h("h3", { id: "all-title" }, "Every sample, live"), this.summary), this.button),
      h(
        "div",
        { class: "all__scroll", tabindex: "0", role: "region", "aria-label": "Results for every sample" },
        h(
          "table",
          { class: "all__table" },
          h(
            "thead",
            {},
            h("tr", {}, ...["File", "Type", "Original", "antman", "Browser gzip", "Model", "Round trip"].map((title) => h("th", { scope: "col" }, title))),
          ),
          this.rows,
        ),
      ),
    );
    this.rows.replaceChildren(...entries.map((entry) => this.pendingRow(entry)));
  }

  async run(): Promise<void> {
    this.button.disabled = true;
    this.rows.replaceChildren(...this.entries.map((entry) => this.pendingRow(entry)));
    let identical = 0;
    for (const [index, entry] of this.entries.entries()) {
      this.summary.textContent = `Running ${index + 1} of ${this.entries.length}: ${entry.file.name}…`;
      const trip = await this.runOne(entry);
      const result = outcome(trip);
      if (result.ok) identical += 1;
      this.rows.children[index]?.replaceWith(this.row(trip, result));
    }
    this.summary.textContent = `${identical} of ${this.entries.length} samples identical after the round trip.`;
    this.element.classList.toggle("is-all-identical", identical === this.entries.length);
    this.button.disabled = false;
  }

  private pendingRow(entry: RunAllEntry): HTMLElement {
    return h(
      "tr",
      {},
      h("th", { scope: "row" }, entry.file.name),
      h("td", {}, TYPE_NAMES[entry.type]),
      h("td", { class: "num" }, formatBytes(entry.file.bytes.length)),
      h("td", { class: "num", colspan: "3" }, ""),
      h("td", { class: "all__state" }, "waiting"),
    );
  }

  private row(trip: RoundTrip, result: { text: string; ok: boolean }): HTMLElement {
    const original = trip.file.bytes.length;
    const packed = trip.compress.stdout.length;
    return h(
      "tr",
      {},
      h("th", { scope: "row" }, trip.file.name),
      h("td", {}, TYPE_NAMES[trip.type]),
      h("td", { class: "num" }, formatBytes(original)),
      h("td", { class: "num" }, `${formatBytes(packed)} (${formatRatio(packed, original)})`),
      h("td", { class: "num" }, trip.gzip === null ? "-" : `${formatBytes(trip.gzip.size)} (${formatRatio(trip.gzip.size, original)})`),
      h("td", {}, trip.header === null ? "-" : MODEL_LABEL[trip.header.model]),
      h("td", { class: `all__state ${result.ok ? "is-ok" : "is-bad"}` }, result.text),
    );
  }
}
