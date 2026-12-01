#!/bin/sh
# Runs the real antman and giantman binaries: every fixture must come back
# byte for byte, and every misuse must fail with exit code 84, a clear
# message on the error output and nothing on the standard output. The
# Epitech files are only checked when they are present locally.
# Usage: sh tests/cli/run_cli.sh ./antman/antman ./giantman/giantman
set -u
antman=$(cd "$(dirname "$1")" && pwd)/$(basename "$1")
giantman=$(cd "$(dirname "$2")" && pwd)/$(basename "$2")
root=$(cd "$(dirname "$0")/.." && pwd)
work=$(mktemp -d)
trap 'chmod -R u+rw "$work"; rm -rf "$work"' EXIT
passed=0
failed=0

fail() {
    failed=$((failed + 1))
    echo "FAIL $*"
}

type_of() {
    case "$1" in
        *.ppm) echo 3 ;;
        *.html) echo 2 ;;
        *) echo 1 ;;
    esac
}

round_trip() {
    "$antman" "$1" "$2" > "$work/packed" 2> "$work/err" \
        && "$giantman" "$work/packed" "$2" > "$work/back" 2>> "$work/err" \
        && cmp -s "$1" "$work/back" && [ ! -s "$work/err" ]
}

# expect <exit code> <expected error output> <command...>
expect() {
    code=$1
    message=$2
    shift 2
    "$@" > "$work/out" 2> "$work/err"
    got=$?
    if [ "$got" -ne "$code" ]; then
        fail "$* exited with $got, expected $code"
    elif [ -n "$message" ] && [ "$(cat "$work/err")" != "$message" ]; then
        fail "$*: error output was '$(cat "$work/err")'"
    elif [ "$code" -ne 0 ] && [ -s "$work/out" ]; then
        fail "$*: wrote on the standard output while failing"
    else
        passed=$((passed + 1))
    fi
}

for file in "$root"/fixtures/samples/* "$root"/fixtures/epitech-local/*/*; do
    [ -f "$file" ] || continue
    case "$file" in
        */samples/*) types="1 2 3" ;;
        *) types=$(type_of "$file") ;;
    esac
    for type in $types; do
        if round_trip "$file" "$type"; then
            passed=$((passed + 1))
        else
            fail "round trip of ${file#"$root"/} with type $type"
        fi
    done
done

cd "$work" || exit 1
printf 'Small things, small things\n' > song.txt
"$antman" song.txt 1 > song.ant
head -c 20 song.ant > cut.ant
cp song.ant flipped.ant
printf '\377' | dd of=flipped.ant bs=1 seek=24 conv=notrunc 2> /dev/null
mkdir folder
usage="antman: expected a file and a type, see antman -h"

expect 84 "$usage" "$antman"
expect 84 "$usage" "$antman" song.txt
expect 84 "$usage" "$antman" song.txt 1 extra
expect 84 "giantman: expected a file and a type, see giantman -h" "$giantman"
for type in 0 4 12 1a ""; do
    expect 84 "antman: invalid type '$type': use 1 (text), 2 (HTML) or 3 (PPM image)" \
        "$antman" song.txt "$type"
done
expect 84 "antman: missing.txt: No such file or directory" "$antman" missing.txt 1
expect 84 "antman: folder: Is a directory" "$antman" folder 1
expect 84 "giantman: song.txt: not a file compressed by antman" "$giantman" song.txt 1
expect 84 "giantman: song.ant: compressed as type 1 (text), not 2 (HTML)" "$giantman" song.ant 2
expect 84 "giantman: cut.ant: truncated: the compressed data stops too early" "$giantman" cut.ant 1
expect 84 "" "$giantman" flipped.ant 1
expect 0 "" "$antman" -h
expect 0 "" "$giantman" --help
cp song.txt readonly.txt
chmod 444 readonly.txt
expect 0 "" "$antman" readonly.txt 1
"$antman" readonly.txt 1 > readonly.ant
chmod 444 readonly.ant
if "$giantman" readonly.ant 1 | cmp -s - song.txt; then
    passed=$((passed + 1))
else
    fail "a read-only compressed file does not come back"
fi
if [ "$(id -u)" -ne 0 ]; then
    cp song.txt locked.txt
    chmod 000 locked.txt
    expect 84 "antman: locked.txt: Permission denied" "$antman" locked.txt 1
fi
if [ -w /dev/full ]; then
    "$antman" song.txt 1 > /dev/full 2> err
    code=$?
    if [ "$code" -eq 84 ] && grep -q "cannot write the output" err; then
        passed=$((passed + 1))
    else
        fail "a full disk is not reported (exit $code)"
    fi
fi

echo "cli: $passed passed, $failed failed"
[ "$failed" -eq 0 ]
