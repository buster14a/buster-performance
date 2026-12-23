#!/bin/bash
# p1.sh ARM PAD (ARM: base or head tree)
set -e
cd /tmp/claude-0/s/048499011285/scratchpad; mkdir -p bin; t=/root/.cache/buster/toolchain/4444af0bee44de2d/llvm-23.1.4/bin/clang; a=$1; n=$2; d=$a; [ $a = head ] && d=headtree
mapfile -d '' -t z < <(cd /home/user/buster && BUSTER_HOST_ARCH=znver5 ./build.sh print-host-flags)
read -r -a c < <(sed -n 's/^buster-wf-cc compile //p' $d/tools/wavefront/drivers.flags); read -r -a l < <(sed -n 's/^buster-wf-cc link //p' $d/tools/wavefront/drivers.flags)
$t "${z[@]}" "${c[@]}" -DBUSTER_WF_HOT_PAD_BYTES=$n -I$d/src -c $d/tools/wavefront/wf_cc.c -o bin/$a-p$n.o
$t -DWF_PAD_BYTES=$n -c $d/tools/wavefront/wf_pad.c -o bin/$a-pad$n.o
$t bin/$a-pad$n.o bin/$a-p$n.o -o bin/$a-$n "${l[@]}"; strip -o bin/$a-$n.s bin/$a-$n
