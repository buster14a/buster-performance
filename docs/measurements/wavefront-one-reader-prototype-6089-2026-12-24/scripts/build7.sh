#!/bin/bash
# build7.sh OUT PADS NAME=TREE[:FLAG]...: buster-wf-opt of each tree with the shipped flags at the pads given, both knobs alike
out=$1; pads=$2; shift 2; export out
z=(-march=x86-64-v4 -maes -mgfni -mvaes -mavx512vbmi -mavx512vbmi2 -mavx512vpopcntdq -mavx512bitalg -mavx512vnni -mtune=znver5)
one() { IFS='|' read -r a t n x <<< "$1"; cd $t || exit 1
  clang -O3 $2 -fno-strict-aliasing -mllvm -enable-ipra -fno-pie $x -DBUSTER_WF_HOT_PAD_BYTES=$n -Isrc -c tools/wavefront/wf_opt_cc.c -o $out/$a-p$n.o &&
  clang -DWF_PAD_BYTES=$n -c tools/wavefront/wf_pad.c -o $out/$a-pad$n.o &&
  clang $out/$a-pad$n.o $out/$a-p$n.o -o $out/$a-opt-p$n -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start && strip -g $out/$a-opt-p$n && rm -f $out/$a-p$n.o $out/$a-pad$n.o && echo "$a p$n ok $(nm $out/$a-opt-p$n | awk '/ wf_sink_walk_expr$/{print $1}')"; }
export -f one
for n in $pads; do for q in "$@"; do v=${q#*=}; x=; case $v in *:*) x=${v#*:}; v=${v%%:*};; esac; echo "${q%%=*}|$v|$n|$x"; done; done | xargs -P 4 -I{} bash -c 'one "$1" "$2"' _ {} "${z[*]}"
