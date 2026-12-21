#!/usr/bin/env bash
# Touched memory with huge pages off, and warm compiles in one process; every step takes the lock itself (buster#5673).
set -uo pipefail
W=$HOME/buster-fast-bench/5673-claude
cd "$W"
run() { echo "== $* $(date -u +%T)"; timeout 1500 ./lock.sh ./warm.sh "$@" 2>&1 | grep -v '^exclusive.sh: ' | tail -5; echo "rc=${PIPESTATUS[0]}"; }
for c in intx hello lvm shell sqlite radbin lnk raddbg lua musl; do run "$c" smaps_thpoff; run "$c" stat_thpoff; done
for s in hello:400 lvm:100 shell:60 sqlite:40 radbin:30 lnk:30 raddbg:12; do c=${s%%:*}; n=${s##*:}; run "$c" warm_stat; run "$c" warm_strace; run "$c" warm_pf; run "$c" warm_prof "$n"; done
echo "queue3 done $(date -u +%T)"
