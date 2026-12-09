#!/bin/bash
# One hold: times one list with linkbench (LISTS_DIR RESULTS_DIR LIST WARMUPS ROUNDS PAUSE_MS MAX_SECONDS), recording
# what else ran, the free memory and the compaction counters before and after. Every configuration of a list writes
# the same output path.
D=$HOME/buster-fast-bench/4273-antigravity
cd $D
lists=$1; results=$2; list=$3
input=${list%.*}
mkdir -p $results /dev/shm/4273-antigravity/$input
snapshot() { date -Is; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -8; grep -E 'MemFree|MemAvailable|AnonHugePages|Shmem:' /proc/meminfo; grep -E 'compact_stall|compact_fail|compact_success|thp_fault_alloc|thp_fault_fallback ' /proc/vmstat; }
snapshot > $results/$list.env
../linkers-claude/bin/linkbench $lists/$list.list "$4" "$5" "$6" "$7" > $results/$list.tsv 2> $results/$list.err
echo "linkbench exit $?" >> $results/$list.err
snapshot >> $results/$list.env
ls -la /dev/shm/4273-antigravity/$input >> $results/$list.env
rm -rf /dev/shm/4273-antigravity/$input
