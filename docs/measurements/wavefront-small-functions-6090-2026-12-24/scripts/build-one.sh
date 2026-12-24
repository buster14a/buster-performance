#!/bin/bash
# build-one.sh OUT TREE NAME "FLAGS" PAD...: buster-wf-opt of TREE for the Zen 5 host at each placement, as OUT/NAME-pPAD.
set -eu
out=$1; tree=$2; name=$3; extra=$4; shift 4
mkdir -p "$out"
mapfile -d '' -t host < <(cd "$tree" && BUSTER_TOOLCHAIN=path BUSTER_HOST_ARCH=znver5 ./build.sh print-host-flags)
flags=(-O3 -fno-strict-aliasing -Wall -Wextra -Werror -mllvm -enable-ipra -fno-pie $extra)
link=(-static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start)
for n in "$@"; do
    clang -DWF_PAD_BYTES=$n -c "$tree/tools/wavefront/wf_pad.c" -o "$out/$name-pad$n.o"
    clang "${host[@]}" "${flags[@]}" -DBUSTER_WF_HOT_PAD_BYTES=$n -I"$tree/src" -c "$tree/tools/wavefront/wf_opt_cc.c" -o "$out/$name-p$n.o"
    clang "$out/$name-pad$n.o" "$out/$name-p$n.o" -o "$out/$name-p$n" "${link[@]}"
    rm "$out/$name-pad$n.o" "$out/$name-p$n.o"
done
echo "$name built"
