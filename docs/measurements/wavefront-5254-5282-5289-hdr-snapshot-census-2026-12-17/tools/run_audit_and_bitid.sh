#!/usr/bin/env bash
set -euo pipefail

DIR="$HOME/buster-fast-bench/census-5254-5282-5289"
STOCK="$DIR/bin/buster-wf-cc"
PROBE="$DIR/bin/buster-wf-cc-hdr-probe"
CORP=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
RAD="$HOME/buster-fast-bench/wf-ceiling-agy/corpora/rad/raddebugger"
HDR="$HOME/buster-fast-bench/wf-ceiling-agy/corpora/rad/headers"
LUA_LIST="$HOME/buster-fast-bench/wf-ceiling-agy/corpora/lua33.list"
MUSL_LIST="$HOME/buster-fast-bench/wf-ceiling-agy/corpora/musl1336.list"
RES="$DIR/results"
TMP="/dev/shm/wf_5254_audit_$$"

mkdir -p "$RES" "$RES/hdrlists" "$TMP"
trap 'rm -rf "$TMP"' EXIT

EXCL_ENV=(
  EXCLUSIVE_OWNER=agy-5254-census
  EXCLUSIVE_TITLE="Wavefront #5254/#5282/#5289 audit + SHA-256 bit-identity"
  EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5254"
)

rm -f "$RES/audit_single.tsv" "$RES/audit_lua33.tsv" "$RES/audit_musl1336.tsv" "$RES/bit_identity.log"
rm -f "$RES/hdrlists"/*.tsv

run_single_audit() {
  local name="$1"; shift
  echo "=== AUDIT + BIT_ID [$name] ==="
  env "${EXCL_ENV[@]}" ~/buster-fast-bench/exclusive.sh timeout -k 5 120 bash -c '
    set -euo pipefail
    STOCK="$1"; PROBE="$2"; TMP="$3"; NAME="$4"; RES="$5"; shift 5
    echo "[pre] loadavg=$(cat /proc/loadavg)"
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6
    ok=0
    for try in 1 2 3; do
      rm -f "$TMP/${NAME}_s.o" "$TMP/${NAME}_p.o" "$TMP/${NAME}_aud.tsv" "$TMP/${NAME}_hdr.tsv"
      taskset -c 2 "$STOCK" "$@" -o "$TMP/${NAME}_s.o"
      taskset -c 2 "$PROBE" --probe-audit "$TMP/${NAME}_aud.tsv" --probe-hdrlist "$TMP/${NAME}_hdr.tsv" --probe-label "$NAME" "$@" -o "$TMP/${NAME}_p.o"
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
    sha=$(sha256sum "$TMP/${NAME}_s.o" | awk "{print \$1}")
    sz=$(stat -c%s "$TMP/${NAME}_s.o")
    echo "BIT_ID OK: $NAME ($sz B, sha256=$sha)" | tee -a "$RES/bit_identity.log"
    if [ ! -f "$RES/audit_single.tsv" ]; then
      cat "$TMP/${NAME}_aud.tsv" > "$RES/audit_single.tsv"
    else
      tail -n +2 "$TMP/${NAME}_aud.tsv" >> "$RES/audit_single.tsv"
    fi
    cp "$TMP/${NAME}_hdr.tsv" "$RES/hdrlists/${NAME}.tsv"
    echo "[post] loadavg=$(cat /proc/loadavg)"
  ' _ "$STOCK" "$PROBE" "$TMP" "$name" "$RES" "$@"
}

RAD_COMMON=(-O0 -c -w -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1
  -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 -nostdinc
  -I"$RAD/src" -I"$RAD/local" -I"$HDR/gui/freetype2" -I"$HDR/gui/libpng16"
  -isystem "$HDR/gui" -isystem "$HDR/clang" -isystem "$HDR/system")

run_single_audit stdio_main -c "$DIR/stdio_main.c"
run_single_audit sqlite3 -O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "$CORP/sqlite/sqlite3.c"
run_single_audit shell -O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I"$CORP/sqlite" "$CORP/sqlite/shell.c"
run_single_audit raddbg "${RAD_COMMON[@]}" -DBUILD_CLI=0 -DBUILD_TITLE_STRING_LITERAL='"raddbg"' "$RAD/src/raddbg/raddbg_main.c"
run_single_audit radbin "${RAD_COMMON[@]}" -DBUILD_CLI=1 -DBUILD_TITLE_STRING_LITERAL='"radbin"' "$RAD/src/radbin/radbin_main.c"
run_single_audit lnk "${RAD_COMMON[@]}" -DBUILD_CLI=1 -DBUILD_TITLE_STRING_LITERAL='"radlink"' "$RAD/src/linker/lnk.c"

echo "=== AUDIT + BIT_ID [lua33 per-unit fresh cold] ==="
env "${EXCL_ENV[@]}" ~/buster-fast-bench/exclusive.sh timeout -k 5 120 bash -c '
  set -euo pipefail
  STOCK="$1"; PROBE="$2"; TMP="$3"; RES="$4"; LIST="$5"
  mapfile -t FILES < "$LIST"
  mkdir -p "$TMP/lua_s" "$TMP/lua_p"
  echo "[pre] loadavg=$(cat /proc/loadavg)"
  ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6
  ok_cnt=0
  for f in "${FILES[@]}"; do
    b=$(basename "$f" .c)
    taskset -c 2 "$STOCK" -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "$f" -o "$TMP/lua_s/${b}.o"
    taskset -c 2 "$PROBE" --probe-audit "$RES/audit_lua33.tsv" --probe-hdrlist "$RES/hdrlists/lua33.tsv" --probe-label "$b" \
      -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "$f" -o "$TMP/lua_p/${b}.o"
    cmp -s "$TMP/lua_s/${b}.o" "$TMP/lua_p/${b}.o" || { echo "BIT_ID FAIL: lua/$b" >&2; exit 1; }
    ok_cnt=$((ok_cnt + 1))
  done
  sha_s=$(cd "$TMP/lua_s" && sha256sum *.o | sha256sum | awk "{print \$1}")
  sha_p=$(cd "$TMP/lua_p" && sha256sum *.o | sha256sum | awk "{print \$1}")
  [ "$sha_s" = "$sha_p" ] || { echo "SHA256 TREE MISMATCH: lua33" >&2; exit 1; }
  echo "BIT_ID OK: lua33 ($ok_cnt/${#FILES[@]} units, tree_sha256=$sha_s)" | tee -a "$RES/bit_identity.log"
  echo "[post] loadavg=$(cat /proc/loadavg)"
' _ "$STOCK" "$PROBE" "$TMP" "$RES" "$LUA_LIST"

echo "=== AUDIT + BIT_ID [musl1336 per-unit fresh cold] ==="
env "${EXCL_ENV[@]}" ~/buster-fast-bench/exclusive.sh timeout -k 5 180 bash -c '
  set -euo pipefail
  STOCK="$1"; PROBE="$2"; TMP="$3"; RES="$4"; LIST="$5"; CORP="$6"
  mapfile -t FILES < "$LIST"
  mkdir -p "$TMP/musl_s" "$TMP/musl_p"
  FLAGS=(-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700
    -I"$CORP/libc/musl/arch/x86_64" -I"$CORP/libc/musl/arch/generic" -I"$CORP/musl-generated/obj/src/internal"
    -I"$CORP/libc/musl/src/include" -I"$CORP/libc/musl/src/internal" -I"$CORP/musl-generated/obj/include"
    -I"$CORP/libc/musl/include")
  echo "[pre] loadavg=$(cat /proc/loadavg)"
  ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6
  ok_cnt=0
  for f in "${FILES[@]}"; do
    b=$(basename "$f" .c)
    taskset -c 2 "$STOCK" "${FLAGS[@]}" -c "$f" -o "$TMP/musl_s/${b}.o"
    taskset -c 2 "$PROBE" --probe-audit "$RES/audit_musl1336.tsv" --probe-hdrlist "$RES/hdrlists/musl1336.tsv" --probe-label "$b" \
      "${FLAGS[@]}" -c "$f" -o "$TMP/musl_p/${b}.o"
    cmp -s "$TMP/musl_s/${b}.o" "$TMP/musl_p/${b}.o" || { echo "BIT_ID FAIL: musl/$b" >&2; exit 1; }
    ok_cnt=$((ok_cnt + 1))
  done
  sha_s=$(cd "$TMP/musl_s" && sha256sum *.o | sha256sum | awk "{print \$1}")
  sha_p=$(cd "$TMP/musl_p" && sha256sum *.o | sha256sum | awk "{print \$1}")
  [ "$sha_s" = "$sha_p" ] || { echo "SHA256 TREE MISMATCH: musl1336" >&2; exit 1; }
  echo "BIT_ID OK: musl1336 ($ok_cnt/${#FILES[@]} units, tree_sha256=$sha_s)" | tee -a "$RES/bit_identity.log"
  echo "[post] loadavg=$(cat /proc/loadavg)"
' _ "$STOCK" "$PROBE" "$TMP" "$RES" "$MUSL_LIST" "$CORP"

echo "ALL 8 CORPORA (1,375 UNITS) AUDIT + BIT-IDENTITY COMPLETE."
