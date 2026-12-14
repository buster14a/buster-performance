#!/bin/bash
# mutw.sh: each planted fault built (Develop) and run through test-executable, which must fail; status in eh/mutw.status.
S=/tmp/claude-0/s/088835983725/scratchpad
cd $S/wt-w || exit 1
F=src/buster/compiler/executable_impl.c
cp $F $S/eh/executable_impl.w.c
: > $S/eh/mutw.status
for n in 0 1 2 3 4 5 6 7 8 9 10 11; do
    cp $S/eh/executable_impl.w.c $F
    python3 $S/eh/mutw.py $n $F || { echo "$n not planted" >> $S/eh/mutw.status; continue; }
    ./build.sh > $S/eh/mutw-build-$n.log 2>&1 || { echo "$n build failed" >> $S/eh/mutw.status; continue; }
    timeout 600 ./build/compiler test-executable > $S/eh/mutw-$n.log 2>&1
    echo "$n exit $? $(grep -c 'unwind scanner: ' $S/eh/mutw-$n.log) $(grep 'unwind scanner: .* checks' $S/eh/mutw-$n.log)" >> $S/eh/mutw.status
done
cp $S/eh/executable_impl.w.c $F
./build.sh > $S/eh/mutw-build-restore.log 2>&1; echo "restored build $?" >> $S/eh/mutw.status
echo done >> $S/eh/mutw.status
