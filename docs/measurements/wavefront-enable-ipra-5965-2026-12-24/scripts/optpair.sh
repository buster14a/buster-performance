#!/usr/bin/env bash
# optpair.sh PLACEMENT CORPUS: balanced 4-arm cold buster-wf-opt --wf-opt -O2 (noipra, ipra, ipra-again, noipra-again), 2 copies/arm (=4/build).
set -euo pipefail
. "$HOME/buster-fast-bench/5965-agy/scripts/corp.sh"
p="$1"; c="$2"
echo "before: $(cat /proc/loadavg)"
ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6
prep_opt_args() {
  local obj="$1"
  args_for "$c" "$obj"
  local A=()
  local skip=0
  for a in "${ARGS[@]}"; do
    if [ "$skip" = 1 ]; then skip=0; continue; fi
    case "$a" in
      -O0) ;;
      -c) ;;
      *.c) ;;
      *) A+=("$a") ;;
    esac
  done
  local F=()
  mapfile -t F < "$ROOT/out/opt_ok_${c}.list"
  if [ "${#F[@]}" -eq 0 ]; then echo "no accepted units for $c" >&2; return 1; fi
  OPT_ARGS=("${A[@]}" -c "${F[@]}")
}
prep_opt_args "$T/op1_${p}_${c}.o"; A1=("${OPT_ARGS[@]}")
prep_opt_args "$T/op2_${p}_${c}.o"; A2=("${OPT_ARGS[@]}")
prep_opt_args "$T/op3_${p}_${c}.o"; A3=("${OPT_ARGS[@]}")
prep_opt_args "$T/op4_${p}_${c}.o"; A4=("${OPT_ARGS[@]}")
cd "$RUNDIR"
"$ROOT/bin-tools/wf_bench" --cpu 2 --sibling-max 2 --reps "${REPS:-25}" --copies 2 --copy-dir "$T" \
  --raw "$ROOT/out/optpair${TAG:-}_${p}_${c}.raw" --pair -- \
  noipra       "$ROOT/bin-noipra/buster-wf-opt-p$p" --wf-opt -O2 "${A1[@]}" ::: \
  ipra         "$ROOT/bin-ipra/buster-wf-opt-p$p"   --wf-opt -O2 "${A2[@]}" ::: \
  ipra-again   "$ROOT/bin-ipra/buster-wf-opt-p$p"   --wf-opt -O2 "${A3[@]}" ::: \
  noipra-again "$ROOT/bin-noipra/buster-wf-opt-p$p" --wf-opt -O2 "${A4[@]}"
rm -f "$T"/op[1-4]_${p}_${c}.o
echo "after: $(cat /proc/loadavg)"
ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6
