import type { FileType } from "./container";

export interface DemoFile {
  readonly name: string;
  readonly bytes: Uint8Array;
  readonly origin: "sample" | "upload";
  readonly description?: string;
}

export const MAX_UPLOAD_BYTES = 16 * 1024 * 1024;

/**
 * File names come from the visitor's disk: keep the base name only, and make
 * sure it can never be read as an option or escape the working directory.
 */
export function safeFileName(name: string): string {
  const base = name.split(/[\\/]/).pop() ?? "";
  const cleaned = base.replace(/[^\w.+@=,-]/g, "_").replace(/^[-.]+/, "");
  return cleaned.length > 0 ? cleaned.slice(0, 96) : "upload.bin";
}

function startsWith(bytes: Uint8Array, text: string): boolean {
  return text.split("").every((char, index) => bytes[index] === char.charCodeAt(0));
}

/** The type antman should get: by extension first, then by the first bytes. */
export function guessType(name: string, bytes: Uint8Array): FileType {
  const lower = name.toLowerCase();
  if (/\.(ppm|pnm)$/.test(lower)) return 3;
  if (/\.html?$/.test(lower)) return 2;
  if (startsWith(bytes, "P3")) return 3;
  const head = new TextDecoder().decode(bytes.subarray(0, 64)).trimStart().toLowerCase();
  if (head.startsWith("<!doctype html") || head.startsWith("<html")) return 2;
  return 1;
}

/** A free name for an upload: "a.txt", "a.txt.1", "a.txt.2"... */
export function freeName(wanted: string, taken: ReadonlySet<string>): string {
  let candidate = wanted;
  for (let i = 1; taken.has(candidate); i++) candidate = `${wanted}.${i}`;
  return candidate;
}
