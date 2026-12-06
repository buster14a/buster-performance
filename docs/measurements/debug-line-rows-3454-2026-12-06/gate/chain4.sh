#!/bin/bash
cd ~/buster-fast-bench/3454-debug-claude-fable || exit 1
L="env EXCLUSIVE_OWNER=claude-fable-3454 EXCLUSIVE_TITLE=DWARF-line-rows EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3454 $HOME/buster-fast-bench/exclusive.sh"
$L ./gate.sh g4 5 main head4
echo done > chain4.status
