#!/bin/bash
D=~/buster-fast-bench/4371-claude
export EXCLUSIVE_OWNER=claude-4371 EXCLUSIVE_TITLE="#4371 identifier table growth in place: 9700X before/after" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4371
X=~/buster-fast-bench/exclusive.sh
mkdir -p $D/inputs; cd $D/inputs
: > $D/results.tsv; : > $D/objects.log; : > $D/system.log
for f in enum20000 enum80000 enum160000 enum320000 enum640000 int80000 int320000 static80000 long200000; do
  $X timeout -k 5 300 bash $D/inner.sh 11 $f $D/inputs -c -w $f.c 2>> $D/busy.log
done
SQ=~/buster-fast-bench/4400-opencode/inputs
$X timeout -k 5 300 bash $D/inner.sh 11 sqlite3 $SQ -c -w sqlite3.c 2>> $D/busy.log
RAD=~/buster-fast-bench/3743-claude-rad/raddebugger-tape-5b0d5f6
source $RAD/options.sh
for u in "${rad_units[@]}"; do
  $X timeout -k 5 300 bash $D/inner.sh 11 $(basename $u) $RAD/raddebugger/build "${rad_flags[@]}" ../src/$u.c 2>> $D/busy.log
done
# Where the cycles go at 320,000 names, both trees.
for c in before after fix; do
  $X timeout -k 5 120 bash -c "cd $D/inputs && perf record -q -e cycles:u -o $D/perf-$c.data taskset -c 2 $D/compiler-$c -c -w enum320000.c -o $D/p.o && perf report -i $D/perf-$c.data --stdio --no-children 2>/dev/null | grep -v '^#' | grep -v '^$' | head -12 > $D/perf-$c.txt" 2>> $D/busy.log
done
echo done > $D/measure.status
