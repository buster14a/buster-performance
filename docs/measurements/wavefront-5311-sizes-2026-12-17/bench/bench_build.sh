#!/bin/bash
# Build base and head buster-wf-cc at three pads, plus buster-wf, with one clang and the documented flags.
set -eu
d=~/buster-fast-bench/5329-claude
CL=$(ls -d ~/.cache/buster/benchpress-clang/*/bin 2>/dev/null | head -1)/clang
[ -x "$CL" ] || CL=clang
echo "clang: $CL $($CL --version | head -1)"
mkdir -p $d/bin
for arm in base new; do
  src=$d/$arm
  $CL -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -Isrc -c $src/tools/wavefront/wf_cc.c -o $d/bin/wf_cc_$arm.o -I$src/src
  for pad in 0 1040 2080; do
    $CL -O2 -c -DWF_PAD_BYTES=$pad $src/tools/wavefront/wf_pad.c -o $d/bin/pad_$pad.o
    $CL -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start $d/bin/pad_$pad.o $d/bin/wf_cc_$arm.o -o $d/bin/cc_${arm}_$pad
  done
  $CL -O3 -g -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -I$src/src $src/tools/wavefront/wf_driver.c -o $d/bin/wf_$arm -lm
done
$CL -O2 -Wall -Wextra -Werror $d/new/tools/wavefront/wf_bench.c -o $d/bin/wf_bench
ls -la $d/bin
