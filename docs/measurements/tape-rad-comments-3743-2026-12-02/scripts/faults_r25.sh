#!/usr/bin/env bash
# Each of round 25's faults in turn (plant_r25.py): planted, built, then test-tape, and the comment and lexer fuzzers
# against the round's own build until a difference (300 units each). Usage: faults_r25.sh FAULT...
S=/tmp/claude-0/-home-user/75fdd35f-9cce-50af-b37b-f3fce6670259/scratchpad
base=$S/zyd/r25-dev-compiler
cd /home/user/buster-eng
for fault in "$@"; do
    git checkout -q -- src/buster/compiler/c_tape_front.c
    python3 $S/zyd/plant_r25.py src/buster/compiler/c_tape_front.c "$fault" > /dev/null || { echo "$fault: NOT PLANTED"; continue; }
    if ! ./build.sh > $S/zyd/fault-build-$fault.log 2>&1; then echo "$fault: BUILD FAILED"; continue; fi
    cp build/compiler $S/zyd/fault-compiler
    timeout 600 $S/zyd/fault-compiler test-tape > $S/zyd/test-fault-$fault.log 2>&1; t="exit $?"
    c=$(cd $S/zyd && BUSTER_FUZZ_STOP=1 BUSTER_FUZZ_TIMEOUT=20 timeout 1200 python3 comment_fuzz.py $base $S/zyd/fault-compiler 407 300 2>&1 | grep -c DIFFER)
    l=$(cd $S/zyd && BUSTER_FUZZ_STOP=1 BUSTER_FUZZ_TIMEOUT=20 timeout 1200 python3 lex_fuzz.py $base $S/zyd/fault-compiler 408 300 2>&1 | grep -c DIFFER)
    echo "$fault: test-tape $t comment_fuzz $c lex_fuzz $l"
done
git checkout -q -- src/buster/compiler/c_tape_front.c
./build.sh > $S/zyd/fault-build-restore.log 2>&1; echo "restored $(tail -1 $S/zyd/fault-build-restore.log)"
