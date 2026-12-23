#!/bin/bash
cd ~/buster-fast-bench/5968-claude; export EXCLUSIVE_OWNER=claude-5980-splice EXCLUSIVE_TITLE='Splices PR 6214' EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/6214; X=~/buster-fast-bench/exclusive.sh; rm -f all.done ab-*.log
h(){ out=$1; shift; $X timeout 118 ./abba2.sh "$@" >> $out 2>&1; }
for g in "0 528 1056" "1584 2112 2640" "3168 3696"; do h ab-lua.log buster-wf-cc - lua 25 $g; done
for g in "0 528 1056 1584" "2112 2640 3168 3696"; do h ab-ctest.log buster-wf-cc - ctest 25 $g; h ab-lua-O2.log buster-wf-opt -O2 lua 10 $g; done
for g in "0 528 1056" "1584 2112 2640" "3168 3696"; do h ab-sqlite-O2.log buster-wf-opt -O2 sqlite 8 $g; done
./hold.sh 0 528 1056 1584 2112 2640 3168 3696
$X timeout 110 ./perf.sh > perf.log 2>&1
touch all.done
