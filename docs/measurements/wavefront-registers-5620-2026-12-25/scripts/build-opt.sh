#!/bin/bash
# build-opt.sh TREE OUT [PROGRAM SOURCE]: a wavefront driver of TREE as wf_gates builds it, for CI's vector target
set -e; cd "$1"; p=${3:-buster-wf-opt}; src=${4:-wf_opt_cc.c}
read -ra C <<< "$(sed -n "s/^$p compile //p" tools/wavefront/drivers.flags)"; read -ra L <<< "$(sed -n "s/^$p link //p" tools/wavefront/drivers.flags)"
mapfile -d '' -t H < <(BUSTER_HOST_ARCH=${ARCH:-vector} ./build.sh print-host-flags)
clang "${H[@]}" "${C[@]}" -Isrc -Itools/wavefront -c tools/wavefront/$src -o "$2.o" && clang "${H[@]}" "$2.o" "${L[@]}" -o "$2"
