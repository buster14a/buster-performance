#!/bin/bash
# current main against the pull request's exact head; one hold a line.
cd ~/buster-fast-bench/6189b-claude; ./lk.sh timeout 600 ./build.sh > build.log 2>&1; tail -1 build.log | grep -q built || { echo buildfail >> progress.txt; exit 1; }
P="0 528 1056 1584 2112 2640 3168 3696"
run() { ./lk.sh timeout 170 ./pair2.sh $2 $3 $4 "$5" > gate-$1-$2-$3.log 2>&1 < /dev/null; x=$?; echo "$2 $3 $5 exit $x" >> progress.txt; }
run c cc sqlite 25 "$P"; run c cc shell 25 "$P"; run c cc lua 25 "$P"; run c cc musl 9 "$P"; echo ccdone >> progress.txt
for p in "0 528 1056" "1584 2112 2640" "3168 3696"; do run s${p%% *} opt sqlite 25 "$p"; done; run s opt shell 25 "$P"
for p in "0 528" "1056 1584" "2112 2640" "3168 3696"; do run l${p%% *} opt lua 25 "$p"; done
for p in $P; do run m$p opt musl 9 $p; done; echo done >> progress.txt
