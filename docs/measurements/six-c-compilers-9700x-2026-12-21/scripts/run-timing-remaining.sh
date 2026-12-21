#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
# Finish the remaining timing blocks after the fast block, in one bounded lock hold.
set -euo pipefail
root=${1:-/home/david/5707-ref}
R=$root
qual=$R/work/qual
timing=$R/work/timing
log=$R/work/timing-remaining.log
: > "$log"
test -f "$timing/raw/timing-fast.tsv"
test -f "$timing/raw/perf-fast.tsv"

script="
set -uo pipefail
R=$R
QUAL=$qual
TIMING=$timing
for spec in ctest-fresh:5:1 ctest-batch-matched:5:1 musl-fresh:3:1 musl-batch:3:1; do
    block=\${spec%%:*}
    rest=\${spec#*:}
    rounds=\${rest%%:*}
    warmups=\${rest##*:}
    bp=\"\$TIMING/plan-\$block.tsv\"
    out_t=\"\$TIMING/raw/timing-\$block.tsv\"
    out_p=\"\$TIMING/raw/perf-\$block.tsv\"
    find \"\$R/inputs/corpus/sqlite\" \"\$R/inputs/corpus/libc/musl/src\" \"\$R/inputs/corpus/libc/musl/include\" \"\$R/inputs/corpus/musl-generated\" \"\$R/inputs/lua/src\" \"\$R/inputs/c-testsuite/tests/single-exec\" \"\$R/inputs/raddebugger/src\" -type f -exec cat {} + > /dev/null 2>&1 || true
    while IFS= read -r path; do rm -f -- \"\$path\"; done < \"\$TIMING/outputs-\$block.txt\"
    \"\$R/bin/cellbench\" --plan \"\$bp\" --out \"\$out_t\" --cpu 2 --rounds \"\$rounds\" --warmups \"\$warmups\"
    timing_rc=\$?
    \"\$R/bin/cellbench\" --plan \"\$bp\" --out \"\$out_p\" --cpu 2 --rounds 1 --warmups 0 --perf
    perf_rc=\$?
    printf '=== block %s timing_rc=%s perf_rc=%s %s\\n' \"\$block\" \"\$timing_rc\" \"\$perf_rc\" \"\$(date -u +%FT%TZ)\"
    printf '%s %s %s %s %s\\n' \"\$block\" \"\$rounds\" \"\$timing_rc\" \"\$perf_rc\" \"\$(date -u +%FT%TZ)\" >> \"\$TIMING/blocks.tsv\"
done
: > \"\$TIMING/object-stats.tsv\"
while IFS=\$'\\t' read -r group row compiler mode tu_total tu_run bytes_total bytes_run workdir commands outputs; do
    [ -n \"\${group:-}\" ] || continue
    [ \"\$group\" = group ] && continue
    [ -f \"\$outputs\" ] || continue
    printf '%s\\t%s\\t%s\\t%s\\t%s\\t' \"\$group\" \"\$row\" \"\$compiler\" \"\$mode\" \"\$outputs\" >> \"\$TIMING/object-stats.tsv\"
    \"\$QUAL/validation/elfcheck\" \"\$outputs\" | tr \" \" \"\\t\" >> \"\$TIMING/object-stats.tsv\"
done < \"\$TIMING/plan.tsv\"
printf 'object-stats done %s\\n' \"\$(date -u +%FT%TZ)\"
"
printf '=== remaining timing+perf start %s\n' "$(date -u +%FT%TZ)" >> "$log"
status=0
EXCLUSIVE_OWNER=opencode-deepseek-5707 \
EXCLUSIVE_TITLE="Six-compiler single-thread reference remaining blocks on Ryzen 7 9700X (#5707)" \
EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5707" \
    "$HOME/buster-fast-bench/exclusive.sh" bash -c "$script" >> "$log" 2>&1 || status=$?
printf '=== remaining exit %s %s\n' "$status" "$(date -u +%FT%TZ)" >> "$log"
printf 'timing done %s remaining exit %s\n' "$(date -u +%FT%TZ)" "$status" > "$R/work/timing.done"
cat "$log"
