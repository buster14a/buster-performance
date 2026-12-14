#!/bin/bash
# run-own.sh LABEL: bin/compiler-LABEL against main and the others with each configuration on its own output path
# (lists/LABEL-own), the issue's matrix; then the large -g inputs with the output removed before each link.
cd ~/buster-fast-bench/4273-opencode
D=$PWD
label=$1
o=$label-own
python3 scripts/mklists.py ~/buster-fast-bench/linkers-claude/scripts/lists lists/$o /dev/shm/4273-opencode --own --others=bald,wild,mold,lld main=$D/bin/compiler-main2 head=$D/bin/compiler-$label headn=$D/bin/compiler-$label:--no-merge-debug-strings
cat > queue-$o.txt <<EOQ
scripts/time-one.sh lists/$o results/$o synthcpp_g.1t 2 11 50 110; scripts/time-one.sh lists/$o results/$o synthcpp_g.mt 2 15 50 110
scripts/phases.sh lists/$o results/$o-phases synthcpp_g.1t 3; scripts/phases.sh lists/$o results/$o-phases synthcpp_g.mt 3; scripts/time-one.sh lists/$o results/$o synthcpp_o.1t 3 21 20 40; scripts/time-one.sh lists/$o results/$o synthcpp_o.mt 3 21 20 40
scripts/time-one.sh lists/$o results/$o synth_g.1t 3 21 20 60; scripts/time-one.sh lists/$o results/$o synth_g.mt 3 21 20 60; scripts/time-one.sh lists/$o results/$o synth_o.1t 3 21 20 60; scripts/time-one.sh lists/$o results/$o synth_o.mt 3 21 20 60
scripts/time-one.sh lists/$o results/$o buster_self.1t 3 21 20 60; scripts/time-one.sh lists/$o results/$o buster_self.mt 3 21 20 60; scripts/phases.sh lists/$o results/$o-phases synth_g.1t 3; scripts/phases.sh lists/$o results/$o-phases synth_g.mt 3; scripts/phases.sh lists/$o results/$o-phases buster_self.1t 3; scripts/phases.sh lists/$o results/$o-phases buster_self.mt 3
scripts/time-one.sh lists/$o results/$o raddbg.1t 5 31 10 30; scripts/time-one.sh lists/$o results/$o raddbg.mt 5 31 10 30; scripts/time-one.sh lists/$o results/$o sqlite_g.1t 5 31 10 30; scripts/time-one.sh lists/$o results/$o sqlite_g.mt 5 31 10 30; scripts/time-one.sh lists/$o results/$o hello_pie.1t 5 31 10 30; scripts/time-one.sh lists/$o results/$o hello_pie.mt 5 31 10 30
mkdir -p results/$label-fresh /dev/shm/4273-opencode/synthcpp_g; python3 scripts/fresh.py lists/$o/synthcpp_g.1t.list results/$label-fresh/synthcpp_g.1t.tsv 7; python3 scripts/fresh.py lists/$o/synthcpp_g.mt.list results/$label-fresh/synthcpp_g.mt.tsv 11; rm -rf /dev/shm/4273-opencode/synthcpp_g
mkdir -p /dev/shm/4273-opencode/synth_g /dev/shm/4273-opencode/buster_self; python3 scripts/fresh.py lists/$o/synth_g.1t.list results/$label-fresh/synth_g.1t.tsv 11; python3 scripts/fresh.py lists/$o/synth_g.mt.list results/$label-fresh/synth_g.mt.tsv 15; python3 scripts/fresh.py lists/$o/buster_self.1t.list results/$label-fresh/buster_self.1t.tsv 11; python3 scripts/fresh.py lists/$o/buster_self.mt.list results/$label-fresh/buster_self.mt.tsv 15; rm -rf /dev/shm/4273-opencode/synth_g /dev/shm/4273-opencode/buster_self
EOQ
scripts/queue.sh queue-$o.txt "debug strings merged: each configuration over its own output ($label)"
