#!/bin/bash
# pads.sh TREE OUT PAD...: buster-cc of the tree at each pad, as wf_bench --sweep builds it
T=$1; O=$2; shift 2; mkdir -p $O; cd $T
mapfile -d '' -t Z < <(BUSTER_HOST_ARCH=znver5 ./build.sh print-host-flags)
read -r -a C < <(sed -n 's/^buster-cc compile //p' src/buster/app/drivers.flags); read -r -a L < <(sed -n 's/^buster-cc link //p' src/buster/app/drivers.flags)
one(){ clang "${Z[@]}" "${C[@]}" -DBUSTER_WF_HOT_PAD_BYTES=$1 -Isrc -c src/buster/app/cc.c -o $O/p$1.o && clang -DWF_PAD_BYTES=$1 -c src/buster/tools/dev/pad.c -o $O/pad$1.o && clang $O/pad$1.o $O/p$1.o -o $O/cc-p$1 "${L[@]}"; }
for n in "$@"; do one $n & done; wait; rm -f $O/*.o
