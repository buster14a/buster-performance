#!/usr/bin/env bash
set -euo pipefail
p="$1"
s=$(date +%s)
for c in sqlite shell lua raddbg radbin lnk musl; do
  echo "=== cc p$p $c ==="
  REPS=13 "$HOME/buster-fast-bench/5965-agy/scripts/pair.sh" "$p" "$c"
done
echo "held $(($(date +%s) - s)) s"
