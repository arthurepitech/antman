#!/bin/sh
# Compressed sizes of antman next to gzip -9, bzip2 -9 and xz -9, on the
# generated samples and on the Canterbury corpus, downloaded once from its
# official site and checked against its SHA-256 (it is not redistributed
# here). The Epitech files are added when present in
# tests/fixtures/epitech-local, which is never published. Every antman result
# is decompressed and compared before it is counted. Prints Markdown tables:
# one row per group, then one per file. Sizes are in percent of the original
# (lower is better).
# Usage: sh tests/bench/ratios.sh ./antman/antman ./giantman/giantman
set -eu
export LC_ALL=C
antman=$(cd "$(dirname "$1")" && pwd)/$(basename "$1")
giantman=$(cd "$(dirname "$2")" && pwd)/$(basename "$2")
root=$(cd "$(dirname "$0")/../.." && pwd)
corpus_url=https://corpus.canterbury.ac.nz/resources/cantrbry.tar.gz
corpus_sha=f140e8a5b73d3f53198555a63bfb827889394a42f20825df33c810c3d5e3f8fb
cache=${XDG_CACHE_HOME:-$HOME/.cache}/antman-corpus
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT

sha256() {
    if command -v sha256sum > /dev/null; then sha256sum "$1"; else shasum -a 256 "$1"; fi \
        | cut -d ' ' -f 1
}

if [ ! -f "$cache/alice29.txt" ]; then
    mkdir -p "$cache"
    curl -sSfL -o "$work/corpus.tar.gz" "$corpus_url"
    [ "$(sha256 "$work/corpus.tar.gz")" = "$corpus_sha" ] || {
        echo "the Canterbury corpus does not match its checksum" >&2
        exit 1
    }
    tar xzf "$work/corpus.tar.gz" -C "$cache"
fi

size() {
    wc -c | tr -d ' '
}

local="local, not published"
for file in "$root"/tests/fixtures/samples/* "$cache"/* "$root"/tests/fixtures/epitech-local/*/*; do
    [ -f "$file" ] || continue
    case "$file" in
        */epitech-local/ppm/*) type=3 group="Epitech PPM images ($local)" ;;
        */epitech-local/html/*) type=2 group="Epitech HTML pages ($local)" ;;
        */epitech-local/*) type=1 group="Epitech song lyrics ($local)" ;;
        */samples/broken.ppm | */samples/*.bin | */samples/empty.txt | */samples/one-byte.txt)
            type=$([ "${file##*.}" = ppm ] && echo 3 || echo 1) group="Samples: edge cases" ;;
        */samples/*.ppm) type=3 group="Samples: PPM images" ;;
        */samples/*.html) type=2 group="Samples: text and HTML" ;;
        */samples/*) type=1 group="Samples: text and HTML" ;;
        *.html) type=2 group="Canterbury corpus" ;;
        *) type=1 group="Canterbury corpus" ;;
    esac
    "$antman" "$file" "$type" > "$work/packed"
    "$giantman" "$work/packed" "$type" | cmp -s - "$file" || {
        echo "$file does not round trip" >&2
        exit 1
    }
    printf '%s|%s|%s|%s|%s|%s|%s|%s\n' "$group" \
        "$(basename "$file" | sed 's/^test_files_students-[0-9]-//')" "$type" \
        "$(size < "$file")" "$(size < "$work/packed")" "$(gzip -9c "$file" | size)" \
        "$(bzip2 -9c "$file" | size)" "$(xz -9c "$file" | size)"
done > "$work/sizes"

awk -F '|' '
function pct(a, b) { return b == 0 ? "-" : sprintf("%.1f %%", 100 * a / b) }
{
    print "| " $2 " | " $3 " | " $4 " | " pct($5, $4) " | " pct($6, $4) " | " pct($7, $4) " | " pct($8, $4) " |" > "/dev/stderr"
    if (!($1 in o)) order[++groups] = $1
    count[$1]++; o[$1] += $4; a[$1] += $5; g[$1] += $6; b[$1] += $7; x[$1] += $8
    if (index($1, "not published") == 0) {
        n++; to += $4; ta += $5; tg += $6; tb += $7; tx += $8
    }
}
END {
    print "| Files | Original | antman | gzip -9 | bzip2 -9 | xz -9 |"
    print "|---|---:|---:|---:|---:|---:|"
    for (i = 1; i <= groups; i++) {
        k = order[i]
        if (index(k, "not published") > 0) continue
        print "| " k " (" count[k] ") | " o[k] " | " pct(a[k], o[k]) " | " pct(g[k], o[k]) " | " pct(b[k], o[k]) " | " pct(x[k], o[k]) " |"
    }
    print "| **All published** (" n ") | " to " | " pct(ta, to) " | " pct(tg, to) " | " pct(tb, to) " | " pct(tx, to) " |"
    for (i = 1; i <= groups; i++) {
        k = order[i]
        if (index(k, "not published") == 0) continue
        print "| " k " (" count[k] ") | " o[k] " | " pct(a[k], o[k]) " | " pct(g[k], o[k]) " | " pct(b[k], o[k]) " | " pct(x[k], o[k]) " |"
    }
}' "$work/sizes" 2> "$work/files"
echo
echo "| File | Type | Original | antman | gzip -9 | bzip2 -9 | xz -9 |"
echo "|---|---|---:|---:|---:|---:|---:|"
cat "$work/files"
