#!/bin/bash
cd ~/buster-fast-bench/3454-debug-claude-fable || exit 1
L="env EXCLUSIVE_OWNER=claude-fable-3454 EXCLUSIVE_TITLE=DWARF-line-rows EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3454 $HOME/buster-fast-bench/exclusive.sh"
./mk.sh head3 head3.patch
$L ./gate.sh g3 5 main head3
echo done > chain3.status
