#!/bin/bash
# pprof.sh: one hold. User cycles by function for synth_o on the default lanes: main at its slow (0) and fast (16) shift.
cd ~/buster-fast-bench/5848-claude || exit 2
input=synth_o; D=$PWD/bin/pprof; mkdir -p "$D" prof /dev/shm/5848-claude/$input
line=$(sed "s#/dev/shm/5848-claude/$input/[^\t]*\.out#/dev/shm/5848-claude/$input/one.out#g" lists/$input.mt.list | head -1); IFS=$'\t' read -r -a f <<< "$line"
for b in rb1.0 rb1.16; do cp --reflink=never real/$b "$D/$b"; done; sync
for r in 1 2 3; do for b in rb1.0 rb1.16; do perf record -q -F 9973 -e cycles:u -o prof/$b.$r.data -- bash -c "for i in {1..250}; do \"\$@\"; done" _ "$D/$b" "${f[@]:4}" > /dev/null 2>&1; done; done
rm -rf /dev/shm/5848-claude/$input
