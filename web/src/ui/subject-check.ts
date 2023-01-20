import { imageLabel, shortSha, summary, type ImportedFunction, type Recording, type SubjectCheck } from "../subject/recording";
import { h } from "./dom";

const ACTIONS_URL = "https://github.com/arthurepitech/antman/actions/workflows/ci.yml";

const BADGES: Record<SubjectCheck["state"], string> = {
  verified: "Verified",
  failed: "Check failed",
  "other-commit": "Not this version",
  "unknown-build": "Not verified",
  missing: "Not recorded",
};

function reason(check: SubjectCheck): string {
  switch (check.state) {
    case "verified":
      return `Recorded by CI on commit ${shortSha(check.recording.commit)}, the commit this site is built from.`;
    case "failed":
      return "The last recording found functions or Makefile rules the subject does not allow.";
    case "other-commit":
      return `This recording comes from commit ${shortSha(check.recording.commit)}, the site from commit ${shortSha(check.buildCommit)}: it does not prove this version.`;
    case "unknown-build":
      return `This site was built outside CI, so it cannot tell whether the recording of commit ${shortSha(check.recording.commit)} matches its code.`;
    case "missing":
      return "This build carries no recording of the check: it was built outside CI, or the recording could not be read.";
  }
}

function functionItem(entry: ImportedFunction, binaries: number): HTMLElement {
  const only = entry.binaries.length < binaries ? entry.binaries.join(" ") : null;
  return h(
    "li",
    { class: `fn ${entry.authorized ? "fn--allowed" : "fn--refused"}` },
    h("code", { class: "fn__name" }, entry.name),
    only === null ? null : h("span", { class: "fn__only" }, `${only} only`),
    h("span", { class: "fn__verdict" }, entry.authorized ? "authorized" : "not authorized"),
  );
}

function details(recording: Recording): HTMLElement[] {
  const binaries = recording.binaries.length;
  return [
    h("p", { class: "check__meta" }, `${recording.binaries.join(" and ")}, built with the project's Makefiles${recording.image === "" ? "" : ` in the ${imageLabel(recording.image)} image`} on ${recording.runner}, ${recording.compiler}.`),
    h("p", { class: "check__summary" }, `${summary(recording)}.`),
    h("ul", { class: "check__functions", "aria-label": "Imported functions" }, ...recording.functions.map((entry) => functionItem(entry, binaries))),
    h("h4", {}, "Makefile rules, each run in CI"),
    h(
      "ul",
      { class: "check__rules", "aria-label": "Makefile rules" },
      ...recording.makefile.map((rule) => h("li", { class: `fn ${rule.works ? "fn--allowed" : "fn--refused"}` }, h("code", { class: "fn__name" }, rule.rule), h("span", { class: "fn__verdict" }, rule.works ? "works" : "fails"))),
    ),
    h("h4", {}, "Added by the compiler and the C start-up code"),
    h("p", { class: "check__note" }, "The code that starts and stops every C program imports these: they are not calls made by the code of the project."),
    h("ul", { class: "tags", "aria-label": "Start-up symbols" }, ...recording.startup.map((name) => h("li", { class: "tag" }, name))),
  ];
}

/** The functions the subject authorizes, from subject/allowed-functions.txt. */
export function renderAllowed(names: string[]): HTMLElement {
  return h("ul", { class: "tags", "aria-label": "Functions the subject authorizes" }, ...names.map((name) => h("li", { class: "tag tag--accent" }, name)));
}

/** The "Checked on every push" card: what CI saw in the compiled binaries, and how far it proves this page. */
export function renderSubjectCheck(check: SubjectCheck): HTMLElement {
  const tone = check.state === "verified" ? "ok" : check.state === "failed" ? "error" : "warn";
  return h(
    "div",
    { class: `check check--${tone}`, "data-state": check.state },
    h("p", { class: "check__status" }, h("span", { class: "check__badge" }, BADGES[check.state]), h("span", {}, reason(check))),
    ...(check.state === "missing" ? [] : details(check.recording)),
    check.state === "verified" ? null : h("a", { class: "check__link", href: ACTIONS_URL, target: "_blank", rel: "noopener noreferrer" }, "See the checks of the latest commits"),
  );
}
