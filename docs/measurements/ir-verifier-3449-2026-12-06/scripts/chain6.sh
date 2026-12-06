#!/bin/bash
cd ~/buster-fast-bench/3449-claude-fable || exit 1
L="env EXCLUSIVE_OWNER=claude-fable-3449 EXCLUSIVE_TITLE=IR-verifier-3449 EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3449 $HOME/buster-fast-bench/exclusive.sh"
./mk.sh tv8 v8.patch ticks
$L ./synth.sh s6 3 base v5 v8
./mk.sh v8 v8.patch
$L ./gate.sh g6 5 base v5 v8
echo done > chain6.status
