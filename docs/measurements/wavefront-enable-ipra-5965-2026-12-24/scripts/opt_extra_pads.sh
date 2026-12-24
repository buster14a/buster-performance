#!/usr/bin/env bash
set -euo pipefail
. "$HOME/buster-fast-bench/5965-agy/scripts/corp.sh"
export PATH="$CLANG_DIR/bin:$PATH"
cd "$ROOT/src"
mapfile -d "" -t zen5 < <(BUSTER_HOST_ARCH=znver5 ./build.sh print-host-flags)
cc_l=$(sed -n "s/^buster-wf-cc link //p" tools/wavefront/drivers.flags)
read -r -a opt_la <<< "$cc_l"
opt_ipra=(-O3 -fno-strict-aliasing -Wall -Wextra -Werror -mllvm -enable-ipra -fno-pie)
opt_noipra=(-O3 -fno-strict-aliasing -Wall -Wextra -Werror -fno-pie)

W="$T/opt-extra"; rm -rf "$W"; mkdir -p "$W"
pids=()
for n in 528 1584; do
  (
    clang -DWF_PAD_BYTES=$n -c tools/wavefront/wf_pad.c -o "$W/pad_$n.o"
    clang "${zen5[@]}" "${opt_ipra[@]}" -DBUSTER_WF_HOT_PAD_BYTES=$n -Isrc -c tools/wavefront/wf_opt_cc.c -o "$W/ipra_$n.o"
    clang "$W/pad_$n.o" "$W/ipra_$n.o" -o "$ROOT/bin-ipra/buster-wf-opt-p$n" "${opt_la[@]}"
  ) & pids+=($!)
  (
    clang -DWF_PAD_BYTES=$n -c tools/wavefront/wf_pad.c -o "$W/pad2_$n.o"
    clang "${zen5[@]}" "${opt_noipra[@]}" -DBUSTER_WF_HOT_PAD_BYTES=$n -Isrc -c tools/wavefront/wf_opt_cc.c -o "$W/noipra_$n.o"
    clang "$W/pad2_$n.o" "$W/noipra_$n.o" -o "$ROOT/bin-noipra/buster-wf-opt-p$n" "${opt_la[@]}"
  ) & pids+=($!)
done
for p in "${pids[@]}"; do wait "$p"; done
rm -rf "$W"

echo "=== check-placements: buster-wf-opt (noipra, 0 528 1040 1584) ==="
"$ROOT/bin-tools/wf_bench" --check-placements "$ROOT/bin-noipra/buster-wf-opt-p0" "$ROOT/bin-noipra/buster-wf-opt-p528" "$ROOT/bin-noipra/buster-wf-opt-p1040" "$ROOT/bin-noipra/buster-wf-opt-p1584"
echo "=== check-placements: buster-wf-opt (ipra, 0 528 1040 1584) ==="
"$ROOT/bin-tools/wf_bench" --check-placements "$ROOT/bin-ipra/buster-wf-opt-p0" "$ROOT/bin-ipra/buster-wf-opt-p528" "$ROOT/bin-ipra/buster-wf-opt-p1040" "$ROOT/bin-ipra/buster-wf-opt-p1584"
echo "=== sha256sum ==="
sha256sum "$ROOT"/bin-noipra/buster-wf* "$ROOT"/bin-ipra/buster-wf* | sed "s,$ROOT/,,"
