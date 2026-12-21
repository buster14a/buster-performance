#!/bin/bash
# queue7.sh: buster#5744's compile-cost placement sweep (main and head at BUSTER_WF_HOT_PAD_BYTES 0/16/32/48/1040),
# one exclusive.sh hold per round, order rotating.
D=$HOME/buster-fast-bench/5744-claude
cd "$D" || exit 1
mkdir -p out7
arms=(base-p0 head-p0 base-p16 head-p16 base-p32 head-p32 base-p48 head-p48 base-p1040 head-p1040)
for r in 1 2 3 4 5 6 7
do
    order=()
    for i in 0 1 2 3 4 5 6 7 8 9; do order+=("${arms[$(( (i + r * 3) % 10 ))]}"); done
    EXCLUSIVE_OWNER=5744-claude EXCLUSIVE_TITLE="buster#5744 compile-cost placement sweep round $r" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5744 \
        ~/buster-fast-bench/exclusive.sh timeout -k 5 300 ./round7.sh "$r" "${order[@]}"
    status=$?
    echo "$(date -u +%FT%TZ) round $r exit $status" >> out7/queue.log
done
echo done >> out7/queue.log
