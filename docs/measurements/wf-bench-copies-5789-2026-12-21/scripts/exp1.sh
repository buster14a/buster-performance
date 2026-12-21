#!/usr/bin/env bash
# Fresh copies of one buster-wf-cc: physical placement of their text (pageprobe, root) and front-end counters
# on sqlite3.c, one lock grant per file and round. Round 3 re-reads the btrfs copies after dropping their pages.
set -uo pipefail
W=$HOME/buster-fast-bench/wfcopies-claude
S=/dev/shm/wfcopies-claude
export EXCLUSIVE_OWNER=claude-wfcopies EXCLUSIVE_TITLE="wf_bench --pair copies: file placement bias" EXCLUSIVE_LINK="https://claude.ai/code/session_01TiDLnwSKALqEAGmuvjMc9i"
L=$HOME/buster-fast-bench/exclusive.sh
c=$W/inputs/sqlite
mkdir -p $S
A="cycles:u,instructions:u,ic_tag_hit_miss.instruction_cache_miss:u,l2_cache_req_stat.ic_access_in_l2:u,l2_cache_req_stat.ic_fill_miss:u"
B="L1-icache-load-misses:u,bp_l1_tlb_miss_l2_tlb_hit:u,bp_l1_tlb_miss_l2_tlb_miss.all:u,bp_l1_tlb_miss_l2_tlb_miss.coalesced_4k:u,op_cache_hit_miss.op_cache_miss:u"
measure() {
    local tag=$1 f=$2
    $L timeout 300 bash -c "
        sudo $W/pageprobe $f | sed 's|^|probe $tag |'
        for g in A B; do
            ev=\$( [ \$g = A ] && echo '$A' || echo '$B' )
            taskset -c 2 perf stat -x, -r 15 -e \$ev $f -w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I$c $c/sqlite3.c -o $S/out.o 2>&1 >/dev/null | sed 's|^|perf $tag |'
        done" 2>&1 | grep -v '^exclusive.sh: \|^  '
}
files=()
for i in 1 2 3 4 5 6; do files+=(h$i:$W/copies/h$i); done
for i in 1 2 3 4 5 6; do files+=(s$i:$S/s$i); done
for r in 1 2; do
    measure orig-base-p0-r$r $HOME/buster-fast-bench/5669-claude/bin/base/buster-wf-cc-p0
    measure orig-head-p48-r$r $HOME/buster-fast-bench/5669-claude/bin/head/buster-wf-cc-p48
    for e in "${files[@]}"; do measure ${e%%:*}-r$r ${e#*:}; done
done
for i in 1 2 3 4 5 6; do
    python3 -c "import os,sys; fd=os.open(sys.argv[1], os.O_RDONLY); os.posix_fadvise(fd, 0, 0, os.POSIX_FADV_DONTNEED)" $W/copies/h$i
    cat $W/copies/h$i > /dev/null
done
for i in 1 2 3 4 5 6; do measure h$i-evicted $W/copies/h$i; done
echo EXP1-DONE
