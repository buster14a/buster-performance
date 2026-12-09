#!/bin/bash
# buster#4648, second run: 'head3' (the stacked tree: #4647's -Wall variant that reports, with -Wpedantic and -Wformat=2
# taken, an empty unit said, a zero-length array only where written) built Release under the lock; G1 with
# -Wpedantic -Wformat=2 (P) and -Wall -Wextra -Wpedantic -Wformat=2 (Q) by head3's tape path (A) against its --no-tape
# (B), CPU 2; G2: plain -c of sqlite3.c by base's (main at 673172463) and head3's compilers, in turn, five rounds.
set -u
D=$HOME/buster-fast-bench/4648-claude
export EXCLUSIVE_OWNER=4648-claude EXCLUSIVE_TITLE="buster#4648: tape -Wpedantic -Wformat=2 G1/G2" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4648
X=~/buster-fast-bench/exclusive.sh
sqlite=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
(cd $D/head3 && $X ./build.sh --config Release > $D/results/build-head3.log 2>&1; echo "build head3 $?")
cd $D/work
for set in P Q; do
  for c in empty sqlite lua musl; do
    case $c in musl) r=5 ;; *) r=11 ;; esac
    $X bash -c "taskset -c 2 $D/abrun $D/head3/build/compiler $r $D/lists/$c.${set}A $D/lists/$c.${set}B; echo exit \$?" > $D/results/g1c-$set-$c.txt 2>&1
    echo "g1b $set $c $?"
  done
done
for round in 1 2 3 4 5; do
  for tree in base head3; do
    $X taskset -c 2 $D/$tree/build/compiler measure-compile --runs 3 -- -c -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 \
      -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE "-I$sqlite" "$sqlite/sqlite3.c" -o $D/work/g2-$tree.o > $D/results/g2c-$tree-$round.txt 2>&1
    echo "g2b $tree $round $?"
  done
done
rm -f $D/work/*.o
echo m4648c-done
