#!/bin/bash
# build.sh LABEL TREE PAD : both compilers once per hot pad, linked behind wf_pad.o, stripped (S: a scratch directory)
S=${S:?a scratch directory}
L=$1; T=$2; n=$3
C=~/.cache/buster/toolchain/4444af0bee44de2d/llvm-23.1.4/bin/clang; cd $T
mapfile -d '' -t zen5 < <(BUSTER_HOST_ARCH=znver5 ./build.sh print-host-flags 2>/dev/null)
$C "${zen5[@]}" -O3 -DWF_PAD_BYTES=$n -c tools/wavefront/wf_pad.c -o $S/z/$L-pad$n.o || exit 1
for d in cc opt; do
    name=buster-wf-$d
    read -r -a compile < <(sed -n "s/^$name compile //p" tools/wavefront/drivers.flags)
    read -r -a link < <(sed -n "s/^$name link //p" tools/wavefront/drivers.flags)
    src=tools/wavefront/wf_cc.c
    if [ $d = opt ]; then # not in drivers.flags: docs/commands/wavefront.md's build command
        src=tools/wavefront/wf_opt_cc.c
        read -r -a link < <(sed -n "s/^buster-wf-cc link //p" tools/wavefront/drivers.flags)
        compile=(-O3 -fno-strict-aliasing -Wall -Wextra -Werror -mllvm -enable-ipra -fno-pie)
    fi
    mkdir -p $S/z/$d
    $C "${zen5[@]}" "${compile[@]}" -DBUSTER_WF_HOT_PAD_BYTES=$n -Isrc -c $src -o $S/z/$L-$d-$n.o &&
        $C $S/z/$L-pad$n.o $S/z/$L-$d-$n.o -o $S/z/$d/$L-$n "${link[@]}"
    echo $L $d $n rc $? ${#zen5[@]} flags
done
