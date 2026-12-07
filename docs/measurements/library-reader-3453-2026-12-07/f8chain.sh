#!/bin/bash
# f8chain.sh: build f8 (f7 with the analyzer's fix) and two rounds of f2round.sh for f8 and for f7, a hold each.
cd ~/buster-fast-bench/3453-index-claude-fable || exit 1
export EXCLUSIVE_OWNER=claude-fable-3453 EXCLUSIVE_TITLE='library import fallback' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3453
L=~/buster-fast-bench/exclusive.sh
[ -f compiler-f8 ] || ./mkl.sh f8 21d11ac55a639571877a5bf275bd033287c77dd4 f7.patch f8fix.patch
[ -f compiler-f8 ] || { echo build > chain-f8.rounds; exit 1; }
mkdir -p lr-f8
for round in 1 2; do
    for name in f8 f7; do
        $L timeout -k 5 120 ./f2round.sh $name lr-f8/$name-round-$round.txt > lr-f8/$name-hold-$round.txt 2>&1
        echo "$name round $round: $?" >> lr-f8/rounds.txt
    done
done
echo rounds > chain-f8.rounds
