#!/bin/bash
D=$PWD; I=$(cd ../claude-6247-sweep-4bc33bbec4a49482 && pwd)/wavefront-inputs; W=$(mktemp -d /dev/shm/ctr6247.XXXX); cd $W; cp $D/*.x .
Q="-w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I$I/corpus/sqlite $I/corpus/sqlite/sqlite3.c -o sqlite3.o"
G=(cycles:u,instructions:u,branch-misses:u,branches:u cycles:k,instructions:k,page-faults cycles:u,L1-icache-load-misses:u,ic_tag_hit_miss.instruction_cache_miss:u,op_cache_hit_miss.op_cache_miss:u cycles:u,L1-dcache-load-misses:u,iTLB-load-misses:u,dTLB-load-misses:u cycles:u,ls_bad_status2.stli_other:u,ex_ret_brn_ind_misp:u,bp_l2_btb_correct:u)
for r in $(seq 1 12); do for g in "${!G[@]}"; do for x in base-p2112 head-p2112 head-p2640 base-p2640; do
 taskset -c 2 perf stat -x, -r 5 -e ${G[$g]} -o s.txt ./$x.x $Q >/dev/null 2>&1; grep , s.txt | sed "s/^/$r,$g,$x,/" >> $D/out.csv; done; done; done
rm -rf $W; echo done > $D/finished
