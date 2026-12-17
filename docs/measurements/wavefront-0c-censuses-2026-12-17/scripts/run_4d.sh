#!/usr/bin/env bash
set -euo pipefail

DIR="$HOME/buster-fast-bench/0c-censuses-agy"
BIN="$DIR/bin"
RES="$DIR/results/4d"
TMP="/dev/shm/wf_0c_4d_$$"
CORP=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
RAD="$HOME/buster-fast-bench/wf-ceiling-agy/corpora/rad/raddebugger"
HDR="$HOME/buster-fast-bench/wf-ceiling-agy/corpora/rad/headers"
LUA_LIST="$HOME/buster-fast-bench/wf-ceiling-agy/corpora/lua33.list"
MUSL_LIST="$HOME/buster-fast-bench/wf-ceiling-agy/corpora/musl1336.list"

mkdir -p "$RES" "$TMP"
trap 'rm -rf "$TMP"' EXIT

EXCL_ENV=(
  EXCLUSIVE_OWNER=agy-0c-censuses
  EXCLUSIVE_TITLE="Wavefront 0C Sub-Census 4D (#5274 7-corpus cold-call escape reason census)"
  EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5274"
)

STOCK="$BIN/buster-wf-cc"
P4D="$BIN/buster-wf-census4d"

SQ_FLAGS=(-O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION)
SH_FLAGS=(-O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I"$CORP/sqlite")
RAD_DBG_FLAGS=(-O0 -c -D_GNU_SOURCE -DBUILD_CLI=0 -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 -DBUILD_TITLE_STRING_LITERAL='"raddbg"' -I"$RAD/src" -I"$HDR/clang" -I"$HDR/gui" -I"$HDR/system")
RAD_BIN_FLAGS=(-O0 -c -D_GNU_SOURCE -DBUILD_CLI=1 -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 -DBUILD_TITLE_STRING_LITERAL='"radbin"' -I"$RAD/src" -I"$HDR/clang" -I"$HDR/gui" -I"$HDR/system")
RAD_LNK_FLAGS=(-O0 -c -D_GNU_SOURCE -DBUILD_CLI=1 -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 -DBUILD_TITLE_STRING_LITERAL='"radlink"' -I"$RAD/src" -I"$HDR/clang" -I"$HDR/gui" -I"$HDR/system")

run_4d_single() {
  local name="$1"; shift
  echo "=== 4D CENSUS [$name] ==="
  env "${EXCL_ENV[@]}" ~/buster-fast-bench/exclusive.sh timeout -k 5 120 bash -c '
    set -euo pipefail
    STOCK="$1"; P4D="$2"; TMP="$3"; RES="$4"; NAME="$5"; shift 5
    echo "[pre] loadavg=$(cat /proc/loadavg)"
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | awk "NR<=6"
    ok=0
    for try in 1 2; do
      rm -f "$TMP/${NAME}_s.o" "$TMP/${NAME}_p.o" "$RES/census_4d_${NAME}.tsv"
      taskset -c 2 "$STOCK" "$@" -o "$TMP/${NAME}_s.o"
      BUSTER_4D_OUT="$RES/census_4d_${NAME}.tsv" taskset -c 2 "$P4D" "$@" -o "$TMP/${NAME}_p.o"
      if cmp -s "$TMP/${NAME}_s.o" "$TMP/${NAME}_p.o"; then ok=1; break; fi
      echo "[retry $try] $NAME differed (possible __TIME__ tick)"
    done
    if [ "$ok" != 1 ]; then echo "BIT_ID FAIL: $NAME" >&2; exit 1; fi
    echo "BIT_ID OK: $NAME ($(stat -c%s "$TMP/${NAME}_s.o") B, sha256=$(sha256sum "$TMP/${NAME}_s.o" | awk "{print \$1}"))"
    echo "[post] loadavg=$(cat /proc/loadavg)"
  ' _ "$STOCK" "$P4D" "$TMP" "$RES" "$name" "$@" | tee "$RES/log_${name}.txt"
}

run_4d_single raddbg  "${RAD_DBG_FLAGS[@]}" "$RAD/src/raddbg/raddbg_main.c"
run_4d_single radbin  "${RAD_BIN_FLAGS[@]}" "$RAD/src/radbin/radbin_main.c"
run_4d_single lnk     "${RAD_LNK_FLAGS[@]}" "$RAD/src/linker/lnk.c"
run_4d_single sqlite3 "${SQ_FLAGS[@]}" "$CORP/sqlite/sqlite3.c"
run_4d_single shell   "${SH_FLAGS[@]}" "$CORP/sqlite/shell.c"

echo "=== 4D CENSUS [lua33] ==="
env "${EXCL_ENV[@]}" ~/buster-fast-bench/exclusive.sh timeout -k 5 120 bash -c '
  set -euo pipefail
  STOCK="$1"; P4D="$2"; TMP="$3"; RES="$4"; LIST="$5"
  mapfile -t FILES < "$LIST"
  mkdir -p "$TMP/lua_s" "$TMP/lua_p"
  echo "[pre] loadavg=$(cat /proc/loadavg)"
  ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | awk "NR<=6"
  (cd "$TMP/lua_s" && taskset -c 2 "$STOCK" -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${FILES[@]}")
  (cd "$TMP/lua_p" && BUSTER_4D_OUT="$RES/census_4d_lua33.tsv" taskset -c 2 "$P4D" -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${FILES[@]}")
  diff -rq "$TMP/lua_s" "$TMP/lua_p"
  echo "BIT_ID OK: lua33 (${#FILES[@]} units)"
  echo "[post] loadavg=$(cat /proc/loadavg)"
' _ "$STOCK" "$P4D" "$TMP" "$RES" "$LUA_LIST" | tee "$RES/log_lua33.txt"

echo "=== 4D CENSUS [musl1336] ==="
env "${EXCL_ENV[@]}" ~/buster-fast-bench/exclusive.sh timeout -k 5 180 bash -c '
  set -euo pipefail
  STOCK="$1"; P4D="$2"; TMP="$3"; RES="$4"; LIST="$5"; CORP="$6"
  mapfile -t FILES < "$LIST"
  mkdir -p "$TMP/musl_s" "$TMP/musl_p"
  FLAGS=(-w -std=c99 -D_XOPEN_SOURCE=700
    -I"$CORP/libc/musl/arch/x86_64" -I"$CORP/libc/musl/arch/generic" -I"$CORP/musl-generated/obj/src/internal"
    -I"$CORP/libc/musl/src/include" -I"$CORP/libc/musl/src/internal" -I"$CORP/musl-generated/obj/include"
    -I"$CORP/libc/musl/include")
  echo "[pre] loadavg=$(cat /proc/loadavg)"
  ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | awk "NR<=6"
  (cd "$TMP/musl_s" && taskset -c 2 "$STOCK" "${FLAGS[@]}" -c "${FILES[@]}")
  (cd "$TMP/musl_p" && BUSTER_4D_OUT="$RES/census_4d_musl1336.tsv" taskset -c 2 "$P4D" "${FLAGS[@]}" -c "${FILES[@]}")
  diff -rq "$TMP/musl_s" "$TMP/musl_p"
  echo "BIT_ID OK: musl1336 (${#FILES[@]} units)"
  echo "[post] loadavg=$(cat /proc/loadavg)"
' _ "$STOCK" "$P4D" "$TMP" "$RES" "$MUSL_LIST" "$CORP" | tee "$RES/log_musl1336.txt"

echo "=== 4D_ALL_DONE ==="
