#!/bin/sh
# Runs on benchpress, detached, after the A/B. Times main's build three ways, each build under its own hold of the
# lock: Release with whole units (the default), Release with units in parts (BUSTER_RELEASE_PARTS=1) and Develop;
# each clean, and after an edit of one file of the largest unit (foreign.c) and of one of the x86 unit
# (x86_64_encoder.c). Three rounds.
set -u
export EXCLUSIVE_OWNER=claude-5337
export EXCLUSIVE_TITLE='Cleanup #5337: do units in parts still pay? build timings'
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5337
X=$HOME/buster-fast-bench/exclusive.sh
W=$HOME/buster-fast-bench/cleanup-5341
while ! grep -q DONE $W/out2/status.txt 2>/dev/null; do sleep 20; done
mkdir -p $W/parts-out
for mode in whole parts develop; do
    rm -rf $W/tree-$mode && cp -r $W/base $W/tree-$mode && rm -rf $W/tree-$mode/build
done
build() {
    mode=$1; label=$2
    case $mode in
        whole) env="" ; config=Release ;;
        parts) env="BUSTER_RELEASE_PARTS=1" ; config=Release ;;
        develop) env="" ; config=Develop ;;
    esac
    (cd $W/tree-$mode && start=$(date +%s%N) && env $env timeout -k 5 1200 $X ./build.sh --config $config > $W/parts-out/$mode.$label.log 2>&1; status=$?; end=$(date +%s%N); echo "$mode $label exit $status wall_ms $(( (end - start) / 1000000 )) $(grep -o 'the build took [0-9.]* s' $W/parts-out/$mode.$label.log | tail -1)" >> $W/parts-out/status.txt)
}
for round in 1 2 3; do
    for mode in whole parts develop; do
        rm -rf $W/tree-$mode/build
        build $mode clean.$round
        echo "// edit $round" >> $W/tree-$mode/src/buster/compiler/foreign.c
        build $mode foreign.$round
        echo "// edit $round" >> $W/tree-$mode/src/buster/compiler/x86_64_encoder.c
        build $mode encoder.$round
    done
done
rm -rf $W/tree-whole $W/tree-parts $W/tree-develop
echo DONE >> $W/parts-out/status.txt
