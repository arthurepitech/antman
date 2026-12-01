/** The file types of the subject, as antman and giantman take them on the command line. */
export type FileType = 1 | 2 | 3;

export type Model = "general" | "image" | "stored";

export interface ContainerHeader {
  version: number;
  type: FileType;
  model: Model;
  originalSize: number;
  checksum: number;
}

export const HEADER_SIZE = 14;
const MODELS: Model[] = ["general", "image", "stored"];

export const TYPE_NAMES: Record<FileType, string> = { 1: "Text", 2: "HTML", 3: "PPM image" };

function readU32(bytes: Uint8Array, offset: number): number {
  return ((bytes[offset] ?? 0) | ((bytes[offset + 1] ?? 0) << 8) | ((bytes[offset + 2] ?? 0) << 16) | ((bytes[offset + 3] ?? 0) << 24)) >>> 0;
}

/**
 * Reads the 14 byte header of a compressed file, to show which model antman chose.
 * Display only: giantman does the real checks. See docs/adr/0001-compression-design.md.
 */
export function readHeader(bytes: Uint8Array): ContainerHeader | null {
  if (bytes.length < HEADER_SIZE || bytes[0] !== 0x41 || bytes[1] !== 0x4e || bytes[2] !== 0x54) return null;
  const type = bytes[4];
  const model = MODELS[bytes[5] ?? 255];
  if ((type !== 1 && type !== 2 && type !== 3) || model === undefined) return null;
  return { version: bytes[3] ?? 0, type, model, originalSize: readU32(bytes, 6), checksum: readU32(bytes, 10) };
}
