#!/bin/bash
cd ~/buster-fast-bench/3449-claude-fable || exit 1
L="env EXCLUSIVE_OWNER=claude-fable-3449 EXCLUSIVE_TITLE=IR-verifier-3449 EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3449 $HOME/buster-fast-bench/exclusive.sh"
./mk.sh tv9 v9.patch ticks
$L ./synth.sh s7 3 base v8 v9
./mk.sh v9 v9.patch
$L ./gate.sh g7 5 base v8 v9
echo done > chain7.status
