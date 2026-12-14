#!/bin/bash
# attribute2.sh: stalefix (main, buster#3757's line and the fix, without #3755) built; the seeds main+fix still gets
# wrong run again with mainfix and stalefix.
W=$(cd "$(dirname "$0")" && pwd)
cd "$W" && rm -rf stalefix && mkdir -p stalefix && cp -r tree/src stalefix/src
(cd stalefix && git -C "$W/tree" diff origin/main 871ba45e2 -- src/buster/compiler/c_tape_values.c | patch -s -p1 && patch -s -p1 < ../upper.patch)
grep -c "HIGH_ARM" stalefix/src/buster/compiler/c_tape_expr.c; git -C tree diff origin/main 871ba45e2 -- src/buster/compiler/c_tape_values.c | grep "^+ " 
./mk.sh stalefix "$W/stalefix/src" > /dev/null
for s in $(grep "^seed" results/fuzz-main-mainfix.log | grep -v "mainfix=S" | cut -d: -f1 | cut -d" " -f2); do
    ./variants.sh $s 1 mainfix stalefix | grep -v "^total"
done
