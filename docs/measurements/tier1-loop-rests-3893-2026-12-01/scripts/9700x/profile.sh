#!/bin/bash
# profile.sh: perf profiles of sqlite3.c's --tier1 compile by compiler-toggle, the loop rests on and off; one hold.
cd ~/buster-fast-bench/3893-claude-swap && mkdir -p profile && cd profile
I=~/buster-fast-bench/3893-claude-swap/inputs
for mode in on off; do
    if [ $mode = off ]; then export BUSTER_LOOP_RESTS_OFF=1; else unset BUSTER_LOOP_RESTS_OFF; fi
    taskset -c 2 perf record -q -e cycles:u -c 100003 -o $mode.data ../compiler-toggle --tier1 --lanes 1 -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -c $I/sqlite/sqlite3.c -o /tmp/claude3893-$mode.o > /dev/null 2>&1
    perf report -q -i $mode.data --stdio --sort sym 2>/dev/null | head -80 > $mode.txt
    rm -f /tmp/claude3893-$mode.o
done
echo done > done.txt
