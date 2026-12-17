#!/usr/bin/env bash
set -euo pipefail

DIR="$HOME/buster-fast-bench/5315-agy"
WFB="$DIR/bin/wf_bench"
CLANG="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"
CORP=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
RAD="$HOME/buster-fast-bench/wf-ceiling-agy/corpora/rad/raddebugger"
HDR="$HOME/buster-fast-bench/wf-ceiling-agy/corpora/rad/headers"
LUA_LIST="$HOME/buster-fast-bench/wf-ceiling-agy/corpora/lua33.list"
MUSL_LIST="$HOME/buster-fast-bench/wf-ceiling-agy/corpora/musl1336.list"
RES="$DIR/results/compile_ab"
PBIN="$DIR/bin/placements"
TMP="/dev/shm/wf_5315_cab_$$"

mkdir -p "$RES" "$PBIN" "$TMP"
trap 'rm -rf "$TMP"' EXIT

EXCL_ENV=(
  EXCLUSIVE_OWNER=agy-5315
  EXCLUSIVE_TITLE="Wavefront #5315 Phase C.3 3-placement 7-corpus compile A/B"
  EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5315"
)

# Hold 1: Build 3 padded placements (0, 1040, 2080) for base and head and save nm hot symbols
env "${EXCL_ENV[@]}" ~/buster-fast-bench/exclusive.sh timeout -k 5 180 bash -c '
  set -euo pipefail
  CLANG="$1"; DIR="$2"; PBIN="$3"; RES="$4"
  for arm in base head; do
    repo=$([ "$arm" = base ] && echo "$DIR/repo" || echo "$DIR/new_repo")
    "$CLANG" -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -I"$repo/src" -c "$repo/tools/wavefront/wf_cc.c" -o "$PBIN/wf_cc_${arm}.o"
    for pad in 0 1040 2080; do
      "$CLANG" -O2 -c -DWF_PAD_BYTES="$pad" "$repo/tools/wavefront/wf_pad.c" -o "$PBIN/pad_${arm}_${pad}.o"
      "$CLANG" -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start \
        "$PBIN/pad_${arm}_${pad}.o" "$PBIN/wf_cc_${arm}.o" -o "$PBIN/wf_cc_${arm}_p${pad}"
      nm -n "$PBIN/wf_cc_${arm}_p${pad}" | grep -E " (wf_eval_expr|wf_lower_function_body_fast|wf_expr_compound_lit_cold|wf_lower_local_decl_loop_cold|wf_emit_zero_slot_cold|wf_encode_flush|wf_compile_unit)$" > "$RES/nm_${arm}_p${pad}.txt" || true
    done
  done
  sha256sum "$PBIN"/wf_cc_*_p* | tee "$RES/placements.sha256"
' _ "$CLANG" "$DIR" "$PBIN" "$RES"

run_corpus_3p() {
  local name="$1"; local reps="$2"; shift 2
  echo "=== COMPILE A/B (3 placements) [$name] ==="
  env "${EXCL_ENV[@]}" ~/buster-fast-bench/exclusive.sh timeout -k 5 180 bash -c '
    set -euo pipefail
    WFB="$1"; PBIN="$2"; RES="$3"; TMP="$4"; NAME="$5"; REPS="$6"; shift 6
    echo "[pre] loadavg=$(cat /proc/loadavg)"
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6
    for pad in 0 1040 2080; do
      echo "--- $NAME pad=$pad ---"
      "$WFB" --cpu 2 --reps "$REPS" --raw "$RES/${NAME}_p${pad}.raw" --pair -- \
        base "$PBIN/wf_cc_base_p${pad}" "$@" -o "$TMP/${NAME}_b.o" ::: \
        head "$PBIN/wf_cc_head_p${pad}" "$@" -o "$TMP/${NAME}_h.o" | tee "$RES/${NAME}_p${pad}.txt"
    done
    echo "[post] loadavg=$(cat /proc/loadavg)"
  ' _ "$WFB" "$PBIN" "$RES" "$TMP" "$name" "$reps" "$@"
}

run_corpus_3p sqlite3 15 -O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "$CORP/sqlite/sqlite3.c"
run_corpus_3p shell 15 -O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I"$CORP/sqlite" "$CORP/sqlite/shell.c"
run_corpus_3p raddbg 11 -O0 -c -D_GNU_SOURCE -DBUILD_CLI=0 -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 -DBUILD_TITLE_STRING_LITERAL='"raddbg"' -I"$RAD/src" -I"$HDR/clang" -I"$HDR/gui" -I"$HDR/system" "$RAD/src/raddbg/raddbg_main.c"
run_corpus_3p radbin 15 -O0 -c -D_GNU_SOURCE -DBUILD_CLI=1 -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 -DBUILD_TITLE_STRING_LITERAL='"radbin"' -I"$RAD/src" -I"$HDR/clang" -I"$HDR/gui" -I"$HDR/system" "$RAD/src/radbin/radbin_main.c"
run_corpus_3p lnk 15 -O0 -c -D_GNU_SOURCE -DBUILD_CLI=1 -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 -DBUILD_TITLE_STRING_LITERAL='"radlink"' -I"$RAD/src" -I"$HDR/clang" -I"$HDR/gui" -I"$HDR/system" "$RAD/src/linker/lnk.c"

# Batch corpora: Lua 33 & musl 1,336 (write .o inside tmpfs directory)
echo "=== COMPILE A/B (3 placements) [lua33] ==="
env "${EXCL_ENV[@]}" ~/buster-fast-bench/exclusive.sh timeout -k 5 180 bash -c '
  set -euo pipefail
  WFB="$1"; PBIN="$2"; RES="$3"; TMP="$4"; LUA_LIST="$5"
  mapfile -t LFILES < "$LUA_LIST"
  mkdir -p "$TMP/lua_out"
  cd "$TMP/lua_out"
  echo "[pre] loadavg=$(cat /proc/loadavg)"
  ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6
  for pad in 0 1040 2080; do
    echo "--- lua33 pad=$pad ---"
    "$WFB" --cpu 2 --reps 15 --raw "$RES/lua33_p${pad}.raw" --pair -- \
      base "$PBIN/wf_cc_base_p${pad}" -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${LFILES[@]}" ::: \
      head "$PBIN/wf_cc_head_p${pad}" -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${LFILES[@]}" | tee "$RES/lua33_p${pad}.txt"
  done
  echo "[post] loadavg=$(cat /proc/loadavg)"
' _ "$WFB" "$PBIN" "$RES" "$TMP" "$LUA_LIST"

echo "=== COMPILE A/B (3 placements) [musl1336] ==="
env "${EXCL_ENV[@]}" ~/buster-fast-bench/exclusive.sh timeout -k 5 180 bash -c '
  set -euo pipefail
  WFB="$1"; PBIN="$2"; RES="$3"; TMP="$4"; MUSL_LIST="$5"; CORP="$6"
  mapfile -t MFILES < "$MUSL_LIST"
  FLAGS=(-w -std=c99 -D_XOPEN_SOURCE=700
    -I"$CORP/libc/musl/arch/x86_64" -I"$CORP/libc/musl/arch/generic" -I"$CORP/musl-generated/obj/src/internal"
    -I"$CORP/libc/musl/src/include" -I"$CORP/libc/musl/src/internal" -I"$CORP/musl-generated/obj/include"
    -I"$CORP/libc/musl/include")
  mkdir -p "$TMP/musl_out"
  cd "$TMP/musl_out"
  echo "[pre] loadavg=$(cat /proc/loadavg)"
  ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6
  for pad in 0 1040 2080; do
    echo "--- musl1336 pad=$pad ---"
    "$WFB" --cpu 2 --reps 11 --raw "$RES/musl1336_p${pad}.raw" --pair -- \
      base "$PBIN/wf_cc_base_p${pad}" "${FLAGS[@]}" -c "${MFILES[@]}" ::: \
      head "$PBIN/wf_cc_head_p${pad}" "${FLAGS[@]}" -c "${MFILES[@]}" | tee "$RES/musl1336_p${pad}.txt"
  done
  echo "[post] loadavg=$(cat /proc/loadavg)"
' _ "$WFB" "$PBIN" "$RES" "$TMP" "$MUSL_LIST" "$CORP"

echo "=== PHASE C.3 COMPILE A/B COMPLETE ==="
