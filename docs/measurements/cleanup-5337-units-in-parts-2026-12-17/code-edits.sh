#!/bin/sh
# Runs on benchpress, detached. As parts.sh's edit rounds, but each edit adds a function to the file, so that the
# unit's code changes: parts.sh's comment-only edits changed no part's bitcode in Develop.
set -u
export EXCLUSIVE_OWNER=claude-5337
export EXCLUSIVE_TITLE='Cleanup #5337: do units in parts still pay? build timings, code edits'
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5337
X=$HOME/buster-fast-bench/exclusive.sh
W=$HOME/buster-fast-bench/cleanup-5341
mkdir -p $W/parts3-out
build() {
    mode=$1; label=$2
    case $mode in
        whole) env="" ; config=Release ;;
        parts) env="BUSTER_RELEASE_PARTS=1" ; config=Release ;;
        develop) env="" ; config=Develop ;;
    esac
    (cd $W/tree-$mode && env $env timeout -k 5 1200 $X ./build.sh --config $config > $W/parts3-out/$mode.$label.log 2>&1; status=$?; echo "$mode $label exit $status $(grep -o 'the build took [0-9.]* s' $W/parts3-out/$mode.$label.log | tail -1) $(grep -o '[0-9]* units compiled' $W/parts3-out/$mode.$label.log | tail -1)" >> $W/parts3-out/status.txt)
}
for mode in whole parts develop; do
    rm -rf $W/tree-$mode && cp -r $W/base $W/tree-$mode && rm -rf $W/tree-$mode/build
    build $mode clean.0
done
for round in 1 2 3; do
    for mode in whole parts develop; do
        printf '\nstatic __attribute__((used, noinline)) int buster_edit_probe_foreign_%s(int x)\n{\n    return x * %s + 1;\n}\n' $round $round >> $W/tree-$mode/src/buster/compiler/foreign.c
        build $mode foreign.$round
        printf '\nstatic __attribute__((used, noinline)) int buster_edit_probe_encoder_%s(int x)\n{\n    return x * %s + 2;\n}\n' $round $round >> $W/tree-$mode/src/buster/compiler/x86_64_encoder.c
        build $mode encoder.$round
    done
done
rm -rf $W/tree-whole $W/tree-parts $W/tree-develop
echo DONE >> $W/parts3-out/status.txt
