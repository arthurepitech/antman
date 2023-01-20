import { formatHex } from "./format";

export interface GzipResult {
  size: number;
  durationMs: number;
}

/** The same file through the browser's own gzip, for comparison. Null where the API is missing. */
export async function gzipSize(bytes: Uint8Array): Promise<GzipResult | null> {
  if (typeof CompressionStream === "undefined") return null;
  const started = performance.now();
  const stream = new Blob([bytes as Uint8Array<ArrayBuffer>]).stream().pipeThrough(new CompressionStream("gzip"));
  const compressed = await new Response(stream).arrayBuffer();
  return { size: compressed.byteLength, durationMs: performance.now() - started };
}

/** SHA-256 in hexadecimal, a second witness that two files are the same. Null outside secure contexts. */
export async function sha256(bytes: Uint8Array): Promise<string | null> {
  const subtle = globalThis.crypto?.subtle;
  if (subtle === undefined) return null;
  return formatHex(new Uint8Array(await subtle.digest("SHA-256", bytes as Uint8Array<ArrayBuffer>)));
}
