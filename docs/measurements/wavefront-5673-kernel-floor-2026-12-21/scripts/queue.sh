#!/usr/bin/env bash
# The census queue: every step takes the lock for itself (buster#5673).
set -uo pipefail
W=$HOME/buster-fast-bench/5673-claude
cd "$W"
run() { echo "== $* $(date -u +%T)"; timeout 1500 ./lock.sh ./census.sh "$@" 2>&1 | grep -v '^exclusive.sh: ' | tail -5; echo "rc=${PIPESTATUS[0]}"; }
#        corpus  prof-runs
SPEC="intx:3000 hello:1000 lvm:300 shell:300 sqlite:200 radbin:150 lnk:150 raddbg:100 lua:200 musl:150"
for s in $SPEC; do c=${s%%:*}; run "$c" smoke; done
for s in $SPEC; do c=${s%%:*}; run "$c" stat_ow 15; run "$c" stat_fresh 15; done
for s in $SPEC; do c=${s%%:*}; run "$c" strace; run "$c" pf; run "$c" smaps; done
for s in $SPEC; do c=${s%%:*}; n=${s##*:}; run "$c" prof "$n"; run "$c" prof_fresh "$n"; done
echo "queue done $(date -u +%T)"
