#!/bin/bash
cd ~/buster-fast-bench/3449-claude-fable || exit 1
L="env EXCLUSIVE_OWNER=claude-fable-3449 EXCLUSIVE_TITLE=IR-verifier-3449 EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3449 $HOME/buster-fast-bench/exclusive.sh"
./mk.sh tv10 v10.patch ticks
$L ./synth.sh s8 3 base v8 v10
./mk.sh v10 v10.patch
$L ./gate.sh g8 5 base v8 v10
echo done > chain8.status
