# Web demo

The WebAssembly builds of `antman` and `giantman` in a page: pick a sample or drop a file, see
the compressed size next to the browser's own gzip, then the decompression and a byte by byte
check with a map of any difference. Live at
[antman.adsdevelopment.site](https://antman.adsdevelopment.site).

```bash
make build   # Emscripten (in Docker), samples, npm install, then vite build into dist/
make test    # typecheck, Vitest (unit + WebAssembly round trips), Playwright
npm run dev  # local server with hot reload
```

| Folder | Content |
|---|---|
| `src/core/` | WebAssembly runner, round trip, byte comparison, container header, browser gzip and SHA-256 |
| `src/ui/` | Guided steps, file picker, result panel, every sample table; DOM built with `textContent` only |
| `src/styles/` | One mobile first stylesheet: tokens (colours, type scale, spacing), breakpoints at 600, 900 and 1100 px |
| `tests/` | `unit/`, `integration/` (the WebAssembly builds on every sample, fast-check properties), `e2e/` (Playwright, desktop and Pixel 7, no horizontal scroll at 360 px) |

Both programs are compiled with byte callbacks for their standard output and error output:
compressed data is binary, and line based output would decode it as text. Each run gets a fresh
instance, built from bytes downloaded once. Files opened by the visitor are read with the File
API and written to the in memory file system of that instance: nothing is sent to a server. The
page needs no inline script or style, so it runs under a strict Content Security Policy
(`script-src 'self' 'wasm-unsafe-eval'; style-src 'self'`).
