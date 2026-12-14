#!/bin/bash
cd ~/buster-fast-bench/3449-claude-fable || exit 1
L="env EXCLUSIVE_OWNER=claude-fable-3449 EXCLUSIVE_TITLE=IR-verifier-3449 EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3449 $HOME/buster-fast-bench/exclusive.sh"
./mk.sh tvA vA.patch ticks
./mk.sh tv4 v4.patch ticks
$L ./synth.sh s2 3 base vA v4
./mk.sh vA vA.patch
./mk.sh v4 v4.patch
$L ./gate.sh g2 5 base vA v4
echo done > chain2.status
