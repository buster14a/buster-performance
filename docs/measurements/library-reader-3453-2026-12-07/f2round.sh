#!/bin/bash
# f2round.sh NAME OUT: one round of #3453's library loops, meant for one hold of the lock (about 40 s): whole reads at
# six sizes by compiler-NAME's one reader and by main's two paths (compiler-l0: main at 21d11ac55 with the --reads
# loop), then compiler-NAME's counters at libc.so.6. Reads are scaled to the library's size and every process is cut
# off at 20 s.
cd ~/buster-fast-bench/3453-index-claude-fable || exit 1
name=$1; out=$2
B="timeout 20 taskset -c 2"
small="--library /usr/lib/libicudata.so.78.3 --library /usr/lib/libunwind-setjmp.so.0.0.0 --library /usr/lib/traceevent/plugins/plugin_jbd2.so"
sizes() { # COMPILER FLAGS...
    c=$1; shift
    $B ./$c benchmark-import --reads 200000 "$@" $small; echo "exit $?"
    $B ./$c benchmark-import --reads 50000 "$@" --library /usr/lib/libgcc_s.so.1; echo "exit $?"
    $B ./$c benchmark-import --reads 5000 "$@" --library /usr/lib/libc.so.6; echo "exit $?"
    $B ./$c benchmark-import --reads 1000 "$@" --library /usr/lib/libstdc++.so.6; echo "exit $?"
}
{
    echo "== head"; sizes compiler-$name
    echo "== main exact"; sizes compiler-l0 --exact
    echo "== main vector"; sizes compiler-l0
    echo "== head again"; sizes compiler-$name
    A=cycles,instructions,ls_dmnd_fills_from_sys.local_l2,ls_bad_status2.stli_other,ls_stlf,branch-misses
    C=de_dispatch_stall_cycle_dynamic_tokens_part1.load_queue_rsrc_stall,de_dispatch_stall_cycle_dynamic_tokens_part1.store_queue_rsrc_stall,de_dispatch_stall_cycle_dynamic_tokens_part2.retq,de_dispatch_stall_cycle_dynamic_tokens_part1.fp_sch_rsrc_stall,de_no_dispatch_per_slot.backend_stalls,de_no_dispatch_per_slot.no_ops_from_frontend
    for events in $A $C; do
        echo "== perf stat compiler-$name libc 5000 reads (105,000 in all; the benchmark's own two counters share the six)"
        timeout 20 perf stat -x, -e $events taskset -c 2 ./compiler-$name benchmark-import --reads 5000 --library /usr/lib/libc.so.6 2>&1 | cut -d, -f1,3 | tail -6
    done
} >> $out 2>&1
