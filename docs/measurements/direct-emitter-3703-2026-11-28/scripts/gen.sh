#!/bin/bash
# gen.sh TAG NAME...: each bin/direct-NAME on the frozen sqlite3.c, 31 compiles a process with a stage's user-mode
# counters, one locked run each, the names in turn; results/TAG-NAME.out.
cd ~/buster-fast-bench/3703-claude-emit
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
S=$C/sqlite/sqlite3.c
H=(--predefines $C/provenance/gnu17-pinned-predefines.txt -isystem $C/headers/usr/lib/clang/23/include -isystem $C/headers/usr/local/include -isystem $C/headers/usr/include -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$C/sqlite $S)
export FEATURES=$PWD/features.txt
mkdir -p results
tag=$1; shift
for n in "$@"; do
  ./run1.sh "generator stage, $n" ./bin/direct-$n "${H[@]}" --repeat 31 --summary --counters -o /dev/shm/3703-emit-$n.o > results/$tag-$n.out 2>&1
  echo "exit $?" >> results/$tag-$n.out
done
