#!/bin/bash
# build.sh OUT TREE NAME PAD...: buster-wf-opt of TREE for znver5 at each placement, as OUT/NAME-pPAD.
set -eu
out=$1; tree=$2; name=$3; shift 3
t=/root/.cache/buster/toolchain/4444af0bee44de2d/llvm-23.1.4/bin/clang
mkdir -p "$out"
mapfile -d '' -t host < <(cd "$tree" && BUSTER_TOOLCHAIN=path BUSTER_HOST_ARCH=znver5 ./build.sh print-host-flags)
flags=(-O3 -fno-strict-aliasing -Wall -Wextra -Werror -mllvm -enable-ipra -fno-pie)
link=(-static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start)
for n in "$@"; do
    $t -DWF_PAD_BYTES=$n -c "$tree/tools/wavefront/wf_pad.c" -o "$out/$name-pad$n.o"
    $t "${host[@]}" "${flags[@]}" -DBUSTER_WF_HOT_PAD_BYTES=$n -I"$tree/src" -c "$tree/tools/wavefront/wf_opt_cc.c" -o "$out/$name-p$n.o"
    $t "$out/$name-pad$n.o" "$out/$name-p$n.o" -o "$out/$name-p$n" "${link[@]}"
    rm "$out/$name-pad$n.o" "$out/$name-p$n.o"
    echo "$name-p$n built"
done
