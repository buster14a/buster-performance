#!/usr/bin/env bash
# The huge-page-text experiment, a lock hold a corpus (buster#5673).
set -uo pipefail
cd "$HOME/buster-fast-bench/5673-claude"
for s in intx:2000 hello:1000 lvm:150 sqlite:30; do c=${s%%:*}; n=${s##*:}; echo "== $c thp $(date -u +%T)"; timeout 1500 ./lock.sh ./thp_run.sh "$c" "$n" 2>&1 | grep -v '^exclusive.sh: ' | tail -4; echo "rc=${PIPESTATUS[0]}"; done
echo "queue6 done $(date -u +%T)"
