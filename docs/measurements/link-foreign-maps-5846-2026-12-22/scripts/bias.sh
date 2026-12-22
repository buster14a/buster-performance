#!/bin/bash
# A biased section-symbol reference through each linker (buster#5846). usage: bias.sh WORKDIR LINKER...
# Needs a.s, m.c and turn.c beside it: turn rewrites an object's references into mergeable sections to the section's
# own symbol, keeping their addends' bias.
here=$(cd "$(dirname "$0")" && pwd); mkdir -p "$1"; cd "$1" || exit 1; shift
clang -c "$here/bias/a.s" -o a.o
sed 's/first of a/another first, of b/; s/globl f/globl g/; s/^f:/g:/' "$here/bias/a.s" > b.s
clang -c b.s -o b.o && clang -O2 -fPIE -c "$here/bias/m.c" -o m.o && clang -w -o turn "$here/bias/turn.c" && ./turn b.o c.o
readelf -rW b.o c.o | grep PC32
for l in "$@"; do
    echo "== $("$l" --version | head -1)"
    clang -pie --ld-path="$l" a.o b.o m.o -o x1 && ./x1 | tr '\n' '|'; echo " <- the string's own symbol"
    clang -pie --ld-path="$l" a.o c.o m.o -o x2 && ./x2 | tr '\n' '|'; echo " <- the section's symbol, with the bias"
done
