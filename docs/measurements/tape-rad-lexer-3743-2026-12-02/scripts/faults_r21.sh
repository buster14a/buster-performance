#!/usr/bin/env bash
# Each of round 21's faults in turn: planted, built, then the lexer fuzzers against main's build until a difference
# (300 units each, two shapes), and test-tape where both pass. Usage: faults_r21.sh FAULT...
S=/tmp/claude-0/-home-user/75fdd35f-9cce-50af-b37b-f3fce6670259/scratchpad
cd /home/user/buster-eng
for fault in "$@"; do
    git checkout -q -- src/buster/compiler/c_tape_front.c
    python3 $S/zyd/plant_r21.py src/buster/compiler/c_tape_front.c "$fault" || { echo "$fault: NOT PLANTED"; continue; }
    if ! ./build.sh > $S/zyd/fault-build-$fault.log 2>&1; then echo "$fault: BUILD FAILED"; continue; fi
    cp build/compiler $S/zyd/fault-compiler
    a=$(cd $S/zyd && BUSTER_FUZZ_STOP=1 BUSTER_FUZZ_TIMEOUT=20 timeout 1200 python3 lex_fuzz.py /home/user/buster-next/build/compiler $S/zyd/fault-compiler 401 300 2>&1 | grep -c DIFFER)
    b=$(cd $S/zyd && BUSTER_FUZZ_STOP=1 BUSTER_FUZZ_TIMEOUT=20 timeout 1200 python3 lex_fuzz2.py /home/user/buster-next/build/compiler $S/zyd/fault-compiler 402 300 2>&1 | grep -c DIFFER)
    t=skipped
    if [ "$a" = 0 ] && [ "$b" = 0 ]; then
        timeout 1500 ./build/compiler test-tape > $S/zyd/test-fault-$fault.log 2>&1; t="exit $?"
    fi
    echo "$fault: lex_fuzz $a lex_fuzz2 $b test-tape $t"
done
git checkout -q -- src/buster/compiler/c_tape_front.c
./build.sh > $S/zyd/fault-build-restore.log 2>&1; echo "restored $(tail -1 $S/zyd/fault-build-restore.log)"
