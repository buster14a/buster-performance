#!/bin/bash
# fault.sh NAME OLD NEW: plant a fault in c_tape_pipe.c (OLD, which must occur once, made NEW), rebuild the native
# Release build without debug information, run test-tape, restore the file from c_tape_pipe.good.c beside this run's
# scratch. (tape-pipe-3743-2026-12-05's fault.sh, for the lazy start.)
cd /home/user/buster
S=/tmp/claude-0/s/304808109021/scratchpad
python3 - "$2" "$3" <<'PY'
import sys
p='/home/user/buster/src/buster/compiler/c_tape_pipe.c'
s=open(p).read()
assert s.count(sys.argv[1])==1, s.count(sys.argv[1])
open(p,'w').write(s.replace(sys.argv[1],sys.argv[2]))
PY
BUSTER_DEBUG_INFO=0 ./build.sh --config Release 2>&1 | grep -E " error|build.sh: Release: build/" | head -5
timeout 300 ./build/compiler test-tape > $S/fault.out 2>&1; echo "== $1: test-tape exit $? : $(grep -v '^test-tape: [0-9]* programs\|^test-tape: with the front\|^test-tape: -g' $S/fault.out | head -1 | cut -c1-260)"
cp $S/c_tape_pipe.good.c src/buster/compiler/c_tape_pipe.c
