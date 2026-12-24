#!/usr/bin/env bash
# build.sh: builds tools (wf_bench, fetch-pinned) and both arms (noipra, ipra) of buster-wf, buster-wf-cc and buster-wf-opt
# at shipping and placements 0, 48 and 1040 (with matching wf_pad.o + BUSTER_WF_HOT_PAD_BYTES), from src/ (main c43eb09b).
set -euo pipefail
. "$HOME/buster-fast-bench/5965-agy/scripts/corp.sh"
export PATH="$CLANG_DIR/bin:$PATH"
cd "$ROOT/src"

mkdir -p "$ROOT/bin-tools" "$ROOT/bin-noipra" "$ROOT/bin-ipra" "$ROOT/out"
clang --version | head -1

mapfile -d '' -t zen5 < <(BUSTER_HOST_ARCH=znver5 ./build.sh print-host-flags)
if [ "${#zen5[@]}" -eq 0 ]; then echo "empty zen5 flags" >&2; exit 1; fi
echo "zen5: ${zen5[*]}"

wf_c=$(sed -n 's/^buster-wf compile //p' tools/wavefront/drivers.flags)
wf_l=$(sed -n 's/^buster-wf link //p' tools/wavefront/drivers.flags)
cc_c=$(sed -n 's/^buster-wf-cc compile //p' tools/wavefront/drivers.flags)
cc_l=$(sed -n 's/^buster-wf-cc link //p' tools/wavefront/drivers.flags)
opt_c="-O3 -fno-strict-aliasing -Wall -Wextra -Werror -mllvm -enable-ipra -fno-pie"
opt_l="$cc_l"

strip_ipra() {
  local out="${1/ -mllvm -enable-ipra/}"
  if [ "$out" = "$1" ] || [[ "$out" == *enable-ipra* ]]; then
    echo "failed to strip -mllvm -enable-ipra from: $1" >&2
    return 1
  fi
  printf '%s' "$out"
}

wf_c_no=$(strip_ipra "$wf_c")
cc_c_no=$(strip_ipra "$cc_c")
opt_c_no=$(strip_ipra "$opt_c")

{
  clang --version | head -1
  echo "zen5: ${zen5[*]}"
  echo "ipra   wf : $wf_c | $wf_l"
  echo "noipra wf : $wf_c_no | $wf_l"
  echo "ipra   cc : $cc_c | $cc_l"
  echo "noipra cc : $cc_c_no | $cc_l"
  echo "ipra   opt: $opt_c | $opt_l"
  echo "noipra opt: $opt_c_no | $opt_l"
} | tee "$ROOT/out/build-flags.txt"

clang -O2 -Wall -Wextra -Werror tools/wavefront/wf_bench.c -o "$ROOT/bin-tools/wf_bench" -lm &
p_bench=$!
clang -O2 -Wall -Wextra -Werror tools/ci/fetch-pinned.c -o "$ROOT/bin-tools/fetch-pinned" &
p_fetch=$!
wait "$p_bench" "$p_fetch"

build_arm() {
  local arm="$1" wfc="$2" ccc="$3" optc="$4"
  local O="$ROOT/bin-$arm"
  local W="$T/build-$arm"
  rm -rf "$W"; mkdir -p "$W"
  local -a wf_ca cc_ca opt_ca wf_la cc_la opt_la
  read -r -a wf_ca <<< "$wfc"
  read -r -a cc_ca <<< "$ccc"
  read -r -a opt_ca <<< "$optc"
  read -r -a wf_la <<< "$wf_l"
  read -r -a cc_la <<< "$cc_l"
  read -r -a opt_la <<< "$opt_l"

  local pids=()
  clang -g "${zen5[@]}" "${wf_ca[@]}" -Isrc tools/wavefront/wf_driver.c -o "$O/buster-wf" "${wf_la[@]}" & pids+=($!)
  clang "${zen5[@]}" "${cc_ca[@]}" -Isrc tools/wavefront/wf_cc.c -o "$O/buster-wf-cc" "${cc_la[@]}" & pids+=($!)
  clang "${zen5[@]}" "${opt_ca[@]}" -Isrc tools/wavefront/wf_opt_cc.c -o "$O/buster-wf-opt" "${opt_la[@]}" & pids+=($!)
  for n in 0 48 1040; do
    (
      clang -DWF_PAD_BYTES=$n -c tools/wavefront/wf_pad.c -o "$W/pad_$n.o"
      clang "${zen5[@]}" "${cc_ca[@]}" -DBUSTER_WF_HOT_PAD_BYTES=$n -Isrc -c tools/wavefront/wf_cc.c -o "$W/cc_$n.o"
      clang "$W/pad_$n.o" "$W/cc_$n.o" -o "$O/buster-wf-cc-p$n" "${cc_la[@]}"
    ) & pids+=($!)
    (
      clang -DWF_PAD_BYTES=$n -c tools/wavefront/wf_pad.c -o "$W/optpad_$n.o"
      clang "${zen5[@]}" "${opt_ca[@]}" -DBUSTER_WF_HOT_PAD_BYTES=$n -Isrc -c tools/wavefront/wf_opt_cc.c -o "$W/opt_$n.o"
      clang "$W/optpad_$n.o" "$W/opt_$n.o" -o "$O/buster-wf-opt-p$n" "${opt_la[@]}"
    ) & pids+=($!)
  done
  for p in "${pids[@]}"; do wait "$p"; done
  rm -rf "$W"
}

build_arm ipra   "$wf_c"    "$cc_c"    "$opt_c"
build_arm noipra "$wf_c_no" "$cc_c_no" "$opt_c_no"

echo "=== check-placements: buster-wf-cc (noipra) ==="
"$ROOT/bin-tools/wf_bench" --check-placements "$ROOT/bin-noipra/buster-wf-cc-p0" "$ROOT/bin-noipra/buster-wf-cc-p48" "$ROOT/bin-noipra/buster-wf-cc-p1040"
echo "=== check-placements: buster-wf-cc (ipra) ==="
"$ROOT/bin-tools/wf_bench" --check-placements "$ROOT/bin-ipra/buster-wf-cc-p0" "$ROOT/bin-ipra/buster-wf-cc-p48" "$ROOT/bin-ipra/buster-wf-cc-p1040"
echo "=== check-placements: buster-wf-opt (noipra) ==="
"$ROOT/bin-tools/wf_bench" --check-placements "$ROOT/bin-noipra/buster-wf-opt-p0" "$ROOT/bin-noipra/buster-wf-opt-p48" "$ROOT/bin-noipra/buster-wf-opt-p1040"
echo "=== check-placements: buster-wf-opt (ipra) ==="
"$ROOT/bin-tools/wf_bench" --check-placements "$ROOT/bin-ipra/buster-wf-opt-p0" "$ROOT/bin-ipra/buster-wf-opt-p48" "$ROOT/bin-ipra/buster-wf-opt-p1040"

echo "=== sha256sum ==="
sha256sum "$ROOT"/bin-noipra/buster-wf* "$ROOT"/bin-ipra/buster-wf* | sed "s,$ROOT/,,"
