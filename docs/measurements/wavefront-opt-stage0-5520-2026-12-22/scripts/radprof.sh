#!/bin/bash
# radprof.sh: one hold: where radbin spends its cycles, in -O0 code and in the optimized code
export LC_ALL=C; cd "$(dirname "$0")" || exit 1; W=/dev/shm/5520r; mkdir -p $W out; cp raddbg_c0g $W/input
for a in o0 opt; do cp $a.rad.0 $W/$a; perf record -q -e cycles:u -c 1000003 -o $W/$a.data taskset -c 2 $W/$a --rdi $W/input --out:$W/$a.rdi --thread_count:1 > /dev/null 2>&1; perf script -i $W/$a.data -F ip,sym 2>/dev/null | awk "{print \$1,\$2}" | sort | uniq -c | sort -rn > out/radprof.$a.txt
  perf stat -x, -e cycles:u,instructions:u,ls_bad_status2.stli_other:u,ls_st_commit_cancel2.st_commit_cancel_wcb_full:u,ex_ret_ops:u,ls_stlf:u -o out/radstat.$a.txt taskset -c 2 $W/$a --rdi $W/input --out:$W/$a.rdi --thread_count:1 > /dev/null 2>&1; done
perf list 2>/dev/null | grep -i -E "stlf|stli|bad_status|store_to_load|misalign" | head -20 > out/radevents.txt; rm -r $W
