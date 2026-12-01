/** What one stretch of the file looks like after the round trip. */
export type CellState = "same" | "different" | "missing" | "extra";

export interface Comparison {
  identical: boolean;
  originalSize: number;
  resultSize: number;
  /** Positions, within the shorter file, where both hold the same byte. */
  matchingBytes: number;
  firstDifference: number | null;
  /** The file cut in equal stretches, for the map of differences. */
  cells: CellState[];
}

const MAP_CELLS = 96;

function cellState(original: Uint8Array, result: Uint8Array, start: number, end: number): CellState {
  if (start >= result.length) return "missing";
  if (start >= original.length) return "extra";
  const common = Math.min(end, original.length, result.length);
  for (let i = start; i < common; i++) if (original[i] !== result[i]) return "different";
  if (end > result.length) return "missing";
  if (end > original.length) return "extra";
  return "same";
}

/** Compares every byte: identical means same length and same bytes in the same order. */
export function compareBytes(original: Uint8Array, result: Uint8Array, cellCount = MAP_CELLS): Comparison {
  const common = Math.min(original.length, result.length);
  let matchingBytes = 0;
  let firstDifference: number | null = null;
  for (let i = 0; i < common; i++) {
    if (original[i] === result[i]) matchingBytes += 1;
    else firstDifference ??= i;
  }
  if (firstDifference === null && original.length !== result.length) firstDifference = common;
  const longest = Math.max(original.length, result.length);
  const count = Math.min(cellCount, longest);
  const cells: CellState[] = [];
  for (let cell = 0; cell < count; cell++) {
    const start = Math.floor((cell * longest) / count);
    const end = Math.floor(((cell + 1) * longest) / count);
    cells.push(cellState(original, result, start, end));
  }
  return {
    identical: firstDifference === null,
    originalSize: original.length,
    resultSize: result.length,
    matchingBytes,
    firstDifference,
    cells,
  };
}
