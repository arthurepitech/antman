import fc from "fast-check";
import { readdirSync, readFileSync } from "node:fs";
import { describe, expect, it } from "vitest";
import type { FileType } from "../../src/core/container";
import type { DemoFile } from "../../src/core/files";
import { roundTrip } from "../../src/core/round-trip";
import { runTool, type ToolLoader } from "../../src/core/runner";
import { SAMPLES } from "../../src/samples";

/** The WebAssembly builds, run in Node exactly as the page runs them. */
const loader: ToolLoader = async (tool) => ({
  factory: (await import(`../../src/wasm/${tool}.mjs`)).default,
  wasmBinary: readFileSync(new URL(`../../src/wasm/${tool}.wasm`, import.meta.url)),
});

const samplesDir = new URL("../../../tests/fixtures/samples/", import.meta.url);
const samples: DemoFile[] = readdirSync(samplesDir)
  .sort()
  .map((name) => ({ name, bytes: new Uint8Array(readFileSync(new URL(name, samplesDir))), origin: "sample" }));
const types: FileType[] = [1, 2, 3];

describe("WebAssembly round trips", () => {
  it("ships every sample the page lists", () => {
    expect(SAMPLES.map((sample) => sample.name).sort()).toEqual(samples.map((sample) => sample.name));
  });

  it.each(samples.flatMap((file) => types.map((type) => [file.name, type, file] as const)))("%s with type %i comes back identical", async (_name, type, file) => {
    const trip = await roundTrip(loader, file, type);
    expect(trip.compress.exitCode).toBe(0);
    expect(trip.compress.stderr).toBe("");
    expect(trip.decompress?.exitCode).toBe(0);
    expect(trip.comparison?.identical).toBe(true);
    expect(trip.digests?.original).toBe(trip.digests?.result);
    expect(trip.compress.stdout.length).toBeLessThanOrEqual(file.bytes.length + 14);
  });

  it("chooses the model the format describes", async () => {
    const byName = (name: string) => samples.find((file) => file.name === name) as DemoFile;
    expect((await roundTrip(loader, byName("sunset.ppm"), 3)).header?.model).toBe("image");
    expect((await roundTrip(loader, byName("sunset.ppm"), 1)).header?.model).toBe("general");
    expect((await roundTrip(loader, byName("broken.ppm"), 3)).header?.model).toBe("general");
    expect((await roundTrip(loader, byName("random.bin"), 1)).header?.model).toBe("stored");
  });

  it("refuses a damaged file and writes nothing", async () => {
    const song = samples.find((file) => file.name === "song.txt") as DemoFile;
    const trip = await roundTrip(loader, song, 1, { damage: true });
    expect(trip.decompress?.exitCode).toBe(84);
    expect(trip.decompress?.stdout.length).toBe(0);
    expect(trip.decompress?.stderr).toMatch(/^giantman: song\.txt\.ant: (corrupted|checksum mismatch)/);
    expect(trip.comparison).toBeNull();
  });

  it("reports misuse like the native binaries", async () => {
    const none = await runTool(loader, "antman", [], []);
    expect(none).toMatchObject({ exitCode: 84, stderr: "antman: expected a file and a type, see antman -h\n" });
    expect(none.stdout.length).toBe(0);
    const text = { name: "notes.txt", bytes: new TextEncoder().encode("hello") };
    const wrong = await runTool(loader, "giantman", ["notes.txt", "1"], [text]);
    expect(wrong).toMatchObject({ exitCode: 84, stderr: "giantman: notes.txt: not a file compressed by antman\n" });
    const badType = await runTool(loader, "antman", ["notes.txt", "7"], [text]);
    expect(badType.stderr).toBe("antman: invalid type '7': use 1 (text), 2 (HTML) or 3 (PPM image)\n");
  });
});

describe("round trip properties", () => {
  const roundTripsAs = async (bytes: Uint8Array, type: FileType): Promise<boolean> => {
    const trip = await roundTrip(loader, { name: "input.bin", bytes, origin: "upload" }, type);
    return trip.comparison?.identical === true;
  };

  it("gives back any bytes, with any type", async () => {
    await fc.assert(
      fc.asyncProperty(fc.uint8Array({ maxLength: 2000 }), fc.constantFrom<FileType>(1, 2, 3), async (bytes, type) => {
        expect(await roundTripsAs(bytes, type)).toBe(true);
      }),
      { numRuns: 60 },
    );
  }, 60_000);

  it("gives back any plain PPM image, valid or not", async () => {
    const image = fc
      .record({
        width: fc.integer({ min: 1, max: 12 }),
        height: fc.integer({ min: 1, max: 8 }),
        maxval: fc.constantFrom(1, 255, 1000, 65535),
        blank: fc.constantFrom(" ", "\n", "\r\n", "\t", "  "),
        cut: fc.nat({ max: 40 }),
      })
      .chain((shape) =>
        fc.record({
          shape: fc.constant(shape),
          samples: fc.array(fc.integer({ min: 0, max: shape.maxval }), { minLength: shape.width * shape.height * 3, maxLength: shape.width * shape.height * 3 }),
        }),
      );
    await fc.assert(
      fc.asyncProperty(image, async ({ shape, samples: values }) => {
        const text = `P3\n${shape.width} ${shape.height}\n${shape.maxval}${values.map((value) => `${shape.blank}${value}`).join("")}\n`;
        const bytes = new TextEncoder().encode(text);
        expect(await roundTripsAs(bytes, 3)).toBe(true);
        expect(await roundTripsAs(bytes.subarray(0, Math.max(0, bytes.length - shape.cut)), 3)).toBe(true);
      }),
      { numRuns: 40 },
    );
  }, 60_000);
});
