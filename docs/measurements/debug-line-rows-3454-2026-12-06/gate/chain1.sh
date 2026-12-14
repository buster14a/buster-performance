#!/bin/bash
cd ~/buster-fast-bench/3454-debug-claude-fable || exit 1
L="env EXCLUSIVE_OWNER=claude-fable-3454 EXCLUSIVE_TITLE=DWARF-line-rows EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3454 $HOME/buster-fast-bench/exclusive.sh"
git -C ../3449-claude-fable/base fetch -q origin main > fetch.log 2>&1
./mk.sh main bench.patch
./mk.sh head head.patch
$L ./gate.sh g1 5 main head
echo done > chain1.status
