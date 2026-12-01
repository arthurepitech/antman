# Third-party software

What the web demo ships that this project did not write. The site shows the same list, with the
licence texts these components require, on its
[Third-party software](https://antman.adsdevelopment.site/third-party.html) page, written at each
build by `web/build/third-party.ts`.

The command line programs ship nothing else: they call seven functions of the system's C
library, linked at run time (see the README).

## Compiled into the WebAssembly modules

Listed from the link of `antman.wasm` and `giantman.wasm` (`wasm-ld --trace`, Emscripten
7.0.1). Their licence texts are in `web/third-party/`.

| Component | Version | Licence | Upstream | In the page |
|---|---|---|---|---|
| Emscripten runtime | 7.0.1 | MIT OR NCSA | https://github.com/emscripten-core/emscripten | the JavaScript glue, libemcc and libstubs |
| musl libc, as adapted by Emscripten | 1.2.6 | MIT | https://musl.libc.org | 32 objects of libc.a: open, read, write, close, stat and their helpers |
| dlmalloc | 2.8.6 | CC0-1.0 (public domain) | https://gee.cs.oswego.edu/dl/html/malloc.html | malloc and free |

## Bundled npm packages

The build reads the modules and assets that end up in the page, takes each package's version and
licence from `web/package-lock.json`, and fails when this table differs from them.

| Package | Version | Licence | Upstream | In the page |
|---|---|---|---|---|
| `@fontsource-variable/inter` | 5.3.0 | OFL-1.1 | https://fontsource.org/fonts/inter | the Inter font files and their @font-face rules |
| `@fontsource/jetbrains-mono` | 5.3.0 | OFL-1.1 | https://fontsource.org/fonts/jetbrains-mono | the JetBrains Mono font files and their @font-face rules |
| `rolldown` | 1.3.4 | MIT | https://rolldown.rs | the runtime helpers of the bundle |
| `vite` | 8.4.0 | MIT | https://vite.dev | the module preload polyfill and an empty stub for Node built-ins |

None of these components is under the GPL or the LGPL: no source offer is needed.
