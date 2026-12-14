#!/bin/bash
# buster#4647: G2 again after the driver's gate went back to the condition's last term: 'head2' built Release under the
# lock, then plain -c of sqlite3.c by base's and head2's compilers, in turn, five rounds (measure-compile --runs 3).
set -u
D=$HOME/buster-fast-bench/4647-claude
export EXCLUSIVE_OWNER=4647-claude EXCLUSIVE_TITLE="buster#4647: tape -Wextra said G2" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4647
X=~/buster-fast-bench/exclusive.sh
sqlite=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
(cd $D/head2 && $X ./build.sh --config Release > $D/results/build-head2.log 2>&1; echo "build head2 $?")
for round in 1 2 3 4 5; do
  for tree in base head2; do
    $X taskset -c 2 $D/$tree/build/compiler measure-compile --runs 3 -- -c -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 \
      -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE "-I$sqlite" "$sqlite/sqlite3.c" -o $D/work/g2-$tree.o > $D/results/g2b-$tree-$round.txt 2>&1
    echo "g2b $tree $round $?"
  done
done
rm -f $D/work/*.o
echo g2b-done
