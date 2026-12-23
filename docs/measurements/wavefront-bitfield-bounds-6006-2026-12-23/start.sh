#!/bin/bash
cd ~/buster-fast-bench/6006-claude; ./lk.sh timeout 600 ./build.sh > build.log 2>&1; tail -1 build.log | grep -q built || { echo buildfail >> progress.txt; exit 1; }
k=0; while read -r d l r p; do k=$((k+1)); ./lk.sh ./pair.sh $d $l $r "$p" > gate-$k-$d-$l.log 2>&1 < /dev/null; echo "$d $l $p exit $?" >> progress.txt; done <<'L'
cc sqlite 25 0 528 1056 1584 2112 2640 3168 3696
cc shell 25 0 528 1056 1584 2112 2640 3168 3696
cc lua 25 0 528 1056 1584 2112 2640 3168 3696
cc musl 9 0 528 1056 1584 2112 2640 3168 3696
opt sqlite 25 0 528 1056
opt sqlite 25 1584 2112 2640
opt sqlite 25 3168 3696
opt shell 25 0 528 1056 1584 2112 2640 3168 3696
opt lua 25 0 528 1056
opt lua 25 1584 2112 2640
opt lua 25 3168 3696
opt musl 9 0 528
opt musl 9 1056 1584
opt musl 9 2112 2640
opt musl 9 3168 3696
L
echo done >> progress.txt
