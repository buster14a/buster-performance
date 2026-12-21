#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
# Prepare and qualify every compiler/row pair on Benchpress, one bounded lock hold per block.
set -euo pipefail
root=${1:-/home/david/5707-ref}
R=$root
WORK=$R/work/qual
LOG=$R/work/qualification.log
rm -rf "$WORK"
mkdir -p "$WORK"
: > "$LOG"
BUSTER_COMMIT=$(git -C "$R/buster" rev-parse HEAD 2>/dev/null || echo unknown)
export BUSTER_COMMIT
bash "$R/scripts/make-manifests.sh" "$R" > "$R/work/manifest-stdout.txt"
bash "$R/scripts/make-commands.sh" "$R" "$WORK" > "$R/work/qual-make.log"
python3 - "$WORK/plan.tsv" "$WORK" <<'PY'
import sys
src, out = sys.argv[1], sys.argv[2]
lines = open(src).read().splitlines()
header, rows = lines[0], lines[1:]
groups = {
    "part1": lambda r: r[1] in {"sqlite3", "shell", "raddbg", "raddbg_server", "radbin", "lnk", "metagen", "lua33"},
    "part2": lambda r: r[1] == "ctest220",
    "part3": lambda r: r[1] == "musl1336" and r[2] not in {"cuik", "lance"},
    "part4": lambda r: r[1] == "musl1336" and r[2] == "cuik",
    "part5": lambda r: r[1] == "musl1336" and r[2] == "lance",
}
for name, pred in groups.items():
    with open(f"{out}/plan-{name}.tsv", "w") as f:
        f.write(header + "\n")
        for line in rows:
            fields = line.split("\t")
            if pred(fields):
                f.write(line + "\n")
PY
for part in part1 part2 part3 part4 part5; do
    printf '=== %s %s\n' "$part" "$(date -u +%FT%TZ)" >> "$LOG"
    status=0
    EXCLUSIVE_OWNER=opencode-deepseek-5707 \
    EXCLUSIVE_TITLE="Six-compiler reference qualification on Ryzen 7 9700X (#5707)" \
    EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5707" \
        "$HOME/buster-fast-bench/exclusive.sh" bash "$R/scripts/qualify.sh" "$R" "$WORK" "$WORK/plan-$part.tsv" >> "$LOG" 2>&1 || status=$?
    printf '=== %s exit %s %s\n' "$part" "$status" "$(date -u +%FT%TZ)" >> "$LOG"
done
status=0
EXCLUSIVE_OWNER=opencode-deepseek-5707 \
EXCLUSIVE_TITLE="Six-compiler reference validation on Ryzen 7 9700X (#5707)" \
EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5707" \
    "$HOME/buster-fast-bench/exclusive.sh" bash "$R/scripts/validate.sh" "$R" "$WORK" > "$R/work/validation.log" 2>&1 || status=$?
printf '=== validation exit %s %s\n' "$status" "$(date -u +%FT%TZ)" >> "$LOG"
printf 'qualification done %s validation exit %s\n' "$(date -u +%FT%TZ)" "$status" > "$R/work/qualification.done"
cat "$LOG"
cat "$R/work/validation.log"
