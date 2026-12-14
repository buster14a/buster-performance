#!/bin/bash
# #4250's -Wextra slice on the 9700X: the tree 'wextra' at the slice's head built (Release, under the lock); G1: -Wall
# -Wextra -c of each corpus by wextra's tape path (A) against its --no-tape (B), CPU 2; G2: plain -c of sqlite3.c's user
# instructions by 'werror' (#4586's head, the slice's base) and wextra's compilers, in turn, five rounds.
set -u
D=$HOME/buster-fast-bench/4250-claude
export EXCLUSIVE_OWNER=4250-claude EXCLUSIVE_TITLE="buster#4250: tape -Wextra slice G1/G2" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4250
X=~/buster-fast-bench/exclusive.sh
sqlite=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
cd $D
[ -d wextra ] || git clone -q https://github.com/buster14a/buster wextra
git -C wextra fetch -q origin claude/tape-wextra-4250 && git -C wextra checkout -q 490c6b769ff57adab0b2c3b6d80d8caab38e141a && echo "wextra at $(git -C wextra rev-parse HEAD)"
(cd wextra && $X ./build.sh --config Release > $D/results/build-wextra.log 2>&1; echo "build wextra $?")
for c in empty sqlite lua musl; do
  for s in A B; do sed 's/\t-Wall\t/\t-Wall\t-Wextra\t/; s/-\(A\|B\)\(-\?[a-z0-9_]*\)\.o$/-X\1\2.o/' lists/$c.$s > lists/$c.X$s; done
done
cd $D/work
for c in empty sqlite lua musl; do
  case $c in musl) r=5 ;; *) r=11 ;; esac
  $X bash -c "taskset -c 2 $D/abrun $D/wextra/build/compiler $r $D/lists/$c.XA $D/lists/$c.XB; echo exit \$?" > $D/results/wextra-g1-$c.txt 2>&1
  echo "g1 $c $?"
done
for round in 1 2 3 4 5; do
  for tree in werror wextra; do
    $X taskset -c 2 $D/$tree/build/compiler measure-compile --runs 3 -- -c -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 \
      -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE "-I$sqlite" "$sqlite/sqlite3.c" -o $D/work/g2-$tree.o > $D/results/wextra-g2-$tree-$round.txt 2>&1
    echo "g2 $tree $round $?"
  done
done
rm -f $D/work/*.o
echo wextra-done
