#!/usr/bin/env bash
# stli.sh COMPILER: where sqlite3.c's loads fail to forward from a store (ls_bad_status2.stli_other:u, one sample
# per 997 events, 12 compiles, -c -w, CPU 2), by symbol (S) and by symbol and 64-byte bucket (B).
compiler=$1
work=/dev/shm/tape-probes-claude; mkdir -p "$work"
S=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
F="-w -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$S"
export BUSTER_EXIT_HELPER=0
for run in $(seq 12); do
    timeout -k 2 20 perf record -q -e ls_bad_status2.stli_other:u -c 997 -o "$work/perf.$run.data" -- taskset -c 2 "$compiler" $F -c "$S/sqlite3.c" -o "$work/out.o" > /dev/null 2>&1
    timeout -k 2 30 perf script -i "$work/perf.$run.data" -F ip,sym,symoff 2>/dev/null
done | awk '{ split($2, p, "+"); off = strtonum(p[2]); s[p[1]] += 1; b[sprintf("%s+0x%x", p[1], int(off / 64) * 64)] += 1; t += 1 } END { printf "%d samples\n", t; for (k in s) printf "S %6d %5.1f%% %s\n", s[k], 100 * s[k] / t, k; for (k in b) printf "B %6d %5.1f%% %s\n", b[k], 100 * b[k] / t, k }' | sort -k1,1 -k2,2nr
rm -f "$work"/perf.*.data
