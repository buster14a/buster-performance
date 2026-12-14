#!/bin/bash
# fullprof.sh: the profile by function of 31 compiles of sqlite3.c with every symbol listed and the report's own
# header (its event count), by main's harness and by the change's, each a hold of the lock:
# results/f11-prof-NAME-cycles-all.txt (without the harness's own counters, which share the counters' registers with the sampler).
W=$(cd "$(dirname "$0")" && pwd)
cd "$W"
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
S=$C/sqlite/sqlite3.c
H=(--predefines $C/provenance/gnu17-pinned-predefines.txt -isystem $C/headers/usr/lib/clang/23/include -isystem $C/headers/usr/local/include -isystem $C/headers/usr/include -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$C/sqlite $S)
export FEATURES=$W/features.txt
R=$W/results
one() # NAME
{
  local d=/dev/shm/3703-front-f11-$1.perf o=/dev/shm/3703-front-f11-prof-$1.o
  ./lock.sh "profile, every symbol, $1" perf record -q -e cycles:u -c 20011 -o $d taskset -c 2 bin/direct-$1 "${H[@]}" --repeat 31 --summary -o $o > $R/f11-prof-$1-cycles-all.log 2>&1
  perf report -i $d --stdio --no-children --sort symbol 2>/dev/null | grep -v "^$" > $R/f11-prof-$1-cycles-all.txt
  rm -f $d $o
}
one hf8 &
one base7 &
wait
touch $R/f11.done
