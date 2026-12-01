# Audit of the 2023 version

The 2023 repository stopped at an early stage: the programs parsed their arguments but did not
compress anything yet. Every function was read, built and run, also under AddressSanitizer and
UBSan. This is what was found, and how the 2026 rewrite deals with each problem.

Severity: **critical** (data loss or memory corruption), **high** (crash or wrong result on
ordinary input), **medium** (wrong behaviour on some input), **low** (hygiene).

| # | Symptom | Cause | Severity | Fix |
|---|---|---|---|---|
| 1 | `antman` prints `txt file` instead of compressed data; `giantman` prints a percentage | The four `compress_*` functions were stubs; `giantman` compared its input with a hard coded `compressed.data` | critical | A compression library: general model, image model, stored fallback ([ADR 0001](adr/0001-compression-design.md)) |
| 2 | `antman` without arguments crashes (SIGSEGV, exit 139) | `main` read `av[1]`, which is NULL, before checking the number of arguments | high | `cli_parse` checks the count first; test `cli_parse::refuses_a_wrong_number_of_arguments` |
| 3 | `giantman` writes before its buffer when a file cannot be opened (ASan: heap buffer overflow) | `invalid_open` and `invalid_read` return -1 but the callers compared with 84, so `read(-1)` gave -1 and `buffer[-1] = '\0'` ran | critical | `read_file` returns a status named by the step that failed (stat, open, read), checked on every path; tests `read_file::tells_each_failure_apart` and the CLI cases |
| 4 | One byte written past the buffer for files of 2,147,479,560 bytes or more | `buffer[size] = '\0'` after `malloc(size)` | high | Growable buffer, no terminator needed |
| 5 | Every load allocates 2 GiB without checking the result | `malloc(2147479560)` per file, never tested for NULL | high | Reads in 64 KiB chunks into a growable buffer, checks every allocation, refuses files above 1 GiB with a clear message |
| 6 | Input silently cut when `read` returns less than asked (pipes, signals, large files) | A single `read` call | high | Reads until the end of the file, retries on `EINTR` |
| 7 | Data after a zero byte ignored: `giantman` called `a\0b` and `a\0c` identical (exit 0) | `my_strlen` and `my_strcmp` on file contents | critical | Sizes carried explicitly, CRC-32 of the original checked on decompression, tests with zero bytes |
| 8 | Division by zero on an empty file (UBSan; SIGFPE on x86) | `compressed_len * 100 / initial_len` with `initial_len == 0` | high | Removed; an empty file compresses to its 14 byte header and back |
| 9 | `./tests/a.lyr`, `../a.lyr`, `a.b.txt` or a file without extension refused | The type came from the path split on every `.`, and `file[1]` was taken as the extension | medium | The type comes from the argument only, as the subject asks; any file is accepted with any type |
| 10 | Errors end with exit code 0 (`File type not supported`) | The result of `check_type_of_file` was ignored | medium | Every error ends with 84; the CLI tests check exit codes and messages |
| 11 | Type `1abc` accepted, long digit strings overflow (undefined behaviour), and types numbered 1 HTML, 2 lyrics, 3 PPM, 4 text | `my_getnbr` on the type, a mapping that differs from the subject (1 text, 2 HTML, 3 PPM) | medium | Exactly `1`, `2` or `3`; test `cli_parse::accepts_only_types_1_to_3` |
| 12 | `giantman file type` refused | `giantman` expected one argument | medium | Both programs take a file and a type |
| 13 | Memory never freed (file contents, word arrays, structures), a structure field left uninitialised | No ownership rules | low | Each buffer has one owner and is freed; ASan leak detection in the Linux runs |
| 14 | Heap overflow in `my_str_to_word_array` on short strings, unchecked allocations | `malloc(sizeof(char *) * len + 1)`: the `+ 1` adds one byte, not one pointer | high | Removed with the path parsing |
| 15 | The helper library links only by luck | `my_showstr.c` defines a second `main`, `my_strcapitalize.c` redefines `my_str_isnalpha`, prototypes disagree with definitions (`my_putstr`, `my_putchar`) | medium | Library removed; the few helpers needed are in `lib/bytes.c` and `lib/output.c`, within the subject's seven functions |
| 16 | Error messages wrapped in terminal colour codes even in files and logs | `my_putstr_red` everywhere | low | Plain `program: file: reason` messages |
| 17 | Build warnings, `unit_tests` rules pointing to missing files, `re` building twice, header changes not rebuilt | Copied Makefiles | low | One Makefile with strict warnings, `-Werror` in CI |
| 18 | `typedef struct giantman_s {} giantman_t;` | Empty structures are a GNU extension, not ISO C | low | Removed |

## Found while rewriting

Each of these was caught by a test before the change was committed, and kept as a regression test.

| Symptom | Cause | Fix |
|---|---|---|
| P3 images failed to decompress | The parser stored each separator after reading the next sample, digits included | Separators recorded before the sample; test `ppm_parse::keeps_only_blanks_in_the_separators` |
| Random data grew by 1.4 % | Coding bytes with probabilities near one half costs slightly more than 8 bits each | Stored mode: incompressible data costs its 14 byte header, nothing more; test `codec::stores_incompressible_data_as_it_is` |
| The rewrite imported `calloc`, `realloc`, `memchr`, `memcpy`, `memmove`, `strcmp`, `fprintf`, `fputs`, `strerror`, `fstat` and `errno`, none authorized by the subject (the 2023 version only imported `open`, `read`, `write`, `malloc` and `free`) | The C library used freely | Own helpers and messages, `stat` instead of `fstat`, compiler flags that add no call; `ci/check_subject.py` fails CI on any other import ([ADR 0002](adr/0002-subject-functions.md)) |
