#!/bin/sh
# __COUNTER__ read by #if next to text that also expands it (buster#5317): compiles each file with buster-wf-cc
# at its default tile target and at --tile-target 16..80, and with clang, and prints the objects' symbols and values.
# Usage: WF=/path/to/buster-wf-cc [CLANG=clang] sh run.sh
set -u
WF=${WF:?set WF to buster-wf-cc}
CLANG=${CLANG:-clang}
T=$(mktemp -d)
here=$(cd "$(dirname "$0")" && pwd)
vals() { python3 -I "$here/symvals.py" "$1" | tr ' ' '\n' | grep -v -E '^(filler_[0-9]+)=' | tr '\n' ' '; }
for f in ctr seq viamacro uniq ids far; do
    echo "== $f.c"
    "$CLANG" -c "$here/$f.c" -o "$T/c.o"
    echo "   clang:              $(vals "$T/c.o")"
    "$WF" -c "$here/$f.c" -o "$T/w.o"
    echo "   wf default:         $(vals "$T/w.o")"
    for t in 16 32 48 64 80; do
        "$WF" --tile-target $t -c "$here/$f.c" -o "$T/w$t.o"
        echo "   wf --tile-target $t: $(vals "$T/w$t.o")"
    done
done
echo "buster-wf-cc sha256 $(sha256sum "$WF" | cut -d' ' -f1)"
echo "clang: $("$CLANG" --version | head -1)"
rm -rf "$T"
