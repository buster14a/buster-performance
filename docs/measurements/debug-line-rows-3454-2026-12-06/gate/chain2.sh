#!/bin/bash
cd ~/buster-fast-bench/3454-debug-claude-fable || exit 1
L="env EXCLUSIVE_OWNER=claude-fable-3454 EXCLUSIVE_TITLE=DWARF-line-rows EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3454 $HOME/buster-fast-bench/exclusive.sh"
./mk.sh head2 head2.patch
$L ./gate.sh g2 5 main head2
echo done > chain2.status
