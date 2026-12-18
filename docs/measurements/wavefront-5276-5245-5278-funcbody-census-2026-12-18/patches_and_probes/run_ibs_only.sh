#!/usr/bin/env bash
set -euo pipefail
CORPUS="$1"
VARIANT="${2:-stock}"
PERIOD="${3:-400000}"
DIR="$HOME/buster-fast-bench/census-5276-5245-5278-funcbody"
CORP="/var/lib/buster-9700x/corpora/preprocessor-391e729af658"
STAGED="$HOME/buster-fast-bench/census-5254-5282-5289/corpora"
RAD="$STAGED/rad/raddebugger"
HDR="$STAGED/rad/headers"
mapfile -t LUA_FILES < "$STAGED/lua33.list"
mapfile -t MUSL_FILES < "$STAGED/musl1336.list"
RADF=(-D_GNU_SOURCE -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 -I"$RAD/src" -I"$HDR/clang" -I"$HDR/gui" -I"$HDR/gui/freetype2" -I"$HDR/gui/libpng16" -I"$HDR/system")

BIN="$DIR/bin/buster-wf-${VARIANT}-g"
OUT="$DIR/out/perf_${VARIANT}/${CORPUS}"
TMP="/dev/shm/wf_ibs_${VARIANT}_${CORPUS}"
rm -rf "$TMP"
mkdir -p "$TMP" "$OUT"
trap 'rm -rf "$TMP"' EXIT

case "$CORPUS" in
  sqlite3) CMD=("$BIN" --bench-warm 250 "$CORP/sqlite/sqlite3.c" "$TMP/out.o" -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION) ;;
  raddbg)  CMD=("$BIN" --bench-warm 60  "$RAD/src/raddbg/raddbg_main.c" "$TMP/out.o" "${RADF[@]}" -DBUILD_CLI=0 "-DBUILD_TITLE_STRING_LITERAL=\"raddbg\"") ;;
  radbin)  CMD=("$BIN" --bench-warm 180 "$RAD/src/radbin/radbin_main.c" "$TMP/out.o" "${RADF[@]}" -DBUILD_CLI=1 "-DBUILD_TITLE_STRING_LITERAL=\"radbin\"") ;;
  lnk)     CMD=("$BIN" --bench-warm 140 "$RAD/src/linker/lnk.c" "$TMP/out.o" "${RADF[@]}" -DBUILD_CLI=1 "-DBUILD_TITLE_STRING_LITERAL=\"radlink\"") ;;
  lua)     CMD=("$BIN" --bench-batch 200 -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -- "${LUA_FILES[@]}") ;;
  musl)    CMD=("$BIN" --bench-batch 60 -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 \
             -I"$CORP/libc/musl/arch/x86_64" -I"$CORP/libc/musl/arch/generic" -I"$CORP/musl-generated/obj/src/internal" \
             -I"$CORP/libc/musl/src/include" -I"$CORP/libc/musl/src/internal" -I"$CORP/musl-generated/obj/include" \
             -I"$CORP/libc/musl/include" -- "${MUSL_FILES[@]}") ;;
  *) echo "unknown corpus: $CORPUS" >&2; exit 2 ;;
esac

taskset -c 2 perf record -q --raw-samples -e ibs_op/cnt_ctl=1/ -c "$PERIOD" -o "$TMP/ibs_op.data" -- "${CMD[@]}" >/dev/null
TH=$(perf report -D -i "$TMP/ibs_op.data" 2>/dev/null | grep -c "PERF_RECORD_THROTTLE" || true)
echo -e "THROTTLE\t${CORPUS}\t${VARIANT}\tibs_op_c${PERIOD}\t${TH}" | tee "$OUT/throttle_ibs.tsv"
if [ "$TH" != "0" ]; then
  echo "ERROR: PERF_RECORD_THROTTLE=$TH on $CORPUS $VARIANT ibs_op -c $PERIOD" >&2
  exit 1
fi
perf report -D -i "$TMP/ibs_op.data" 2>/dev/null | python3 "$DIR/scripts/parse_ibs_op.py" "$BIN" "$OUT/ibs_op_pcs.tsv"
