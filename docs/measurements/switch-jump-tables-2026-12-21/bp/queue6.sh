#!/bin/bash
# queue6.sh: buster#5744's final A/B (main, a copy of main, the head), programs and compiles, one hold per round.
D=$HOME/buster-fast-bench/5744-claude
cd "$D" || exit 1
mkdir -p out6
arms=(base same final2)
for r in 1 2 3 4 5 6 7 8 9
do
    order=()
    for i in 0 1 2; do order+=("${arms[$(( (i + r) % 3 ))]}"); done
    EXCLUSIVE_OWNER=5744-claude EXCLUSIVE_TITLE="buster#5744 jump tables compile cost round $r" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5744 \
        ~/buster-fast-bench/exclusive.sh timeout -k 5 300 ./round6.sh "$r" "${order[@]}"
    status=$?
    echo "$(date -u +%FT%TZ) round $r exit $status" >> out6/queue.log
done
echo done >> out6/queue.log
