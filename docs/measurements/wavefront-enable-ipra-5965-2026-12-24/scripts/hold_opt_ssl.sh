#!/usr/bin/env bash
set -euo pipefail
s=$(date +%s)
for p in "$@"; do
  for c in sqlite shell lua; do
    echo "=== opt p$p $c ==="
    REPS=25 "$HOME/buster-fast-bench/5965-agy/scripts/optpair.sh" "$p" "$c"
  done
done
echo "held $(($(date +%s) - s)) s"
