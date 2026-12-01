# Tests

| Folder | Content |
|---|---|
| `fixtures/epitech/` | The files given with the subject: song lyrics, HTML pages, PPM images |
| `fixtures/samples/` | Samples written by `fixtures/make_samples.py`, one per type and edge case, also served by the web demo |
| `unit/` | Criterion unit tests of every module of `lib/` |
| `cli/` | `run_cli.sh`: the real binaries, round trips and every misuse |
| `robustness/` | Damaged copies of compressed files, decoded in memory under ASan and UBSan |
| `property/` | Generated inputs (bytes, runs, words, P3 images in any layout), each compressed and decompressed |
| `fuzz/` | libFuzzer targets: the decoder on any input, the round trip of any input |
| `bench/` | `ratios.sh`: sizes next to gzip, bzip2 and xz on the Epitech files and the Canterbury corpus |

## Running them

```bash
make tests_run      # unit, cli, robustness, property
make fuzz CC=clang  # needs LLVM clang; FUZZ_TIME=60 seconds per target by default
make bench          # downloads the Canterbury corpus once (SHA-256 checked)
```

On macOS, Criterion comes from Homebrew: `make unit CPPFLAGS="-Iinclude -I/opt/homebrew/include"
LDFLAGS="-L/opt/homebrew/lib"`.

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
