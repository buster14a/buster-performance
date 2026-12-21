#!/bin/bash
# One hold: the decoder census, CPU 2, every group in one process.
set -u
D=$HOME/buster-fast-bench/inflate-census-claude
cd $D || exit 1
cat /sys/kernel/mm/transparent_hugepage/enabled /proc/loadavg
args=()
for g in sqlite/clang-gz sqlite/gcc-gz sqlite/zl sqlite/zg self/zl self/zg tools/zl tools/zg; do
    args+=(--group $g inputs/$g/*.o)
done
taskset -c 2 bin/census --rounds ${ROUNDS:-11} "${args[@]}" > results/census${SUFFIX:-}.tsv
echo "census exit $?"
cat /proc/loadavg
