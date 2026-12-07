#!/bin/bash
# fchain.sh NAME:ROUNDS...: for each, build NAME from NAME.patch if it isn't built, then ROUNDS rounds of f2round.sh
# (a hold each). One after another, so that one run of this session waits for the lock at a time.
cd ~/buster-fast-bench/3453-index-claude-fable || exit 1
export EXCLUSIVE_OWNER=claude-fable-3453 EXCLUSIVE_TITLE='library import fallback' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3453
L=~/buster-fast-bench/exclusive.sh
for item in "$@"; do
    name=${item%%:*}; rounds=${item##*:}
    rm -f chain-$name.rounds
    [ -f compiler-$name ] || ./mkl.sh $name 21d11ac55a639571877a5bf275bd033287c77dd4 $name.patch
    [ -f compiler-$name ] || { echo build > chain-$name.rounds; continue; }
    mkdir -p lr-$name
    for round in $(seq 1 $rounds); do
        $L timeout -k 5 120 ./f2round.sh $name lr-$name/round-$round.txt > lr-$name/hold-$round.txt 2>&1
        echo "round $round: $?" >> lr-$name/rounds.txt
    done
    echo rounds > chain-$name.rounds
done
