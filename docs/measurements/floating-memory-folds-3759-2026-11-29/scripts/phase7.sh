#!/bin/bash
# buster#2829 (PR #3759), phase 7: whether ltable.o carries znver5 calls.lua's +0.94% (phase 5). Lua at znver5 in the twelve
# orders of phases 4 and 5, linked from head's objects but main's ltable.o (head-maintable) and from main's but head's ltable.o
# (main-headtable), checked against clang -O0's output, then calls.lua timed over all four builds' twelve orders.
set -u
R=~/buster-fast-bench/2829-claude
cd $R || exit 1
export EXCLUSIVE_OWNER=claude-2829 EXCLUSIVE_TITLE="buster #2829: floating memory operands (PR #3759)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/3759
LOCK=~/buster-fast-bench/exclusive.sh
step() { echo "$(date -u +%FT%TZ) $*" >> $R/progress.txt; }
CLANG=$(ls -d ~/.cache/buster/benchpress-clang/*/bin/clang | head -1)
DRIVER=$R/base/build/compiler
P=$R/programs
MARCH=znver5
$LOCK bash -c "
    set -e
    cat $R/lua-orders.txt $R/lua-orders-more.txt | while read order objects; do
        for mix in head-maintable main-headtable; do
            files=\$(for o in \$objects; do
                side=\$([ \$mix = head-maintable ] && echo head || echo base)
                if [ \$o = ltable ]; then side=\$([ \$mix = head-maintable ] && echo base || echo head); fi
                printf '%s ' $P/\$side-$MARCH/\$o.o
            done)
            $CLANG -no-pie \$files -lm -ldl -o $P/exe/lua-$MARCH-\$mix-\$order
            timeout 60 taskset -c 2 $P/exe/lua-$MARCH-\$mix-\$order $R/inputs/scripts/calls.lua > $P/receipts/lua-$MARCH-\$mix-\$order-calls.out
            cmp $P/receipts/lua-$MARCH-\$mix-\$order-calls.out $R/inputs/ref/calls-clang0.out
        done
    done
" > $P/receipts/link-mixtable-$MARCH.log 2>&1
step "mixed ltable.o builds linked and checked: $?"
builds=()
for order in 0 1 2 3 4 5 6 7 8 9 10 11; do
    builds+=(--build base $P/exe/lua-$MARCH-base-$order --build head $P/exe/lua-$MARCH-head-$order --build head-maintable $P/exe/lua-$MARCH-head-maintable-$order --build main-headtable $P/exe/lua-$MARCH-main-headtable-$order)
done
$LOCK timeout 1200 taskset -c 2 $DRIVER time-runs --runs 12 --warmups 1 "${builds[@]}" --list $R/inputs/scripts/calls.lua > $P/receipts/time-mixtable-calls-$MARCH.txt 2> $P/receipts/time-mixtable-calls-$MARCH.log
step "timed mixed ltable calls $MARCH: $?"
step "phase7 done"
