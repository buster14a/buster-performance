#!/bin/sh
set -u
export EXCLUSIVE_OWNER=claude-4372
export EXCLUSIVE_TITLE='#4372 first-look equivalence (temporary trap build)'
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4372
X=$HOME/buster-fast-bench/exclusive.sh
E=$HOME/buster-fast-bench/4372-claude-first-look-equiv
W=$HOME/buster-fast-bench/4372-first-look-work
if [ ! -d $E/.git ]; then git clone -q https://github.com/buster14a/buster.git $E || exit 1; fi
git -C $E fetch -q origin claude/tape-first-look-4372 && git -C $E checkout -q -f b18c17fbc
cp $HOME/buster-fast-bench/c_tape_sequence_equiv.c $E/src/buster/compiler/c_tape_sequence.c
cd $E && $X timeout -k 5 1400 ./build.sh --config Release > build.log 2>&1; echo "equiv build exit $?"
cd $E && $X timeout -k 5 900 ./build/compiler test-tape > $W/test-tape-equiv.txt 2>&1; echo "equiv test-tape exit $?"
cd $E && $X timeout -k 5 1500 ./build/compiler test-checker-driver --quiet-roots-only --executable ./build/compiler > $W/checker-quiet-equiv.txt 2>&1; echo "equiv checker quiet-roots exit $?"
cd $W && $X timeout -k 5 600 $E/build/compiler -c unit-a.c -o eq-a.o; echo "equiv unit a exit $?"
cd $W && $X timeout -k 5 600 $E/build/compiler -c unit-b.c -o eq-b.o; echo "equiv unit b exit $?"
echo EQUIV_DONE
