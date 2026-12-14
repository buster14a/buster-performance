#!/bin/bash
D=~/buster-fast-bench/4371-claude
export EXCLUSIVE_OWNER=claude-4371 EXCLUSIVE_TITLE="#4371 growth: 9700X before/fix over eight placements" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4371
X=~/buster-fast-bench/exclusive.sh
mkdir -p $D/run4
for t in before fix; do
  cd $D/$t && git log --oneline -1 && $X timeout -k 10 1800 ./build.sh shifts --config Release $D/shifts-$t c_tape.c 0 16 32 48 64 80 96 112 > $D/run4/build-$t.log 2>&1 || { echo build-failed $t; tail -5 $D/run4/build-$t.log; exit 1; }
done
ls $D/shifts-before $D/shifts-fix
for f in enum20000 enum80000 enum160000 enum320000 enum640000 int80000 int320000 static80000 long200000; do
  $X timeout -k 5 600 bash $D/inner4.sh 3 $f $D/inputs -c -w $f.c 2>> $D/run4/busy.log
done
$X timeout -k 5 600 bash $D/inner4.sh 3 sqlite3 ~/buster-fast-bench/4400-opencode/inputs -c -w sqlite3.c 2>> $D/run4/busy.log
RAD=~/buster-fast-bench/3743-claude-rad/raddebugger-tape-5b0d5f6
source $RAD/options.sh
for u in "${rad_units[@]}"; do
  $X timeout -k 5 600 bash $D/inner4.sh 3 $(basename $u) $RAD/raddebugger/build "${rad_flags[@]}" ../src/$u.c 2>> $D/run4/busy.log
done
echo done > $D/run4/status
