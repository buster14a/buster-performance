#!/usr/bin/env bash
# Head f7281ba with the three narrow cold functions in .text.wf_cold_end (after the hot sections), built at pads
# 0/16/48 with CI's clang (one lock grant per build); then L1I misses, cycles and instructions on sqlite3.c for base,
# head and the variant at each pad (one grant per perf stat).
W=$HOME/buster-fast-bench/5669-claude
CLANG=$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang
c=$W/inputs/corpus
V=$W/endcold
rm -rf $V && mkdir -p $V && cp -r $W/head/src $W/head/tools $V/
L=$V/src/buster/compiler/c_wavefront_lower.c
perl -0pi -e 's/BUSTER_WF_PRESERVE_COLD_OZ\nstatic WfExprOut wf_eval_direct_call_narrow_cold/BUSTER_WF_PRESERVE_END_COLD_OZ\nstatic WfExprOut wf_eval_direct_call_narrow_cold/; s/BUSTER_WF_COLD_OZ\nstatic uint32_t wf_eval_call_1nl_narrow_cold/BUSTER_WF_PRESERVE_END_COLD_OZ\nstatic uint32_t wf_eval_call_1nl_narrow_cold/; s/BUSTER_WF_COLD_OZ\nstatic void wf_call_arg_load_narrow_cold/BUSTER_WF_PRESERVE_END_COLD_OZ\nstatic void wf_call_arg_load_narrow_cold/' $L
grep -c "BUSTER_WF_PRESERVE_END_COLD_OZ" $L
for n in 0 16 48; do
  (cd $V && $W/lock.sh timeout 600 bash -c "$CLANG -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -DBUSTER_WF_HOT_PAD_BYTES=$n -Isrc -c tools/wavefront/wf_cc.c -o wf_cc_p$n.o && $CLANG -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start wf_cc_p$n.o -o buster-wf-cc-p$n") || echo "p$n build failed"
done
nm -S -n $V/buster-wf-cc-p0 | grep -E " wf_eval_call_1nl_pm| wf_eval_call_multi_cold| wf_expr_call_slow_cold| wf_vstk_live_mask_warm| wf_eval_direct_call_narrow_cold"
for n in 0 16 48; do
  for arm in $W/bin/base/buster-wf-cc-p$n $W/bin/head/buster-wf-cc-p$n $V/buster-wf-cc-p$n; do
    printf 'p%s %s ' $n "$(basename $(dirname $arm))"
    $W/lock.sh timeout 120 taskset -c 2 perf stat -x, -r 30 -e L1-icache-load-misses:u,cycles:u,instructions:u $arm -w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I$c/sqlite $c/sqlite/sqlite3.c -o /dev/shm/5669-ec.o 2>&1 | grep -E "icache|cycles|instructions" | cut -d, -f1,3 | tr '\n' ' '
    echo
  done
done
echo ENDCOLD-DONE
