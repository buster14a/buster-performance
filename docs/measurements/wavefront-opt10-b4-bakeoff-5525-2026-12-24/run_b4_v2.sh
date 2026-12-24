#!/usr/bin/env bash
set -euo pipefail
DIR=~/buster-fast-bench/5525-antigravity
RES="$DIR/results"
rm -f "$DIR/bench_v2.rc"
trap 'rc=$?; echo "$rc" > "$DIR/bench_v2.rc"' EXIT

EXCLUSIVE_OWNER=antigravity-5525 \
EXCLUSIVE_TITLE="B4 bake-off hold 1 (4-event): cold core+aux perf" \
EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5525" \
~/buster-fast-bench/exclusive.sh timeout -k 5 115 "$DIR/bench_cold4.sh" > "$RES/hold1_v2.log" 2>&1

EXCLUSIVE_OWNER=antigravity-5525 \
EXCLUSIVE_TITLE="B4 bake-off hold 2a (4-event): warm pads 0/16 + aux" \
EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5525" \
~/buster-fast-bench/exclusive.sh timeout -k 5 115 "$DIR/bench_warm4.sh" "$RES/warm_core_0_16.tsv" 1 0 16 > "$RES/hold2a_v2.log" 2>&1

EXCLUSIVE_OWNER=antigravity-5525 \
EXCLUSIVE_TITLE="B4 bake-off hold 2b (4-event): warm pads 32/48" \
EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5525" \
~/buster-fast-bench/exclusive.sh timeout -k 5 115 "$DIR/bench_warm4.sh" "$RES/warm_core_32_48.tsv" 0 32 48 > "$RES/hold2b_v2.log" 2>&1
