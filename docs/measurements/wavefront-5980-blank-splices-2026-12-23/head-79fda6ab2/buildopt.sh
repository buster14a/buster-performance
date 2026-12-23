#!/bin/bash
# buildopt.sh PADS...: buster-wf-opt of both trees, the guide's flags
set -eu; cd ~/buster-fast-bench/5968-claude; CLANG=$(ls -d ~/.cache/buster/benchpress-clang/*/bin/clang 2>/dev/null | tail -1); CLANG=${CLANG:-$(find ~/.cache/buster/benchpress-clang -name clang -path '*bin*' | head -1)}
mapfile -d '' -t zen5 < <(cd head && BUSTER_HOST_ARCH=znver5 ./build.sh print-host-flags)
for n in "$@"; do for a in base head; do ( $CLANG -O3 "${zen5[@]}" -fno-strict-aliasing -mllvm -enable-ipra -fno-pie -DBUSTER_WF_HOT_PAD_BYTES=$n -I$a/src -c $a/tools/wavefront/wf_opt_cc.c -o out/$a/opt$n.o && $CLANG out/$a/pad$n.o out/$a/opt$n.o -o out/$a/p$n/buster-wf-opt -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start ) & done; done; wait; ls out/*/p*/buster-wf-opt | wc -l
