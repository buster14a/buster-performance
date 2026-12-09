#!/usr/bin/env bash
# sprof.sh COMPILER: user-cycle samples of 16 compiles of sqlite3.c (-c -w, CPU 2) at one sample per 100,003
# cycles, a rate the kernel doesn't throttle; by symbol.
compiler=$1
work=/dev/shm/tape-probes-claude; mkdir -p "$work"
S=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
F="-w -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$S"
export BUSTER_EXIT_HELPER=0
cat /proc/sys/kernel/perf_event_max_sample_rate
for run in $(seq 16); do
    timeout -k 2 20 perf record -q -e cycles:u -c 100003 -o "$work/perf.$run.data" -- taskset -c 2 "$compiler" $F -c "$S/sqlite3.c" -o "$work/out.o" > /dev/null 2>&1
    timeout -k 2 30 perf script -i "$work/perf.$run.data" -F ip,sym 2>/dev/null
done | awk '{ s[$2] += 1; t += 1 } END { printf "%d samples\n", t; for (k in s) printf "%6d %5.2f%% %s\n", s[k], 100 * s[k] / t, k }' | sort -rn | head -90
rm -f "$work"/perf.*.data
