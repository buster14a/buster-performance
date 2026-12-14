#!/bin/bash
# buster#4648 on the 9700X: 'head' (the PR's tree, shipped by git archive) and 'base' (main at the branch point) built
# Release under the lock; G1: -c of each corpus with -Wpedantic -Wformat=2 (P) and with -Wall -Wextra -Wpedantic
# -Wformat=2 (Q) by head's tape path (A) against its --no-tape (B), CPU 2, #4250's lists; G2: plain -c of sqlite3.c's user
# instructions by base's and head's compilers, in turn, five rounds.
set -u
D=$HOME/buster-fast-bench/4648-claude
BASE=${1:?base commit}
export EXCLUSIVE_OWNER=4648-claude EXCLUSIVE_TITLE="buster#4648: tape -Wpedantic -Wformat=2 G1/G2" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4648
X=~/buster-fast-bench/exclusive.sh
sqlite=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
cd $D
cp ~/buster-fast-bench/4250-claude/abrun ~/buster-fast-bench/4250-claude/abrun.c $D/
cp ~/buster-fast-bench/4250-claude/work/empty.c $D/work/
for c in empty sqlite lua musl; do
  for s in A B; do
    sed 's|/4250-claude/|/4648-claude/|g; s/\t-Wall\t-Wextra\t/\t-Wpedantic\t-Wformat=2\t/; s/-X\(A\|B\)\(-\?[a-z0-9_]*\)\.o$/-P\1\2.o/' ~/buster-fast-bench/4250-claude/lists/$c.X$s > lists/$c.P$s
    sed 's|/4250-claude/|/4648-claude/|g; s/\t-Wall\t-Wextra\t/\t-Wall\t-Wextra\t-Wpedantic\t-Wformat=2\t/; s/-X\(A\|B\)\(-\?[a-z0-9_]*\)\.o$/-Q\1\2.o/' ~/buster-fast-bench/4250-claude/lists/$c.X$s > lists/$c.Q$s
  done
done
[ -d base ] || git clone -q https://github.com/buster14a/buster base
git -C base fetch -q origin main && git -C base checkout -q "$BASE" && echo "base at $(git -C base rev-parse HEAD)"
(cd base && $X ./build.sh --config Release > $D/results/build-base.log 2>&1; echo "build base $?")
(cd head && $X ./build.sh --config Release > $D/results/build-head.log 2>&1; echo "build head $?")
cd $D/work
for set in P Q; do
  for c in empty sqlite lua musl; do
    case $c in musl) r=5 ;; *) r=11 ;; esac
    $X bash -c "taskset -c 2 $D/abrun $D/head/build/compiler $r $D/lists/$c.${set}A $D/lists/$c.${set}B; echo exit \$?" > $D/results/g1-$set-$c.txt 2>&1
    echo "g1 $set $c $?"
  done
done
for round in 1 2 3 4 5; do
  for tree in base head; do
    $X taskset -c 2 $D/$tree/build/compiler measure-compile --runs 3 -- -c -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 \
      -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE "-I$sqlite" "$sqlite/sqlite3.c" -o $D/work/g2-$tree.o > $D/results/g2-$tree-$round.txt 2>&1
    echo "g2 $tree $round $?"
  done
done
rm -f $D/work/*.o
echo m4648-done
