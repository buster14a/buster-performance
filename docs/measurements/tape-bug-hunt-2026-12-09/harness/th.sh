#!/bin/bash
# usage: th.sh file.c [flags...]  -> one line verdict
f=$1; shift
B=${B:-/home/user/buster/build/tapehunt/compiler-release}
d=$(mktemp -d ${TMPDIR:-/tmp}/th.XXXXXX)
BUSTER_TEST_TAPE_BAILS=$d/bails timeout 20 $B -c "$@" "$f" -o $d/t.o 2>$d/t.err; trc=$?
timeout 20 $B -c --no-tape "$@" "$f" -o $d/n.o 2>$d/n.err; nrc=$?
timeout 20 clang -c -O0 "$@" "$f" -o $d/c.o 2>$d/c.err; crc=$?
kept=no
if [ $trc = 0 ] && [ ! -s $d/bails ] && readelf -p .comment $d/t.o 2>/dev/null | grep -q "buster tape"; then kept=yes; fi
ts=$(wc -c < $d/t.err); ns=$(wc -c < $d/n.err); cs=$(wc -c < $d/c.err)
v=ok
if [ $kept = yes ]; then
  if [ $nrc = 0 ] && [ $ns != 0 ] && cmp -s $d/t.err $d/n.err; then v="ok(says-same)";
  elif [ $nrc != 0 ] || [ $ns != 0 ]; then v="CONTRACT(no-tape-says)"; 
  elif [ $crc != 0 ]; then v="BOTH-ACCEPT(clang-error)";
  elif [ $cs != 0 ]; then v="BOTH-SILENT(clang-warns)"; fi
else
  if [ $trc -gt 1 ] && [ $trc != $nrc ]; then v="TAPE-RC=$trc"; fi
  if ! cmp -s $d/t.err $d/n.err; then v="$v STDERR-DIFF"; fi
fi
run=""
if [ $crc = 0 ] && [ $trc = 0 ] && grep -q "main *(" "$f"; then
  clang $d/c.o -o $d/c.exe -lm 2>/dev/null && (timeout 10 $d/c.exe > $d/c.out 2>&1; echo "rc=$?" >> $d/c.out)
  clang -O2 -w "$@" "$f" -o $d/c2.exe -lm 2>/dev/null && (timeout 10 $d/c2.exe > $d/c2.out 2>&1; echo "rc=$?" >> $d/c2.out)
  clang $d/t.o -o $d/t.exe -lm 2>$d/t.link && (timeout 10 $d/t.exe > $d/t.out 2>&1; echo "rc=$?" >> $d/t.out)
  if [ -s $d/t.link ]; then run="LINKFAIL"; 
  elif ! cmp -s $d/c.out $d/c2.out; then run="clang-O0/O2-differ";
  elif ! cmp -s $d/c.out $d/t.out; then run="RUNDIFF"; else run="run-same"; fi
  if [ $nrc = 0 ]; then
    clang $d/n.o -o $d/n.exe -lm 2>/dev/null && (timeout 10 $d/n.exe > $d/n.out 2>&1; echo "rc=$?" >> $d/n.out)
    cmp -s $d/c.out $d/n.out || run="$run NOTAPE-RUNDIFF"
  fi
fi
bail=""; [ -s $d/bails ] && bail="bail=[$(head -1 $d/bails | cut -c1-70)]"
echo "$(basename $f) kept=$kept t=$trc n=$nrc c=$crc $v $run $bail"
if [ -n "$KEEP" ]; then echo "  dir: $d"; else rm -rf $d; fi
