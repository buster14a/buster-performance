#!/bin/bash
# queue5842.sh NAME: runs queue/NAME's lines, each "check INPUT..." or "time INPUT HOLD STATE ROUNDS PAUSE_MS", one hold each.
D=$HOME/buster-fast-bench/5842b-claude
cd $D; . scripts/env5842.sh; mkdir -p results/check
echo $$ > logs/queue-$1.pid
while read -r kind a b c d e; do
    if [ "$kind" = check ]; then set -- "$1" scripts/check5842.sh $a $b $c $d $e; l=logs/check-$a.log
    else set -- "$1" scripts/hold5842.sh $a $b $c $d $e 95; l=logs/time-$a-$c-h$b.log; fi
    begin=$(date +%s)
    ~/buster-fast-bench/exclusive.sh timeout -k 5 115 "${@:2}" > $l 2>&1 < /dev/null
    echo "$kind $a $b $c $d $e: exit $? $(( $(date +%s) - begin )) s with the wait"
    sleep 2
done < queue/$1
echo finished
