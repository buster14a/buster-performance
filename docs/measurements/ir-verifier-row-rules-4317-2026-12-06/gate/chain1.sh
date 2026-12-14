#!/bin/bash
cd ~/buster-fast-bench/4317-claude-fable || exit 1
L="env EXCLUSIVE_OWNER=claude-fable-4317 EXCLUSIVE_TITLE=IR-verifier-row-rules EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4317 $HOME/buster-fast-bench/exclusive.sh"
./mk.sh tbase - ticks
./mk.sh tr1 r1.patch ticks
./mk.sh base -
./mk.sh r1 r1.patch
$L ./gate.sh g1 5 base r1
echo done > chain1.status
