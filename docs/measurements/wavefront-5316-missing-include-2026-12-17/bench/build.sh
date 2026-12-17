#!/bin/sh
# Builds base (972214c8) and head buster-wf-cc at three wf_pad placements each, and wf_bench.
set -e
CL=~/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang
R=~/buster-fast-bench/5325-claude
O=$R/bench/bin
mkdir -p $O
for arm in base head; do
  d=$R; [ $arm = base ] && d=$R-base
  $CL -O3 -march=znver5 -fno-strict-aliasing -I$d/src -c $d/tools/wavefront/wf_cc.c -o $O/wf_cc-$arm.o
  for pad in 64 1040 2600; do
    $CL -O2 -c -DWF_PAD_BYTES=$pad $R/tools/wavefront/wf_pad.c -o $O/pad-$pad.o
    $CL -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start $O/pad-$pad.o $O/wf_cc-$arm.o -o $O/cc-$arm-p$pad
    nm $O/cc-$arm-p$pad | grep -i " t wf_pp_handle_include\| t wf_compile_memory\| t wf_lex" | head -8 > $O/cc-$arm-p$pad.nm || true
  done
done
$CL -O2 -Wall -Wextra -Werror $R/tools/wavefront/wf_bench.c -o $O/wf_bench
ls -la $O
