#!/bin/bash
# The gate's holds, one after another, each its own hold of the lock.
set -u
D=$HOME/buster-fast-bench/5730-opencode
cd $D || exit 1
mkdir -p variants/head/buster/compiler
git -C tree show 735b20c342572495be4567f49df8ecd84fe0b791:src/buster/compiler/inflate.c > variants/head/buster/compiler/inflate.c
scripts/hold.sh test-head bin/compiler-head test-inflate
scripts/hold.sh linkargs scripts/linkargs.sh
for input in self sqlite; do
    scripts/hold.sh link-$input-1 scripts/link.sh $input 1 21
    scripts/hold.sh link-$input-all scripts/link.sh $input all 21
done
scripts/hold.sh wall scripts/wall.sh 15
ROUNDS=15 scripts/hold.sh abfinal scripts/ab.sh final 5 base head
echo "gate done" > results/gate.log
