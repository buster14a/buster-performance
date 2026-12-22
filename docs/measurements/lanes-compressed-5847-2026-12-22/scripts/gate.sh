#!/bin/bash
# One hold: gate.sh TAG INPUT HOLD ROUNDS VARIANTS LANES. main's and the head's linkers, every variant and lane count.
set -u
D=$HOME/buster-fast-bench/5847-claude
O=/dev/shm/5847-claude
cd $D || exit 1
mkdir -p $O
state() { cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6; }
arms=()
for v in $5; do for l in $6; do arms+=($v:$l:main $v:$l:head); done; done
state
bin/sweep run $4 $3 $D/bin/compiler $O results/link-$2.args "${arms[@]}" > results/$1-$2-$3.tsv || exit 1
state
sha256sum $O/*.out | sed "s#$O/##"
rm -rf $O
