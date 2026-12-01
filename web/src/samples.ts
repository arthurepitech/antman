import type { FileType } from "./core/container";

type SampleGroup = "documents" | "images" | "edge";

export interface Sample {
  name: string;
  type: FileType;
  description: string;
  group: SampleGroup;
}

/** Files shipped with the demo, all written by tests/fixtures/make_samples.py. */
export const SAMPLES: Sample[] = [
  { name: "song.txt", type: 1, description: "song lyrics with a chorus that comes back, and two emoji", group: "documents" },
  { name: "notes-crlf.txt", type: 1, description: "a short note with Windows line endings and no final newline", group: "documents" },
  { name: "article.html", type: 2, description: "an HTML page: the same tags again and again", group: "documents" },
  { name: "sunset.ppm", type: 3, description: "a photo like picture: gradients, texture and sensor noise", group: "images" },
  { name: "sprite.ppm", type: 3, description: "pixel art: one sprite, a handful of colours", group: "images" },
  { name: "wrapped.ppm", type: 3, description: "a gradient written like netpbm does: spaces, lines of 70 characters", group: "images" },
  { name: "noise.ppm", type: 3, description: "random pixels: nothing to predict", group: "images" },
  { name: "broken.ppm", type: 3, description: "an image cut in the middle: not valid, still given back exactly", group: "edge" },
  { name: "empty.txt", type: 1, description: "zero bytes", group: "edge" },
  { name: "one-byte.txt", type: 1, description: "a single byte", group: "edge" },
  { name: "all-bytes.bin", type: 1, description: "the 256 byte values, zero included", group: "edge" },
  { name: "zeros.bin", type: 1, description: "100,000 zero bytes", group: "edge" },
  { name: "random.bin", type: 1, description: "random bytes: no model can shrink them", group: "edge" },
];

export const SAMPLE_GROUPS: { id: SampleGroup; title: string }[] = [
  { id: "documents", title: "Text and HTML" },
  { id: "images", title: "PPM images" },
  { id: "edge", title: "Edge cases" },
];

type StepAction = { kind: "round-trip"; file: string; type: FileType; damage: boolean } | { kind: "run-all" };

export interface Step {
  title: string;
  detail: string;
  command: string;
  action: StepAction;
}

/** The guided first steps: one plain goal each, and the command line it stands for. */
export const STEPS: Step[] = [
  {
    title: "Compress a song",
    detail: "Lines that come back are written once, then pointed to.",
    command: "antman song.txt 1",
    action: { kind: "round-trip", file: "song.txt", type: 1, damage: false },
  },
  {
    title: "Compress a picture",
    detail: "Each pixel is predicted from its neighbours: only the surprise is kept.",
    command: "antman sunset.ppm 3",
    action: { kind: "round-trip", file: "sunset.ppm", type: 3, damage: false },
  },
  {
    title: "Damage a compressed file",
    detail: "One byte changed: giantman refuses it instead of giving wrong bytes.",
    command: "giantman song.txt.ant 1",
    action: { kind: "round-trip", file: "song.txt", type: 1, damage: true },
  },
  {
    title: "Check every sample",
    detail: "All samples compressed, given back and compared byte by byte.",
    command: "for f in samples/*",
    action: { kind: "run-all" },
  },
];
