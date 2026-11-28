#!/bin/bash
# sim.sh SPINE_SIM STRETCHES.tsv: census/spine_sim over sqlite3.c's stretches, with the per-unit costs this record's
# README derives from docs/direct-path-redesign.md's budget (main cc7d4ffb, the 9700X at 5.5 GHz): an estimate.
set -euo pipefail
sim=$1; stretches=$2
slow() { case $1 in 1) echo 1.0 ;; 2) echo 1.026 ;; 4) echo 1.077 ;; 8) echo 1.27 ;; esac; }
echo "# today's costs: 441 cycles a directive, skipped groups by pass A (0 on the spine), 15.0 K a header's push, 31.3 a stream token"
for target in 4096 16384 32768 65536; do
    for lanes in 1 2 4 8; do "$sim" "$stretches" sqlite "$target" "$lanes" 441 0 15000 31.3 "$(slow "$lanes")"; done
done
echo "# the plan's: 221 a directive, 8.7 K a push, 26.4 a stream token"
for target in 16384 32768; do
    for lanes in 1 2 4 8; do "$sim" "$stretches" sqlite "$target" "$lanes" 221 0 8700 26.4 "$(slow "$lanes")"; done
done
