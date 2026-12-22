#!/bin/bash
cd "$HOME/buster-fast-bench/6041-claude"; mkdir -p out
E1="EXCLUSIVE_OWNER=6041-claude EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/6041"
env $E1 EXCLUSIVE_TITLE="buster#6041 instruction counts" ~/buster-fast-bench/exclusive.sh timeout 100 taskset -c 2 bash scripts/insn.sh base-cc-p0 head-cc-p0 > insn.log 2>&1
bash scripts/sweep.sh 0 528 1056 1584 2112 2640 3168 3696 > sweep.log 2>&1
