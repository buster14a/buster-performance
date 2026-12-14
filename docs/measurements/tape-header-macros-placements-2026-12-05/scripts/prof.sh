#!/usr/bin/env bash
# prof.sh: perf record of user cycles for base and p38 (placement 0) on SQLite and the RAD units, then each profile's
# functions by share and perf diff of the two; every record and report its own hold of the lock.
set -uo pipefail
cd ~/buster-fast-bench/4037-claude-nbbocz
export EXCLUSIVE_OWNER=claude-nbbocz EXCLUSIVE_TITLE="more measurements for #4037 and #4038" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/4037
W=$PWD; OUT=$W/prof; mkdir -p $OUT
for l in sqlite:120 rad:12; do
  name=${l%%:*}; rounds=${l##*:}
  for b in base p38 p37; do
    ~/buster-fast-bench/exclusive.sh taskset -c 2 perf record -q -e cycles:u -F 25000 -o $OUT/$name-$b.data ./runset $W/list-$name.txt $W/shifts-$b/compiler-0 $rounds 2> $OUT/$name-$b.record.txt
    ~/buster-fast-bench/exclusive.sh perf report -i $OUT/$name-$b.data --no-children --sort sym --stdio -q --percent-limit 0.3 2> /dev/null > $OUT/$name-$b.report
  done
  ~/buster-fast-bench/exclusive.sh perf diff -i $OUT/$name-base.data $OUT/$name-p38.data --sort sym -q 2> /dev/null | head -60 > $OUT/$name-diff-p38.txt
  ~/buster-fast-bench/exclusive.sh perf diff -i $OUT/$name-base.data $OUT/$name-p37.data --sort sym -q 2> /dev/null | head -60 > $OUT/$name-diff-p37.txt
done
echo done
