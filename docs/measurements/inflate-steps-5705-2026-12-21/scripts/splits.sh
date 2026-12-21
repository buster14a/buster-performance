#!/bin/bash
# One hold: the streams' counts alone (no timing), with why matches are no step: splits.sh VARIANT
set -u
D=$HOME/buster-fast-bench/inflate-census-claude
S=$D/steps
cd $D || exit 1
T=$(ls -d $HOME/.cache/buster/benchpress-clang/*/bin | head -1)
flags="-g -march=native -fwrapv -funsigned-char -fno-strict-aliasing -fno-stack-protector -O3"
$T/clang $flags -Wall -Wextra -I $S/src/$1 -I tree/src $S/scripts/census.c -lz -o $S/bin/census-$1 || exit 1
args=()
for g in sqlite/zl sqlite/gcc-gz self/zl tools/zl; do
    args+=(--group $g inputs/$g/*.o)
done
taskset -c 2 $S/bin/census-$1 --no-time "${args[@]}" | grep -v "^kind" > $S/results/splits.tsv
echo "splits exit $?"
