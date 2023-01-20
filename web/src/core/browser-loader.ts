import type { LoadedTool, ModuleFactory, ToolLoader, ToolName } from "./runner";

const SOURCES: Record<ToolName, { module: () => Promise<{ default: unknown }>; wasm: URL }> = {
  antman: { module: () => import("../wasm/antman.mjs"), wasm: new URL("../wasm/antman.wasm", import.meta.url) },
  giantman: { module: () => import("../wasm/giantman.mjs"), wasm: new URL("../wasm/giantman.wasm", import.meta.url) },
};

const cache = new Map<ToolName, Promise<LoadedTool>>();

async function fetchTool(tool: ToolName): Promise<LoadedTool> {
  const source = SOURCES[tool];
  const [module, response] = await Promise.all([source.module(), fetch(source.wasm)]);
  if (!response.ok) throw new Error(`cannot load ${tool}: HTTP ${response.status}`);
  return { factory: module.default as ModuleFactory, wasmBinary: await response.arrayBuffer() };
}

/**
 * Downloads each tool once; every run then gets a fresh instance built from these bytes,
 * so the page keeps working even if the network drops after loading.
 */
export const browserLoader: ToolLoader = (tool) => {
  let loaded = cache.get(tool);
  if (loaded === undefined) {
    loaded = fetchTool(tool);
    cache.set(tool, loaded);
    loaded.catch(() => cache.delete(tool));
  }
  return loaded;
};

/** Starts both downloads at once, when the page opens. */
export function preloadTools(): Promise<unknown> {
  return Promise.all((Object.keys(SOURCES) as ToolName[]).map((tool) => browserLoader(tool)));
}
