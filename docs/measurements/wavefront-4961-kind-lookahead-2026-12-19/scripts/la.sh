#!/usr/bin/env bash
# One-token kind lookahead in wf_eval_expr: build, parity and counter A/B (9700X, each mode under exclusive.sh).
set -euo pipefail
WORK="$HOME/buster-fast-bench/4961-claude-lookahead"
CEN="$HOME/buster-fast-bench/census-5491-fb-semantic-bmiss"
CLANG="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"
CORP="/var/lib/buster-9700x/corpora/preprocessor-391e729af658"
RAD="$CEN/corpora/rad/raddebugger"
HDR="$CEN/corpora/rad/headers"
mapfile -t LUA_FILES < "$CEN/corpora/lua33.list"
mapfile -t MUSL_FILES < "$CEN/corpora/musl1336.list"
RADF=(-c -w -O0 -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I"$RAD/src" -I"$RAD/local" -I"$HDR/gui/freetype2" -I"$HDR/gui/libpng16" -isystem "$HDR/gui" -isystem "$HDR/clang" -isystem "$HDR/system")
LUAF=(-w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c)
MUSLF=(-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I"$CORP/libc/musl/arch/x86_64" -I"$CORP/libc/musl/arch/generic" -I"$CORP/musl-generated/obj/src/internal" -I"$CORP/libc/musl/src/include" -I"$CORP/libc/musl/src/internal" -I"$CORP/musl-generated/obj/include" -I"$CORP/libc/musl/include" -c)
MODE="$1"
ARMS="${ARMS:-base head}"
mkdir -p "$WORK/out"

if [[ "$MODE" == "build" ]]; then
  tag="$2"
  S="$WORK/src_$tag"
  mkdir -p "$WORK/bin/$tag"
  "$CLANG" -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -I"$S/src" -c "$S/tools/wavefront/wf_cc.c" -o "$WORK/bin/$tag/wf_cc.o"
  for pad in 0 1040 2096; do
    "$CLANG" -O2 -c -DWF_PAD_BYTES=$pad "$S/tools/wavefront/wf_pad.c" -o "$WORK/bin/$tag/pad_${pad}.o"
    "$CLANG" -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start \
      "$WORK/bin/$tag/pad_${pad}.o" "$WORK/bin/$tag/wf_cc.o" -o "$WORK/bin/$tag/cc-p${pad}"
  done
  readelf -SW "$WORK/bin/$tag/wf_cc.o" | grep -E "wf_hot_be|wf_warm_be|wf_hot_fe|unlikely" > "$WORK/out/sections_$tag.txt"
  nm -S "$WORK/bin/$tag/cc-p0" | grep -E " (wf_eval_expr|wf_lower_function_body_fast|wf_eval_direct_call_hot|wf_lower_function)$" > "$WORK/out/nm_$tag.txt"
  sha256sum "$WORK/bin/$tag"/cc-p* > "$WORK/out/sha256_bin_$tag.txt"
  cat "$WORK/out/sections_$tag.txt" "$WORK/out/nm_$tag.txt"
  echo "BUILD_DONE $tag"
  exit 0
fi

if [[ "$MODE" == "parity" ]]; then
  TMP="/dev/shm/la4961_par_$$"
  trap 'rm -rf "$TMP"' EXIT
  for tag in $ARMS; do
    mkdir -p "$TMP/$tag/lua" "$TMP/$tag/musl"
    B="$WORK/bin/$tag/cc-p0"
    (cd "$TMP/$tag" && "$B" -O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "$CORP/sqlite/sqlite3.c" -o "$TMP/$tag/sqlite3.o")
    (cd "$TMP/$tag" && "$B" "${RADF[@]}" "$RAD/src/raddbg/raddbg_main.c" -o "$TMP/$tag/raddbg.o")
    (cd "$TMP/$tag" && "$B" "${RADF[@]}" "$RAD/src/linker/lnk.c" -o "$TMP/$tag/lnk.o")
    (cd "$TMP/$tag/lua" && "$B" "${LUAF[@]}" "${LUA_FILES[@]}")
    (cd "$TMP/$tag/musl" && "$B" "${MUSLF[@]}" "${MUSL_FILES[@]}")
    (cd "$TMP/$tag" && find . -name '*.o' | sort | xargs sha256sum) > "$WORK/out/sha256_objs_${tag}.txt"
  done
  first="${ARMS%% *}"
  for tag in $ARMS; do
    if cmp -s "$WORK/out/sha256_objs_${first}.txt" "$WORK/out/sha256_objs_${tag}.txt"; then
      echo "PARITY $tag vs $first: $(wc -l < "$WORK/out/sha256_objs_${tag}.txt") objects identical"
    else
      echo "PARITY FAIL $tag vs $first"; diff "$WORK/out/sha256_objs_${first}.txt" "$WORK/out/sha256_objs_${tag}.txt" | head -20
    fi
  done
  exit 0
fi

if [[ "$MODE" == "bench" ]]; then
  corpus="$2"; pad="$3"; rounds="${4:-5}"; reps="${5:-7}"
  EV="${EV:-cycles:u,cycles:k,instructions:u,branch-misses:u}"
  EVTAG="${EVTAG:-core}"
  TMP="/dev/shm/la4961_bench_$$"
  mkdir -p "$TMP/musl"
  trap 'rm -rf "$TMP"' EXIT
  case "$corpus" in
    sqlite3) rundir="$TMP"; ARGS=(-O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "$CORP/sqlite/sqlite3.c" -o "$TMP/o.o") ;;
    raddbg) rundir="$TMP"; ARGS=("${RADF[@]}" "$RAD/src/raddbg/raddbg_main.c" -o "$TMP/o.o") ;;
    lnk) rundir="$TMP"; ARGS=("${RADF[@]}" "$RAD/src/linker/lnk.c" -o "$TMP/o.o") ;;
    musl1336) rundir="$TMP/musl"; ARGS=("${MUSLF[@]}" "${MUSL_FILES[@]}") ;;
  esac
  cd "$rundir"
  for tag in $ARMS; do taskset -c 2 "$WORK/bin/$tag/cc-p${pad}" "${ARGS[@]}"; done
  read -r -a arms <<< "$ARMS"
  n=${#arms[@]}
  for ((r = 0; r < rounds; r++)); do
    for ((i = 0; i < n; i++)); do
      tag="${arms[$(((i + r) % n))]}"
      taskset -c 2 perf stat -j -r "$reps" -e "$EV" -o "$WORK/out/stat_${EVTAG}_${corpus}_p${pad}_${tag}_r${r}.json" -- "$WORK/bin/$tag/cc-p${pad}" "${ARGS[@]}"
    done
  done
  echo "BENCH_DONE $corpus p$pad $EVTAG"
  exit 0
fi
