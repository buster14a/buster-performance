#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
# Run the selected timing and perf-counter blocks on Benchpress, each in its own bounded lock hold.
set -euo pipefail
root=${1:-/home/david/5707-ref}
R=$root
qual=$R/work/qual
timing=$R/work/timing
log=$R/work/timing.log
rm -rf "$timing"
mkdir -p "$timing/raw" "$timing/logs"
: > "$log"

bash "$R/scripts/make-manifests.sh" "$R" > "$R/work/manifest-stdout.txt"
bash "$R/scripts/make-selection.sh" "$R" "$qual" "$timing" >> "$log" 2>&1

python3 - "$timing/plan.tsv" "$timing" <<'PY'
import sys, os
src, out = sys.argv[1], sys.argv[2]
lines = open(src).read().splitlines()
header, rows = lines[0], lines[1:]
def block_of(fields):
    group, row, compiler, mode = fields[0], fields[1], fields[2], fields[3]
    if group.startswith("matched-lua") or row in {"sqlite3", "shell", "lua33", "raddbg", "raddbg_server", "radbin", "lnk", "metagen"}:
        return "fast"
    if row == "ctest220" and group == "headline" and mode == "fresh":
        return "ctest-fresh"
    if (row == "ctest220" and group == "headline" and mode == "batch") or group in {"matched-ctest220", "matched-musl1336"}:
        return "ctest-batch-matched"
    if row == "musl1336" and group == "headline" and mode == "fresh":
        return "musl-fresh"
    if row == "musl1336" and group == "headline" and mode == "batch":
        return "musl-batch"
    raise SystemExit("unclassified plan row: " + "\t".join(fields))
blocks = {}
for line in rows:
    fields = line.split("\t")
    blocks.setdefault(block_of(fields), []).append((line, fields))
for name, items in blocks.items():
    with open(f"{out}/plan-{name}.tsv", "w") as f:
        f.write(header + "\n")
        for line, _ in items:
            f.write(line + "\n")
    with open(f"{out}/outputs-{name}.txt", "w") as f:
        for _, fields in items:
            for path in open(fields[10]).read().splitlines():
                f.write(path + "\n")
    print(name, len(items))
PY

run_block()
{
    local block=$1 rounds=$2 warmups=$3 status=0
    local bp=$timing/plan-$block.tsv
    local out_t=$timing/raw/timing-$block.tsv
    local out_p=$timing/raw/perf-$block.tsv
    test -f "$bp"
    local script="
set -uo pipefail
R=$R
find \"\$R/inputs/corpus/sqlite\" \"\$R/inputs/corpus/libc/musl/src\" \"\$R/inputs/corpus/libc/musl/include\" \"\$R/inputs/corpus/musl-generated\" \"\$R/inputs/lua/src\" \"\$R/inputs/c-testsuite/tests/single-exec\" \"\$R/inputs/raddebugger/src\" -type f -exec cat {} + > /dev/null 2>&1 || true
while IFS= read -r path; do rm -f -- \"\$path\"; done < \"$timing/outputs-$block.txt\"
\"\$R/bin/cellbench\" --plan \"$bp\" --out \"$out_t\" --cpu 2 --rounds $rounds --warmups $warmups
timing_rc=\$?
\"\$R/bin/cellbench\" --plan \"$bp\" --out \"$out_p\" --cpu 2 --rounds 1 --warmups 0 --perf
perf_rc=\$?
printf 'timing_rc=%s perf_rc=%s\n' \"\$timing_rc\" \"\$perf_rc\"
printf '%s %s %s %s %s\n' \"$block\" \"$rounds\" \"\$timing_rc\" \"\$perf_rc\" \"\$(date -u +%FT%TZ)\" >> \"$timing/blocks.tsv\"
if [ \"\$timing_rc\" -ne 0 ]; then exit \"\$timing_rc\"; fi
exit \"\$perf_rc\"
"
    printf '=== block %s timing+perf %s\n' "$block" "$(date -u +%FT%TZ)" >> "$log"
    EXCLUSIVE_OWNER=opencode-deepseek-5707 \
    EXCLUSIVE_TITLE="Six-compiler single-thread reference $block on Ryzen 7 9700X (#5707)" \
    EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5707" \
        "$HOME/buster-fast-bench/exclusive.sh" bash -c "$script" > "$timing/logs/$block.log" 2>&1 || status=$?
    printf '=== block %s exit %s %s\n' "$block" "$status" "$(date -u +%FT%TZ)" >> "$log"
    cat "$timing/logs/$block.log" >> "$log"
}

: > "$timing/blocks.tsv"
[ -f "$timing/plan-fast.tsv" ] && run_block fast 5 1
[ -f "$timing/plan-ctest-fresh.tsv" ] && run_block ctest-fresh 5 1
[ -f "$timing/plan-ctest-batch-matched.tsv" ] && run_block ctest-batch-matched 5 1
[ -f "$timing/plan-musl-fresh.tsv" ] && run_block musl-fresh 3 1
[ -f "$timing/plan-musl-batch.tsv" ] && run_block musl-batch 3 1

status=0
EXCLUSIVE_OWNER=opencode-deepseek-5707 \
EXCLUSIVE_TITLE="Six-compiler reference object inventory on Ryzen 7 9700X (#5707)" \
EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5707" \
    "$HOME/buster-fast-bench/exclusive.sh" bash -c "
set -euo pipefail
R=$R
: > \"$timing/object-stats.tsv\"
if [ -x \"$qual/validation/elfcheck\" ]; then
    while IFS=\$'\\t' read -r group row compiler mode tu_total tu_run bytes_total bytes_run workdir commands outputs; do
        [ -n \"\${group:-}\" ] || continue
        [ \"\$group\" = group ] && continue
        [ -f \"\$outputs\" ] || continue
        printf '%s\\t%s\\t%s\\t%s\\t%s\\t' \"\$group\" \"\$row\" \"\$compiler\" \"\$mode\" \"\$outputs\" >> \"$timing/object-stats.tsv\"
        \"$qual/validation/elfcheck\" \"\$outputs\" | tr \" \" \"\\t\" >> \"$timing/object-stats.tsv\"
    done < \"$timing/plan.tsv\"
fi
" > "$timing/logs/object-stats.log" 2>&1 || status=$?
printf 'object-stats exit %s\n' "$status" >> "$log"
printf 'timing done %s\n' "$(date -u +%FT%TZ)" > "$R/work/timing.done"
cat "$log"
