#!/bin/bash
# #4250's -Werror slice on the 9700X: the tree 'werror' at the slice's head and 'head' at #4577's built (Release, each under
# the lock); G1: -Wall -Werror -c of each corpus by werror's tape path (A) against its --no-tape (B), CPU 2; G2: plain -c of
# sqlite3.c's user instructions by head's and werror's compilers, in turn, five rounds.
set -u
D=$HOME/buster-fast-bench/4250-claude
export EXCLUSIVE_OWNER=4250-claude EXCLUSIVE_TITLE="buster#4250: tape -Werror slice G1/G2" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4250
X=~/buster-fast-bench/exclusive.sh
sqlite=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
cd $D
[ -d werror ] || git clone -q https://github.com/buster14a/buster werror
git -C werror fetch -q origin claude/tape-werror-4250 && git -C werror checkout -q 26407f453abf861f818b936e7758919c02133adb && echo "werror at $(git -C werror rev-parse HEAD)"
(cd werror && $X ./build.sh --config Release > $D/results/build-werror.log 2>&1; echo "build werror $?")
for c in empty sqlite lua musl; do
  for s in A B; do sed 's/\t-Wall\t/\t-Wall\t-Werror\t/; s/-\(A\|B\)\(-\?[a-z0-9_]*\)\.o$/-E\1\2.o/' lists/$c.$s > lists/$c.E$s; done
done
cd $D/work
for c in empty sqlite lua musl; do
  case $c in musl) r=5 ;; *) r=11 ;; esac
  $X bash -c "taskset -c 2 $D/abrun $D/werror/build/compiler $r $D/lists/$c.EA $D/lists/$c.EB; echo exit \$?" > $D/results/werror-g1-$c.txt 2>&1
  echo "g1 $c $?"
done
for round in 1 2 3 4 5; do
  for tree in head werror; do
    $X taskset -c 2 $D/$tree/build/compiler measure-compile --runs 3 -- -c -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 \
      -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE "-I$sqlite" "$sqlite/sqlite3.c" -o $D/work/g2-$tree.o > $D/results/werror-g2-$tree-$round.txt 2>&1
    echo "g2 $tree $round $?"
  done
done
rm -f $D/work/*.o
echo werror-done
