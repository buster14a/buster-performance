#!/bin/bash
# hold5842.sh INPUT HOLD STATE ROUNDS PAUSE_MS MAX_SECONDS: one hold. Times lists/INPUT.hHOLD.list with every
# configuration over its own last output (warm) or with none there (fresh); what else ran, free memory and the
# compaction counters are recorded before and after.
D=$HOME/buster-fast-bench/5842b-claude
cd $D || exit 2
input=$1; hold=$2; state=$3; r=results/time/$input.$state.h$hold
mkdir -p results/time /dev/shm/5842b-claude/$input
snapshot() { echo "== $1 $(date -Is)"; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -8; grep -E '^(MemFree|MemAvailable|AnonHugePages|Shmem|Cached):' /proc/meminfo; grep -E '^(compact_stall|compact_fail|compact_success|compact_daemon_wake|thp_fault_alloc|thp_fault_fallback|pgmajfault) ' /proc/vmstat; }
snapshot before > $r.env
bin/linkbench lists/$input.h$hold.list 2 "$4" "$5" "$6" $state $((5842 + hold)) > $r.tsv 2> $r.err
rc=$?
echo "linkbench exit $rc" >> $r.err
snapshot after >> $r.env
rm -rf /dev/shm/5842b-claude/$input
exit $rc
