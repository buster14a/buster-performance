#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# buster#4388: pooled walls per condition and sentinel over every round (walls.c, built beside this script as walls),
# then each round's median, p90/median, max/median and runs over twice the median, and the /proc/vmstat deltas per
# condition summed over the rounds (compaction stalls, collapses made and failed, pages migrated). The captures may be
# xz-compressed (CAPTURE.txt.xz).
#   tally.sh AB_DIR
set -uo pipefail
ab=$1
here=$(cd "$(dirname "$0")" && pwd)
pooled=$(mktemp -d)
for s in lua sqlite; do
    for c in base fix base-helper0 fix-helper0; do
        xzcat -f "$ab"/round-*/"$c-$s.txt"* > "$pooled/$c-$s.txt"
    done
done
(cd "$pooled" && "$here/walls" base-lua.txt fix-lua.txt base-helper0-lua.txt fix-helper0-lua.txt base-sqlite.txt fix-sqlite.txt base-helper0-sqlite.txt fix-helper0-sqlite.txt)
rm -rf -- "$pooled"
echo
echo "per round: median/p90 over median/max over median/runs over twice the median"
for s in lua sqlite; do
    for c in base fix base-helper0 fix-helper0; do
        printf '%-20s' "$c-$s"
        for d in "$ab"/round-*/; do
            "$here/walls" <(xzcat -f "$d$c-$s.txt"*) | awk 'NR==2 {printf " %6.3f/%5.2f/%5.1f/%3d", $3, $7, $8, $9}'
        done
        echo
    done
done
echo
echo "vmstat deltas summed over rounds: compact_stall thp_collapse_alloc thp_collapse_alloc_failed pgmigrate_success"
for s in lua sqlite; do
    for c in base fix base-helper0 fix-helper0; do
        cat "$ab"/round-*/"$c-$s.vm" | awk -v name="$c-$s" '
            /^before/ { for (i = 2; i < NF; i += 2) b[$i] = $(i + 1) }
            /^after/ { for (i = 2; i < NF; i += 2) { a = $(i + 1); d[$i] += a - b[$i] } }
            END { printf "%-20s %8d %8d %8d %12d\n", name, d["compact_stall"], d["thp_collapse_alloc"], d["thp_collapse_alloc_failed"], d["pgmigrate_success"] }'
    done
done
