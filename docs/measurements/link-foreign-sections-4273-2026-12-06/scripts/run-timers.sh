#!/bin/bash
# The sections step's parts (temporary timers in foreign_link_build_begin, TMP_TIMES=1), main against the change that
# imports no discarded section and keeps only the names a link can observe.
cd ~/buster-fast-bench/4273-opencode
while pgrep -u david -f "run-fina[l].sh" > /dev/null; do sleep 5; done
scripts/build-variant.sh base-timers base-timers.patch
scripts/build-variant.sh c1-timers c1-timers.patch
D=$PWD
[ -x bin/compiler-base-timers ] && [ -x bin/compiler-c1-timers ] || exit 1
python3 scripts/mklists.py ~/buster-fast-bench/linkers-claude/scripts/lists lists/timers /dev/shm/4273-opencode --others= basetimers=$D/bin/compiler-base-timers c1timers=$D/bin/compiler-c1-timers
export TMP_TIMES=1
cat > queue-timers.txt <<'EOQ'
scripts/phases.sh lists/timers results/timers synthcpp_o.1t 7; scripts/phases.sh lists/timers results/timers synthcpp_o.mt 7; scripts/phases.sh lists/timers results/timers synth_g.1t 5; scripts/phases.sh lists/timers results/timers synth_g.mt 5; scripts/phases.sh lists/timers results/timers buster_self.1t 5; scripts/phases.sh lists/timers results/timers buster_self.mt 5; scripts/phases.sh lists/timers results/timers synthcpp_g.1t 3; scripts/phases.sh lists/timers results/timers synthcpp_g.mt 3
EOQ
scripts/queue.sh queue-timers.txt "sections step's parts"
