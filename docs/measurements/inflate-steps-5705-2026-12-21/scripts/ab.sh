#!/bin/bash
# One hold: the decoder census of several inflate.c variants, CPU 2, the variants taking turns as whole processes.
#   ab.sh TAG TURNS VARIANT...   (src/VARIANT/buster/compiler/inflate.c; results/TAG-VARIANT-TURN.tsv)
# Every variant is built here by the same line (the census record's flags), so that only inflate.c differs.
set -u
D=$HOME/buster-fast-bench/inflate-census-claude
S=$D/steps
cd $D || exit 1
tag=$1; turns=$2; shift 2
T=$(ls -d $HOME/.cache/buster/benchpress-clang/*/bin | head -1)
flags="-g -march=native -fwrapv -funsigned-char -fno-strict-aliasing -fno-stack-protector -O3"
mkdir -p $S/bin $S/results
for v in "$@"; do
    $T/clang $flags -Wall -Wextra -I $S/src/$v -I tree/src $S/scripts/census.c -lz -o $S/bin/census-$v || exit 1
    sha256sum $S/src/$v/buster/compiler/inflate.c $S/bin/census-$v
done
cat /sys/kernel/mm/transparent_hugepage/enabled /proc/loadavg
args=()
for g in ${GROUPS_LIST:-sqlite/zl sqlite/gcc-gz self/zl tools/zl}; do
    args+=(--group $g inputs/$g/*.o)
done
for turn in $(seq 1 $turns); do
    for v in "$@"; do
        taskset -c 2 $S/bin/census-$v --rounds ${ROUNDS:-11} "${args[@]}" > $S/results/$tag-$v-$turn.tsv 2> $S/results/$tag-$v-$turn.err
        echo "census $v turn $turn exit $?"
    done
done
cat /proc/loadavg
