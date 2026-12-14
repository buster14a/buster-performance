#!/bin/bash
# sweep.sh file.c : print a line only when tape keeps a unit the full pipeline says something about
B=/home/user/buster/build/tapehunt/compiler-release
f=$1; d=$(mktemp -d ${TMPDIR:-/tmp}/sw.XXXXXX)
BUSTER_TEST_TAPE_BAILS=$d/b timeout 20 $B -c "$f" -o $d/t.o 2>$d/t.err; trc=$?
if [ $trc -ge 124 ]; then echo "SIGNAL/TIMEOUT rc=$trc $f"; fi
if [ $trc = 0 ] && [ ! -s $d/b ]; then
  timeout 60 $B -c --no-tape "$f" -o $d/n.o 2>$d/n.err; nrc=$?
  if [ $nrc != 0 ] || ! cmp -s $d/t.err $d/n.err; then echo "CONTRACT nrc=$nrc $f :: $(head -1 $d/n.err | cut -c1-160)"; fi
elif [ $trc != 0 ]; then
  timeout 60 $B -c --no-tape "$f" -o $d/n.o 2>$d/n.err; nrc=$?
  if [ $nrc != $trc ] || ! cmp -s $d/t.err $d/n.err; then echo "LEAVE-DIFF trc=$trc nrc=$nrc $f"; fi
fi
rm -rf $d
