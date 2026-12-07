#!/bin/bash
# #4277 step 3 on the 9700X: where head's tape -S spends its cycles, and base's for comparison. Each a run under the
# lock, pinned to CPU 2: perf stat of 15 compiles of sqlite3.c's tape -S (instructions, cycles), then perf record of
# 20 more (cycles, user and kernel), reported by symbol (self) and, for the record printer's two callers, by source
# line (inlined helpers by their own lines); then one pass of the musl and Lua lists with head, by symbol.
B=/home/david/buster-fast-bench/4277-claude
export EXCLUSIVE_OWNER=claude-4277-s07rqu EXCLUSIVE_TITLE="-S per-form table of AT&T spellings (#4277)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4277
X=~/buster-fast-bench/exclusive.sh
M=/dev/shm/claude-4277-profile
R=$B/results
unset SOURCE_DATE_EPOCH
until grep -q '^g2-done' $R/g2.log 2>/dev/null; do sleep 10; done
CORP=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
sq=(-DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$CORP/sqlite -S $CORP/sqlite/sqlite3.c)
mkdir -p $M
for side in base head; do
  c=$B/$side/build/compiler
  $X sh -c "taskset -c 2 perf stat -r 15 -e instructions:u,cycles:u,task-clock $c ${sq[*]} -o $M/$side.s 2> $R/stat-$side.txt;
            taskset -c 2 perf record -q -e cycles -F 20000 -o $M/$side.perf -- sh -c 'for i in \$(seq 20); do $c ${sq[*]} -o $M/$side.s; done'"
  perf report -q -i $M/$side.perf --no-children --sort symbol --percent-limit 0.2 --stdio > $R/profile-$side.txt 2>/dev/null
  for symbol in assembly_instruction tape_assembly_print; do
    perf annotate -i $M/$side.perf --stdio -l -s $symbol 2>/dev/null | sed -n '/Sorted summary/,/Percent/p' | head -60 > $R/annotate-$side-$symbol.txt
  done
  echo "profile $side $?" >> $R/profile.log
done
c=$B/head/build/compiler
mkdir -p /dev/shm/claude-4277/head/musl-tape /dev/shm/claude-4277/head/lua-tape
for name in musl-tape lua-tape; do
  $X taskset -c 2 perf record -q -e cycles -F 20000 -o $M/head-$name.perf -- $B/scripts/abrun2 1 $c $B/lists/$name.head $c $B/lists/$name.head > /dev/null 2>&1
  perf report -q -i $M/head-$name.perf --no-children --sort symbol --percent-limit 0.2 --stdio > $R/profile-head-$name.txt 2>/dev/null
done
rm -rf $M /dev/shm/claude-4277
echo profile-done >> $R/profile.log
