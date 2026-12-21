#!/bin/bash
# queue2.sh: buster#5744's rule variants, programs only, one exclusive.sh hold per round, order rotating.
D=$HOME/buster-fast-bench/5744-claude
cd "$D" || exit 1
mkdir -p out4
arms=(base same head m48 xm)
for r in 1 2 3 4 5 6 7 8 9 10
do
    order=()
    for i in 0 1 2 3 4; do order+=("${arms[$(( (i + r) % 5 ))]}"); done
    EXCLUSIVE_OWNER=5744-claude EXCLUSIVE_TITLE="buster#5744 jump-table control batch round $r" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5744 \
        ~/buster-fast-bench/exclusive.sh timeout -k 5 300 ./round4.sh "$r" "${order[@]}"
    status=$?
    echo "$(date -u +%FT%TZ) round $r exit $status" >> out4/queue.log
done
echo done >> out4/queue.log
