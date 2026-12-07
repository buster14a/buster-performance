#!/bin/bash
# #4429: each of 15 tape -S compiles of sqlite3.c by stack-base and by stack-head, one perf stat apiece (user
# instructions, task-clock, context switches), pinned to CPU 2, both sides in one run under the lock: whether a side's
# instruction count varies between runs (stat-stack-head.txt's +- 0.06%).
B=/home/david/buster-fast-bench/4429-claude
export EXCLUSIVE_OWNER=claude-4429-ym2wzx EXCLUSIVE_TITLE="-S branch targets by one sort and merge (#4429)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4429
X=~/buster-fast-bench/exclusive.sh
M=/dev/shm/claude-4429-counts
R=$B/results
unset SOURCE_DATE_EPOCH
CORP=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
sq="-DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$CORP/sqlite -S $CORP/sqlite/sqlite3.c"
mkdir -p $M
$X sh -c "for i in \$(seq 15); do for side in stack-base stack-head; do taskset -c 2 perf stat -x, -e instructions:u,task-clock,context-switches,cpu-migrations -o $M/stat \$B/\$side/build/compiler $sq -o $M/\$side.s; printf '%s %s ' \$side \$i; grep -v '^#' $M/stat | grep -v '^\$' | cut -d, -f1,3 | tr '\n' ' '; echo; done; done" B=$B > $R/counts-stack.txt 2> $R/counts-stack.err
echo "counts $?" >> $R/counts-stack.txt
rm -rf $M
