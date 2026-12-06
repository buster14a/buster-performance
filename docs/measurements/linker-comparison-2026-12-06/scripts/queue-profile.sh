#!/bin/bash
# One hold: scripts/profile-one.sh.
D=$HOME/buster-fast-bench/linkers-claude
export EXCLUSIVE_OWNER=linkers-claude
export EXCLUSIVE_TITLE="Linker comparison: buster vs mold, wild, lld, GNU ld, gold, bald, radlink"
export EXCLUSIVE_LINK=https://claude.ai/code/session_01EgbxneMqqh8SLxi9beRj51
echo $$ > $D/results/queue-profile.pid
cd $D
~/buster-fast-bench/exclusive.sh timeout -k 5 300 ./scripts/profile-one.sh
echo "profile exit $?" >> results/queue-profile.log
echo finished >> results/queue-profile.log
