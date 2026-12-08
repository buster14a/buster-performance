#!/bin/bash
# mut2.sh: each planted fault built (Develop) and run through the linker suites, one of which must fail.
# WT (worktree), MUTPY, MUTATIONS, STATUS; the good source is kept per worktree.
S=/tmp/claude-0/s/088835983725/scratchpad
cd $S/$WT || exit 1
F=src/buster/compiler/executable_impl.c
G=$S/rf/good-$WT.c
cp $F $G
mkdir -p $S/rf/$LOGS
: > $S/rf/$STATUS
for n in $MUTATIONS; do
    cp $G $F
    python3 $S/rf/$MUTPY $n $F || { echo "$n not planted" >> $S/rf/$STATUS; continue; }
    ./build.sh > $S/rf/$LOGS/build-$n.log 2>&1 || { echo "$n build failed" >> $S/rf/$STATUS; continue; }
    line="$n"
    for t in "test-executable" "test-static --cross-check" "test-dynamic --cross-check" "test-link"; do
        name=$(echo $t | tr ' ' '_')
        timeout 600 ./build/compiler $t > $S/rf/$LOGS/$n-$name.log 2>&1
        line="$line | $t $?"
    done
    echo "$line" >> $S/rf/$STATUS
done
cp $G $F
./build.sh > $S/rf/$LOGS/build-restore-$WT.log 2>&1; echo "restored build $?" >> $S/rf/$STATUS
echo done >> $S/rf/$STATUS
