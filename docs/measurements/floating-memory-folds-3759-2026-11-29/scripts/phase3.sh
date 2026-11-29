#!/bin/bash
# buster#2829 (PR #3759), phase 3: the 25 kernels' timings, every build at four placements in three rounds, the builds'
# order reversed every other round and placement; one hold of the lock per build, placement and round.
set -u
R=~/buster-fast-bench/2829-claude
cd $R || exit 1
export EXCLUSIVE_OWNER=claude-2829 EXCLUSIVE_TITLE="buster #2829: floating memory operands (PR #3759)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/3759
LOCK=~/buster-fast-bench/exclusive.sh
step() { echo "$(date -u +%FT%TZ) $*" >> $R/progress.txt; }
for MARCH in znver5 x86-64; do
    out=$R/loops/out/$MARCH/results.txt
    : > $out
    for PAD in 0 16 32 48; do
        for ROUND in 1 2 3; do
            names=(clang base head base-unroll head-unroll)
            if (( (ROUND + PAD / 16) % 2 )); then names=(head-unroll base-unroll head base clang); fi
            for NAME in "${names[@]}"; do
                $LOCK bash -c "timeout 900 $R/loops/run-one.sh $MARCH $NAME $PAD $ROUND" >> $out 2>> $R/loops/out/$MARCH/run.log
            done
        done
        step "kernels ran $MARCH pad $PAD"
    done
done
step "phase3 done"
