#!/bin/bash
# fault.sh NAME OLD NEW: plant a fault in c_tape_pipe.c, rebuild, run test-tape, restore.
cd /home/user/buster
S=/tmp/claude-0/s/200794544461/scratchpad
python3 - "$2" "$3" <<'PY'
import sys
p='/home/user/buster/src/buster/compiler/c_tape_pipe.c'
s=open(p).read()
assert s.count(sys.argv[1])==1, s.count(sys.argv[1])
open(p,'w').write(s.replace(sys.argv[1],sys.argv[2]))
PY
./build.sh --config Release 2>&1 | grep -E " error|build.sh: Release: build/" | head -5
timeout 120 ./build/compiler test-tape > $S/fault.out 2>&1; echo "== $1: test-tape exit $? : $(head -1 $S/fault.out | cut -c1-200)"
cp $S/c_tape_pipe.good.c src/buster/compiler/c_tape_pipe.c
