#!/usr/bin/env bash
# pair.sh PLACEMENT CORPUS: balanced 4-arm cold buster-wf-cc (noipra, ipra, ipra-again, noipra-again), 2 copies/arm (=4/build).
set -euo pipefail
. "$HOME/buster-fast-bench/5965-agy/scripts/corp.sh"
p="$1"; c="$2"
echo "before: $(cat /proc/loadavg)"
ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6
args_for "$c" "$T/p1_${p}_${c}.o"; A1=("${ARGS[@]}")
args_for "$c" "$T/p2_${p}_${c}.o"; A2=("${ARGS[@]}")
args_for "$c" "$T/p3_${p}_${c}.o"; A3=("${ARGS[@]}")
args_for "$c" "$T/p4_${p}_${c}.o"; A4=("${ARGS[@]}")
cd "$RUNDIR"
"$ROOT/bin-tools/wf_bench" --cpu 2 --sibling-max 2 --reps "${REPS:-13}" --copies 2 --copy-dir "$T" \
  --raw "$ROOT/out/pair${TAG:-}_${p}_${c}.raw" --pair -- \
  noipra       "$ROOT/bin-noipra/buster-wf-cc-p$p" "${A1[@]}" ::: \
  ipra         "$ROOT/bin-ipra/buster-wf-cc-p$p"   "${A2[@]}" ::: \
  ipra-again   "$ROOT/bin-ipra/buster-wf-cc-p$p"   "${A3[@]}" ::: \
  noipra-again "$ROOT/bin-noipra/buster-wf-cc-p$p" "${A4[@]}"
rm -f "$T"/p[1-4]_${p}_${c}.o
echo "after: $(cat /proc/loadavg)"
ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6
