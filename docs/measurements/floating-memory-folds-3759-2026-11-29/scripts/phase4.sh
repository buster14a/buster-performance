#!/bin/bash
# buster#2829 (PR #3759), phase 4: speedtest1 and Lua by main's and head's objects (phase 2), linked by clang the same
# way for both: Lua in four recorded object orders (lua-orders.txt, the first the Makefile's), speedtest1 behind 0, 16,
# 32 and 48 bytes of padding. Every executable's output checked (speedtest1's verification hash, each script's against
# clang -O0's) before time-runs compares them, one hold of the lock per target and program.
set -u
R=~/buster-fast-bench/2829-claude
cd $R || exit 1
export EXCLUSIVE_OWNER=claude-2829 EXCLUSIVE_TITLE="buster #2829: floating memory operands (PR #3759)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/3759
LOCK=~/buster-fast-bench/exclusive.sh
step() { echo "$(date -u +%FT%TZ) $*" >> $R/progress.txt; }
CLANG=$(ls -d ~/.cache/buster/benchpress-clang/*/bin/clang | head -1)
DRIVER=$R/base/build/compiler
P=$R/programs
mkdir -p $P/exe $P/receipts $P/db
for pad in 0 16 32 48; do
    printf '.text\n.p2align 6\n.fill %d,1,0x90\n.section .note.GNU-stack,"",@progbits\n' "$pad" > $P/exe/pad-$pad.s
done
for MARCH in znver5 x86-64; do
    $LOCK bash -c "
        set -e
        for pad in 0 16 32 48; do
            $CLANG -c $P/exe/pad-\$pad.s -o $P/exe/pad-\$pad.o
            for side in base head; do
                $CLANG -no-pie $P/exe/pad-\$pad.o $P/\$side-$MARCH/speedtest1.o -lm -o $P/exe/speedtest1-$MARCH-\$side-\$pad
            done
        done
        while read order objects; do
            for side in base head; do
                files=\$(for o in \$objects; do printf '%s ' $P/\$side-$MARCH/\$o.o; done)
                $CLANG -no-pie \$files -lm -ldl -o $P/exe/lua-$MARCH-\$side-\$order
            done
        done < $R/lua-orders.txt
        for exe in $P/exe/speedtest1-$MARCH-*; do
            timeout 120 taskset -c 2 \$exe --shrink-memory --reprepare --stats --journal wal --size 5 --heap 40000000 64 --testset mix1 --verify $P/db/verify.db > $P/receipts/\$(basename \$exe).verify
            grep -qx 'Verification Hash: 1248168 a7fa3957840af6d608d53fcdd57a125b35385b9d1e813739' $P/receipts/\$(basename \$exe).verify
        done
        for exe in $P/exe/lua-$MARCH-*; do
            for s in arithmetic calls closures strings tables; do
                timeout 60 taskset -c 2 \$exe $R/inputs/scripts/\$s.lua > $P/receipts/\$(basename \$exe)-\$s.out
                cmp $P/receipts/\$(basename \$exe)-\$s.out $R/inputs/ref/\$s-clang0.out
            done
        done
    " > $P/receipts/link-$MARCH.log 2>&1
    step "programs linked and checked $MARCH: $?"
done
sha256sum $P/exe/speedtest1-* $P/exe/lua-* > $P/exe.sha256
for MARCH in znver5 x86-64; do
    builds=()
    for pad in 0 16 32 48; do builds+=(--build base $P/exe/speedtest1-$MARCH-base-$pad --build head $P/exe/speedtest1-$MARCH-head-$pad); done
    $LOCK timeout 900 taskset -c 2 $DRIVER time-runs --runs 8 --warmups 1 "${builds[@]}" --list --shrink-memory --reprepare --stats --journal wal --size 5 --heap 40000000 64 --testset mix1 $P/db/speedtest1.db > $P/receipts/time-speedtest1-$MARCH.txt 2> $P/receipts/time-speedtest1-$MARCH.log
    step "timed speedtest1 $MARCH: $?"
    builds=()
    for order in 0 1 2 3; do builds+=(--build base $P/exe/lua-$MARCH-base-$order --build head $P/exe/lua-$MARCH-head-$order); done
    for s in arithmetic calls closures strings tables; do
        $LOCK timeout 900 taskset -c 2 $DRIVER time-runs --runs 16 --warmups 1 "${builds[@]}" --list $R/inputs/scripts/$s.lua > $P/receipts/time-$s-$MARCH.txt 2> $P/receipts/time-$s-$MARCH.log
        step "timed $s $MARCH: $?"
    done
done
step "phase4 done"
