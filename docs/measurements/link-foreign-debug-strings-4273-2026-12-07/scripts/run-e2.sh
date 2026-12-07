#!/bin/bash
# Debug strings merged in one read with a table that grows (e2): main ed4b2de1c against it, it with
# --no-merge-debug-strings, and the first implementation (e1, two reads).
cd ~/buster-fast-bench/4273-opencode
D=$PWD
[ -x bin/compiler-e2 ] || exit 1
python3 scripts/mklists.py ~/buster-fast-bench/linkers-claude/scripts/lists lists/e2 /dev/shm/4273-opencode --others=bald,wild main=$D/bin/compiler-main2 e1=$D/bin/compiler-e1 e2=$D/bin/compiler-e2 e2n=$D/bin/compiler-e2:--no-merge-debug-strings
cat > queue-e2.txt <<'EOQ'
scripts/time-one.sh lists/e2 results/e2 synthcpp_g.1t 2 11 50 110; scripts/time-one.sh lists/e2 results/e2 synthcpp_g.mt 2 11 50 110; scripts/phases.sh lists/e2 results/e2-phases synthcpp_g.1t 3; scripts/phases.sh lists/e2 results/e2-phases synthcpp_g.mt 3
scripts/time-one.sh lists/e2 results/e2 synth_g.1t 3 15 20 60; scripts/time-one.sh lists/e2 results/e2 synth_g.mt 3 15 20 60; scripts/time-one.sh lists/e2 results/e2 buster_self.1t 3 15 20 60; scripts/time-one.sh lists/e2 results/e2 buster_self.mt 3 15 20 60; scripts/phases.sh lists/e2 results/e2-phases synth_g.1t 3; scripts/phases.sh lists/e2 results/e2-phases synth_g.mt 3; scripts/phases.sh lists/e2 results/e2-phases buster_self.1t 3; scripts/phases.sh lists/e2 results/e2-phases buster_self.mt 3
EOQ
scripts/queue.sh queue-e2.txt "debug strings merged in one read"
