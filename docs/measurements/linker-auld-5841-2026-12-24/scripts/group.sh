#!/bin/bash
# group.sh STATE HOLD ROUNDS INPUT...: several inputs in one hold of the lock; it starts no new input after 80 s.
D=$HOME/buster-fast-bench/auld-claude; cd $D || exit 2; state=$1; hold=$2; rounds=$3; shift 3; t0=$(date +%s)
for input in "$@"; do
    [ $(($(date +%s) - t0)) -gt 80 ] && { echo "left out: $input"; continue; }
    W=/dev/shm/auld-claude/$input; mkdir -p $W res; o=res/$input.$state.h$hold
    { date -u +%FT%TZ; cat /proc/loadavg; ps -eo psr,pcpu,etimes,comm --sort=-pcpu | head -5; grep -E '^(MemFree|MemAvailable)' /proc/meminfo; } > $o.env
    bin/linkbench lists/$input.h$hold.list 2 $rounds 5 $((105 - ($(date +%s) - t0))) $state $((6000 + hold)) > $o.tsv 2> $o.err; echo "linkbench exit $?" >> $o.err; rm -rf /dev/shm/auld-claude
    echo "$input $state $hold: $(tail -1 $o.err), $(($(date +%s) - t0)) s"
done
