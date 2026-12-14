#!/bin/sh
# Builds the wavefront -c driver at 4c2484d6b as docs/commands/wavefront.md says, and runs the address-of probes.
set -u
cd "$(dirname "$0")"
CLANG=${CLANG:-$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang}
mkdir -p build
"$CLANG" -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -static -Isrc tools/wavefront/wf_cc.c -o build/buster-wf-cc || exit 1
for t in b1 a1 a2 a3 a4 a5 a6; do
  "$CLANG" -O0 $t.c -o $t.clang 2>/dev/null; ./$t.clang; want=$?
  if ./build/buster-wf-cc -c $t.c -o $t.o 2> $t.err && "$CLANG" $t.o -o $t.wf 2>> $t.err; then ./$t.wf 2>/dev/null; got=$?; else got="compile failed"; fi
  echo "$t: clang -O0 exits $want; wavefront exits $got"
done
objdump -d --no-show-raw-insn a1.o | sed -n "/<f>:/,/ret/p"
