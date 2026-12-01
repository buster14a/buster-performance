#!/bin/bash
set -euo pipefail
printf 'arch\tbuild\tkernel\tlength\tns_per_call\tdigest\n' > results/short.tsv
./lock.sh timeout 60 "$CLANG" -O2 -Iinputs -c short.c -o results/short.o
for arch in znver5 x86-64; do
    for build in base head clang; do
        ./lock.sh timeout 20 "$CLANG" results/short.o "results/$arch-$build.o" -o results/short-run
        ./lock.sh taskset -c 2 timeout 60 results/short-run | awk -v a="$arch" -v b="$build" '{print a "\t" b "\t" $0}' >> results/short.tsv
    done
done
