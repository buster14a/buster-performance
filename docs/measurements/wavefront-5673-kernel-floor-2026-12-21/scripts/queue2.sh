#!/usr/bin/env bash
# Unit prices and process floors, a lock hold each (buster#5673).
set -uo pipefail
cd "$HOME/buster-fast-bench/5673-claude"
for i in 2 3 4; do echo "== kprice $i $(date -u +%T)"; timeout 1500 ./lock.sh ./kprice_run.sh $i 2>&1 | grep -v '^exclusive.sh: ' | tail -3; done
echo "== spawn $(date -u +%T)"; timeout 1500 ./lock.sh ./spawn_run.sh 2>&1 | grep -v '^exclusive.sh: ' | tail -40
echo "queue2 done $(date -u +%T)"
