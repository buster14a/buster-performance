#!/bin/bash
# gate2chain.sh NAME LINES: gate2.sh over gate-plan.txt, LINES lines a hold.
cd ~/buster-fast-bench/3453-index-claude-fable || exit 1
name=$1; lines=$2
export EXCLUSIVE_OWNER=claude-fable-3453 EXCLUSIVE_TITLE='library import fallback' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3453
L=~/buster-fast-bench/exclusive.sh
total=$(wc -l < gate-plan.txt)
mkdir -p gate-$name; rm -f gate-$name/done
for first in $(seq 1 $lines $total); do
    last=$((first + lines - 1))
    $L timeout -k 5 110 ./gate2.sh $name $first $last gate-$name/lines-$first.txt > gate-$name/hold-$first.txt 2>&1
    echo "lines $first-$last: $?" >> gate-$name/holds.txt
done
echo done > gate-$name/done
