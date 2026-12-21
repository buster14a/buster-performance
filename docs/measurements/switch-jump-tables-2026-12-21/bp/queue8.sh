#!/bin/bash
# queue8.sh: buster#5744's pre-registered pad-0 compile-cycle rerun (main, a copy of main, head), 15 holds.
D=$HOME/buster-fast-bench/5744-claude
cd "$D" || exit 1
mkdir -p out8
arms=(base-p0 same-p0 head-p0)
for r in $(seq 1 15)
do
    order=()
    for i in 0 1 2; do order+=("${arms[$(( (i + r) % 3 ))]}"); done
    EXCLUSIVE_OWNER=5744-claude EXCLUSIVE_TITLE="buster#5744 pad-0 compile rerun round $r" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/5773 \
        ~/buster-fast-bench/exclusive.sh timeout -k 5 300 ./round8.sh "$r" "${order[@]}"
    status=$?
    echo "$(date -u +%FT%TZ) round $r exit $status" >> out8/queue.log
done
echo done >> out8/queue.log
