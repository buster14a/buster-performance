#!/usr/bin/env bash
# build.sh ARM: buster-wf-cc and buster-wf-opt at placements 0, 48 and 1040, with the guide's build lines and the tree's own
# host flags (base: -march=znver5, as main's guide gives them; head: build.sh print-host-flags), and buster-wf. Into bin-ARM/.
set -euo pipefail
. "$HOME/buster-fast-bench/5827-claude/scripts/corp.sh"
export PATH="$CLANG_DIR/bin:$PATH"
cd "$ROOT/$1"; O="$ROOT/bin-$1"; rm -rf "$O"; mkdir -p "$O"
mapfile -d '' -t H < <(BUSTER_HOST_ARCH=znver5 ./build.sh print-host-flags)
[ "$1" = head ] || H=(-march=znver5)
C=(-O3 "${H[@]}" -fno-strict-aliasing -Wall -Wextra -Werror -mllvm -enable-ipra)
F=(-mllvm -phi-node-folding-threshold=8 -mllvm -two-entry-phi-node-folding-threshold=16 -mllvm -enable-ext-tsp-block-placement -mllvm -inline-threshold=100)
L=(-fno-pie -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start -Isrc)
{ clang --version | head -1; echo "${C[*]}"; } | tee "$O/lines.txt"
pids=()
clang "${C[@]}" "${F[@]}" -g -fno-pie -no-pie -Isrc tools/wavefront/wf_driver.c -o "$O/buster-wf" -lm & pids+=($!)
for p in 0 48 1040; do
  clang "${C[@]}" "${F[@]}" "${L[@]}" -DBUSTER_WF_HOT_PAD_BYTES=$p tools/wavefront/wf_cc.c -o "$O/buster-wf-cc-p$p" & pids+=($!)
  clang "${C[@]}" "${L[@]}" -DBUSTER_WF_HOT_PAD_BYTES=$p tools/wavefront/wf_opt_cc.c -o "$O/buster-wf-opt-p$p" & pids+=($!)
done
for p in "${pids[@]}"; do wait "$p"; done
cp "$O/buster-wf-cc-p0" "$O/buster-wf-cc"; cp "$O/buster-wf-opt-p0" "$O/buster-wf-opt"
clang -O2 -Wall -Wextra -Werror tools/wavefront/wf_bench.c -o "$O/wf_bench" -lm
"$O/wf_bench" --check-placements "$O"/buster-wf-cc-p{0,48,1040}
sha256sum "$O"/buster-wf* | sed "s,$ROOT/,,"
