#!/bin/bash
# One hold: whole-process counters for one list of compiles (runset2's), on one hardware thread.
# usage: stat.sh LIST RUNS [bails]
set -uo pipefail
D=~/buster-fast-bench/3743-opencode-gbs
list=$D/lists/$1.list; runs=$2
cpu=${CPU:-3}
B=${COMPILER:-$D/buster/build/compiler}
run=($D/runset2 $list $B 1)
echo "== $1 ($(wc -l < $list) units) $(date -u +%FT%TZ) compiler $B"
echo "load $(cat /proc/loadavg)"; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -4
taskset -c $cpu "${run[@]}" || echo "FAILED"
taskset -c $cpu perf stat -r 3 -e cycles:u "${run[@]}" 2>/dev/null   # an uncounted first row
for i in $(seq $runs); do taskset -c $cpu "${run[@]}"; done 2>&1 | sort -n | awk '{a[NR] = $0} END {print "  wall", a[int((NR + 1) / 2)], "(median of", NR ", least", a[1] ", most", a[NR] ")"}'
taskset -c $cpu perf stat -r $runs "${run[@]}" 2>&1 | grep -E 'task-clock|page-faults|elapsed' | sed 's/^ */  /'
g() { taskset -c $cpu perf stat -x, -r $runs -e "$1" "${run[@]}" 2>&1 | grep -v elapsed_ns | awk -F, '{printf "  %-52s %14.0f  +-%s\n", $3, $1, $4}'; }
g cycles:u,cycles:k,instructions:u,branches:u,branch-misses:u
g cycles:u,ex_ret_ops:u,de_src_op_disp.all:u,de_no_dispatch_per_slot.no_ops_from_frontend:u,de_no_dispatch_per_slot.backend_stalls:u
g cycles:u,ex_ret_brn_ind_misp:u,L1-dcache-load-misses:u,l2_cache_req_stat.ic_dc_miss_in_l2:u,ic_tag_hit_miss.instruction_cache_miss:u
g cycles:u,op_cache_hit_miss.op_cache_miss:u,de_op_queue_empty:u,dTLB-load-misses:u,iTLB-load-misses:u
g instructions:k,branch-misses:k,cycles:k
if [ "${3:-}" = bails ]; then
    rm -f /dev/shm/opencode-gbs/bails.$1; BUSTER_TEST_TAPE_BAILS=/dev/shm/opencode-gbs/bails.$1 taskset -c $cpu "${run[@]}" > /dev/null 2>&1
    echo "  units the tape path left: $(wc -l < /dev/shm/opencode-gbs/bails.$1 2>/dev/null || echo 0)"
    cut -f1 /dev/shm/opencode-gbs/bails.$1 2>/dev/null | sort | uniq -c | sort -rn | head -8 | sed 's/^/    /'
fi
echo "load $(cat /proc/loadavg)"
