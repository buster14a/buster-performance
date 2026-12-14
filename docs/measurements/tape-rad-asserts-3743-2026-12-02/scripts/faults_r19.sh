#!/usr/bin/env bash
# Each of round 19's faults planted alone, built, and test-tape run; then the tree restored and rebuilt.
cd /home/user/buster-eng
S=/tmp/claude-0/-home-user/75fdd35f-9cce-50af-b37b-f3fce6670259/scratchpad/zyd
for f in L1 S1 F1 P1 S2; do
    python3 $S/plant_r19.py $f
    ./build.sh > $S/build-fault-$f.log 2>&1
    timeout 900 ./build/compiler test-tape > $S/test-fault-$f.log 2>&1
    echo "$f: exit $? $(grep -v '^test-tape: -g\|programs ran' $S/test-fault-$f.log | head -2 | tr '\n' ' ' | cut -c1-200)"
    git checkout -- src/buster/compiler/c_tape_front.c
done
./build.sh > $S/build-restore-r19.log 2>&1; tail -1 $S/build-restore-r19.log
git status --short | head -3
echo done
