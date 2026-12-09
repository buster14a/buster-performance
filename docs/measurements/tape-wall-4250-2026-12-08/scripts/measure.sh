#!/bin/bash
# #4250 on the 9700X. G1: -Wall -c of each corpus by the head's tape path (A: the default, the -Wall variant) against
# its full pipeline (B: --no-tape), the head's Release compiler on CPU 2, each corpus one run under the lock (a warm-up
# round, then ROUNDS rounds of A then B); the units the variant leaves, by reason (one untimed round). G2: the default
# -c of sqlite3.c (no -Wall), its user instructions by the base's and the head's compilers (measure-compile), in turn,
# each a run under the lock. Each hold writes the busiest processes and the load before and after.
set -u
D=$HOME/buster-fast-bench/4250-claude
export EXCLUSIVE_OWNER=4250-claude EXCLUSIVE_TITLE="buster#4250: tape -Wall variant G1/G2" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4250
X=~/buster-fast-bench/exclusive.sh
sqlite=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
compiler=$D/head/build/compiler
snapshot() { echo "== $1 $(date -Is) loadavg $(cat /proc/loadavg)"; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -8; }
export -f snapshot
export D compiler
cd $D/work
: > $D/lists/none
for corpus in empty sqlite lua musl; do
  rm -f $D/results/bails-$corpus.txt
  BUSTER_TEST_TAPE_BAILS=$D/results/bails-$corpus.txt $X taskset -c 2 $D/abrun $compiler 1 $D/lists/$corpus.A $D/lists/none > /dev/null 2> $D/results/census-$corpus.err
  echo "census $corpus $? $(cat $D/results/bails-$corpus.txt 2> /dev/null | wc -l)"
done
for corpus in empty sqlite lua musl; do
  case $corpus in musl) rounds=5 ;; *) rounds=11 ;; esac
  $X bash -c "snapshot before; taskset -c 2 $D/abrun $compiler $rounds $D/lists/$corpus.A $D/lists/$corpus.B; echo exit \$?; snapshot after" > $D/results/g1-$corpus.txt 2> $D/results/g1-$corpus.err
  echo "g1 $corpus $?"
done
for round in 1 2 3 4 5; do
  for tree in base head; do
    $X taskset -c 2 $D/$tree/build/compiler measure-compile --runs 3 -- -c -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 \
      -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE "-I$sqlite" "$sqlite/sqlite3.c" -o $D/work/g2-$tree.o > $D/results/g2-$tree-$round.txt 2>&1
    echo "g2 $tree $round $?"
  done
done
echo measure-done
