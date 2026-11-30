#!/bin/bash
# buster#2829 (PR #3759), phase 3b: the rest of phase 3 (znver5's 48-byte placement, x86-64's four) with one hold of the
# lock per placement and round, its five builds in turn in the alternating order, as the 9700X's queue grew to nine
# waiters while phase 3 took a hold per build.
set -u
R=~/buster-fast-bench/2829-claude
cd $R || exit 1
export EXCLUSIVE_OWNER=claude-2829 EXCLUSIVE_TITLE="buster #2829: floating memory operands (PR #3759)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/3759
LOCK=~/buster-fast-bench/exclusive.sh
step() { echo "$(date -u +%FT%TZ) $*" >> $R/progress.txt; }
run_pad()
{
    MARCH=$1
    PAD=$2
    out=$R/loops/out/$MARCH/results.txt
    for ROUND in 1 2 3; do
        names="clang base head base-unroll head-unroll"
        if (( (ROUND + PAD / 16) % 2 )); then names="head-unroll base-unroll head base clang"; fi
        $LOCK bash -c "for NAME in $names; do timeout 900 $R/loops/run-one.sh $MARCH \$NAME $PAD $ROUND; done" >> $out 2>> $R/loops/out/$MARCH/run.log
    done
    step "kernels ran $MARCH pad $PAD"
}
run_pad znver5 48
: > $R/loops/out/x86-64/results.txt
for PAD in 0 16 32 48; do
    run_pad x86-64 $PAD
done
step "phase3 done"
