#!/bin/bash
# run-final.sh LABEL: patches/LABEL.patch on main ed4b2de1c, built and tested; then the issue's matrix: main, LABEL and
# LABEL with --no-merge-debug-strings against bald, wild, mold and lld, and link-foreign's phases.
cd ~/buster-fast-bench/4273-opencode
D=$PWD
label=$1
scripts/try.sh $label $label.patch "test-foreign --cross-check" test-executable test-dynamic test-static test-foreign-corpus test-check-debug test-debug test-link test-object-writer "-fsyntax-only -march=native -Isrc -fwrapv -funsigned-char -fno-strict-aliasing -Wall -Werror src/buster/compiler/main.c" test-call-graph
[ "$(cat results/try-$label.done)" = "finished 0" ] || exit 1
grep -q "test exit 0" results/try-$label.test1.log || exit 1
python3 scripts/mklists.py ~/buster-fast-bench/linkers-claude/scripts/lists lists/$label /dev/shm/4273-opencode --others=bald,wild,mold,lld main=$D/bin/compiler-main2 head=$D/bin/compiler-$label headn=$D/bin/compiler-$label:--no-merge-debug-strings
cat > queue-$label.txt <<EOQ
scripts/time-one.sh lists/$label results/$label synthcpp_g.1t 2 11 50 110; scripts/time-one.sh lists/$label results/$label synthcpp_g.mt 2 11 50 110
scripts/phases.sh lists/$label results/$label-phases synthcpp_g.1t 3; scripts/phases.sh lists/$label results/$label-phases synthcpp_g.mt 3; scripts/time-one.sh lists/$label results/$label synthcpp_o.1t 3 21 20 40; scripts/time-one.sh lists/$label results/$label synthcpp_o.mt 3 21 20 40
scripts/time-one.sh lists/$label results/$label synth_g.1t 3 21 20 60; scripts/time-one.sh lists/$label results/$label synth_g.mt 3 21 20 60; scripts/time-one.sh lists/$label results/$label synth_o.1t 3 21 20 60; scripts/time-one.sh lists/$label results/$label synth_o.mt 3 21 20 60
scripts/time-one.sh lists/$label results/$label buster_self.1t 3 21 20 60; scripts/time-one.sh lists/$label results/$label buster_self.mt 3 21 20 60; scripts/phases.sh lists/$label results/$label-phases synth_g.1t 3; scripts/phases.sh lists/$label results/$label-phases synth_g.mt 3; scripts/phases.sh lists/$label results/$label-phases buster_self.1t 3; scripts/phases.sh lists/$label results/$label-phases buster_self.mt 3
scripts/perf-one.sh lists/$label results/$label-perf synthcpp_g.1t head_1t 1; scripts/perf-one.sh lists/$label results/$label-perf synthcpp_g.mt head 1; scripts/perf-one.sh lists/$label results/$label-perf synth_g.1t head_1t 1
EOQ
cat >> queue-$label.txt <<EOQ
scripts/time-one.sh lists/$label results/$label raddbg.1t 5 31 10 30; scripts/time-one.sh lists/$label results/$label raddbg.mt 5 31 10 30; scripts/time-one.sh lists/$label results/$label sqlite_g.1t 5 31 10 30; scripts/time-one.sh lists/$label results/$label sqlite_g.mt 5 31 10 30; scripts/time-one.sh lists/$label results/$label hello_pie.1t 5 31 10 30; scripts/time-one.sh lists/$label results/$label hello_pie.mt 5 31 10 30; scripts/phases.sh lists/$label results/$label-phases raddbg.1t 5; scripts/phases.sh lists/$label results/$label-phases sqlite_g.1t 5; scripts/phases.sh lists/$label results/$label-phases synthcpp_o.mt 5
EOQ
scripts/queue.sh queue-$label.txt "debug strings merged: the matrix ($label)"
