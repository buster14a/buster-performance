#!/usr/bin/env bash
set -euo pipefail

DIR="$HOME/buster-fast-bench/5315-agy"
STOCK="$DIR/bin/buster-wf-cc-base"
CENSUS="$DIR/bin/buster-wf-census"
REPO="$DIR/repo"
ZF="$DIR/scripts/zerofill.py"
CORP=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
RAD="$HOME/buster-fast-bench/wf-ceiling-agy/corpora/rad/raddebugger"
HDR="$HOME/buster-fast-bench/wf-ceiling-agy/corpora/rad/headers"
LUA_LIST="$HOME/buster-fast-bench/wf-ceiling-agy/corpora/lua33.list"
MUSL_LIST="$HOME/buster-fast-bench/wf-ceiling-agy/corpora/musl1336.list"
RES="$DIR/results/census"
TMP="/dev/shm/wf_5315_census_$$"

mkdir -p "$RES" "$TMP"
trap 'rm -rf "$TMP"' EXIT

EXCL_ENV=(
  EXCLUSIVE_OWNER=agy-5315
  EXCLUSIVE_TITLE="Wavefront #5315 Phase A.2 9-target zero-fill census"
  EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5315"
)

run_single() {
  local name="$1"; shift
  local out_tsv="$RES/${name}.tsv"
  local zf_txt="$RES/${name}.zerofill.txt"
  rm -f "$out_tsv" "$zf_txt"
  echo "=== CENSUS [$name] ==="
  env "${EXCL_ENV[@]}" ~/buster-fast-bench/exclusive.sh timeout -k 5 120 bash -c '
    set -euo pipefail
    STOCK="$1"; CENSUS="$2"; ZF="$3"; TMP="$4"; NAME="$5"; OUT="$6"; ZFT="$7"; shift 7
    echo "[pre] loadavg=$(cat /proc/loadavg)"
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6
    "$STOCK" "$@" -o "$TMP/${NAME}_s.o"
    WF_CENSUS_5315_OUT="$OUT" "$CENSUS" "$@" -o "$TMP/${NAME}_c.o"
    if ! cmp -s "$TMP/${NAME}_s.o" "$TMP/${NAME}_c.o"; then
      rm -f "$OUT"
      "$STOCK" "$@" -o "$TMP/${NAME}_s.o"
      WF_CENSUS_5315_OUT="$OUT" "$CENSUS" "$@" -o "$TMP/${NAME}_c.o"
      cmp -s "$TMP/${NAME}_s.o" "$TMP/${NAME}_c.o" || echo "WARN: $NAME stock vs census differed"
    fi
    touch "$OUT"
    python3 "$ZF" 8 "$TMP/${NAME}_s.o" | tee "$ZFT"
    echo "[post] loadavg=$(cat /proc/loadavg)"
  ' _ "$STOCK" "$CENSUS" "$ZF" "$TMP" "$name" "$out_tsv" "$zf_txt" "$@"
}

run_single sqlite3 -O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "$CORP/sqlite/sqlite3.c"
run_single sqlite3_default -w -c -I"$CORP/sqlite" "$CORP/sqlite/sqlite3.c"
run_single shell -O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I"$CORP/sqlite" "$CORP/sqlite/shell.c"
run_single raddbg -O0 -c -D_GNU_SOURCE -DBUILD_CLI=0 -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 -DBUILD_TITLE_STRING_LITERAL='"raddbg"' -I"$RAD/src" -I"$HDR/clang" -I"$HDR/gui" -I"$HDR/system" "$RAD/src/raddbg/raddbg_main.c"
run_single radbin -O0 -c -D_GNU_SOURCE -DBUILD_CLI=1 -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 -DBUILD_TITLE_STRING_LITERAL='"radbin"' -I"$RAD/src" -I"$HDR/clang" -I"$HDR/gui" -I"$HDR/system" "$RAD/src/radbin/radbin_main.c"
run_single lnk -O0 -c -D_GNU_SOURCE -DBUILD_CLI=1 -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 -DBUILD_TITLE_STRING_LITERAL='"radlink"' -I"$RAD/src" -I"$HDR/clang" -I"$HDR/gui" -I"$HDR/system" "$RAD/src/linker/lnk.c"
run_single resources -w -c -I"$REPO/src" "$REPO/tests/arena/resources.c"
run_single campaign -w -c -I"$REPO/src" "$REPO/tests/ci/campaign.c"

echo "=== CENSUS [lua33] ==="
rm -f "$RES/lua33.tsv" "$RES/lua33.zerofill.txt"
env "${EXCL_ENV[@]}" ~/buster-fast-bench/exclusive.sh timeout -k 5 120 bash -c '
  set -euo pipefail
  STOCK="$1"; CENSUS="$2"; ZF="$3"; TMP="$4"; OUT="$5"; ZFT="$6"; LIST="$7"
  mapfile -t FILES < "$LIST"
  mkdir -p "$TMP/lua_s" "$TMP/lua_c"
  (cd "$TMP/lua_s" && "$STOCK" -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${FILES[@]}")
  (cd "$TMP/lua_c" && WF_CENSUS_5315_OUT="$OUT" "$CENSUS" --no-preamble-pool -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${FILES[@]}")
  touch "$OUT"
  python3 "$ZF" 8 "$TMP/lua_s"/*.o > "$ZFT"
  grep -v "runs of >= 8 stores: 0," "$ZFT" || echo "lua33: 0 runs >= 8 stores"
' _ "$STOCK" "$CENSUS" "$ZF" "$TMP" "$RES/lua33.tsv" "$RES/lua33.zerofill.txt" "$LUA_LIST"

echo "=== CENSUS [musl1336] ==="
rm -f "$RES/musl1336.tsv" "$RES/musl1336.zerofill.txt"
env "${EXCL_ENV[@]}" ~/buster-fast-bench/exclusive.sh timeout -k 5 180 bash -c '
  set -euo pipefail
  STOCK="$1"; CENSUS="$2"; ZF="$3"; TMP="$4"; OUT="$5"; ZFT="$6"; LIST="$7"; CORP="$8"
  mapfile -t FILES < "$LIST"
  mkdir -p "$TMP/musl_s" "$TMP/musl_c"
  FLAGS=(-w -std=c99 -D_XOPEN_SOURCE=700
    -I"$CORP/libc/musl/arch/x86_64" -I"$CORP/libc/musl/arch/generic" -I"$CORP/musl-generated/obj/src/internal"
    -I"$CORP/libc/musl/src/include" -I"$CORP/libc/musl/src/internal" -I"$CORP/musl-generated/obj/include"
    -I"$CORP/libc/musl/include")
  (cd "$TMP/musl_s" && "$STOCK" "${FLAGS[@]}" -c "${FILES[@]}")
  (cd "$TMP/musl_c" && WF_CENSUS_5315_OUT="$OUT" "$CENSUS" --no-preamble-pool "${FLAGS[@]}" -c "${FILES[@]}")
  touch "$OUT"
  python3 "$ZF" 8 "$TMP/musl_s"/*.o > "$ZFT"
  grep -v "runs of >= 8 stores: 0," "$ZFT" || echo "musl1336: 0 runs >= 8 stores"
' _ "$STOCK" "$CENSUS" "$ZF" "$TMP" "$RES/musl1336.tsv" "$RES/musl1336.zerofill.txt" "$MUSL_LIST" "$CORP"

echo "=== CENSUS COMPLETE ==="
