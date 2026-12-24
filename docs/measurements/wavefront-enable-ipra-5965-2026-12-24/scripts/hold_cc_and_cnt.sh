#!/usr/bin/env bash
set -euo pipefail
p="$1"
s=$(date +%s)
for c in sqlite shell lua raddbg radbin lnk musl; do
  echo "=== cc p$p $c ==="
  REPS=13 "$HOME/buster-fast-bench/5965-agy/scripts/pair.sh" "$p" "$c"
done
echo "=== counters buster-wf-opt p0 ==="
for c in sqlite shell lua musl; do
  "$HOME/buster-fast-bench/5965-agy/scripts/counters.sh" buster-wf-opt "$c"
done
echo "=== counters buster-wf-cc p0 ==="
for c in sqlite shell lua raddbg radbin lnk musl; do
  "$HOME/buster-fast-bench/5965-agy/scripts/counters.sh" buster-wf-cc "$c"
done
echo "held $(($(date +%s) - s)) s"
