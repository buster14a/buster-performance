#!/usr/bin/env bash
set -euo pipefail
. "$HOME/buster-fast-bench/5297-attr-claude/corp.sh"; mkdir -p "$D/bin"
F=(-O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -mllvm -enable-ipra -mllvm -phi-node-folding-threshold=8 -mllvm -two-entry-phi-node-folding-threshold=16 -mllvm -enable-ext-tsp-block-placement -mllvm -inline-threshold=100 -fno-pie -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start -Isrc)
"$CLANG" -O2 "$D/head/tools/wavefront/wf_bench.c" -o "$D/bin/wf_bench" -lm
for t in base head; do for p in 0 48 1040; do ( cd "$D/$t"; "$CLANG" "${F[@]}" -DBUSTER_WF_HOT_PAD_BYTES=$p tools/wavefront/wf_cc.c -o "$D/bin/$t-$p" ) & done; done
for j in $(jobs -p); do wait "$j"; done
sha256sum "$D"/bin/*
