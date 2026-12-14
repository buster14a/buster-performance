#!/bin/bash
# prof.sh NAME: the fused tape path on sqlite3.c: whole processes (perf stat, 30 runs), 31 compiles in a process with
# counters, and a profile by function. Run under the lock.
W=$(cd "$(dirname "$0")" && pwd)
cd "$W"
name=$1
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
H=(--predefines $C/provenance/gnu17-pinned-predefines.txt -isystem $C/headers/usr/lib/clang/23/include -isystem $C/headers/usr/local/include -isystem $C/headers/usr/include -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$C/sqlite $C/sqlite/sqlite3.c)
export FEATURES=$W/features.txt
echo "== $name: whole processes, 30 runs (the harness alone: no shell, no taskset inside the count)"
taskset -c 2 perf stat -r 30 -e task-clock,cycles:u,instructions:u,branch-misses:u,cycles:k,instructions:k,page-faults bin/tape-$name "${H[@]}" -o /dev/shm/3743-int-$name.o 2>&1 | tail -13
ls -la /dev/shm/3743-int-$name.o; readelf -S -W /dev/shm/3743-int-$name.o | grep -E " \.text| \.data| \.rodata| \.rela\.text| \.symtab| \.strtab| \.eh_frame" | cut -c1-110
echo "== $name: in process, 31 compiles"
./run.sh $name --repeat 31 --summary --counters -o /dev/shm/3743-int-$name.o 2>&1 | tail -7
echo "== $name: profile by function"
perf record -q -e cycles:u -c 100003 -o /dev/shm/3743-int-$name.data ./run.sh $name --repeat 200 -o /dev/shm/3743-int-$name.o > /dev/null 2>&1
perf report -i /dev/shm/3743-int-$name.data --no-children --percent-limit 0.6 --stdio 2>/dev/null | grep -v "^#" | grep -v "^$" | head -${PROF_LINES:-60}
echo "== $name: the profile by stage (the front: front_*, tape_intern*, tape_ident*, tape_refill, tape_cc_refill; the generator: the other tape_*)"
perf report -i /dev/shm/3743-int-$name.data --no-children --stdio 2>/dev/null | grep -v "^#" | grep -v "^$" | awk '{ p = $1; sub("%", "", p); f = $NF; if (f ~ /^front_/ || f ~ /^tape_intern/ || f ~ /^tape_ident/ || f == "tape_refill" || f == "tape_cc_refill") { a += p } else if (f ~ /^tape_/) { b += p } else { c += p; } } END { printf "front %.2f%%  generator %.2f%%  other (libc, the harness) %.2f%%\n", a, b, c }'
rm -f /dev/shm/3743-int-$name.data /dev/shm/3743-int-$name.o
