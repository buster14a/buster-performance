#!/bin/bash
cd ~/buster-fast-bench/3449-inline-claude-fable || exit 1
L="env EXCLUSIVE_OWNER=claude-fable-3449 EXCLUSIVE_TITLE=inliner-splice-3449 EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3449 $HOME/buster-fast-bench/exclusive.sh"
./mk.sh tbase - ticks
./mk.sh ti1 i1.patch ticks
$L ./gate.sh g1 5 base i1
echo done > chain1.status
