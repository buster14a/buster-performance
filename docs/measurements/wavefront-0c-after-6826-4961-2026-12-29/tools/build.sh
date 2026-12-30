#!/usr/bin/env bash
# build.sh TREE OUTDIR [NAME...]: the drivers of TREE with its drivers.flags, in parallel: cc wf opt cxx. ARCH (znver5), EXTRA flags, PAD.
export CL=/root/.cache/buster/toolchain/4444af0bee44de2d/llvm-23.1.4/bin/clang
T=$1; O=$2; shift 2; cd "$T" || exit 1; mkdir -p "$O"; N="${*:-cc wf}"
mapfile -d '' -t H < <(BUSTER_HOST_ARCH=${ARCH:-znver5} ./build.sh print-host-flags 2>/dev/null)
declare -A SRC=([cc]=src/buster/app/cc.c [wf]=src/tests/compiler/driver.c [opt]=src/buster/app/opt.c [cxx]=src/buster/app/cxx.c)
rc=0; pids=()
for n in $N; do
  F=$(sed -n "s/^buster-$n compile //p" src/buster/app/drivers.flags); L=$(sed -n "s/^buster-$n link //p" src/buster/app/drivers.flags)
  ( rm -f "$O/buster-$n"; if $CL "${H[@]}" $F $EXTRA -Isrc ${SRC[$n]} -o $O/buster-$n $L 2> $O/$n.err; then echo "$n ok"; else echo "$n FAILED"; grep -E 'error|warning' -A4 $O/$n.err | head -${LINES_MAX:-40}; exit 1; fi ) & pids+=($!)
done; for p in "${pids[@]}"; do wait $p || rc=1; done; exit $rc
