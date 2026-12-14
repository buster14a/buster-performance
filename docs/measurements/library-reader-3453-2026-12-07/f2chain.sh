#!/bin/bash
# f2chain.sh NAME PATCH ROUNDS: build NAME if it isn't built, ROUNDS rounds of f2round.sh (a hold each), then
# test-import --cross-check (a hold).
cd ~/buster-fast-bench/3453-index-claude-fable || exit 1
name=$1; patch=$2; rounds=$3
export EXCLUSIVE_OWNER=claude-fable-3453 EXCLUSIVE_TITLE='library import fallback' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3453
L=~/buster-fast-bench/exclusive.sh
rm -f chain-$name.done chain-$name.rounds
[ -f compiler-$name ] || ./mkl.sh $name 21d11ac55a639571877a5bf275bd033287c77dd4 $patch
[ -f compiler-$name ] || { echo build > chain-$name.done; exit 1; }
mkdir -p lr-$name
for round in $(seq 1 $rounds); do
    $L timeout -k 5 120 ./f2round.sh $name lr-$name/round-$round.txt > lr-$name/hold-$round.txt 2>&1
    echo "round $round: $?" >> lr-$name/rounds.txt
done
echo rounds > chain-$name.rounds
(cd tree-$name && $L timeout -k 5 300 ./build/compiler test-import --cross-check) > lr-$name/test-import-cross-check.log 2>&1
echo "test-import --cross-check: $? $(tail -1 lr-$name/test-import-cross-check.log)" >> lr-$name/tests.txt
echo done > chain-$name.done
