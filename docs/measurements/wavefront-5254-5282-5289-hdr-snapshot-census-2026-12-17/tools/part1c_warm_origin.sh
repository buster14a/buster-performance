#!/usr/bin/env bash
set -euo pipefail

DIR="$HOME/buster-fast-bench/census-5254-5282-5289"
STOCK="$DIR/bin/buster-wf-cc"
WF="$DIR/bin/buster-wf"
WARM="$DIR/bin/wf_warm_hdr_probe"
CORP=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
RAD="$DIR/corpora/rad/raddebugger"
HDR="$DIR/corpora/rad/headers"
LUA_LIST="$DIR/corpora/lua33.list"
MUSL_LIST="$DIR/corpora/musl1336.list"
RES="$DIR/results"
TMP="/dev/shm/wf_5254_1c_$$"

mkdir -p "$RES" "$TMP/stock" "$TMP/warm" "$TMP/lua_s" "$TMP/lua_w" "$TMP/musl_s" "$TMP/musl_w"
trap 'rm -rf "$TMP"' EXIT

EXCL_ENV=(
  EXCLUSIVE_OWNER=agy-5254-census
  EXCLUSIVE_TITLE="Wavefront #5254/#5282/#5289 Part 1C warm origin PMU (CPU 2)"
  EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5254"
)

RAD_COMMON=(-O0 -c -w -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1
  -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 -nostdinc
  -I"$RAD/src" -I"$RAD/local" -I"$HDR/gui/freetype2" -I"$HDR/gui/libpng16"
  -isystem "$HDR/gui" -isystem "$HDR/clang" -isystem "$HDR/system")

MUSL_FLAGS=(-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700
  -I"$CORP/libc/musl/arch/x86_64" -I"$CORP/libc/musl/arch/generic" -I"$CORP/musl-generated/obj/src/internal"
  -I"$CORP/libc/musl/src/include" -I"$CORP/libc/musl/src/internal" -I"$CORP/musl-generated/obj/include"
  -I"$CORP/libc/musl/include")

LUA_FLAGS=(-w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX)

mapfile -t LUA_FILES < "$LUA_LIST"
mapfile -t MUSL_FILES < "$MUSL_LIST"

rm -f "$RES/warm_origin_all.tsv" "$RES/warm_origin_all.log" "$RES/stock_perf_stages.log" "$RES/warm_bit_identity.log"

# 1. Warm origin-split PMU + verify 100% SHA-256 byte-identity of wf_warm_hdr_probe vs stock buster-wf-cc
run_warm_origin_single() {
  local name="$1"; local reps="$2"; shift 2
  echo "=== WARM ORIGIN PMU [$name, reps=$reps] ===" | tee -a "$RES/warm_origin_all.log"
  env "${EXCL_ENV[@]}" ~/buster-fast-bench/exclusive.sh timeout -k 5 120 bash -c '
    set -euo pipefail
    STOCK="$1"; WARM="$2"; TMP="$3"; NAME="$4"; REPS="$5"; TSV="$6"; BID="$7"; shift 7
    echo "[pre] loadavg=$(cat /proc/loadavg)"
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6
    taskset -c 2 "$WARM" --reps "$REPS" --label "$NAME" --tsv "$TSV" "$@" -o "$TMP/warm/${NAME}.o"
    echo "[post] loadavg=$(cat /proc/loadavg)"
    # Verify byte-identical .o vs stock (re-run stock immediately after for __TIME__-safe lnk)
    taskset -c 2 "$STOCK" "$@" -o "$TMP/stock/${NAME}.o"
    if cmp -s "$TMP/stock/${NAME}.o" "$TMP/warm/${NAME}.o"; then
      h=$(sha256sum "$TMP/warm/${NAME}.o" | awk "{print \$1}")
      echo "WARM_BIT_ID OK: $NAME (sha256=$h)" | tee -a "$BID"
    else
      # lnk uses __TIME__, retry both back-to-back within the same second
      taskset -c 2 "$STOCK" "$@" -o "$TMP/stock/${NAME}.o"
      taskset -c 2 "$WARM" --reps 1 --label "${NAME}_chk" "$@" -o "$TMP/warm/${NAME}_chk.o" > /dev/null
      cmp -s "$TMP/stock/${NAME}.o" "$TMP/warm/${NAME}_chk.o"
      h=$(sha256sum "$TMP/warm/${NAME}_chk.o" | awk "{print \$1}")
      echo "WARM_BIT_ID OK (same-sec __TIME__ retry): $NAME (sha256=$h)" | tee -a "$BID"
    fi
  ' _ "$STOCK" "$WARM" "$TMP" "$name" "$reps" "$RES/warm_origin_all.tsv" "$RES/warm_bit_identity.log" "$@" 2>&1 | tee -a "$RES/warm_origin_all.log"
}

run_warm_origin_single stdio_main 25 -c "$DIR/stdio_main.c"
run_warm_origin_single sqlite3 5 -O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "$CORP/sqlite/sqlite3.c"
run_warm_origin_single shell 7 -O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I"$CORP/sqlite" "$CORP/sqlite/shell.c"
run_warm_origin_single raddbg 5 "${RAD_COMMON[@]}" -DBUILD_CLI=0 -DBUILD_TITLE_STRING_LITERAL='"raddbg"' "$RAD/src/raddbg/raddbg_main.c"
run_warm_origin_single radbin 5 "${RAD_COMMON[@]}" -DBUILD_CLI=1 -DBUILD_TITLE_STRING_LITERAL='"radbin"' "$RAD/src/radbin/radbin_main.c"
run_warm_origin_single lnk 5 "${RAD_COMMON[@]}" -DBUILD_CLI=1 -DBUILD_TITLE_STRING_LITERAL='"radlink"' "$RAD/src/linker/lnk.c"

echo "=== WARM ORIGIN PMU [lua33, reps=5] ===" | tee -a "$RES/warm_origin_all.log"
env "${EXCL_ENV[@]}" ~/buster-fast-bench/exclusive.sh timeout -k 5 120 bash -c '
  set -euo pipefail
  STOCK="$1"; WARM="$2"; TMP="$3"; LIST="$4"; TSV="$5"; BID="$6"
  mapfile -t FILES < "$LIST"
  echo "[pre] loadavg=$(cat /proc/loadavg)"
  ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6
  taskset -c 2 "$WARM" --reps 5 --label lua33 --tsv "$TSV" --out-dir "$TMP/lua_w" -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${FILES[@]}"
  echo "[post] loadavg=$(cat /proc/loadavg)"
  (cd "$TMP/lua_s" && taskset -c 2 "$STOCK" -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${FILES[@]}")
  for f in "${FILES[@]}"; do b=$(basename "$f" .c); cmp -s "$TMP/lua_s/${b}.o" "$TMP/lua_w/${b}.o"; done
  th=$( (cd "$TMP/lua_w" && sha256sum *.o | sort) | sha256sum | awk "{print \$1}" )
  echo "WARM_BIT_ID OK: lua33 (33/33, tree_sha256=$th)" | tee -a "$BID"
' _ "$STOCK" "$WARM" "$TMP" "$LUA_LIST" "$RES/warm_origin_all.tsv" "$RES/warm_bit_identity.log" 2>&1 | tee -a "$RES/warm_origin_all.log"

echo "=== WARM ORIGIN PMU [musl1336, reps=3] ===" | tee -a "$RES/warm_origin_all.log"
env "${EXCL_ENV[@]}" ~/buster-fast-bench/exclusive.sh timeout -k 5 180 bash -c '
  set -euo pipefail
  STOCK="$1"; WARM="$2"; TMP="$3"; LIST="$4"; TSV="$5"; BID="$6"; CORP="$7"
  mapfile -t FILES < "$LIST"
  FLAGS=(-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700
    -I"$CORP/libc/musl/arch/x86_64" -I"$CORP/libc/musl/arch/generic" -I"$CORP/musl-generated/obj/src/internal"
    -I"$CORP/libc/musl/src/include" -I"$CORP/libc/musl/src/internal" -I"$CORP/musl-generated/obj/include"
    -I"$CORP/libc/musl/include")
  echo "[pre] loadavg=$(cat /proc/loadavg)"
  ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6
  taskset -c 2 "$WARM" --reps 3 --label musl1336 --tsv "$TSV" --out-dir "$TMP/musl_w" "${FLAGS[@]}" -c "${FILES[@]}"
  echo "[post] loadavg=$(cat /proc/loadavg)"
  (cd "$TMP/musl_s" && taskset -c 2 "$STOCK" "${FLAGS[@]}" -c "${FILES[@]}")
  for f in "${FILES[@]}"; do b=$(basename "$f" .c); cmp -s "$TMP/musl_s/${b}.o" "$TMP/musl_w/${b}.o"; done
  th=$( (cd "$TMP/musl_w" && sha256sum *.o | sort) | sha256sum | awk "{print \$1}" )
  echo "WARM_BIT_ID OK: musl1336 (1336/1336, tree_sha256=$th)" | tee -a "$BID"
' _ "$STOCK" "$WARM" "$TMP" "$MUSL_LIST" "$RES/warm_origin_all.tsv" "$RES/warm_bit_identity.log" "$CORP" 2>&1 | tee -a "$RES/warm_origin_all.log"

# 2. Cross-check against stock buster-wf --perf-stages 5 on single-TU corpora
run_stock_ps() {
  local name="$1"; local reps="$2"; local src="$3"; shift 3
  echo "=== STOCK --perf-stages [$name, reps=$reps] ===" | tee -a "$RES/stock_perf_stages.log"
  env "${EXCL_ENV[@]}" ~/buster-fast-bench/exclusive.sh timeout -k 5 120 bash -c '
    set -euo pipefail
    WF="$1"; REPS="$2"; SRC="$3"; OUTO="$4"; shift 4
    echo "[pre] loadavg=$(cat /proc/loadavg)"
    taskset -c 2 "$WF" --perf-stages "$REPS" "$SRC" "$OUTO" "$@"
    echo "[post] loadavg=$(cat /proc/loadavg)"
  ' _ "$WF" "$reps" "$src" "$TMP/stock/ps_${name}.o" "$@" 2>&1 | tee -a "$RES/stock_perf_stages.log"
}

run_stock_ps stdio_main 25 "$DIR/stdio_main.c"
run_stock_ps sqlite3 5 "$CORP/sqlite/sqlite3.c" -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION
run_stock_ps shell 7 "$CORP/sqlite/shell.c" -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I"$CORP/sqlite"
run_stock_ps raddbg 5 "$RAD/src/raddbg/raddbg_main.c" -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 -nostdinc -I"$RAD/src" -I"$RAD/local" -I"$HDR/gui/freetype2" -I"$HDR/gui/libpng16" -isystem "$HDR/gui" -isystem "$HDR/clang" -isystem "$HDR/system" -DBUILD_CLI=0 -DBUILD_TITLE_STRING_LITERAL='"raddbg"'
run_stock_ps radbin 5 "$RAD/src/radbin/radbin_main.c" -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 -nostdinc -I"$RAD/src" -I"$RAD/local" -I"$HDR/gui/freetype2" -I"$HDR/gui/libpng16" -isystem "$HDR/gui" -isystem "$HDR/clang" -isystem "$HDR/system" -DBUILD_CLI=1 -DBUILD_TITLE_STRING_LITERAL='"radbin"'
run_stock_ps lnk 5 "$RAD/src/linker/lnk.c" -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 -nostdinc -I"$RAD/src" -I"$RAD/local" -I"$HDR/gui/freetype2" -I"$HDR/gui/libpng16" -isystem "$HDR/gui" -isystem "$HDR/clang" -isystem "$HDR/system" -DBUILD_CLI=1 -DBUILD_TITLE_STRING_LITERAL='"radlink"'

echo "PART 1C COMPLETE."
