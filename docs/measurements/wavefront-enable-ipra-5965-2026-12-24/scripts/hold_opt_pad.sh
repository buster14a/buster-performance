#!/usr/bin/env bash
set -euo pipefail
p="$1"
s=$(date +%s)
for c in sqlite shell lua musl; do
  echo "=== opt p$p $c ==="
  REPS=25 "$HOME/buster-fast-bench/5965-agy/scripts/optpair.sh" "$p" "$c"
done
echo "held $(($(date +%s) - s)) s"
