export type ToolName = "antman" | "giantman";

export interface InputFile {
  readonly name: string;
  readonly bytes: Uint8Array;
}

export interface RunResult {
  stdout: Uint8Array;
  stderr: string;
  exitCode: number;
  durationMs: number;
}

interface EmscriptenFs {
  mkdir(path: string): void;
  chdir(path: string): void;
  writeFile(path: string, data: Uint8Array): void;
}

interface EmscriptenModule {
  FS: EmscriptenFs;
  callMain(args: string[]): number;
}

/** Byte by byte streams: the compressed output is binary, never text. */
interface ModuleOptions {
  wasmBinary: ArrayBuffer | Uint8Array;
  stdin: () => number | null;
  stdout: (byte: number | null) => void;
  stderr: (byte: number | null) => void;
  onExit: (code: number) => void;
}

export type ModuleFactory = (options: ModuleOptions) => Promise<EmscriptenModule>;

export interface LoadedTool {
  factory: ModuleFactory;
  wasmBinary: ArrayBuffer | Uint8Array;
}

export type ToolLoader = (tool: ToolName) => Promise<LoadedTool>;

const WORKING_DIRECTORY = "/work";

/** Collects bytes in a buffer that doubles when full. */
export class ByteSink {
  private buffer = new Uint8Array(4096);
  private length = 0;

  push(byte: number): void {
    if (this.length === this.buffer.length) {
      const grown = new Uint8Array(this.buffer.length * 2);
      grown.set(this.buffer);
      this.buffer = grown;
    }
    // Emscripten hands bytes from a signed view: -1 is 0xff.
    this.buffer[this.length] = byte & 0xff;
    this.length += 1;
  }

  bytes(): Uint8Array {
    return this.buffer.slice(0, this.length);
  }
}

function exitStatus(error: unknown): number | null {
  if (typeof error === "object" && error !== null && "status" in error) {
    const status = (error as { status: unknown }).status;
    if (typeof status === "number") return status;
  }
  return null;
}

/**
 * Runs antman or giantman in a fresh WebAssembly instance, so that no state
 * survives between two runs, exactly like two runs of a real binary. The
 * duration covers main() only, not the instantiation.
 */
export async function runTool(load: ToolLoader, tool: ToolName, args: string[], files: readonly InputFile[]): Promise<RunResult> {
  const { factory, wasmBinary } = await load(tool);
  const out = new ByteSink();
  const err = new ByteSink();
  let exitCode: number | null = null;
  const module = await factory({
    wasmBinary,
    stdin: () => null,
    stdout: (byte) => {
      if (byte !== null) out.push(byte);
    },
    stderr: (byte) => {
      if (byte !== null) err.push(byte);
    },
    onExit: (code) => {
      exitCode = code;
    },
  });

  module.FS.mkdir(WORKING_DIRECTORY);
  module.FS.chdir(WORKING_DIRECTORY);
  for (const file of files) module.FS.writeFile(file.name, file.bytes);
  const started = performance.now();
  try {
    // callMain prepends the program name to the array it receives: give it a copy.
    const returned = module.callMain([...args]);
    exitCode ??= returned;
  } catch (error) {
    const status = exitStatus(error);
    if (status === null) throw error;
    exitCode ??= status;
  }
  return {
    stdout: out.bytes(),
    stderr: new TextDecoder().decode(err.bytes()),
    exitCode: exitCode ?? 0,
    durationMs: performance.now() - started,
  };
}
