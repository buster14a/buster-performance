#!/bin/bash
# buster#2829 (PR #3759), phase 8: i32_to_f32's loop at znver5 over eight placements 8 bytes apart (phase 3 had four, 16
# apart, and head's loop ran 28% slower at one of them). The phase 2 objects of main and head, default and +unroll, each
# linked behind 0 to 56 bytes (copies of the objects whose .text alignment objcopy lowers to 8, which the 16 bytes it
# has would otherwise round each odd step up to); three rounds of the harness's calibrated run and a perf count of its repetitions, the
# builds' order alternating, each placement and round under its own hold of the lock. The loop's address per executable.
set -u
R=~/buster-fast-bench/2829-claude
cd $R/loops || exit 1
export EXCLUSIVE_OWNER=claude-2829 EXCLUSIVE_TITLE="buster #2829: floating memory operands (PR #3759)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/3759
LOCK=~/buster-fast-bench/exclusive.sh
step() { echo "$(date -u +%FT%TZ) $*" >> $R/progress.txt; }
CLANG=$(ls -d ~/.cache/buster/benchpress-clang/*/bin/clang | head -1)
O=out/znver5
F=out/fine
rm -rf $F
mkdir -p $F
for name in base head base-unroll head-unroll; do
    objcopy --set-section-alignment .text=8 $O/k-$name.o $F/k-$name.o
done
for pad in 0 8 16 24 32 40 48 56; do
    printf '.text\n.p2align 3\n.skip %s, 0xcc\n.section .note.GNU-stack,"",@progbits\n' "$pad" > $F/pad$pad.S
    $CLANG -c $F/pad$pad.S -o $F/pad$pad.o
    for name in base head base-unroll head-unroll; do
        $CLANG $O/harness.o $F/pad$pad.o $F/k-$name.o -o $F/p$pad-$name -lm
        objdump -d --no-show-raw-insn $F/p$pad-$name | awk '/<k_i32_to_f32>:/,/^$/' | grep -E "vcvtdq2ps|jb " | tr '\n' ' ' | sed "s/^/p$pad-$name /" >> $F/loops.txt
        echo >> $F/loops.txt
    done
done
: > $F/results.txt
for pad in 0 8 16 24 32 40 48 56; do
    for round in 1 2 3; do
        names=(base head base-unroll head-unroll)
        if (( (round + pad / 8) % 2 )); then names=(head-unroll base-unroll head base); fi
        $LOCK bash -c "
            for name in ${names[*]}; do
                H=$F/p$pad-\$name
                line=\$(taskset -c 2 \$H i32_to_f32 0)
                reps=\$(echo \"\$line\" | cut -d' ' -f3)
                taskset -c 2 perf stat -x, -e cycles:u,instructions:u -o $F/perf.txt -- \$H i32_to_f32 \$reps > /dev/null 2>&1
                echo \"\$name pad$pad r$round \$line | \$(grep cycles $F/perf.txt | cut -d, -f1) \$(grep instructions $F/perf.txt | cut -d, -f1)\"
            done
        " >> $F/results.txt 2>> $F/run.log
    done
done
step "phase8 done"
