import { TYPE_NAMES, type FileType } from "../core/container";
import { freeName, guessType, MAX_UPLOAD_BYTES, safeFileName, type DemoFile } from "../core/files";
import { formatBytes } from "../core/format";
import { h } from "./dom";

export interface PickerHandlers {
  run: (file: DemoFile, type: FileType, damage: boolean) => void;
  added: (file: DemoFile) => void;
  rejected: (message: string) => void;
}

export interface FileGroup {
  title: string;
  names: readonly string[];
}

const TYPES: FileType[] = [1, 2, 3];

/** The files antman can compress: pick one and its type, or open one of yours. */
export class FilePicker {
  readonly element: HTMLElement;
  private readonly files = new Map<string, DemoFile>();
  private readonly list: HTMLElement;
  private readonly detail: HTMLElement;
  private readonly typeInputs = new Map<FileType, HTMLInputElement>();
  private readonly buttons: HTMLButtonElement[] = [];
  private selected: string | undefined;

  constructor(
    files: readonly DemoFile[],
    private readonly groups: readonly FileGroup[],
    private readonly handlers: PickerHandlers,
  ) {
    for (const file of files) this.files.set(file.name, file);
    this.selected = files[0]?.name;
    const input = h("input", { type: "file", multiple: "", hidden: "" });
    const open = h("button", { class: "button", type: "button" }, "Open a file");
    open.addEventListener("click", () => input.click());
    input.addEventListener("change", () => {
      void this.addFiles(input.files);
      input.value = "";
    });
    this.list = h("div", { class: "picker__list" });
    this.detail = h("div", { class: "picker__detail" });
    this.element = h(
      "section",
      { class: "picker", "aria-labelledby": "picker-title" },
      h(
        "div",
        { class: "picker__head" },
        h("h3", { id: "picker-title" }, "Choose a file"),
        h("p", {}, "A sample, or a file of yours. It is read in this tab only: nothing is uploaded."),
        h("div", { class: "picker__open" }, open, h("p", { class: "picker__drop" }, "or drop a file anywhere on the page"), input),
      ),
      this.list,
      this.typeChooser(),
      this.detail,
      this.actions(),
    );
    const first = files[0];
    this.refresh(first === undefined ? 1 : guessType(first.name, first.bytes));
    this.listenForDrops();
  }

  /** Selects a file and the type it should be compressed with. */
  select(name: string, type?: FileType): DemoFile | undefined {
    const file = this.files.get(name);
    if (file === undefined) return undefined;
    this.selected = name;
    this.refresh(type ?? guessType(file.name, file.bytes));
    return file;
  }

  currentType(): FileType {
    return TYPES.find((type) => this.typeInputs.get(type)?.checked === true) ?? 1;
  }

  setBusy(busy: boolean): void {
    for (const button of this.buttons) button.disabled = busy;
  }

  private typeChooser(): HTMLElement {
    const options = TYPES.map((type) => {
      const radio = h("input", { type: "radio", name: "file-type", value: String(type), class: "option__input" });
      this.typeInputs.set(type, radio);
      return h("label", { class: "option option--type" }, radio, h("span", { class: "option__body" }, h("span", { class: "option__key" }, String(type)), TYPE_NAMES[type]));
    });
    return h(
      "fieldset",
      { class: "picker__group picker__types" },
      h("legend", {}, "Type given to antman"),
      h("div", { class: "picker__options" }, ...options),
      h("p", { class: "picker__hint" }, "Any file works with any type: the type only chooses the model."),
    );
  }

  private actions(): HTMLElement {
    const compress = h("button", { class: "button button--primary", type: "button" }, "Compress and check");
    const damage = h("button", { class: "button button--ghost", type: "button" }, "Damage it, then decompress");
    compress.addEventListener("click", () => this.run(false));
    damage.addEventListener("click", () => this.run(true));
    this.buttons.push(compress, damage);
    return h("div", { class: "picker__actions" }, compress, damage);
  }

  private run(damage: boolean): void {
    const file = this.selected === undefined ? undefined : this.files.get(this.selected);
    if (file !== undefined) this.handlers.run(file, this.currentType(), damage);
  }

  private refresh(type?: FileType): void {
    const all = [...this.files.values()];
    const uploads: FileGroup = { title: "Your files", names: all.filter((file) => file.origin === "upload").map((file) => file.name) };
    const groups = [uploads, ...this.groups]
      .map((group) => ({ title: group.title, files: group.names.flatMap((name) => this.files.get(name) ?? []) }))
      .filter((group) => group.files.length > 0);
    this.list.replaceChildren(
      ...(groups.length > 0
        ? groups.map((group) => this.fieldset(group.title, group.files))
        : [h("p", { class: "picker__empty" }, "The samples could not be loaded. Open a file of yours, or reload the page.")]),
    );
    if (type !== undefined) for (const [value, input] of this.typeInputs) input.checked = value === type;
    this.renderDetail(this.selected === undefined ? undefined : this.files.get(this.selected));
  }

  private fieldset(title: string, files: DemoFile[]): HTMLElement {
    return h("fieldset", { class: "picker__group" }, h("legend", {}, title), h("div", { class: "picker__options" }, ...files.map((file) => this.option(file))));
  }

  private option(file: DemoFile): HTMLElement {
    const radio = h("input", { type: "radio", name: "demo-file", value: file.name, class: "option__input" });
    radio.checked = file.name === this.selected;
    radio.addEventListener("change", () => this.select(file.name));
    return h("label", { class: `option option--type-${guessType(file.name, file.bytes)}` }, radio, h("span", { class: "option__body" }, h("span", { class: "option__dot", "aria-hidden": "true" }), file.name));
  }

  private renderDetail(file: DemoFile | undefined): void {
    if (file === undefined) {
      this.detail.replaceChildren(h("p", { class: "picker__empty" }, "No file yet: open one of yours with the button above."));
      return;
    }
    this.detail.replaceChildren(
      h("p", { class: "picker__name" }, file.name),
      h("p", { class: "picker__description" }, `${file.description ?? "Your file"}, ${formatBytes(file.bytes.length)}.`),
    );
  }

  private listenForDrops(): void {
    document.addEventListener("dragover", (event) => {
      event.preventDefault();
      document.body.classList.add("is-dragging");
    });
    document.addEventListener("dragleave", (event) => {
      if (event.relatedTarget === null) document.body.classList.remove("is-dragging");
    });
    document.addEventListener("drop", (event) => {
      event.preventDefault();
      document.body.classList.remove("is-dragging");
      void this.addFiles(event.dataTransfer?.files ?? null);
    });
  }

  private async addFiles(list: FileList | null): Promise<void> {
    for (const upload of list ?? []) {
      if (upload.size > MAX_UPLOAD_BYTES) {
        this.handlers.rejected(`${upload.name}: larger than ${MAX_UPLOAD_BYTES / 1024 / 1024} MB, not loaded`);
        continue;
      }
      const name = freeName(safeFileName(upload.name), new Set(this.files.keys()));
      const file: DemoFile = { name, bytes: new Uint8Array(await upload.arrayBuffer()), origin: "upload", description: "Your file" };
      this.files.set(name, file);
      this.select(name);
      this.handlers.added(file);
    }
  }
}
