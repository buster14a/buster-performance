#!/bin/bash
# #4429's stacked profiles on the 9700X, after g2s.sh: for stack-base and stack-head, perf stat of 15 tape -S compiles
# of sqlite3.c and perf record of 20 more (by symbol, and tape_assembly_print's lines: perf annotate's summary, and
# every line's share of all the cycles), each side a run under the lock, pinned to CPU 2.
B=/home/david/buster-fast-bench/4429-claude
export EXCLUSIVE_OWNER=claude-4429-ym2wzx EXCLUSIVE_TITLE="-S branch targets by one sort and merge (#4429)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4429
X=~/buster-fast-bench/exclusive.sh
M=/dev/shm/claude-4429-profile-stack
R=$B/results
unset SOURCE_DATE_EPOCH
until grep -q '^g2s-done' $R/g2s.log 2>/dev/null; do sleep 10; done
CORP=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
sq=(-DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$CORP/sqlite -S $CORP/sqlite/sqlite3.c)
mkdir -p $M
state='ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head; cat /proc/loadavg'
for side in stack-base stack-head; do
  c=$B/$side/build/compiler
  $X sh -c "{ $state; } > $R/profile-$side.before; taskset -c 2 perf stat -r 15 -e instructions:u,cycles:u,task-clock $c ${sq[*]} -o $M/$side.s 2> $R/stat-$side.txt;
            taskset -c 2 perf record -q -e cycles -F 20000 -o $M/$side.perf -- sh -c 'for i in \$(seq 20); do $c ${sq[*]} -o $M/$side.s; done'; { $state; } > $R/profile-$side.after" 2> $R/profile-$side.err
  perf report -q -i $M/$side.perf --no-children --sort symbol --percent-limit 0.2 --stdio > $R/profile-$side.txt 2>/dev/null
  perf annotate -i $M/$side.perf --stdio -l -s tape_assembly_print 2>/dev/null | sed -n '/Sorted summary/,/Percent/p' | head -80 > $R/annotate-$side-tape_assembly_print.txt
  perf report -q -i $M/$side.perf --no-children --sort srcline --symbols tape_assembly_print --percent-limit 0 --stdio > $R/srcline-$side-tape_assembly_print.txt 2>/dev/null
  echo "profile $side $?" >> $R/profile-stack.log
done
rm -rf $M
echo profile-stack-done >> $R/profile-stack.log
