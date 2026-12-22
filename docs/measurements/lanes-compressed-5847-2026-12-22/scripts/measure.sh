#!/bin/bash
# The measurement's holds, each a run of its own under the lock: the streams on CPU 2, then the sweeps, unpinned.
#   measure.sh TAG HOLDS SELF-ROUNDS SQLITE-ROUNDS
set -u
D=$HOME/buster-fast-bench/5847-claude
cd $D || exit 1
T=$(ls -d $HOME/.cache/buster/benchpress-clang/*/bin | head -1)
flags="-g -march=native -fwrapv -funsigned-char -fno-strict-aliasing -fno-stack-protector -O3"
$T/clang $flags -Wno-unused-function -I tree/src scripts/streams.c -o bin/streams || exit 1
$T/clang $flags scripts/sweep.c -o bin/sweep || exit 1
tag=$1
scripts/hold.sh $tag-streams scripts/streams.sh
for hold in $(seq 1 $2); do
    scripts/hold.sh $tag-self-$hold scripts/sweep.sh $tag self $hold $3
    scripts/hold.sh $tag-sqlite-$hold scripts/sweep.sh $tag sqlite $hold $4
done
echo done > results/$tag.done
