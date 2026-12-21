#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
# Run the fast portfolio block (SQLite, Lua, RAD, matched Lua) timing and perf passes, then leave the lock.
set -euo pipefail
root=${1:-/home/david/5707-ref}
R=$root
timing=$R/work/timing
log=$R/work/timing-fast.log
block=fast
rounds=${FAST_ROUNDS:-5}
warmups=${FAST_WARMUPS:-1}
: > "$log"
test -f "$timing/plan-$block.tsv"
script="
set -uo pipefail
R=$R
TIMING=$timing
block=$block
rounds=$rounds
warmups=$warmups
find \"\$R/inputs/corpus/sqlite\" \"\$R/inputs/corpus/libc/musl/src\" \"\$R/inputs/corpus/libc/musl/include\" \"\$R/inputs/corpus/musl-generated\" \"\$R/inputs/lua/src\" \"\$R/inputs/c-testsuite/tests/single-exec\" \"\$R/inputs/raddebugger/src\" -type f -exec cat {} + > /dev/null 2>&1 || true
while IFS= read -r path; do rm -f -- \"\$path\"; done < \"\$TIMING/outputs-\$block.txt\"
rm -f \"\$TIMING/raw/timing-\$block.tsv\" \"\$TIMING/raw/perf-\$block.tsv\"
\"\$R/bin/cellbench\" --plan \"\$TIMING/plan-\$block.tsv\" --out \"\$TIMING/raw/timing-\$block.tsv\" --cpu 2 --rounds \"\$rounds\" --warmups \"\$warmups\"
timing_rc=\$?
\"\$R/bin/cellbench\" --plan \"\$TIMING/plan-\$block.tsv\" --out \"\$TIMING/raw/perf-\$block.tsv\" --cpu 2 --rounds 1 --warmups 0 --perf
perf_rc=\$?
printf '=== block %s timing_rc=%s perf_rc=%s %s\\n' \"\$block\" \"\$timing_rc\" \"\$perf_rc\" \"\$(date -u +%FT%TZ)\"
printf '%s %s %s %s %s\\n' \"\$block\" \"\$rounds\" \"\$timing_rc\" \"\$perf_rc\" \"\$(date -u +%FT%TZ)\" >> \"\$TIMING/blocks.tsv\"
if [ \"\$timing_rc\" -ne 0 ]; then exit \"\$timing_rc\"; fi
exit \"\$perf_rc\"
"
status=0
EXCLUSIVE_OWNER=opencode-deepseek-5707 \
EXCLUSIVE_TITLE="Six-compiler single-thread reference fast on Ryzen 7 9700X (#5707)" \
EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5707" \
    "$HOME/buster-fast-bench/exclusive.sh" bash -c "$script" >> "$log" 2>&1 || status=$?
printf '=== fast exit %s %s\n' "$status" "$(date -u +%FT%TZ)" >> "$log"
printf '%s\n' "$status" > "$R/work/timing-fast.status"
cat "$log"
exit "$status"
