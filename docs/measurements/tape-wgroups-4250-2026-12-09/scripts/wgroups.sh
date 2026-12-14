#!/bin/bash
# #4250's fourth slice (warning groups and -Wno-) on the 9700X, after wextra.sh: the tree 'wgroups' at the slice's head
# built (Release, under the lock); G1: -Wall -Wextra -Wno-unused-parameter -Wno-sign-compare -c of each corpus by
# wgroups' tape path (A) against its --no-tape (B), CPU 2; G2: plain -c of sqlite3.c by 'wextra' (#4588's head, the
# slice's base) and wgroups' compilers, in turn, five rounds.
set -u
D=$HOME/buster-fast-bench/4250-claude
export EXCLUSIVE_OWNER=4250-claude EXCLUSIVE_TITLE="buster#4250: tape warning groups slice G1/G2" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4250
X=~/buster-fast-bench/exclusive.sh
sqlite=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
cd $D
until grep -q wextra-done $D/wextra.log; do sleep 30; done
[ -d wgroups ] || git clone -q https://github.com/buster14a/buster wgroups
git -C wgroups fetch -q origin claude/tape-wgroups-4250 && git -C wgroups checkout -q 457f6af5814bff1f0a0f448b57e22af260198fa2 && echo "wgroups at $(git -C wgroups rev-parse HEAD)"
(cd wgroups && $X ./build.sh --config Release > $D/results/build-wgroups.log 2>&1; echo "build wgroups $?")
for c in empty sqlite lua musl; do
  for s in A B; do sed 's/\t-Wall\t/\t-Wall\t-Wextra\t-Wno-unused-parameter\t-Wno-sign-compare\t/; s/-\(A\|B\)\(-\?[a-z0-9_]*\)\.o$/-G\1\2.o/' lists/$c.$s > lists/$c.G$s; done
done
cd $D/work
for c in empty sqlite lua musl; do
  case $c in musl) r=5 ;; *) r=11 ;; esac
  $X bash -c "taskset -c 2 $D/abrun $D/wgroups/build/compiler $r $D/lists/$c.GA $D/lists/$c.GB; echo exit \$?" > $D/results/wgroups-g1-$c.txt 2>&1
  echo "g1 $c $?"
done
for round in 1 2 3 4 5; do
  for tree in wextra wgroups; do
    $X taskset -c 2 $D/$tree/build/compiler measure-compile --runs 3 -- -c -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 \
      -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE "-I$sqlite" "$sqlite/sqlite3.c" -o $D/work/g2-$tree.o > $D/results/wgroups-g2-$tree-$round.txt 2>&1
    echo "g2 $tree $round $?"
  done
done
rm -f $D/work/*.o
echo wgroups-done
