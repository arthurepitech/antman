import fc from "fast-check";
import { describe, expect, it } from "vitest";
import { compareBytes } from "../../src/core/compare";
import { HEADER_SIZE, readHeader } from "../../src/core/container";
import { freeName, guessType, safeFileName } from "../../src/core/files";
import { formatBytes, formatDuration, formatHex, formatRatio } from "../../src/core/format";
import { damaged, damageOffset } from "../../src/core/round-trip";
import { ByteSink } from "../../src/core/runner";

const bytes = (...values: number[]) => new Uint8Array(values);

describe("compareBytes", () => {
  it("calls two equal files identical, empty ones included", () => {
    const result = compareBytes(bytes(1, 2, 3), bytes(1, 2, 3));
    expect(result).toMatchObject({ identical: true, matchingBytes: 3, firstDifference: null, cells: ["same", "same", "same"] });
    expect(compareBytes(bytes(), bytes())).toMatchObject({ identical: true, cells: [] });
  });

  it("finds the first difference and marks its stretch", () => {
    const original = new Uint8Array(1000);
    const result = original.slice();
    result[500] = 7;
    const comparison = compareBytes(original, result, 10);
    expect(comparison.identical).toBe(false);
    expect(comparison.firstDifference).toBe(500);
    expect(comparison.matchingBytes).toBe(999);
    expect(comparison.cells).toEqual(["same", "same", "same", "same", "same", "different", "same", "same", "same", "same"]);
  });

  it("tells missing and extra bytes apart", () => {
    expect(compareBytes(bytes(1, 2, 3, 4), bytes(1, 2), 4)).toMatchObject({ identical: false, firstDifference: 2, cells: ["same", "same", "missing", "missing"] });
    expect(compareBytes(bytes(1, 2), bytes(1, 2, 3, 4), 4).cells).toEqual(["same", "same", "extra", "extra"]);
  });

  it("is identical exactly when the bytes are equal", () => {
    fc.assert(
      fc.property(fc.uint8Array({ maxLength: 300 }), fc.uint8Array({ maxLength: 300 }), (a, b) => {
        const same = a.length === b.length && a.every((value, index) => value === b[index]);
        expect(compareBytes(a, b).identical).toBe(same);
        expect(compareBytes(a, a.slice()).identical).toBe(true);
      }),
    );
  });
});

describe("readHeader", () => {
  it("reads the fields antman writes", () => {
    const header = bytes(0x41, 0x4e, 0x54, 1, 3, 1, 0x04, 0x03, 0x02, 0x01, 0xd4, 0xc3, 0xb2, 0xa1);
    expect(readHeader(header)).toEqual({ version: 1, type: 3, model: "image", originalSize: 0x01020304, checksum: 0xa1b2c3d4 });
  });

  it("returns null for anything else", () => {
    expect(readHeader(bytes(1, 2, 3))).toBeNull();
    expect(readHeader(new TextEncoder().encode("P3\n1 1\n255\n0 0 0\n"))).toBeNull();
    expect(readHeader(bytes(0x41, 0x4e, 0x54, 1, 9, 0, 0, 0, 0, 0, 0, 0, 0, 0))).toBeNull();
    expect(readHeader(bytes(0x41, 0x4e, 0x54, 1, 1, 7, 0, 0, 0, 0, 0, 0, 0, 0))).toBeNull();
  });
});

describe("files", () => {
  it("keeps a safe base name", () => {
    expect(safeFileName("../../etc/passwd")).toBe("passwd");
    expect(safeFileName("C:\\Users\\me\\photo 1.ppm")).toBe("photo_1.ppm");
    expect(safeFileName("-rf")).toBe("rf");
    expect(safeFileName("...")).toBe("upload.bin");
  });

  it("guesses the type from the name, then from the first bytes", () => {
    const text = new TextEncoder();
    expect(guessType("photo.PPM", bytes())).toBe(3);
    expect(guessType("index.htm", bytes())).toBe(2);
    expect(guessType("noname", text.encode("P3\n2 2\n255\n"))).toBe(3);
    expect(guessType("page", text.encode("  <!DOCTYPE html><html>"))).toBe(2);
    expect(guessType("notes", text.encode("hello"))).toBe(1);
  });

  it("finds a free name for an upload", () => {
    expect(freeName("a.txt", new Set())).toBe("a.txt");
    expect(freeName("a.txt", new Set(["a.txt", "a.txt.1"]))).toBe("a.txt.2");
  });
});

describe("format", () => {
  it("writes sizes, ratios and durations for people", () => {
    expect(formatBytes(1)).toBe("1 byte");
    expect(formatBytes(1118)).toBe("1,118 bytes");
    expect(formatBytes(266_989)).toBe("267 KB");
    expect(formatBytes(3_897_681)).toBe("3.9 MB");
    expect(formatRatio(493, 1118)).toBe("44.1 %");
    expect(formatRatio(14, 0)).toBe("-");
    expect(formatDuration(0.2)).toBe("under 1 ms");
    expect(formatDuration(12.4)).toBe("12 ms");
    expect(formatDuration(1240)).toBe("1.2 s");
    expect(formatHex(bytes(0, 15, 255))).toBe("000fff");
  });
});

describe("damage", () => {
  it("changes one byte in the coded data, never in the header", () => {
    expect(damageOffset(100)).toBe(HEADER_SIZE + 43);
    expect(damageOffset(HEADER_SIZE)).toBe(HEADER_SIZE - 1);
    const original = bytes(1, 2, 3);
    const copy = damaged(original, 1);
    expect(copy).toEqual(bytes(1, 2 ^ 0x5a, 3));
    expect(original).toEqual(bytes(1, 2, 3));
  });
});

describe("ByteSink", () => {
  it("keeps every byte, signed ones as unsigned", () => {
    const sink = new ByteSink();
    for (let i = 0; i < 10_000; i++) sink.push(i % 256);
    sink.push(-1);
    const out = sink.bytes();
    expect(out.length).toBe(10_001);
    expect(out[9999]).toBe(9999 % 256);
    expect(out[10_000]).toBe(255);
  });
});
