import "@fontsource-variable/inter";
import "@fontsource/jetbrains-mono/latin-400.css";
import "@fontsource/jetbrains-mono/latin-600.css";
import "./styles/main.css";
import allowedText from "../../subject/allowed-functions.txt?raw";
import { browserLoader, preloadTools } from "./core/browser-loader";
import type { FileType } from "./core/container";
import type { DemoFile } from "./core/files";
import { roundTrip } from "./core/round-trip";
import { SAMPLE_GROUPS, SAMPLES, STEPS, type Step } from "./samples";
import { parseNames, subjectCheck } from "./subject/recording";
import { h } from "./ui/dom";
import { FilePicker } from "./ui/picker";
import { ResultPanel } from "./ui/result";
import { RunAllPanel } from "./ui/run-all";
import { GuidedSteps } from "./ui/steps";
import { renderAllowed, renderSubjectCheck } from "./ui/subject-check";

/** What CI recorded on the compiled programs, embedded by the build of the same run when there is one. */
const recordings = import.meta.glob<unknown>("./generated/functions.json", { eager: true, import: "default" });

function showSubjectRules(): void {
  document.querySelector("#subject-allowed")?.replaceChildren(renderAllowed(parseNames(allowedText)));
  const check = subjectCheck(recordings["./generated/functions.json"], import.meta.env.VITE_COMMIT);
  document.querySelector("#subject-check")?.replaceChildren(renderSubjectCheck(check));
}

/** Downloads the samples in parallel, then keeps them in the order of SAMPLES, whatever the network order. */
async function loadSamples(): Promise<DemoFile[]> {
  const loaded = await Promise.all(
    SAMPLES.map(async (sample): Promise<DemoFile | null> => {
      // A missing sample only shortens the list: the picker says so when none arrive.
      const response = await fetch(`./samples/${sample.name}`).catch(() => null);
      if (response === null || !response.ok) return null;
      return { name: sample.name, bytes: new Uint8Array(await response.arrayBuffer()), origin: "sample", description: sample.description };
    }),
  );
  return loaded.filter((file): file is DemoFile => file !== null);
}

function typeOfSample(file: DemoFile): FileType {
  return SAMPLES.find((sample) => sample.name === file.name)?.type ?? 1;
}

async function start(): Promise<void> {
  const mount = document.querySelector<HTMLElement>("#app");
  if (mount === null) return;
  const [files] = await Promise.all([loadSamples(), preloadTools()]);
  const result = new ResultPanel();
  let busy = false;
  const run = async (file: DemoFile, type: FileType, damage: boolean): Promise<void> => {
    if (busy) return;
    busy = true;
    picker.setBusy(true);
    result.showBusy(file.name);
    try {
      result.show(await roundTrip(browserLoader, file, type, { damage }));
    } catch (error) {
      result.showMessage(`The programs could not run: ${error instanceof Error ? error.message : String(error)}. Reload the page to try again.`);
    } finally {
      busy = false;
      picker.setBusy(false);
    }
  };
  const picker: FilePicker = new FilePicker(
    files,
    SAMPLE_GROUPS.map((group) => ({ title: group.title, names: SAMPLES.filter((sample) => sample.group === group.id).map((sample) => sample.name) })),
    {
      run: (file, type, damage) => void run(file, type, damage),
      added: (file) => void run(file, picker.currentType(), false),
      rejected: (message) => result.showMessage(message),
    },
  );
  const all = new RunAllPanel(
    files.map((file) => ({ file, type: typeOfSample(file) })),
    (entry) => roundTrip(browserLoader, entry.file, entry.type),
  );
  const steps = new GuidedSteps(STEPS, (step: Step, index: number) => {
    steps.mark(index);
    if (step.action.kind === "run-all") {
      all.element.scrollIntoView({ block: "start" });
      void all.run();
      return;
    }
    const file = picker.select(step.action.file, step.action.type);
    if (file === undefined) return;
    result.element.scrollIntoView({ block: "start" });
    void run(file, step.action.type, step.action.damage);
  });
  mount.replaceChildren(steps.element, picker.element, result.element, all.element);
  mount.removeAttribute("aria-busy");
  const first = STEPS[0];
  if (first !== undefined && first.action.kind === "round-trip") {
    steps.mark(0);
    const file = picker.select(first.action.file, first.action.type);
    if (file !== undefined) await run(file, first.action.type, false);
  }
}

function showStartError(error: unknown): void {
  const mount = document.querySelector<HTMLElement>("#app");
  mount?.removeAttribute("aria-busy");
  mount?.replaceChildren(
    h(
      "div",
      { class: "loading loading--error", role: "alert" },
      h("p", {}, "The demo could not start in this browser."),
      h("p", { class: "loading__detail" }, `Check your connection, then reload the page. Details: ${error instanceof Error ? error.message : String(error)}`),
    ),
  );
}

showSubjectRules();
start().catch(showStartError);
