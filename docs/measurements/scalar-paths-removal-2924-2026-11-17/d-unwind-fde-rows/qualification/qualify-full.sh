#!/usr/bin/env bash
set -euo pipefail

case_dir="$(cd "$(dirname -- "$0")" && pwd)"
lock="$HOME/buster-fast-bench/exclusive.sh"
export EXCLUSIVE_OWNER=Codex-3454-producer
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3454#issuecomment-7447771371
cd "$case_dir"
mkdir -p records

function run_locked()
{
    local label="$1" title="$2" time="$3" rc=0
    shift 3
    EXCLUSIVE_TITLE="$title" "$lock" timeout -k 10 "$time" "$@" > "records/$label.log" 2>&1 || rc=$?
    printf '%s\n' "$rc" > "records/$label.status"
    return "$rc"
}

run_locked build 'Build exact producer unwind candidate from 3866c56df' 480 bash build-head.sh
pids=()
run_locked unwind 'Cross-check producer unwind in native GDB and perf' 120 bash test-suite.sh test-unwind &
pids+=("$!")
run_locked emitted 'Cross-check producer frames with native GDB' 120 bash test-suite.sh test-emitted-code &
pids+=("$!")
run_locked probe 'Compare real Tier 1 probe object and independent CFI decoding' 60 bash compare-probe.sh &
pids+=("$!")
run_locked compile-probe 'Time complete Tier 1 compilations of probe-heavy translation unit with independent controls' 120 bash measure-compile.sh probe-many.c &
pids+=("$!")
run_locked compile-corpus 'Time complete Tier 1 compilations of the ordinary corpus with independent controls' 120 bash measure-compile.sh compiler-corpus.c &
pids+=("$!")
result=0
for pid in "${pids[@]}"; do
    wait "$pid" || result=1
done
exit "$result"
