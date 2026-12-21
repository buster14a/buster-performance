#!/usr/bin/env bash
set -uo pipefail
cd "$HOME/buster-fast-bench/5673-claude"
for c in intx hello lvm shell sqlite radbin lnk raddbg lua musl; do echo "== $c aslr $(date -u +%T)"; timeout 1500 ./lock.sh ./aslr.sh "$c" 2>&1 | grep -v '^exclusive.sh: ' | tail -4; done
echo "queue4 done $(date -u +%T)"
