#!/bin/bash
# push.sh NAME: this tree's front to benchpress, built as NAME and NAME-clock and profiled under one hold; the log is prof-NAME.log there
name=$1
cd /home/user/work/front
rm -rf bpsrc && mkdir -p bpsrc/src/buster/compiler
cp /home/user/wt-front/src/buster/compiler/c_tape_base.c /home/user/wt-front/src/buster/compiler/c_tape_front.c /home/user/wt-front/src/buster/compiler/c_direct.h bpsrc/src/buster/compiler/
cp front_main.c bpsrc/; cp bp-lock.sh bpsrc/lock.sh; cp bp-mk.sh bpsrc/mk.sh; cp bp-run.sh bpsrc/run.sh; cp bp-prof.sh bpsrc/prof.sh; cp features-auto.txt bpsrc/features.txt
tar cf - -C bpsrc . | timeout 60 tailscale ssh david@benchpress "mkdir -p ~/buster-fast-bench/3743-claude/front/$name && cd ~/buster-fast-bench/3743-claude/front/$name && tar xf - && (nohup ./lock.sh 'build and profile $name' bash -c './mk.sh $name && ./mk.sh $name-clock -DBUSTER_FRONT_CLOCK && ./prof.sh $name' > ../prof-$name.log 2>&1 < /dev/null &); sleep 1; echo queued $name"
