#!/bin/bash
cd ~/buster-fast-bench/3452-claude-epic/tree-a || exit 1
export EXCLUSIVE_OWNER=claude-epic-3452 EXCLUSIVE_TITLE="Phase C/D scalar-route work #2924" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3452
git status --short > ../cross.log; git rev-parse HEAD >> ../cross.log; as --version | head -1 >> ../cross.log
~/buster-fast-bench/exclusive.sh timeout -k 5 300 ./build/compiler test-assembler --cross-check >> ../cross.log 2>&1
echo "exit $?" >> ../cross.log
