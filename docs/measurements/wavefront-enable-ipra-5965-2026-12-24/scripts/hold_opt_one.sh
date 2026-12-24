#!/usr/bin/env bash
set -euo pipefail
p="$1"; c="$2"
s=$(date +%s)
echo "=== opt p$p $c ==="
REPS=25 "$HOME/buster-fast-bench/5965-agy/scripts/optpair.sh" "$p" "$c"
echo "held $(($(date +%s) - s)) s"
