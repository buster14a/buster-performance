#!/usr/bin/env bash
set -euo pipefail

DIR="$HOME/buster-fast-bench/5320-agy"
STOCK="$DIR/bin/buster-wf-cc"
PROBE="$DIR/bin/buster-wf-census"
CORP=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
RAD="$HOME/buster-fast-bench/wf-ceiling-agy/corpora/rad/raddebugger"
HDR="$HOME/buster-fast-bench/wf-ceiling-agy/corpora/rad/headers"
LUA_LIST="$HOME/buster-fast-bench/wf-ceiling-agy/corpora/lua33.list"
MUSL_LIST="$HOME/buster-fast-bench/wf-ceiling-agy/corpora/musl1336.list"
RES="$DIR/results"
TMP=/dev/shm/wf_5320_census_$$

mkdir -p "$RES" "$TMP"
trap 'rm -rf "$TMP"' EXIT

EXCL_ENV=(
  EXCLUSIVE_OWNER=agy-5320
  EXCLUSIVE_TITLE="Wavefront #5320 Step 0 7-corpus census"
  EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5320"
)

run_one_single() {
  local name="$1"; shift
  local out_tsv="$RES/${name}.tsv"
  rm -f "$out_tsv"
  echo "=== CENSUS [$name] ==="
  env "${EXCL_ENV[@]}" ~/buster-fast-bench/exclusive.sh timeout -k 5 120 bash -c '
    set -euo pipefail
    STOCK="$1"; PROBE="$2"; TMP="$3"; NAME="$4"; OUT="$5"; shift 5
    echo "[pre] loadavg=$(cat /proc/loadavg)"
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6
    ok=0
    for try in 1 2; do
      rm -f "$OUT" "$TMP/${NAME}_s.o" "$TMP/${NAME}_p.o"
      "$STOCK" "$@" -o "$TMP/${NAME}_s.o"
      BUSTER_WF_CENSUS_5320_OUT="$OUT" "$PROBE" "$@" -o "$TMP/${NAME}_p.o"
      if cmp -s "$TMP/${NAME}_s.o" "$TMP/${NAME}_p.o"; then
        ok=1
        break
      fi
      echo "[retry $try] $NAME differed (possible __TIME__ tick)"
    done
    if [ "$ok" != 1 ]; then
      echo "BIT_ID FAIL: $NAME" >&2
      exit 1
    fi
    echo "BIT_ID OK: $NAME ($(stat -c%s "$TMP/${NAME}_s.o") B, sha256=$(sha256sum "$TMP/${NAME}_s.o" | awk "{print \$1}"))"
    echo "[post] loadavg=$(cat /proc/loadavg)"
  ' _ "$STOCK" "$PROBE" "$TMP" "$name" "$out_tsv" "$@"
}

run_one_single sqlite3 -O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "$CORP/sqlite/sqlite3.c"
run_one_single shell -O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I"$CORP/sqlite" "$CORP/sqlite/shell.c"
run_one_single raddbg -O0 -c -D_GNU_SOURCE -DBUILD_CLI=0 -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 -DBUILD_TITLE_STRING_LITERAL='"raddbg"' -I"$RAD/src" -I"$HDR/clang" -I"$HDR/gui" -I"$HDR/system" "$RAD/src/raddbg/raddbg_main.c"
run_one_single radbin -O0 -c -D_GNU_SOURCE -DBUILD_CLI=1 -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 -DBUILD_TITLE_STRING_LITERAL='"radbin"' -I"$RAD/src" -I"$HDR/clang" -I"$HDR/gui" -I"$HDR/system" "$RAD/src/radbin/radbin_main.c"
run_one_single lnk -O0 -c -D_GNU_SOURCE -DBUILD_CLI=1 -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 -DBUILD_TITLE_STRING_LITERAL='"radlink"' -I"$RAD/src" -I"$HDR/clang" -I"$HDR/gui" -I"$HDR/system" "$RAD/src/linker/lnk.c"

# Lua 33
echo "=== CENSUS [lua33] ==="
rm -f "$RES/lua33.tsv"
env "${EXCL_ENV[@]}" ~/buster-fast-bench/exclusive.sh timeout -k 5 120 bash -c '
  set -euo pipefail
  STOCK="$1"; PROBE="$2"; TMP="$3"; OUT="$4"; LIST="$5"
  mapfile -t FILES < "$LIST"
  mkdir -p "$TMP/lua_s" "$TMP/lua_p"
  echo "[pre] loadavg=$(cat /proc/loadavg)"
  (cd "$TMP/lua_s" && "$STOCK" -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${FILES[@]}")
  (cd "$TMP/lua_p" && BUSTER_WF_CENSUS_5320_OUT="$OUT" "$PROBE" --no-preamble-pool -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${FILES[@]}")
  diff -rq "$TMP/lua_s" "$TMP/lua_p"
  echo "BIT_ID OK: lua33 (${#FILES[@]} units)"
  echo "[post] loadavg=$(cat /proc/loadavg)"
' _ "$STOCK" "$PROBE" "$TMP" "$RES/lua33.tsv" "$LUA_LIST"

# musl 1,336
echo "=== CENSUS [musl1336] ==="
rm -f "$RES/musl1336.tsv"
env "${EXCL_ENV[@]}" ~/buster-fast-bench/exclusive.sh timeout -k 5 180 bash -c '
  set -euo pipefail
  STOCK="$1"; PROBE="$2"; TMP="$3"; OUT="$4"; LIST="$5"; CORP="$6"
  mapfile -t FILES < "$LIST"
  mkdir -p "$TMP/musl_s" "$TMP/musl_p"
  echo "[pre] loadavg=$(cat /proc/loadavg)"
  FLAGS=(-w -std=c99 -D_XOPEN_SOURCE=700
    -I"$CORP/libc/musl/arch/x86_64" -I"$CORP/libc/musl/arch/generic" -I"$CORP/musl-generated/obj/src/internal"
    -I"$CORP/libc/musl/src/include" -I"$CORP/libc/musl/src/internal" -I"$CORP/musl-generated/obj/include"
    -I"$CORP/libc/musl/include")
  (cd "$TMP/musl_s" && "$STOCK" "${FLAGS[@]}" -c "${FILES[@]}")
  (cd "$TMP/musl_p" && BUSTER_WF_CENSUS_5320_OUT="$OUT" "$PROBE" --no-preamble-pool "${FLAGS[@]}" -c "${FILES[@]}")
  diff -rq "$TMP/musl_s" "$TMP/musl_p"
  echo "BIT_ID OK: musl1336 (${#FILES[@]} units)"
  echo "[post] loadavg=$(cat /proc/loadavg)"
' _ "$STOCK" "$PROBE" "$TMP" "$RES/musl1336.tsv" "$MUSL_LIST" "$CORP"

echo "ALL 7 CORPORA CENSUS + BIT_ID COMPLETE."
