# antman and giantman

A lossless compressor (`antman`) and its decompressor (`giantman`), in C11, calling only the
seven functions the Epitech subject authorizes. They are tuned for song lyrics, HTML pages and plain PPM images, work on any file,
and give back every byte. The same code also runs in the browser, compiled to WebAssembly:
**[antman.adsdevelopment.site](https://antman.adsdevelopment.site)**.

## What it does

- `antman file type > file.ant`: compresses `file` and writes the result on the standard output.
  `type` is `1` for text, `2` for HTML, `3` for a plain PPM image (P3).
- `giantman file.ant type > file`: writes the original bytes back, after checking their size and
  their CRC-32.
- Any file can be compressed with any type: the type only chooses the model. Data that no model
  can shrink is stored as it is, 14 bytes larger.
- A damaged, truncated or foreign file is refused with a message and exit code 84, never read out
  of bounds, and nothing is written on the standard output.

## The subject's rules

The subject ([B-CPE-110 Antman](https://github.com/Studio-17/Epitech-Subjects/blob/main/Semester-1/B-CPE-110/Antman/Antman/Antman.pdf))
asks for two binaries, `antman/antman` and `giantman/giantman`, each folder with its Makefile and
a Makefile at the root building both (rules `re`, `clean`, `fclean`); errors on the error
output with exit status 84; files of any byte value that may only be read. And: "The only
system calls allowed are the following ones": `open`, `read`, `write`, `close`, `malloc`,
`free`, `stat`.

So no `exit` (main returns 84), no `fstat`, no `errno` or `strerror`, no `realloc`, `calloc`,
`mem*`, `str*` or stdio. The memory and text helpers (`lib/bytes.c`) and the messages
(`lib/output.c`) are written for the project, a failure is named by the step that failed (`stat`
then `open`), and `build.mk` keeps the compiler from adding calls of its own
([ADR 0002](docs/adr/0002-subject-functions.md)).

```bash
make check-functions   # Docker on x86-64: every Makefile rule, then nm -u on both binaries
```

`ci/check_subject.py` runs inside the Debian image of `ci/subject.Dockerfile`, pinned by digest:
Debian's gcc neither fortifies (`read` would become `__read_chk`) nor adds stack checks by
default, so the list is what the project's own Makefiles produce. It fails CI on any imported
function missing from `subject/allowed-functions.txt`, and writes `functions.json`, which the
site shows for the commit it is built from. Both binaries import `close`, `free`, `malloc`, `open`, `read`, `stat` and
`write`, plus the symbols of the C start-up code.

## Build and run

Requirements: a C11 compiler and `make` (Linux or macOS).

```bash
make                   # or make -C antman, make -C giantman
./antman/antman tests/fixtures/samples/sunset.ppm 3 > sunset.ant
./giantman/giantman sunset.ant 3 | cmp - tests/fixtures/samples/sunset.ppm && echo identical
```

## How it compresses

One adaptive binary range coder (the arithmetic coder of LZMA) codes every decision, with a
probability that learns from the file. Three models sit on top of it:

- **General model**, for text, HTML and anything else: LZ77. A repeat becomes a reference to
  its first appearance (length and distance), found with hash chains and one step of lazy
  matching; a repeat of the last distance is cheaper still.
- **Image model**, for a P3 file whose exact bytes can be written back: the blanks between
  numbers are kept aside, and each pixel is coded as "same colour as a neighbour", "one of the
  last 16 colours", or a prediction of each sample from its neighbours (the median edge
  predictor of JPEG-LS) plus the error.
- **Stored**, when neither makes the file smaller.

The format and the choices behind it: [docs/adr/0001-compression-design.md](docs/adr/0001-compression-design.md).

## Compression results

Compressed size in percent of the original (lower is better), measured by `make bench` on the
generated samples and on the [Canterbury corpus](https://corpus.canterbury.ac.nz/), which the
script downloads from its official site and checks against a pinned SHA-256. Every antman
result is decompressed and compared before it is counted.

| Files | Original | antman | gzip -9 | bzip2 -9 | xz -9 |
|---|---:|---:|---:|---:|---:|
| Samples: text and HTML (3) | 10,524 | 17.0 % | 17.4 % | 20.9 % | 18.7 % |
| Samples: PPM images (4) | 410,341 | **10.3 %** | 19.7 % | 15.4 % | 15.8 % |
| Samples: edge cases (6) | 106,282 | 4.2 % | 4.4 % | 4.9 % | 4.6 % |
| Canterbury corpus (11) | 2,810,784 | 19.8 % | 25.9 % | 19.3 % | 17.5 % |
| All (24) | 3,337,931 | 18.1 % | 24.4 % | 18.4 % | 16.9 % |

- PPM images are where the dedicated model pays: the photo like sample shrinks to 9.8 %
  against 14.0 % for xz, the netpbm style gradient to 7.2 % against 26.8 %.
- Text and HTML land between gzip and xz: antman is smaller than `gzip -9` on 18 of the 23
  non empty files and at most 1.3 points behind on the others. On long English text, bzip2 and
  xz do better (Alice in Wonderland: 34.3 % against 28.4 % for bzip2).
- Measured locally on the files Epitech gave for the project, which are not published (song
  lyrics, saved web pages and pictures that belong to others): HTML pages 17.5 % (xz 16.3 %),
  song lyrics 40.5 % (gzip 40.5 %), PPM images 8.7 % (xz 15.2 %).

## Architecture

```
lib/       range_coder    adaptive binary range coder: the only place bits are written
           match_finder   hash chains: earlier occurrences of the next bytes
           lz_tokens      literals, matches and repeats, and their probabilities
           lz_encoder     the parse: which token at each position (general model)
           lz_decoder     every length and distance checked before use
           ppm_layout     P3 parsing, only for layouts that can be written back exactly
           image_model    neighbour colours, palette, prediction of samples
           ppm_codec      image mode: layout through LZ77, pixels through the image model
           container      14 byte header: magic, version, type, model, size, CRC-32
           codec          picks the model, stores what does not shrink, checks the result
           cli            the command line shared by both programs
           bytes, output  copies, comparisons and text written with write only
           file_io        reading a file with stat, open, read and close
antman/    compresses to the standard output (its own Makefile)
giantman/  decompresses to the standard output (its own Makefile)
build.mk   flags and sources shared by the three Makefiles
ci/        check_subject.py: the subject's rules on the delivered binaries
web/       TypeScript page around the WebAssembly builds (see web/README.md)
```

Encoder and decoder of the image model are the same code, run in two directions, so they cannot
drift apart. Decoding memory follows the data actually produced, not the size a header claims.

## Tests

```bash
make tests_run      # all of the following but fuzz
make unit           # 58 Criterion unit tests
make cli            # 60 runs of the real binaries on Linux (59 on macOS, without /dev/full)
make robustness     # 22,023 damaged inputs under AddressSanitizer and UBSan
make property       # 7,200 generated round trips under AddressSanitizer and UBSan
make fuzz CC=clang  # libFuzzer: the decoder on any input, the round trip of any input
make bench          # the table above
```

- **Round trips**: the 13 samples with each of the 3 types, the Canterbury corpus, empty files,
  one byte, the 256 byte values, zero bytes inside text, CRLF, no final newline, P3 images in
  every layout, valid or cut. The Epitech files join the command line and benchmark runs when
  they are present locally (see [tests/README.md](tests/README.md)).
- **Damaged input**: every compressed sample truncated at 300 lengths and damaged 1,500 times.
  Each copy must be refused, or decode to exactly the original.
- **Subject**: `ci/check_subject.py` on the delivered binaries (every Makefile rule, every
  imported function), and 4 tests of the check itself in `tests/ci`.
- **Web**: 68 Vitest tests (the WebAssembly builds on every sample and type, fast-check
  properties, every state of the subject check) and 32 Playwright tests in Chromium, desktop
  and Pixel 7.

Details: [tests/README.md](tests/README.md). What was wrong with the 2023 version, and how each
problem was fixed: [docs/audit-2023.md](docs/audit-2023.md).

## Deployment

Each push to `main` that passes every check publishes the web demo as a signed image holding
only its files (`web/site.Dockerfile`), with a build provenance attestation. The server installs
it after checking that the signature comes from this repository's workflow on `main`.

## Third-party software

The web demo ships code written by others: Emscripten's runtime, the musl libc and dlmalloc
compiled into the WebAssembly, two fonts, and the helpers the bundler writes into the page.
[THIRD-PARTY.md](THIRD-PARTY.md) lists them with their licences and upstreams, and the site's
[Third-party software](https://antman.adsdevelopment.site/third-party.html) page adds the exact
versions and the licence texts. Both are generated by the web build from what it really ships;
the build fails when a component, a licence or an upstream changes, never on an npm version bump.

## About

Epitech project (first year, C programming module, 2023), started in a team of two. The 2023
version stopped before compressing anything. Revised in 2026: the compressor and decompressor
written in full, the format, the tests, and the web demo.
