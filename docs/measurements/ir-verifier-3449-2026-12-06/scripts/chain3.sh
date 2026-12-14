#!/bin/bash
cd ~/buster-fast-bench/3449-claude-fable || exit 1
L="env EXCLUSIVE_OWNER=claude-fable-3449 EXCLUSIVE_TITLE=IR-verifier-3449 EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3449 $HOME/buster-fast-bench/exclusive.sh"
until [ -f chain2.status ]; do sleep 20; done
./mk.sh tv5 v5.patch ticks
$L ./synth.sh s3 3 base vA v5
./mk.sh v5 v5.patch
$L ./gate.sh g3 5 base vA v5
echo done > chain3.status
