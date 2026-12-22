#!/bin/bash
# One hold: sweep.sh TAG INPUT HOLD ROUNDS. Every arm of the input takes a turn each round, in a new random order.
set -u
D=$HOME/buster-fast-bench/5847-claude
O=/dev/shm/5847-claude
cd $D || exit 1
mkdir -p $O
state() { cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6; }
arms=()
for v in ${VARIANTS:-none zl zs}; do for l in 0 2 3 4 5 6 7 8; do arms+=($v:$l); done; done
state
bin/sweep run $4 $3 $D/bin/${LINKER:-compiler-main} $O results/link-$2.args "${arms[@]}" > results/$1-$2-$3.tsv || exit 1
state
sha256sum $O/*.out | sed "s#$O/##"
rm -rf $O
