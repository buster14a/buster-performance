#!/bin/bash
set -euo pipefail
D=$HOME/buster-fast-bench/4273-speed-antigravity
LB=$HOME/buster-fast-bench/linkers-claude/bin/linkbench
OUT=${1:?results dir}
MODE=${2:?1t or mt}
shift 2
WARMUPS=${WARMUPS:-3}
ROUNDS=${ROUNDS:-15}
mkdir -p "$OUT"
suf=""; [ "$MODE" = 1t ] && suf="_1t"
for inp in "$@"; do
  mkdir -p "/dev/shm/4273-speed/$inp"
  tmp="/dev/shm/4273-speed/ab_${inp}_${MODE}.list"
  grep -P "^(base_ld${suf}|cur_ld${suf})\t" "$D/lists/ab/${inp}.${MODE}.list" > "$tmp"
  "$LB" "$tmp" "$WARMUPS" "$ROUNDS" 2 45 > "$OUT/${inp}.${MODE}.tsv" 2> "$OUT/${inp}.${MODE}.err"
  rm -rf "/dev/shm/4273-speed/$inp" "$tmp"
done
