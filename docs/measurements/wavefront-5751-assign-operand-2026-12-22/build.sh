#!/bin/bash
set -e
cd WORK
arm=$1; n=$2
mapfile -d '' -t zen5 < <(cd head && BUSTER_HOST_ARCH=znver5 ./build.sh print-host-flags)
read -r -a compile < <(sed -n 's/^buster-wf-cc compile //p' $arm/tools/wavefront/drivers.flags)
read -r -a link < <(sed -n 's/^buster-wf-cc link //p' $arm/tools/wavefront/drivers.flags)
TOOLCHAIN/llvm-23.1.4/bin/clang "${zen5[@]}" "${compile[@]}" -DBUSTER_WF_HOT_PAD_BYTES=$n -I$arm/src -c $arm/tools/wavefront/wf_cc.c -o bin/$arm-p$n.o
TOOLCHAIN/llvm-23.1.4/bin/clang -DWF_PAD_BYTES=$n -c $arm/tools/wavefront/wf_pad.c -o bin/$arm-pad$n.o
TOOLCHAIN/llvm-23.1.4/bin/clang bin/$arm-pad$n.o bin/$arm-p$n.o -o bin/$arm-cc-p$n "${link[@]}"
