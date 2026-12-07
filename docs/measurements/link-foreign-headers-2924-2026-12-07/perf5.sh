#!/bin/bash
cd ~/buster-fast-bench/3453-index-claude-fable || exit 1
export EXCLUSIVE_OWNER=claude-fable-2924 EXCLUSIVE_TITLE='link-foreign twins census' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/2924
mkdir -p p5
perf list 2>/dev/null | grep -o -E '^ +ls_[a-z0-9_.]+' | tr -d ' ' > p5/ls-events.txt
E=cycles:u,instructions:u,ex_ret_ops:u,ex_ret_ucode_ops:u,ex_ret_ucode_instr:u,fp_disp_faults.sse_avx_all:u,bp_redirects.resync:u
for x in ls_bad_status2.stli_other ls_stlf ls_misal_loads.ma64 ls_misal_loads.ma4k ls_dispatch.ld_st_dispatch; do grep -qx "$x" p5/ls-events.txt && E=$E,$x:u; done
for v in exact vector; do
    ~/buster-fast-bench/exclusive.sh perf stat -x, -e $E -o p5/$v.stat taskset -c 2 ./compiler-main benchmark-foreign-gc --counts 4096 --only all --runs 41 --order no-gc-$v > p5/$v.out 2>&1
done
echo done > p5/done
