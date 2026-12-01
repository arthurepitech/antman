const NUMBER = new Intl.NumberFormat("en-US");
const ONE_DECIMAL = new Intl.NumberFormat("en-US", { minimumFractionDigits: 1, maximumFractionDigits: 1 });

export function formatCount(value: number): string {
  return NUMBER.format(value);
}

/** 1,118 bytes, 267 KB, 3.9 MB: exact below 10 KB, where every byte shows. */
export function formatBytes(size: number): string {
  if (size === 1) return "1 byte";
  if (size < 10_000) return `${NUMBER.format(size)} bytes`;
  if (size < 1_000_000) return `${NUMBER.format(Math.round(size / 1000))} KB`;
  return `${ONE_DECIMAL.format(size / 1_000_000)} MB`;
}

/** The compressed size in percent of the original, "-" for an empty original. */
export function formatRatio(compressed: number, original: number): string {
  if (original === 0) return "-";
  return `${ONE_DECIMAL.format((100 * compressed) / original)} %`;
}

export function formatDuration(milliseconds: number): string {
  if (milliseconds < 1) return "under 1 ms";
  if (milliseconds < 1000) return `${NUMBER.format(Math.round(milliseconds))} ms`;
  return `${ONE_DECIMAL.format(milliseconds / 1000)} s`;
}

export function formatHex(bytes: Uint8Array): string {
  return Array.from(bytes, (byte) => byte.toString(16).padStart(2, "0")).join("");
}
