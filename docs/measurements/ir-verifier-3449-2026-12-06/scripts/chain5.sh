#!/bin/bash
cd ~/buster-fast-bench/3449-claude-fable || exit 1
L="env EXCLUSIVE_OWNER=claude-fable-3449 EXCLUSIVE_TITLE=IR-verifier-3449 EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3449 $HOME/buster-fast-bench/exclusive.sh"
until [ -f chain4.status ]; do sleep 20; done
./mk.sh tv7 v7.patch ticks
$L ./synth.sh s5 3 base v6 v7
./mk.sh v7 v7.patch
$L ./gate.sh g5 5 base v6 v7
echo done > chain5.status
