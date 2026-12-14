#!/bin/bash
# The map as an index and the strings (e4): built and tested, then against main, e2 (the map as bits and ranks) and
# itself without the merge.
cd ~/buster-fast-bench/4273-opencode
D=$PWD
label=${1:-e4}
scripts/try.sh $label $label.patch "test-foreign --cross-check" test-executable
[ "$(cat results/try-$label.done)" = "finished 0" ] || exit 1
grep -q "test exit 0" results/try-$label.test1.log || exit 1
python3 scripts/mklists.py ~/buster-fast-bench/linkers-claude/scripts/lists lists/$label /dev/shm/4273-opencode --others=bald,wild main=$D/bin/compiler-main2 e2=$D/bin/compiler-e2 $label=$D/bin/compiler-$label ${label}n=$D/bin/compiler-$label:--no-merge-debug-strings
cat > queue-$label.txt <<EOQ
scripts/time-one.sh lists/$label results/$label synthcpp_g.1t 2 11 50 110; scripts/time-one.sh lists/$label results/$label synthcpp_g.mt 2 11 50 110; scripts/phases.sh lists/$label results/$label-phases synthcpp_g.1t 3; scripts/phases.sh lists/$label results/$label-phases synthcpp_g.mt 3
scripts/perf-one.sh lists/$label results/$label-perf synthcpp_g.1t ${label}_1t 1; scripts/perf-one.sh lists/$label results/$label-perf synthcpp_g.mt ${label} 1
scripts/time-one.sh lists/$label results/$label synth_g.1t 3 15 20 60; scripts/time-one.sh lists/$label results/$label synth_g.mt 3 15 20 60; scripts/time-one.sh lists/$label results/$label buster_self.1t 3 15 20 60; scripts/time-one.sh lists/$label results/$label buster_self.mt 3 15 20 60; scripts/phases.sh lists/$label results/$label-phases synth_g.1t 3; scripts/phases.sh lists/$label results/$label-phases synth_g.mt 3
EOQ
scripts/queue.sh queue-$label.txt "debug strings merged: $label"
