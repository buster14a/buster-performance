#!/usr/bin/env bash
# Function-level cycles:u profile of the warm compile loop on main, CPU 2.
set -euo pipefail
DIR=~/buster-fast-bench/5219-review-claude
W="$DIR/base/buster-wf"
CORP=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
RAD=~/buster-fast-bench/wf-ceiling-agy/corpora/rad/raddebugger
HDR=~/buster-fast-bench/wf-ceiling-agy/corpora/rad/headers
OUT=/dev/shm/wf_e1p_claude
mkdir -p "$OUT"
trap 'rm -rf "$OUT"' EXIT
which=${1:-sqlite}
reps=${2:-40}
case "$which" in
sqlite) ARGS=("$CORP/sqlite/sqlite3.c" -O0 -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION) ;;
shell) ARGS=("$CORP/sqlite/shell.c" -O0 -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I"$CORP/sqlite") ;;
raddbg) ARGS=("$RAD/src/raddbg/raddbg_main.c" -O0 -D_GNU_SOURCE -DBUILD_CLI=0 -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 '-DBUILD_TITLE_STRING_LITERAL="raddbg"' -I"$RAD/src" -I"$HDR/clang" -I"$HDR/gui" -I"$HDR/system") ;;
radbin) ARGS=("$RAD/src/radbin/radbin_main.c" -O0 -D_GNU_SOURCE -DBUILD_CLI=1 -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 '-DBUILD_TITLE_STRING_LITERAL="radbin"' -I"$RAD/src" -I"$HDR/clang" -I"$HDR/gui" -I"$HDR/system") ;;
lnk) ARGS=("$RAD/src/linker/lnk.c" -O0 -D_GNU_SOURCE -DBUILD_CLI=1 -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 '-DBUILD_TITLE_STRING_LITERAL="radlink"' -I"$RAD/src" -I"$HDR/clang" -I"$HDR/gui" -I"$HDR/system") ;;
esac
taskset -c 2 perf record -q -e cycles:u -c 100003 -o "$OUT/p.data" -- "$W" --bench-warm "$reps" "${ARGS[@]}" 2>&1 | tail -3
perf report -i "$OUT/p.data" --stdio --no-children --sort symbol --percent-limit 0.15 2>/dev/null > "$OUT/r.txt" || true; grep -E "^ +[0-9]" "$OUT/r.txt" | sed -n "1,110p"
