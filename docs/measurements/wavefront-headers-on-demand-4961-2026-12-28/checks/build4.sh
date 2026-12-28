#!/usr/bin/env bash
# build4.sh OUTDIR [NAME...]: the drivers of /home/user/buster with drivers.flags, in parallel: cc wf opt cxx
export CL=/root/.cache/buster/toolchain/4444af0bee44de2d/llvm-23.1.4/bin/clang
cd ${TREE:-/home/user/buster}; O=$1; shift; mkdir -p $O; N="${*:-cc wf opt cxx}"
mapfile -d '' -t H < <(BUSTER_HOST_ARCH=${ARCH:-znver5} ./build.sh print-host-flags)
declare -A SRC=([cc]=src/buster/app/cc.c [wf]=src/tests/compiler/driver.c [opt]=src/buster/app/opt.c [cxx]=src/buster/app/cxx.c)
for n in $N; do
  F=$(sed -n "s/^buster-$n compile //p" src/buster/app/drivers.flags); L=$(sed -n "s/^buster-$n link //p" src/buster/app/drivers.flags)
  ( if $CL "${H[@]}" $F $EXTRA -Isrc ${SRC[$n]} -o $O/buster-$n $L 2> $O/$n.err; then echo "$n ok"; else echo "$n FAILED"; grep -E 'error|warning' -A4 $O/$n.err | head -${LINES_MAX:-40}; fi ) &
done; wait
