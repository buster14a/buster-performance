#!/bin/bash
# #4429's stacked head profiled again by its own hot symbol: the head's compiler keeps tape_assembly_code out of
# tape_assembly_print (which inlines it at the base), so profile-stack.sh's line reports of tape_assembly_print missed
# it. perf record of 20 tape -S compiles of sqlite3.c under the lock, pinned to CPU 2; then every line's share of all the
# cycles in tape_assembly_code and in tape_assembly_print, and perf annotate's summary of tape_assembly_code.
B=/home/david/buster-fast-bench/4429-claude
export EXCLUSIVE_OWNER=claude-4429-ym2wzx EXCLUSIVE_TITLE="-S branch targets by one sort and merge (#4429)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4429
X=~/buster-fast-bench/exclusive.sh
M=/dev/shm/claude-4429-profile-code
R=$B/results
unset SOURCE_DATE_EPOCH
CORP=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
sq=(-DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$CORP/sqlite -S $CORP/sqlite/sqlite3.c)
mkdir -p $M
state='ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head; cat /proc/loadavg'
side=stack-head
c=$B/$side/build/compiler
nm $c | grep -i ' t tape_assembly' > $R/symbols-$side.txt
$X sh -c "{ $state; } > $R/profile-code-$side.before; taskset -c 2 perf record -q -e cycles -F 20000 -o $M/$side.perf -- sh -c 'for i in \$(seq 20); do $c ${sq[*]} -o $M/$side.s; done'; { $state; } > $R/profile-code-$side.after" 2> $R/profile-code-$side.err
perf report -q -i $M/$side.perf --no-children --sort symbol --percent-limit 0.2 --stdio > $R/profile-code-$side.txt 2>/dev/null
for symbol in tape_assembly_code tape_assembly_print; do
  perf report -q -i $M/$side.perf --no-children --sort srcline --symbols $symbol --percent-limit 0 --stdio > $R/srcline-$side-$symbol.txt 2>/dev/null
done
perf annotate -i $M/$side.perf --stdio -l -s tape_assembly_code 2>/dev/null | sed -n '/Sorted summary/,/Percent/p' | head -80 > $R/annotate-$side-tape_assembly_code.txt
echo "profile-code $side $?" >> $R/profile-code.log
rm -rf $M
echo profile-code-done >> $R/profile-code.log
