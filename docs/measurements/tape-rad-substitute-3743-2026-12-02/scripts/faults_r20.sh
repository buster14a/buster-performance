#!/usr/bin/env bash
# Each of round 20's faults planted alone, built (a failed build is said, and its test not run), and test-tape run;
# then the tree restored and rebuilt. Runs on a committed tree.
cd /home/user/buster-eng
S=/tmp/claude-0/-home-user/75fdd35f-9cce-50af-b37b-f3fce6670259/scratchpad/zyd
for f in R1 R2 R3 R4; do
    python3 $S/plant_r20.py $f
    if ./build.sh > $S/build-fault-$f.log 2>&1; then
        timeout 900 ./build/compiler test-tape > $S/test-fault-$f.log 2>&1
        echo "$f: exit $? $(grep -v '^test-tape: -g\|programs ran' $S/test-fault-$f.log | head -2 | tr '\n' ' ' | cut -c1-220)"
    else
        echo "$f: BUILD FAILED $(grep -m1 'error' $S/build-fault-$f.log | cut -c1-200)"
    fi
    git checkout -- src/buster/compiler/c_tape_front.c
done
./build.sh > $S/build-restore-r20.log 2>&1; tail -1 $S/build-restore-r20.log
git status --short | head -3
echo done
