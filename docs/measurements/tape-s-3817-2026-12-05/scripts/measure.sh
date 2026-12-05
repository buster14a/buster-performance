#!/bin/bash
# #3817's step 2 on the 9700X: G1, -S of each corpus by the tape path (A, the default) against the full pipeline's
# (B, --no-tape), the branch's Release compiler on CPU 2, each corpus one run under the lock (a warm-up round, then
# ROUNDS rounds of A then B); and G2, the default -c of sqlite3.c's user instructions by the base's and the branch's
# compilers (measure-compile, as the 9700X's baseline step runs it), in turn, each a run under the lock. And what the
# -S writer adds to the tape path's compile: -c (C) against -S (A).
D=$(cd "$(dirname "$0")" && pwd)
export EXCLUSIVE_OWNER=claude-3817-S-wvj0l3 EXCLUSIVE_TITLE="tape -S of one C file (#3817 step 2)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3817
X=~/buster-fast-bench/exclusive.sh
compiler=$D/branch/build/compiler
sqlite=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
cd "$D/work"
# Which units -S leaves to the full pipeline (each list run twice: a warm-up and one round).
: > "$D/lists/none"
for corpus in empty1 sqlite lua musl; do
  rm -f "$D/results/bails-$corpus.txt"
  BUSTER_TEST_TAPE_BAILS="$D/results/bails-$corpus.txt" $X taskset -c 2 "$D/abrun" "$compiler" 1 "$D/lists/$corpus.A" "$D/lists/none" > /dev/null 2>&1
  echo "census $corpus $? $(cat "$D/results/bails-$corpus.txt" 2> /dev/null | wc -l)"
done
for corpus in empty sqlite lua musl; do
  case $corpus in musl) rounds=5 ;; *) rounds=11 ;; esac
  $X taskset -c 2 "$D/abrun" "$compiler" $rounds "$D/lists/$corpus.A" "$D/lists/$corpus.B" > "$D/results/g1-$corpus.txt" 2> "$D/results/g1-$corpus.err"
  echo "g1 $corpus $?"
done
# What -S's writer adds: -c (C) against -S (A), both the tape path's.
for corpus in empty sqlite lua musl; do
  case $corpus in musl) rounds=5 ;; *) rounds=11 ;; esac
  $X taskset -c 2 "$D/abrun" "$compiler" $rounds "$D/lists/$corpus.C" "$D/lists/$corpus.A" > "$D/results/cs-$corpus.txt" 2> "$D/results/cs-$corpus.err"
  echo "cs $corpus $?"
done
for round in 1 2 3 4 5; do
  for tree in base branch; do
    $X taskset -c 2 "$D/$tree/build/compiler" measure-compile --runs 3 -- -c -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 \
      -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE "-I$sqlite" "$sqlite/sqlite3.c" -o "$D/work/sqlite/$tree.o" > "$D/results/g2-$tree-$round.txt" 2>&1
    echo "g2 $tree $round $?"
  done
done
echo done
