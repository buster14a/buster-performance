#!/bin/bash
# queue.sh: buster#5744's rounds, one exclusive.sh hold each, order alternating.
D=$HOME/buster-fast-bench/5744-claude
cd "$D" || exit 1
mkdir -p out
for r in 1 2 3 4 5 6 7
do
    if [ $((r % 2)) = 1 ]; then order="base head"; else order="head base"; fi
    EXCLUSIVE_OWNER=5744-claude EXCLUSIVE_TITLE="buster#5744 jump tables A/B round $r" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5744 \
        ~/buster-fast-bench/exclusive.sh timeout -k 5 300 ./round.sh "$r" $order
    status=$?
    echo "$(date -u +%FT%TZ) round $r exit $status" >> out/queue.log
done
echo done >> out/queue.log
