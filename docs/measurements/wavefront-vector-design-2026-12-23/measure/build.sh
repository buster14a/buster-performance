#!/bin/sh
# Builds bench-PAD and alone into $1, for the pads 0, 16, 32 and 48. $2 is an assembly file of buster-wf-cc made with LLVM's basic allocator; from it
# come wf-SHIFT-PAD, whose wide spill slots start SHIFT bytes past a multiple of 64.
set -e
here=$(cd "$(dirname "$0")" && pwd); out=$1; mkdir -p "$out"; cd "$out"
python3 "$here/gen.py" kernels.S
clang -O2 -march=x86-64-v4 -mtune=znver5 -mllvm -regalloc=basic -S "$here/tile.c" -o tile.s
for s in 0 16 32 48; do python3 "$here/move_spills.py" tile.s tile_$s.s $s; sed -i "s/\bTILE\b/tile_$s/g" tile_$s.s; done
clang -O2 -march=x86-64-v4 -ffp-contract=off -w -c "$here/bench.c" -o bench.o
clang -O1 -march=x86-64-v4 -w -static "$here/alone.c" -o alone
for p in 0 16 32 48; do
    for f in kernels.S tile_0.s tile_16.s tile_32.s tile_48.s; do awk -v p=$p '{print} /^[ \t]*\.text/ && !d {print "\t.p2align 6"; if (p) print "\t.skip " p ", 0x90"; d = 1}' $f > p.S; clang -march=x86-64-v4 -c p.S -o ${f%.*}-$p.o; done
    clang -static kernels-$p.o tile_0-$p.o tile_16-$p.o tile_32-$p.o tile_48-$p.o bench.o -lm -o bench-$p
done
if [ -n "$2" ]; then
    for s in 0 16; do python3 "$here/move_spills.py" "$2" wf_$s.s $s
        for p in 0 16 32 48; do awk -v p=$p '{print} /^[ \t]*\.text/ && !d {print "\t.p2align 6"; if (p) print "\t.skip " p ", 0x90"; d = 1}' wf_$s.s > w-$s-$p.s; (clang -c w-$s-$p.s -o w-$s-$p.o && clang -static w-$s-$p.o -lpthread -o wf-$s-$p) & done; wait
    done
fi
