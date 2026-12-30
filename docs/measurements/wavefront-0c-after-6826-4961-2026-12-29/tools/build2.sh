#!/usr/bin/env bash
# build2.sh TREE OUT ORDER|- [EXTRA compile flags...]: buster-cc of TREE with a section for each function, linked by lld in ORDER
export B=/root/.cache/buster/toolchain/4444af0bee44de2d/llvm-23.1.4/bin; T=$1; O=$2; R=$3; shift 3; cd "$T" || exit 1
mapfile -d '' -t H < <(BUSTER_HOST_ARCH=${ARCH:-znver5} ./build.sh print-host-flags 2>/dev/null)
F=$(sed -n "s/^buster-cc compile //p" src/buster/app/drivers.flags); L=$(sed -n "s/^buster-cc link //p" src/buster/app/drivers.flags)
A=(); [ "$R" = - ] || A=(-Wl,--symbol-ordering-file=$R -Wl,--no-warn-symbol-ordering)
$B/clang "${H[@]}" $F -ffunction-sections "$@" -Isrc src/buster/app/cc.c -o $O -fuse-ld=lld -B$B $L "${A[@]}" 2> $O.err && echo "$O ok" || { echo "$O FAILED"; grep -E "error" -A3 $O.err | head -20; }
