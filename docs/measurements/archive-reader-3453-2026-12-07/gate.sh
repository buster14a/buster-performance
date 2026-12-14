#!/bin/bash
# gate.sh NAME FIRST LAST SUFFIX LISTS [NEW]: rounds FIRST..LAST of round.sh, a hold of the lock a round, into
# rounds-NAME/rROUND.log. Writes gate-NAME.status.
cd ~/buster-fast-bench/3453-index-claude-fable/arch || exit 1
export EXCLUSIVE_OWNER=claude-fable-3453 EXCLUSIVE_TITLE='whole-archive reader' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3453
name=$1; mkdir -p rounds-$name; rm -f gate-$name.status gate-$name.progress
for round in $(seq $2 $3); do
    ~/buster-fast-bench/exclusive.sh timeout -k 5 300 ./round.sh $round "$4" $5 ${6:-an} > rounds-$name/r$round.log 2> rounds-$name/r$round.err
    echo "round $round $?" >> gate-$name.progress
done
echo done > gate-$name.status
