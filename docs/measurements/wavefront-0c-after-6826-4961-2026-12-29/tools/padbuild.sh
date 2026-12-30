#!/usr/bin/env bash
# padbuild.sh TREE NAME PAD...: buster-cc of TREE at code placements, as bin/NAME+PAD: pad.c linked first and BUSTER_WF_HOT_PAD_BYTES, as wf_bench --sweep does it
. /root/w.env; T=$1; N=$2; shift 2; CL=$(ls -d ~/.cache/buster/toolchain/*/llvm-*/bin/clang | head -1); cd "$T" || exit 1
mapfile -d '' -t H < <(BUSTER_HOST_ARCH=znver5 ./build.sh print-host-flags 2>/dev/null); F=$(sed -n "s/^buster-cc compile //p" src/buster/app/drivers.flags); L=$(sed -n "s/^buster-cc link //p" src/buster/app/drivers.flags)
for p in "$@"; do ( O=$W/bin/$N+$p; mkdir -p $O; $CL -c -DWF_PAD_BYTES=$p src/buster/tools/dev/pad.c -o $O/pad.o && $CL "${H[@]}" $F -DBUSTER_WF_HOT_PAD_BYTES=$p -Isrc -c src/buster/app/cc.c -o $O/cc.o 2> $O/err && $CL "${H[@]}" $O/pad.o $O/cc.o -o $O/buster-cc $L 2>> $O/err && echo "$N+$p ok" || { echo "$N+$p FAILED"; head -5 $O/err; }; rm -f $O/cc.o $O/pad.o ) & [ $(jobs -r | wc -l) -ge ${JOBS:-2} ] && wait -n; done; wait
