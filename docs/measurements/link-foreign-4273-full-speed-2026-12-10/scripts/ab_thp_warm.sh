#!/bin/bash
set -euo pipefail
D=$HOME/buster-fast-bench/4273-speed-antigravity
LB=$HOME/buster-fast-bench/linkers-claude/bin/linkbench
OUT=${1:?results dir}
shift
WARMUPS=${WARMUPS:-2}
ROUNDS=${ROUNDS:-11}
mkdir -p "$OUT"
for inp in "$@"; do
  mkdir -p "/dev/shm/4273-speed/$inp"
  tmp="/dev/shm/4273-speed/ab_thp_${inp}.list"
  line=$(grep -P "^cur_ld\t" "$D/lists/ab/${inp}.mt.list")
  {
    printf %sn "${line/cur_ld	/thp_off	}" | sed "s|$D/bin/buster-ld-cur|$D/bin/cur-thp-off|"
    printf %sn "${line/cur_ld	/thp_on	}" | sed "s|$D/bin/buster-ld-cur|$D/bin/cur-thp-on|"
  } > "$tmp"
  "$LB" "$tmp" "$WARMUPS" "$ROUNDS" 2 45 > "$OUT/${inp}.mt.tsv" 2> "$OUT/${inp}.mt.err"
  cat "$OUT/${inp}.mt.err"
  rm -rf "/dev/shm/4273-speed/$inp" "$tmp"
done
