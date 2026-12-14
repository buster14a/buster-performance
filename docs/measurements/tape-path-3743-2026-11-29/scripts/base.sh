#!/bin/bash
# base.sh: today's -c sqlite3.c on the 9700X: whole processes (perf stat, 30 runs), the harness's stages with
# counters (31 compiles in a process), on CPU 2. Run under the lock.
W=$(cd "$(dirname "$0")" && pwd)
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
S=$C/sqlite/sqlite3.c
H=(--predefines $C/provenance/gnu17-pinned-predefines.txt -isystem $C/headers/usr/lib/clang/23/include -isystem $C/headers/usr/local/include -isystem $C/headers/usr/include -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$C/sqlite $S)
export FEATURES=$W/features.txt
cd "$W"
echo "== whole process: perf stat, 30 runs, product build/compiler -c"
taskset -c 2 perf stat -r 30 -e task-clock,cycles:u,instructions:u,cycles:k,instructions:k,branch-misses:u,page-faults tree-main/build/compiler -c "${H[@]}" -o /dev/shm/3743-base.o 2>&1 | tail -16
ls -la /dev/shm/3743-base.o; readelf -S /dev/shm/3743-base.o | grep -A1 -E "\.text|\.data|\.rodata|\.rela\.text|symtab|strtab" | head -30
echo "== harness stages"
taskset -c 2 bin/direct-main "${H[@]}" --repeat 31 --summary --counters -o /dev/shm/3743-base-h.o 2>&1 | tail -8
rm -f /dev/shm/3743-base.o /dev/shm/3743-base-h.o
