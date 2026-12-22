#!/bin/bash
# The two inputs whose default-lane rows failed with one link of each arm, at four placements of each (wf_pad.c, 0/16/32/48).
D=$HOME/buster-fast-bench/5843-claude; cd $D
export EXCLUSIVE_OWNER=claude-5843 EXCLUSIVE_TITLE="buster-ld --incremental's slack (#5843)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5843
hold() { ~/buster-fast-bench/exclusive.sh timeout -k 5 118 "$@" || echo "FAILED $*"; }
for l in lists/ab.*.list; do n=$(basename $l); sed 's/buster-ld-\(base\|head\)-\([0-3]\)\t/buster-ld-\1-p\2\t/' $l > lists/ab.pad_${n#ab.}; done
mkdir -p results/pad
hold scripts/hold.sh ab 1 pad_synth_o.mt:200 pad_synth_g.mt:150
hold scripts/hold.sh ab 1 pad_hello_pie.1t:300 pad_synth_o.1t:50 pad_synth_g.1t:50
hold scripts/hold.sh ab 2 pad_synth_o.mt:200 pad_synth_g.mt:150
hold bash -c 'for i in hello_pie synth_o synth_g; do for a in base head; do for p in 0 2; do cmd=$(awk -F"\t" -v k=$a$p "\$1==k{for(i=4;i<=NF;i++)printf \"%s \",\$i}" lists/ab.pad_$i.1t.list); echo "$i $a p$p $(taskset -c 2 perf stat -x, -r 5 -e instructions:u,cycles:u,branch-misses:u $cmd 2>&1 >/dev/null | cut -d, -f1,3 | tr "\n" " ")"; done; done; done > results/perf-stat.txt; rm -f /dev/shm/5843-claude/ab.*'
echo QUEUE3 DONE
