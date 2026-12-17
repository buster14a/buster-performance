#!/usr/bin/env bash
# stages.sh CORPUS: buster-wf --perf-stages 7 for base and head (sqlite, raddbg), CPU 2. Run under lock.sh.
set -euo pipefail
DIR=~/buster-fast-bench/5331-claude
CORP=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
RAD=~/buster-fast-bench/wf-ceiling-agy/corpora/rad/raddebugger
HDR=~/buster-fast-bench/wf-ceiling-agy/corpora/rad/headers
OUT=/dev/shm/wf5317s_claude
mkdir -p "$OUT"; trap 'rm -rf "$OUT"' EXIT
c="$1"
for arm in base new; do
  W="$DIR/bin_$arm/buster-wf"
  echo "=== stages $c $arm $(date -u +%FT%TZ) loadavg: $(cat /proc/loadavg)"
  case "$c" in
  sqlite) taskset -c 2 "$W" --perf-stages 7 "$CORP/sqlite/sqlite3.c" "$OUT/o.o" -O0 -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION ;;
  raddbg) taskset -c 2 "$W" --perf-stages 7 "$RAD/src/raddbg/raddbg_main.c" "$OUT/o.o" -O0 -D_GNU_SOURCE -DBUILD_CLI=0 -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 '-DBUILD_TITLE_STRING_LITERAL="raddbg"' -I"$RAD/src" -I"$HDR/clang" -I"$HDR/gui" -I"$HDR/gui/freetype2" -I"$HDR/gui/libpng16" -I"$HDR/system" ;;
  esac
done
