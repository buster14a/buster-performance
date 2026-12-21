#!/bin/bash
# queue8.sh: buster#5744's layout control: main with 0, 1188 and 4096 pad bytes linked first, against main and head.
D=$HOME/buster-fast-bench/5744-claude
cd "$D" || exit 1
mkdir -p out9
arms=(base-p0 base-pad0 base-pad1188 base-pad4096 head-p0)
for r in $(seq 1 10)
do
    order=()
    for i in 0 1 2 3 4; do order+=("${arms[$(( (i + r) % 5 ))]}"); done
    EXCLUSIVE_OWNER=5744-claude EXCLUSIVE_TITLE="buster#5744 layout control round $r" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/5773 \
        ~/buster-fast-bench/exclusive.sh timeout -k 5 300 ./round9.sh "$r" "${order[@]}"
    status=$?
    echo "$(date -u +%FT%TZ) round $r exit $status" >> out9/queue.log
done
echo done >> out9/queue.log
