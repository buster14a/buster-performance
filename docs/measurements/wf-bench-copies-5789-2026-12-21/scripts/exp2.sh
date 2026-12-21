#!/usr/bin/env bash
# (a) what L1-icache-load-misses counts on Zen 5 (r81, beside the documented IC fill events);
# (b) six fresh btrfs copies folded into one 2 MiB folio each (MADV_COLLAPSE) against six fresh 4 KiB-page copies,
#     two rounds, one lock grant per file and round;
# (c) r81 and cycles sampled by address in a copy with a high r81 count and one with a low count.
set -uo pipefail
W=$HOME/buster-fast-bench/wfcopies-claude
S=/dev/shm/wfcopies-claude
export EXCLUSIVE_OWNER=claude-wfcopies EXCLUSIVE_TITLE="wf_bench --pair copies: file placement bias" EXCLUSIVE_LINK="https://claude.ai/code/session_01TiDLnwSKALqEAGmuvjMc9i"
L=$HOME/buster-fast-bench/exclusive.sh
c=$W/inputs/sqlite
ARGS="-w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I$c $c/sqlite3.c -o $S/out.o"
A="cycles:u,instructions:u,ic_tag_hit_miss.instruction_cache_miss:u,l2_cache_req_stat.ic_access_in_l2:u,l2_cache_req_stat.ic_fill_miss:u"
B="L1-icache-load-misses:u,bp_l1_tlb_miss_l2_tlb_hit:u,bp_l1_tlb_miss_l2_tlb_miss.all:u,bp_l1_tlb_fetch_hit.if2m:u,op_cache_hit_miss.op_cache_miss:u"
I="L1-icache-load-misses:u,r81:u,r80:u,ic_cache_fill_l2:u,ic_cache_fill_sys:u"
clean() { grep -v '^exclusive.sh: \|^  '; }
measure() {
    local tag=$1 f=$2
    shift 2
    $L timeout 300 bash -c "
        sudo $W/pageprobe $f | sed 's|^|probe $tag |'
        for ev in $*; do
            taskset -c 2 perf stat -x, -r 15 -e \$ev $f $ARGS 2>&1 >/dev/null | sed 's|^|perf $tag |'
        done" 2>&1 | clean
}
rm -rf $W/c2 && mkdir -p $W/c2
for i in 1 2 3 4 5 6; do
    cp --reflink=never $W/bin/buster-wf-cc-p0 $W/c2/huge$i
    cp --reflink=never $W/bin/buster-wf-cc-p0 $W/c2/small$i
done
cp --reflink=never $W/bin/buster-wf-cc-p0 $W/c2/id1
cp --reflink=never $W/bin/buster-wf-cc-p0 $W/c2/id2
sync
$W/collapse $W/c2/huge{1,2,3,4,5,6}
measure id1 $W/c2/id1 $I
measure id2 $W/c2/id2 $I
for r in 1 2; do
    for i in 1 2 3 4 5 6; do
        measure huge$i-r$r $W/c2/huge$i $A $B
        measure small$i-r$r $W/c2/small$i $A $B
    done
done
grep -h 'cycles:u' /dev/null
echo EXP2-MEASURED
