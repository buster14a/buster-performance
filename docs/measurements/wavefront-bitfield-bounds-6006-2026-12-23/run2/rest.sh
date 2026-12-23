#!/bin/bash
# After start.sh's cc part: musl at -O2 for #6211 again with pair2.sh, then the rest of #6189's loads.
run() { cd ~/buster-fast-bench/$1; ./lk.sh timeout 170 ./$2 $4 $5 $6 "$7" > gate-$3-$4-$5.log 2>&1 < /dev/null; echo "$4 $5 $7 exit $?" >> progress.txt; }
P="0 528 1056 1584 2112 2640 3168 3696"
for p in $P; do run 6006-claude pair2.sh m$p opt musl 9 $p; done; echo done2 >> ~/buster-fast-bench/6006-claude/progress.txt
W=6189-claude; cd ~/buster-fast-bench/$W; has() { grep -q "^$1 exit 0" ~/buster-fast-bench/$W/progress.txt; }
for l in sqlite shell lua; do has "cc $l $P" || run $W pair2.sh c cc $l 25 "$P"; done; has "cc musl $P" || run $W pair2.sh c cc musl 9 "$P"
for p in "0 528 1056" "1584 2112 2640" "3168 3696"; do has "opt sqlite $p" || run $W pair2.sh s${p%% *} opt sqlite 25 "$p"; done
has "opt shell $P" || run $W pair2.sh s opt shell 25 "$P"
for p in "0 528" "1056 1584" "2112 2640" "3168 3696"; do has "opt lua $p" || run $W pair2.sh l${p%% *} opt lua 25 "$p"; done
for p in $P; do run $W pair2.sh m$p opt musl 9 $p; done; echo done >> progress.txt
