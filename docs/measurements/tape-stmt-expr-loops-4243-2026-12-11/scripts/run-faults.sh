#!/bin/bash
# run-faults.sh FAULT...: each fault planted in wt-fix, built, and checked: the fixture's value (clang's in c0) and the
# four unsequenced probes' leaves. The file is restored after each.
S=/tmp/claude-0/s/808716178339/scratchpad
cd /home/user/buster/build/wt-p17
want=$($S/sel/c0 | cut -d' ' -f1)
for f in "$@"; do
    python3 $S/lf/faults.py $f || { echo "$f: not planted"; continue; }
    if nice ./build.sh > $S/lf/build-$f.log 2>&1; then
        rm -f $S/lf/b.txt
        BUSTER_TEST_TAPE_BAILS=$S/lf/b.txt build/compiler -c $S/sel/loops.c -o $S/lf/t.o 2>/dev/null
        clang $S/lf/t.o $S/sel/main.o -o $S/lf/tb 2>/dev/null
        got=$(timeout 10 $S/lf/tb | cut -d' ' -f1)
        seq=""
        for u in 1 2 3 4; do rm -f $S/lf/bu; BUSTER_TEST_TAPE_BAILS=$S/lf/bu build/compiler -c $S/lf/u$u.c -o $S/lf/x.o 2>/dev/null; grep -q Wunsequenced $S/lf/bu 2>/dev/null && seq="$seq leave" || seq="$seq WRITTEN"; done
        echo "$f: fixture $( [ "$got" = "$want" ] && echo same || echo "DIFFERS ($got)" ) bails $(wc -l < $S/lf/b.txt 2>/dev/null); unsequenced probes:$seq"
    else
        echo "$f: BUILD FAILED"
    fi
    git checkout -q -- src/buster/compiler/c_tape_stmt_loops.c src/buster/compiler/c_tape_sequence.c
    nice ./build.sh > $S/lf/rebuild.log 2>&1 || echo "REBUILD FAILED"
done
git status --short | grep -v '^??'
echo faults done
