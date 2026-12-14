#!/bin/bash
# buster#4647 on the 9700X: 'head' (the PR's tree, shipped by git archive) and 'base' (main at the merge base) built
# Release under the lock; G1: -Wall -Wextra -c of each corpus by head's tape path (A) against its --no-tape (B), CPU 2,
# #4250's lists; G2: plain -c of sqlite3.c's user instructions by base's and head's compilers, in turn, five rounds.
set -u
D=$HOME/buster-fast-bench/4647-claude
BASE=${1:?base commit}
export EXCLUSIVE_OWNER=4647-claude EXCLUSIVE_TITLE="buster#4647: tape -Wextra said G1/G2" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4647
X=~/buster-fast-bench/exclusive.sh
sqlite=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
cd $D
sed -i "s|/4250-claude/|/4647-claude/|g" lists/*.XA lists/*.XB
[ -d base ] || git clone -q https://github.com/buster14a/buster base
git -C base fetch -q origin main && git -C base checkout -q "$BASE" && echo "base at $(git -C base rev-parse HEAD)"
(cd base && $X ./build.sh --config Release > $D/results/build-base.log 2>&1; echo "build base $?")
(cd head && $X ./build.sh --config Release > $D/results/build-head.log 2>&1; echo "build head $?")
cd $D/work
for c in empty sqlite lua musl; do
  case $c in musl) r=5 ;; *) r=11 ;; esac
  $X bash -c "taskset -c 2 $D/abrun $D/head/build/compiler $r $D/lists/$c.XA $D/lists/$c.XB; echo exit \$?" > $D/results/g1-$c.txt 2>&1
  echo "g1 $c $?"
done
for round in 1 2 3 4 5; do
  for tree in base head; do
    $X taskset -c 2 $D/$tree/build/compiler measure-compile --runs 3 -- -c -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 \
      -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE "-I$sqlite" "$sqlite/sqlite3.c" -o $D/work/g2-$tree.o > $D/results/g2-$tree-$round.txt 2>&1
    echo "g2 $tree $round $?"
  done
done
rm -f $D/work/*.o
echo m4647-done
