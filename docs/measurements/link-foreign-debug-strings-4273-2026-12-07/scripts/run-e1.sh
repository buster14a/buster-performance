#!/bin/bash
# Debug strings merged, first implementation (two passes over the strings): main ed4b2de1c against it, and it with
# --no-merge-debug-strings.
cd ~/buster-fast-bench/4273-opencode
scripts/build-variant.sh e1 e1.patch
D=$PWD
[ -x bin/compiler-e1 ] || exit 1
python3 scripts/mklists.py ~/buster-fast-bench/linkers-claude/scripts/lists lists/e1 /dev/shm/4273-opencode --others=bald,wild main=$D/bin/compiler-main2 e1=$D/bin/compiler-e1 e1n=$D/bin/compiler-e1:--no-merge-debug-strings
cat > queue-e1.txt <<'EOQ'
scripts/time-one.sh lists/e1 results/e1 synthcpp_g.1t 2 11 50 110; scripts/time-one.sh lists/e1 results/e1 synthcpp_g.mt 2 11 50 110; scripts/phases.sh lists/e1 results/e1-phases synthcpp_g.1t 3; scripts/phases.sh lists/e1 results/e1-phases synthcpp_g.mt 3
scripts/time-one.sh lists/e1 results/e1 synth_g.1t 3 15 20 60; scripts/time-one.sh lists/e1 results/e1 synth_g.mt 3 15 20 60; scripts/time-one.sh lists/e1 results/e1 buster_self.1t 3 15 20 60; scripts/time-one.sh lists/e1 results/e1 buster_self.mt 3 15 20 60; scripts/phases.sh lists/e1 results/e1-phases synth_g.1t 3; scripts/phases.sh lists/e1 results/e1-phases synth_g.mt 3; scripts/phases.sh lists/e1 results/e1-phases buster_self.1t 3; scripts/phases.sh lists/e1 results/e1-phases buster_self.mt 3
EOQ
scripts/queue.sh queue-e1.txt "debug strings merged, first implementation"
