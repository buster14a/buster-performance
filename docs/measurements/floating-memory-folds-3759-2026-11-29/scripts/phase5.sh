#!/bin/bash
# buster#2829 (PR #3759), phase 5: after phase 4, Lua in eight more recorded object orders (lua-orders-more.txt, chosen
# before any of their timings), linked and checked as phase 4's, then all twelve orders timed by time-runs per target and
# script, one hold of the lock each.
set -u
R=~/buster-fast-bench/2829-claude
cd $R || exit 1
export EXCLUSIVE_OWNER=claude-2829 EXCLUSIVE_TITLE="buster #2829: floating memory operands (PR #3759)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/3759
LOCK=~/buster-fast-bench/exclusive.sh
step() { echo "$(date -u +%FT%TZ) $*" >> $R/progress.txt; }
until grep -q "phase4 done" $R/progress.txt; do sleep 20; done
CLANG=$(ls -d ~/.cache/buster/benchpress-clang/*/bin/clang | head -1)
DRIVER=$R/base/build/compiler
P=$R/programs
for MARCH in znver5 x86-64; do
    $LOCK bash -c "
        set -e
        while read order objects; do
            for side in base head; do
                files=\$(for o in \$objects; do printf '%s ' $P/\$side-$MARCH/\$o.o; done)
                $CLANG -no-pie \$files -lm -ldl -o $P/exe/lua-$MARCH-\$side-\$order
            done
        done < $R/lua-orders-more.txt
        for order in 4 5 6 7 8 9 10 11; do
            for side in base head; do
                exe=$P/exe/lua-$MARCH-\$side-\$order
                for s in arithmetic calls closures strings tables; do
                    timeout 60 taskset -c 2 \$exe $R/inputs/scripts/\$s.lua > $P/receipts/\$(basename \$exe)-\$s.out
                    cmp $P/receipts/\$(basename \$exe)-\$s.out $R/inputs/ref/\$s-clang0.out
                done
            done
        done
    " > $P/receipts/link-more-$MARCH.log 2>&1
    step "more Lua orders linked and checked $MARCH: $?"
done
sha256sum $P/exe/lua-* > $P/exe-lua.sha256
for MARCH in znver5 x86-64; do
    builds=()
    for order in 0 1 2 3 4 5 6 7 8 9 10 11; do builds+=(--build base $P/exe/lua-$MARCH-base-$order --build head $P/exe/lua-$MARCH-head-$order); done
    for s in arithmetic calls closures strings tables; do
        $LOCK timeout 1200 taskset -c 2 $DRIVER time-runs --runs 12 --warmups 1 "${builds[@]}" --list $R/inputs/scripts/$s.lua > $P/receipts/time12-$s-$MARCH.txt 2> $P/receipts/time12-$s-$MARCH.log
        step "timed twelve orders $s $MARCH: $?"
    done
done
step "phase5 done"
