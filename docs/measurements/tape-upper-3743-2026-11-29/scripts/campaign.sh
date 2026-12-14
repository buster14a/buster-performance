#!/bin/bash
# campaign.sh TAG FIRST LAST STEP HARNESS...: variants.sh over FIRST..LAST in chunks of STEP seeds, each chunk a run
# of its own under the lock; results/TAG.log.
W=$(cd "$(dirname "$0")" && pwd)
tag=$1; first=$2; last=$3; step=$4; shift 4
mkdir -p "$W/results"
for ((s = first; s <= last; s += step)); do
    n=$step; [ $((s + n - 1)) -gt $last ] && n=$((last - s + 1))
    "$W/lock.sh" "$W/variants.sh" $s $n "$@" >> "$W/results/$tag.log" 2>&1
done
echo "campaign done" >> "$W/results/$tag.log"
