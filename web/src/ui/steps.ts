import type { Step } from "../samples";
import { h } from "./dom";

/** The guided first steps: one button per plain goal, with the command line it stands for. */
export class GuidedSteps {
  readonly element: HTMLElement;
  private readonly buttons: HTMLButtonElement[] = [];

  constructor(steps: readonly Step[], run: (step: Step, index: number) => void) {
    const items = steps.map((step, index) => {
      // Named by its goal and command; the longer detail is read as a description.
      const id = `step-${index + 1}`;
      const button = h(
        "button",
        { class: "step", type: "button", "aria-labelledby": `${id}-title ${id}-command`, "aria-describedby": `${id}-detail` },
        h("span", { class: "step__index", "aria-hidden": "true" }, String(index + 1).padStart(2, "0")),
        h("span", { class: "step__title", id: `${id}-title` }, step.title),
        h("span", { class: "step__detail", id: `${id}-detail` }, step.detail),
        h("code", { class: "step__command" }, h("span", { class: "step__prompt", "aria-hidden": "true" }, "$ "), h("span", { id: `${id}-command` }, step.command)),
      );
      button.addEventListener("click", () => run(step, index));
      this.buttons.push(button);
      return h("li", {}, button);
    });
    this.element = h(
      "section",
      { class: "start", "aria-labelledby": "start-title" },
      h(
        "div",
        { class: "start__head" },
        h("h3", { id: "start-title" }, "Start here"),
        h("p", {}, "Four one-click examples. Each one runs the real programs on this page and shows what came back."),
      ),
      h("ol", { class: "steps" }, ...items),
    );
  }

  /** Marks the step that just ran as current, and every step run so far as done. */
  mark(index: number | null): void {
    this.buttons.forEach((button, position) => {
      if (position === index) {
        button.setAttribute("aria-current", "step");
        button.classList.add("is-done");
      } else button.removeAttribute("aria-current");
    });
  }
}
