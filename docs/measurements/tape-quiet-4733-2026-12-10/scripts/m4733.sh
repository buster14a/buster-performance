#!/bin/bash
# buster#4733 on the 9700X: 'head' (shipped by git archive) and 'base' (main at the branch point) built Release under the
# lock; G1: -w -c of each corpus by head's tape path (A) against its --no-tape (B), CPU 2, #4250's -Wall lists with -w for -Wall; G2: plain
# -c of sqlite3.c's user instructions by base's and head's compilers, in turn, five rounds.
set -u
D=$HOME/buster-fast-bench/4733-claude
BASE=${1:?base commit}
export EXCLUSIVE_OWNER=4733-claude EXCLUSIVE_TITLE="buster#4733: tape quiet families G1/G2" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4733
X=~/buster-fast-bench/exclusive.sh
sqlite=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
cd $D
cp ~/buster-fast-bench/4250-claude/abrun ~/buster-fast-bench/4250-claude/abrun.c $D/
cp ~/buster-fast-bench/4250-claude/work/empty.c $D/work/
for c in empty sqlite lua musl; do
  for s in A B; do sed -e 's|/4250-claude/|/4733-claude/|g' -e 's/\t-Wall\t/\t-w\t/' ~/buster-fast-bench/4250-claude/lists/$c.$s > lists/$c.$s; done
done
[ -d base ] || git clone -q https://github.com/buster14a/buster base
git -C base fetch -q origin main && git -C base checkout -q "$BASE" && echo "base at $(git -C base rev-parse HEAD)"
(cd base && $X ./build.sh --config Release > $D/results/build-base.log 2>&1; echo "build base $?")
(cd head && $X ./build.sh --config Release > $D/results/build-head.log 2>&1; echo "build head $?")
cd $D/work
for c in empty sqlite lua musl; do
  case $c in musl) r=5 ;; *) r=11 ;; esac
  $X bash -c "taskset -c 2 $D/abrun $D/head/build/compiler $r $D/lists/$c.A $D/lists/$c.B; echo exit \$?" > $D/results/g1-$c.txt 2>&1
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
echo m4733-done
