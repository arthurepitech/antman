import { gzipSize, sha256, type GzipResult } from "./browser-codecs";
import { compareBytes, type Comparison } from "./compare";
import { HEADER_SIZE, readHeader, type ContainerHeader, type FileType } from "./container";
import type { DemoFile } from "./files";
import { runTool, type RunResult, type ToolLoader } from "./runner";

export interface RoundTrip {
  file: DemoFile;
  type: FileType;
  compressedName: string;
  compress: RunResult;
  header: ContainerHeader | null;
  /** Offset of the byte changed in the compressed file before giantman read it. */
  damagedAt: number | null;
  decompress: RunResult | null;
  comparison: Comparison | null;
  digests: { original: string | null; result: string | null } | null;
  gzip: GzipResult | null;
}

export interface RoundTripOptions {
  damage?: boolean;
}

/** A byte in the middle of the coded data, where a change cannot go unnoticed by luck. */
export function damageOffset(size: number): number {
  return size > HEADER_SIZE ? HEADER_SIZE + Math.floor((size - HEADER_SIZE) / 2) : Math.max(0, size - 1);
}

export function damaged(bytes: Uint8Array, offset: number): Uint8Array {
  const copy = bytes.slice();
  copy[offset] = (copy[offset] ?? 0) ^ 0x5a;
  return copy;
}

/**
 * What the command line does, in the page: antman file type > file.ant, then
 * giantman file.ant type, then a byte by byte comparison with the original.
 */
export async function roundTrip(load: ToolLoader, file: DemoFile, type: FileType, options: RoundTripOptions = {}): Promise<RoundTrip> {
  const compressedName = `${file.name}.ant`;
  const [compress, gzip] = await Promise.all([runTool(load, "antman", [file.name, String(type)], [file]), gzipSize(file.bytes)]);
  const base = { file, type, compressedName, compress, header: readHeader(compress.stdout), gzip };
  if (compress.exitCode !== 0) return { ...base, damagedAt: null, decompress: null, comparison: null, digests: null };
  const damagedAt = options.damage === true ? damageOffset(compress.stdout.length) : null;
  const packed = damagedAt === null ? compress.stdout : damaged(compress.stdout, damagedAt);
  const decompress = await runTool(load, "giantman", [compressedName, String(type)], [{ name: compressedName, bytes: packed }]);
  if (decompress.exitCode !== 0) return { ...base, damagedAt, decompress, comparison: null, digests: null };
  const [original, result] = await Promise.all([sha256(file.bytes), sha256(decompress.stdout)]);
  return { ...base, damagedAt, decompress, comparison: compareBytes(file.bytes, decompress.stdout), digests: { original, result } };
}
