#!/bin/bash
# measure-counters.sh: on the 9700X, under the lock in one hold, the baked main/ and branch/ compilers: where the cycles
# go. Four groups of counters (no multiplexing within a group), each six rounds of perf stat -r 10, the order
# alternating by round, on CPU 2.
W=$(cd "$(dirname "$0")" && pwd)
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
H=(--predefines $C/provenance/gnu17-pinned-predefines.txt -isystem $C/headers/usr/lib/clang/23/include -isystem $C/headers/usr/local/include -isystem $C/headers/usr/include -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$C/sqlite $C/sqlite/sqlite3.c)
cd "$W"
G1=cycles:u,instructions:u,ic_tag_hit_miss.instruction_cache_miss:u,op_cache_hit_miss.op_cache_miss:u,de_src_op_disp.op_cache:u,de_src_op_disp.x:u
G2=cycles:u,ex_ret_brn_misp:u,bp_redirects.resync:u,bp_l1_tlb_miss_l2_tlb_hit:u,bp_l1_tlb_miss_l2_tlb_miss.all:u,ex_no_retire.load_not_complete:u
G3=cycles:u,L1-dcache-load-misses:u,l2_cache_req_stat.ic_access_in_l:u,l2_cache_req_stat.ic_fill_miss:u,ls_dc_accesses:u,ex_no_retire.not_complete:u
for g in 1 2 3; do
  eval "E=\$G$g"
  for round in 1 2 3 4 5 6; do
    order="main branch"; [ $((round % 2)) -eq 0 ] && order="branch main"
    for t in $order; do
      echo "== group $g round $round $t"
      taskset -c 2 perf stat -x, -r 10 -e "$E" $t/compiler -c --tape "${H[@]}" -o /dev/shm/3743-rad-$t.o 2>&1 | cut -d, -f1,3,4
    done
  done
done
for round in 1 2 3; do
  for t in main branch; do
    echo "== topdown round $round $t"
    taskset -c 2 perf stat -x, -r 10 -M PipelineL1 $t/compiler -c --tape "${H[@]}" -o /dev/shm/3743-rad-$t.o 2>&1 | cut -d, -f1,3,4,5,6,7
  done
done
rm -f /dev/shm/3743-rad-*.o
