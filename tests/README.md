# Tests

| Folder | Content |
|---|---|
| `fixtures/epitech-local/` | Not in the repository (ignored by git): the files given with the subject, copied by hand |
| `fixtures/samples/` | Samples written by `fixtures/make_samples.py`, one per type and edge case, also served by the web demo |
| `unit/` | Criterion unit tests of every module of `lib/` |
| `cli/` | `run_cli.sh`: the real binaries, round trips and every misuse |
| `robustness/` | Damaged copies of compressed files, decoded in memory under ASan and UBSan |
| `property/` | Generated inputs (bytes, runs, words, P3 images in any layout), each compressed and decompressed |
| `fuzz/` | libFuzzer targets: the decoder on any input, the round trip of any input |
| `bench/` | `ratios.sh`: sizes next to gzip, bzip2 and xz on the samples and the Canterbury corpus |
| `ci/` | Tests of `ci/check_subject.py`, on the built binaries (x86-64 Linux) |

## Running them

```bash
make tests_run      # unit, cli, robustness, property
make fuzz CC=clang  # needs LLVM clang; FUZZ_TIME=60 seconds per target by default
make bench          # downloads the Canterbury corpus once (SHA-256 checked)
```

On macOS, Criterion comes from Homebrew: `make unit CPPFLAGS="-I/opt/homebrew/include"
LDFLAGS="-L/opt/homebrew/lib"`.

The subject's check runs in the pinned Debian image CI uses, with Docker on x86-64:
`make check-functions` (it also runs the tests of `tests/ci`).

## The Epitech files, locally

The subject comes with test files (song lyrics, saved web pages, pictures) that belong to others
and to Epitech's course material: they are never committed. To use them, copy them by hand from
the Epitech repository of the project:

```
tests/fixtures/epitech-local/lyr/   the .lyr files (type 1)
tests/fixtures/epitech-local/html/  the .html files (type 2)
tests/fixtures/epitech-local/ppm/   the .ppm files (type 3)
```

`make cli` then also round trips each of them with its type, and `make bench` adds them to its
tables, marked "local, not published". Every test passes without them.

## Rebuilding the samples

```bash
python3 tests/fixtures/make_samples.py
```

The script is deterministic: it writes the same bytes on every run. When a sample changes, the
web demo's list in `web/src/samples.ts` and its integration test follow.

## Replaying a failure

The robustness and property harnesses use a fixed xorshift seed, so a failure replays on any
machine. The property harness saves the failing input to `property_failure.bin`, ready for
`./antman/antman property_failure.bin 1`.
