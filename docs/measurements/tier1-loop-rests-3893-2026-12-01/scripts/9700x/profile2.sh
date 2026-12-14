#!/bin/bash
# profile2.sh: a finer perf profile of sqlite3.c's --tier1 compile by compiler-toggle with the swaps on: every symbol, and
# tier1_cfg_loop_swaps' annotated instructions.
cd ~/buster-fast-bench/3893-claude-swap && mkdir -p profile2 && cd profile2
I=~/buster-fast-bench/3893-claude-swap/inputs
for mode in on off; do
    if [ $mode = off ]; then export BUSTER_LOOP_RESTS_OFF=1; else unset BUSTER_LOOP_RESTS_OFF; fi
    taskset -c 2 perf record -q -e instructions:u -c 20011 -o $mode.data ../compiler-toggle --tier1 --lanes 1 -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -c $I/sqlite/sqlite3.c -o /tmp/claude3893-$mode.o > /dev/null 2>&1
    perf report -q -i $mode.data --stdio --sort sym 2>/dev/null > $mode.txt
    rm -f /tmp/claude3893-$mode.o
done
perf annotate -q -i on.data --stdio -s tier1_cfg_loop_swaps 2>/dev/null > swaps-annotate.txt
echo done > done.txt
