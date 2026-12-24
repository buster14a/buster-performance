#!/usr/bin/env bash
set -euo pipefail
drv="$1"; shift
s=$(date +%s)
for c in "$@"; do
  "$HOME/buster-fast-bench/5965-agy/scripts/counters.sh" "$drv" "$c"
done
echo "held $(($(date +%s) - s)) s"
