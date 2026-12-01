# 0002. Only the functions the subject authorizes, checked on the binaries

Status: accepted (2026)

## Context

The subject lists the only functions the programs may call: `open`, `read`, `write`, `close`,
`malloc`, `free` and `stat`. The first rewrite used the C library freely: measured with `nm -u`,
both binaries imported `calloc`, `realloc`, `memchr`, `memcpy`, `memmove`, `strcmp`, `fprintf`,
`fputs`, `strerror`, `fstat` and `errno`. The point of the project is to work within the list,
and to show that it does.

Compilers can also add calls the code never writes: a copy loop becomes `memcpy`, a zeroed
array `memset`, `abs` a call to the library once builtins are off, and a fortified build
(Ubuntu's default) turns `read` into `__read_chk` when it knows the buffer size.

## Decision

- **Helpers written for the project** (`lib/bytes.c`): copy, move, compare, find, zeroed
  allocation with `malloc`, text length and comparison. `lib/output.c` writes text and numbers
  with `write`. The byte buffer grows with `malloc`, a copy and `free`.
- **Errors without errno**: the failing step names the reason. `stat` on the path finds the
  file and tells a directory apart (no `fstat`), `open` then fails only when the file cannot be
  read. The programs write their own messages and `main` returns 84 (no `exit`).
- **No call added by the compiler**: `SUBJECT_FLAGS` in `build.mk` passes `-fno-builtin`,
  `-U_FORTIFY_SOURCE` and, for GCC, `-fno-tree-loop-distribute-patterns`. It stays apart from
  `CFLAGS`, so a caller overriding `CFLAGS` keeps it. Large structures are filled field by field
  rather than copied or initialized as a whole.
- **Checked on the delivered binaries**: `ci/check_subject.py` builds with the project's
  Makefiles on x86-64 Linux, inside the Debian image of `ci/subject.Dockerfile` pinned by
  digest (Ubuntu's gcc, on the CI runner, fortifies and protects the stack by default; Debian's
  does not, so the record is what the delivered Makefiles produce). It runs every rule (root,
  `antman/`, `giantman/`), reads `nm -u`, and fails on any function missing from
  `subject/allowed-functions.txt`. The symbols of the
  compiler and of the C start-up code (`__libc_start_main`, `__cxa_finalize`, `__gmon_start__`,
  `__stack_chk_fail`, `_ITM_*`) are listed apart; no `__*_chk` name is ever read as its plain
  function. `functions.json` records the image and the compiler, and is embedded by the site
  build of the same CI run, which shows it as verified only for its own commit.

Tests, fuzz targets and the WebAssembly glue may use anything: only the two binaries are
checked. The browser build compiles the same sources; Emscripten's C library provides `open`,
`read`, `write` and `stat` over files held in memory.

## Consequences

- Both binaries import exactly the seven authorized functions (gcc 14 and clang 19 on Debian 13,
  gcc on Ubuntu 24.04 in CI). The compressed bytes are identical to those of the previous build,
  and the speed is the same within measurement noise.
- Without errno, a file whose parent directory cannot be searched is reported as missing: `stat`
  fails the same way for both.
- A new call to a library function, or a compiler that starts emitting one, fails CI before the
  site is published.
