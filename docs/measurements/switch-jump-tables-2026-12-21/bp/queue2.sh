#!/bin/bash
# queue2.sh: buster#5744's rule variants, programs only, one exclusive.sh hold per round, order rotating.
D=$HOME/buster-fast-bench/5744-claude
cd "$D" || exit 1
mkdir -p out2
arms=(base head x32 lbl m16 m64)
for r in 1 2 3 4 5
do
    order=()
    for i in 0 1 2 3 4 5; do order+=("${arms[$(( (i + r) % 6 ))]}"); done
    EXCLUSIVE_OWNER=5744-claude EXCLUSIVE_TITLE="buster#5744 jump-table rule variants round $r" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5744 \
        ~/buster-fast-bench/exclusive.sh timeout -k 5 300 ./round2.sh "$r" "${order[@]}"
    status=$?
    echo "$(date -u +%FT%TZ) round $r exit $status" >> out2/queue.log
done
echo done >> out2/queue.log
