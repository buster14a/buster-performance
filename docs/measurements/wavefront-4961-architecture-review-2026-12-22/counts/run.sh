#!/usr/bin/env bash
# run.sh TRACES: every count of this record. TRACES holds sqlite.wfr and raddbg.wfr (README.md, "To run it again").
set -euo pipefail
here=$(cd -- "$(dirname -- "$0")" && pwd)
traces=$(cd -- "$1" && pwd)
skeleton=$here/../../wavefront-4961-body-mispredicts-2026-12-22/skeleton
out=$(mktemp -d)
trap 'rm -rf -- "$out"' EXIT
clang -O3 -march=znver5 -mno-sse4a -w -DCHAIN=0 -I"$skeleton" -o "$out/checks" "$here/checks.c"
for c in sqlite raddbg; do
    for m in 64 256; do
        for mode in kinds finder stubs; do
            echo "== $mode, $c, first $m merges"
            "$out/checks" "$mode" "$traces/$c.wfr" "$skeleton/symbols/${c}_r2.txt" "$m"
        done
    done
    echo "== frames, $c"
    "$out/checks" frames "$traces/$c.wfr"
done
echo "== instructions in the finder's loop, for 64 positions"
python3 -I "$here/loop.py" "$out/checks" find_symbols_8 find_symbols_11
