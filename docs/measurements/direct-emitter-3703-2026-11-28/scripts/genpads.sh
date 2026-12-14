#!/bin/bash
# genpads.sh TAG ROUNDS NAME...: every placement of each NAME (bin/direct-NAME-p*), in turn, ROUNDS times, each run
# under the lock by itself (gen.sh's run); results/TAG/NAME-pPAD-rROUND.out.
cd ~/buster-fast-bench/3703-claude-emit
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
S=$C/sqlite/sqlite3.c
H=(--predefines $C/provenance/gnu17-pinned-predefines.txt -isystem $C/headers/usr/lib/clang/23/include -isystem $C/headers/usr/local/include -isystem $C/headers/usr/include -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$C/sqlite $S)
export FEATURES=$PWD/features.txt
tag=$1; rounds=$2; shift 2
mkdir -p results/$tag
for r in $(seq $rounds); do
  for pad in 0 48 528 1584 2560 4128 6000; do
    for n in "$@"; do
      b=bin/direct-$n-p$pad
      [ -x $b ] || continue
      ./run1.sh "generator stage, $n p$pad" ./$b "${H[@]}" --repeat 31 --summary --counters -o /dev/shm/3703-emit-$n.o > results/$tag/$n-p$pad-r$r.out 2>&1
      echo "exit $?" >> results/$tag/$n-p$pad-r$r.out
    done
  done
done
rm -f /dev/shm/3703-emit-*.o
echo finished > results/$tag/done
