#!/usr/bin/env bash
set -euo pipefail
DIR="$HOME/buster-fast-bench/census-5276-5245-5278-funcbody"
CORP="/var/lib/buster-9700x/corpora/preprocessor-391e729af658"
STAGED="$HOME/buster-fast-bench/census-5254-5282-5289/corpora"
RAD="$STAGED/rad/raddebugger"
HDR="$STAGED/rad/headers"
RADF=(-D_GNU_SOURCE -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 -I"$RAD/src" -I"$HDR/clang" -I"$HDR/gui" -I"$HDR/gui/freetype2" -I"$HDR/gui/libpng16" -I"$HDR/system")
BIN="$DIR/bin/buster-wf-stock-g"
TMP="/dev/shm/wf_ibs_deep"
rm -rf "$TMP"; mkdir -p "$TMP"
trap 'rm -rf "$TMP"' EXIT

run_one() {
  local name="$1"; shift
  local out="$DIR/out/perf_stock/${name}"
  taskset -c 2 perf record -q --raw-samples -e ibs_op/cnt_ctl=1/ -c 400000 -o "$TMP/${name}.data" -- "$@" >/dev/null
  local th
  th=$(perf report -D -i "$TMP/${name}.data" 2>/dev/null | grep -c "PERF_RECORD_THROTTLE" || true)
  printf "THROTTLE\t%s\tstock\tibs_op_deep_400k\t%s\n" "$name" "$th" > "$out/throttle_ibs.tsv"
  if [ "$th" != "0" ]; then echo "ERROR throttle=$th on $name" >&2; exit 1; fi
  perf report -D -i "$TMP/${name}.data" 2>/dev/null | python3 "$DIR/scripts/parse_ibs_op.py" "$BIN" "$out/ibs_op_pcs.tsv"
  echo "DONE $name th=$th"
}

run_one sqlite3 "$BIN" --bench-warm 320 "$CORP/sqlite/sqlite3.c" "$TMP/sq.o" -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION
run_one raddbg  "$BIN" --bench-warm 180  "$RAD/src/raddbg/raddbg_main.c" "$TMP/rad.o" "${RADF[@]}" -DBUILD_CLI=0 "-DBUILD_TITLE_STRING_LITERAL=\"raddbg\""
