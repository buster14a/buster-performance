#!/bin/bash
cd ~/buster-fast-bench/5968-claude; while [ ! -e all.done ]; do sleep 5; done
export EXCLUSIVE_OWNER=claude-5980-splice EXCLUSIVE_TITLE='Splices PR 6214' EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/6214
for g in "1056 1584" "3168 3696"; do ~/buster-fast-bench/exclusive.sh timeout 118 ./abba2.sh buster-wf-opt -O2 lua 10 $g >> ab-lua-O2.log 2>&1; done; touch rest.done
