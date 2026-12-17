#!/usr/bin/env bash
# E1: non-multiplexed per-stage counters on main (c4a534a1), CPU 2.
set -euo pipefail
DIR=~/buster-fast-bench/5219-review-claude
W="$DIR/base/buster-wf"
CORP=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
RAD=~/buster-fast-bench/wf-ceiling-agy/corpora/rad/raddebugger
HDR=~/buster-fast-bench/wf-ceiling-agy/corpora/rad/headers
OUT=/dev/shm/wf_e1_claude
mkdir -p "$OUT"
trap 'rm -rf "$OUT"' EXIT
which=${1:-sqlite}
case "$which" in
sqlite) taskset -c 2 "$W" --perf-stages 5 "$CORP/sqlite/sqlite3.c" "$OUT/o.o" -O0 -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION ;;
shell) taskset -c 2 "$W" --perf-stages 5 "$CORP/sqlite/shell.c" "$OUT/o.o" -O0 -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I"$CORP/sqlite" ;;
raddbg) taskset -c 2 "$W" --perf-stages 5 "$RAD/src/raddbg/raddbg_main.c" "$OUT/o.o" -O0 -D_GNU_SOURCE -DBUILD_CLI=0 -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 '-DBUILD_TITLE_STRING_LITERAL="raddbg"' -I"$RAD/src" -I"$HDR/clang" -I"$HDR/gui" -I"$HDR/system" ;;
radbin) taskset -c 2 "$W" --perf-stages 5 "$RAD/src/radbin/radbin_main.c" "$OUT/o.o" -O0 -D_GNU_SOURCE -DBUILD_CLI=1 -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 '-DBUILD_TITLE_STRING_LITERAL="radbin"' -I"$RAD/src" -I"$HDR/clang" -I"$HDR/gui" -I"$HDR/system" ;;
lnk) taskset -c 2 "$W" --perf-stages 5 "$RAD/src/linker/lnk.c" "$OUT/o.o" -O0 -D_GNU_SOURCE -DBUILD_CLI=1 -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 '-DBUILD_TITLE_STRING_LITERAL="radlink"' -I"$RAD/src" -I"$HDR/clang" -I"$HDR/gui" -I"$HDR/system" ;;
esac
