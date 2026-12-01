#!/usr/bin/env bash
# extras.sh: the census in one hold, then each build's profile in a hold of its own.
set -u
D=$HOME/buster-fast-bench/1213-claude
export EXCLUSIVE_OWNER=claude-1213 EXCLUSIVE_TITLE="#1213: #3541's eight-lane acceptance" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/1213
~/buster-fast-bench/exclusive.sh timeout -k 5 600 $D/scripts/census.sh $D/results/census base cand main base2 2>> $D/results/extras-exclusive.txt
echo "census $? $(date -u +%FT%TZ)" >> $D/results/extras.done
for b in base cand main; do
    ~/buster-fast-bench/exclusive.sh timeout -k 5 600 $D/scripts/profile.sh $D/results/profile $b 2>> $D/results/extras-exclusive.txt
    echo "profile $b $? $(date -u +%FT%TZ)" >> $D/results/extras.done
done
