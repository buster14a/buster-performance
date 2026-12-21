#!/usr/bin/env bash
# The whole-core queue: every step takes the lock for itself (buster#5673).
set -uo pipefail
W=$HOME/buster-fast-bench/5673-claude
cd "$W"
run() { echo "== $* $(date -u +%T)"; timeout 1500 ./lock.sh ./cw.sh "$@" 2>&1 | grep -v '^exclusive.sh: ' | tail -5; echo "rc=${PIPESTATUS[0]}"; }
#     corpus:stat-runs:prof-runs:warm-reps
SPEC="base:5000:20000:0 intx:2000:5000:0 hello:1000:2000:400 lvm:150:300:100 shell:80:200:60 sqlite:30:120:40 radbin:30:100:30 lnk:25:100:30 raddbg:10:40:12 lua:40:120:0 musl:12:40:0"
for s in $SPEC; do IFS=: read -r c ns np nw <<< "$s"; run "$c" cw_stat "$ns"; done
for s in $SPEC; do IFS=: read -r c ns np nw <<< "$s"; run "$c" cw_prof "$np"; done
for s in $SPEC; do IFS=: read -r c ns np nw <<< "$s"; if [ "$nw" != 0 ]; then run "$c" cw_warm "$nw"; fi; done
echo "queue5 done $(date -u +%T)"
