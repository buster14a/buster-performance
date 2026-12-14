#!/bin/bash
D=~/buster-fast-bench/drafts-claude-13zbaj
cd $D

export EXCLUSIVE_OWNER=claude-13zbaj EXCLUSIVE_TITLE="Draft PR sweep: #3666 placements" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/3666
X=~/buster-fast-bench/exclusive.sh
SQL=~/buster-fast-bench/2808-claude/corpus/sqlite3.c
SH="0 704 1408 2112 2816 3520"
mkdir -p out/shift
for b in main pr3666; do
  (cd $b && $X ./build.sh shifts --config Release $D/out/shift/$b c_direct.c $SH > $D/out/shift/build-$b.log 2>&1; echo "shifts $b exit $?" >> $D/out/shift/status)
done
for r in 1 2 3; do for s in $SH; do for b in main pr3666; do
  $X taskset -c 2 perf stat -x, -e cycles:u,instructions:u -r 15 $D/out/shift/$b/compiler-$s -c $SQL -o /tmp/claude13zbaj-sql.o 2> out/shift/sql-$b-$s-$r.csv
  $X taskset -c 2 perf stat -x, -e cycles:u,instructions:u -r 5 $D/out/lua.sh $D/out/shift/$b/compiler-$s 2> out/shift/lua-$b-$s-$r.csv
done; done; done
echo SHIFTDONE >> out/shift/status
