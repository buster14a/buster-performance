#!/bin/bash
# sig.sh COMPILER FILE [flags] -> one signature line
B=$1; f=$2; shift 2
d=$(mktemp -d ${TMPDIR:-/tmp}/sig.XXXXXX); cp "$f" $d/u.c 2>/dev/null; cd $d
BUSTER_TEST_TAPE_BAILS=$d/bails timeout 20 $B -c "$@" u.c -o t.o 2>t.err; trc=$?
kept=no; [ $trc = 0 ] && [ ! -s bails ] && readelf -p .comment t.o 2>/dev/null | grep -q "buster tape" && kept=yes
timeout 20 $B -c --no-tape "$@" u.c -o n.o 2>n.err; nrc=$?
run=-
if [ $trc = 0 ] && grep -q "main *(" u.c; then
  if timeout 20 clang t.o -o t.exe -lm -lpthread 2>/dev/null; then timeout 10 ./t.exe > t.out 2>&1; run="r$?:$(md5sum < t.out | cut -c1-8)"; else run=LINKFAIL; fi
fi
echo "t=$trc kept=$kept terr=$(md5sum < t.err | cut -c1-6) n=$nrc nerr=$(md5sum < n.err | cut -c1-6) run=$run"
cd /; rm -rf $d
