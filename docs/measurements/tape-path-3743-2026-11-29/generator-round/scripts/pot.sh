#!/bin/bash
# pot.sh NAME: the build NAME (sources with the throwaway timer in tape_cc_expr) on sqlite3.c, five processes: what
# today's expression compiler spends by class of expression, in ticks of the time-stamp counter, and the process's
# cycles beside them. One hold.
W=$(cd "$(dirname "$0")" && pwd); cd "$W"
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
H=(--predefines $C/provenance/gnu17-pinned-predefines.txt -isystem $C/headers/usr/lib/clang/23/include -isystem $C/headers/usr/local/include -isystem $C/headers/usr/include -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$C/sqlite $C/sqlite/sqlite3.c)
export FEATURES=$W/features.txt
for i in 1 2 3 4 5; do taskset -c 2 bin/tape-$1 "${H[@]}" -o /dev/shm/3743-pot.o 2>&1 | grep POT | sed "s/^/$i /"; done
taskset -c 2 perf stat -r 10 -e cycles:u,instructions:u,branch-misses:u,task-clock bin/tape-$1 "${H[@]}" -o /dev/shm/3743-pot.o 2>&1 | grep -E "cycles:u|instructions:u|branch-misses|task-clock|elapsed" | cut -c1-80
grep -m1 "cpu MHz" /proc/cpuinfo; grep -o "tsc: Refined TSC clocksource calibration: [0-9.]* MHz" /var/log/dmesg 2>/dev/null | tail -1; dmesg 2>/dev/null | grep -o "tsc: Refined TSC clocksource calibration: [0-9.]* MHz" | tail -1
rm -f /dev/shm/3743-pot.o
