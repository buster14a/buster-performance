#!/bin/bash
# One hold: the decoder census of several inflate.c variants, CPU 2, the variants taking turns as whole processes.
#   ab.sh TAG TURNS VARIANT...   (variants/VARIANT/buster/compiler/inflate.c; results/TAG-VARIANT-TURN.tsv)
set -u
D=$HOME/buster-fast-bench/5730-opencode
cd $D || exit 1
tag=$1; turns=$2; shift 2
T=$(ls -d $HOME/.cache/buster/benchpress-clang/*/bin | head -1)
flags="-g -march=native -fwrapv -funsigned-char -fno-strict-aliasing -fno-stack-protector -O3"
mkdir -p bin results
for v in "$@"; do
    $T/clang $flags -Wall -Wextra -I $D/variants/$v -I tree/src scripts/census.c -lz -o bin/census-$v || exit 1
    sha256sum variants/$v/buster/compiler/inflate.c bin/census-$v
done
cat /sys/kernel/mm/transparent_hugepage/enabled /proc/loadavg
ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -8
args=()
for g in ${GROUPS_LIST:-sqlite/zl sqlite/gcc-gz self/zl tools/zl}; do
    args+=(--group $g inputs/$g/*.o)
done
for turn in $(seq 1 $turns); do
    for v in "$@"; do
        taskset -c 2 bin/census-$v --rounds ${ROUNDS:-11} "${args[@]}" > results/$tag-$v-$turn.tsv 2> results/$tag-$v-$turn.err
        echo "census $v turn $turn exit $?"
    done
done
cat /proc/loadavg
ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -8
