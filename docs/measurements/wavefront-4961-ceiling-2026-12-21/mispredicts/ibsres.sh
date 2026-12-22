#!/usr/bin/env bash
# benchpress side: ibsres.sh BIN CORPUS PERIOD: IBS op samples of the warm stages: how long branches take from dispatch
# (tag) to completion and to retirement, mispredicted ones apart, by function.
D="$HOME/buster-fast-bench/4961-ceiling-claude"; cd "$D"; bin="$1"; c="$2"; per="$3"
. scripts/corp.sh
args_for "$c" "$T/ib_$c.o"; n=${#ARGS[@]}; in="${ARGS[$((n-3))]}"; fl=("${ARGS[@]:0:$((n-3))}")
taskset -c 2 perf record -q -R -e ibs_op/cnt_ctl=1,swfilt=1/u -c "$per" -o "$T/ib.data" -- "$bin" --perf-stages ${REPS:-12} "$in" "$T/ib_$c.o" "${fl[@]}" >/dev/null 2>"$T/ib.err" || head -3 "$T/ib.err"
perf report -D -i "$T/ib.data" 2>/dev/null | grep -E '^(IbsOpRip|ibs_op_data|ibs_op_ctl):|^\s*ibs_op_data:' | head -4
perf report -D -i "$T/ib.data" 2>/dev/null | grep -E 'PERF_RECORD_MMAP2.*r-xp.*'"$(basename "$bin")" | head -1 > "$T/ib.map"
perf report -D -i "$T/ib.data" 2>/dev/null | awk '
  /^IbsOpRip:/ { rip = $2; next }
  /^ibs_op_data:/ {
    c2r = ""; t2r = "";
    if (match($0, /CompToRetCtr +[0-9]+/)) { c2r = substr($0, RSTART + 13, RLENGTH - 13) + 0 }
    if (match($0, /TagToRetCtr +[0-9]+/)) { t2r = substr($0, RSTART + 12, RLENGTH - 12) + 0 }
    if ($0 ~ /RipInvalid 1/) { next }
    print rip, ($0 ~ /BrnRet 1/), ($0 ~ /BrnMisp 1/), ($0 ~ /BrnTaken 1/), t2r, c2r
  }' > "$D/out/ibs_$c.txt"
wc -l "$D/out/ibs_$c.txt"; cat "$T/ib.map"; readelf -lW "$bin" | awk '$1=="LOAD" && $0 ~ /R E/'
rm -f "$T"/ib.* "$T"/ib_*
