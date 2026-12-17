#!/usr/bin/env bash
set -euo pipefail

DIR="$HOME/buster-fast-bench/5322-agy"
BASE="$DIR/repo_b0c9"
HEAD="$DIR/final_head"
FB="$DIR/final_bench"
BIN="$FB/bin"
RES="$FB/results"
CLANG="$(ls -d "$HOME"/.cache/buster/benchpress-clang/*/bin/clang | head -n 1)"
CORP=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
LUASRC="$HOME/buster-fast-bench/4961-fable52/corpora/lua-src"
RAD="$HOME/buster-fast-bench/wf-ceiling-agy/corpora/rad"
HDR="$RAD/headers"
WB="$DIR/bin/wf_bench"
TMP="/dev/shm/wf_5322_fb_$$"

mkdir -p "$BIN" "$RES" "$TMP/lua" "$TMP/musl"
trap 'rm -rf "$TMP"' EXIT

EXCL_ENV=(
  EXCLUSIVE_OWNER=agy-5322
  EXCLUSIVE_TITLE="Wavefront #5322 3-placement 7-corpus benchmark"
  EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5322"
)

PADS=(0 1040 2096)

# 1. Build base (b0c958c5) & head (wf-5322-t1l-oob-fix) wf_cc and wf_driver at all 3 placements, record nm -S
env "${EXCL_ENV[@]}" ~/buster-fast-bench/exclusive.sh timeout -k 5 240 bash -c '
  set -euo pipefail
  CLANG="$1"; BASE="$2"; HEAD="$3"; BIN="$4"; RES="$5"
  for p in 0 1040 2096; do
    "$CLANG" -O2 -c -DWF_PAD_BYTES="$p" "$HEAD/tools/wavefront/wf_pad.c" -o "$BIN/pad_${p}.o"
  done
  for tag in base head; do
    SRC="$BASE"
    [ "$tag" = "head" ] && SRC="$HEAD"
    "$CLANG" -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror \
      -I"$SRC/src" -c "$SRC/tools/wavefront/wf_cc.c" -o "$BIN/wf_cc_${tag}.o"
    "$CLANG" -O3 -g -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror \
      -I"$SRC/src" -c "$SRC/tools/wavefront/wf_driver.c" -o "$BIN/wf_driver_${tag}.o"
    for p in 0 1040 2096; do
      "$CLANG" -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start \
        "$BIN/pad_${p}.o" "$BIN/wf_cc_${tag}.o" -o "$BIN/cc_${tag}_p${p}"
      "$CLANG" "$BIN/pad_${p}.o" "$BIN/wf_driver_${tag}.o" -o "$BIN/wf_${tag}_p${p}" -lm
      {
        echo "=== nm cc_${tag}_p${p} ==="
        nm -S "$BIN/cc_${tag}_p${p}" | grep -E " (wf_pp_intern_baked_zmm56|wf_pp_intern_baked_padded|wf_intern_batch_t1l|wf_intern_batch_t1_2w|wf_intern_batch_t1s_4w|wf_intern_l2|wf_text_pad)$" || true
      } >> "$RES/nm_placements.txt"
    done
  done
' _ "$CLANG" "$BASE" "$HEAD" "$BIN" "$RES"

cat "$RES/nm_placements.txt"

mapfile -t LUA_FILES < <(find "$LUASRC" -maxdepth 1 -name "*.c" ! -name "luac.c" | sort)
mapfile -t MUSL_FILES < <(cat "$HOME/buster-fast-bench/wf-ceiling-agy/corpora/musl1336.list")

# 2. Cold after-itself wf_bench --pair across ALL 7 corpora x 3 placements (1 lock per corpus!)
for p in "${PADS[@]}"; do
  for corpus in raddbg radbin lnk sqlite3 shell lua33 musl1336; do
    echo "=== COLD PAIR [pad=$p $corpus] ==="
    env "${EXCL_ENV[@]}" ~/buster-fast-bench/exclusive.sh timeout -k 5 180 bash -c '
      set -euo pipefail
      WB="$1"; BIN="$2"; TMP="$3"; CORPUS="$4"; PAD="$5"; RAD="$6"; HDR="$7"; CORP="$8"; LUASRC="$9"
      FL_RAD=(-c -w -O0 -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 "-DBUILD_GIT_HASH=\"5b0d5f6\"" -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I"$RAD/raddebugger/src" -I"$RAD/raddebugger/local" -I"$HDR/gui/freetype2" -I"$HDR/gui/libpng16" -isystem "$HDR/gui" -isystem "$HDR/clang" -isystem "$HDR/system")
      case "$CORPUS" in
        raddbg)
          "$WB" --cpu 2 --reps 15 --repeat 2 --pair -- \
            base "$BIN/cc_base_p${PAD}" "${FL_RAD[@]}" "$RAD/raddebugger/src/raddbg/raddbg_main.c" -o "$TMP/b.o" ::: \
            head "$BIN/cc_head_p${PAD}" "${FL_RAD[@]}" "$RAD/raddebugger/src/raddbg/raddbg_main.c" -o "$TMP/h.o" ;;
        radbin)
          "$WB" --cpu 2 --reps 15 --repeat 2 --pair -- \
            base "$BIN/cc_base_p${PAD}" "${FL_RAD[@]}" "$RAD/raddebugger/src/radbin/radbin_main.c" -o "$TMP/b.o" ::: \
            head "$BIN/cc_head_p${PAD}" "${FL_RAD[@]}" "$RAD/raddebugger/src/radbin/radbin_main.c" -o "$TMP/h.o" ;;
        lnk)
          "$WB" --cpu 2 --reps 15 --repeat 2 --pair -- \
            base "$BIN/cc_base_p${PAD}" "${FL_RAD[@]}" "$RAD/raddebugger/src/linker/lnk.c" -o "$TMP/b.o" ::: \
            head "$BIN/cc_head_p${PAD}" "${FL_RAD[@]}" "$RAD/raddebugger/src/linker/lnk.c" -o "$TMP/h.o" ;;
        sqlite3)
          "$WB" --cpu 2 --reps 15 --repeat 2 --pair -- \
            base "$BIN/cc_base_p${PAD}" -c -w -O0 -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "$CORP/sqlite/sqlite3.c" -o "$TMP/b.o" ::: \
            head "$BIN/cc_head_p${PAD}" -c -w -O0 -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "$CORP/sqlite/sqlite3.c" -o "$TMP/h.o" ;;
        shell)
          "$WB" --cpu 2 --reps 15 --repeat 2 --pair -- \
            base "$BIN/cc_base_p${PAD}" -c -w -O0 -I"$CORP/sqlite" -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "$CORP/sqlite/shell.c" -o "$TMP/b.o" ::: \
            head "$BIN/cc_head_p${PAD}" -c -w -O0 -I"$CORP/sqlite" -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "$CORP/sqlite/shell.c" -o "$TMP/h.o" ;;
        lua33)
          mapfile -t LFILES < <(find "$LUASRC" -maxdepth 1 -name "*.c" ! -name "luac.c" | sort)
          cd "$TMP/lua"
          "$WB" --cpu 2 --reps 15 --repeat 2 --pair -- \
            base "$BIN/wf_base_p${PAD}" -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${LFILES[@]}" ::: \
            head "$BIN/wf_head_p${PAD}" -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${LFILES[@]}" ;;
        musl1336)
          mapfile -t MFILES < <(cat "$HOME/buster-fast-bench/wf-ceiling-agy/corpora/musl1336.list")
          MFL=(-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 \
            -I"$CORP/libc/musl/arch/x86_64" -I"$CORP/libc/musl/arch/generic" \
            -I"$CORP/musl-generated/obj/src/internal" -I"$CORP/libc/musl/src/include" \
            -I"$CORP/libc/musl/src/internal" -I"$CORP/musl-generated/obj/include" -I"$CORP/libc/musl/include")
          cd "$TMP/musl"
          "$WB" --cpu 2 --reps 11 --repeat 2 --pair -- \
            base "$BIN/wf_base_p${PAD}" "${MFL[@]}" -c "${MFILES[@]}" ::: \
            head "$BIN/wf_head_p${PAD}" "${MFL[@]}" -c "${MFILES[@]}" ;;
      esac
    ' _ "$WB" "$BIN" "$TMP" "$corpus" "$p" "$RAD" "$HDR" "$CORP" "$LUASRC" > "$RES/cold_p${p}_${corpus}.txt" 2>&1
    grep -E "^(pair |  (base|head))" "$RES/cold_p${p}_${corpus}.txt"
  done
done

# 3. Warm paired wf_bench (--bench-warm 5) across 3 placements on raddbg, radbin, lnk, sqlite3, shell
for p in "${PADS[@]}"; do
  for corpus in raddbg radbin lnk sqlite3 shell; do
    echo "=== WARM PAIR [pad=$p $corpus] ==="
    env "${EXCL_ENV[@]}" ~/buster-fast-bench/exclusive.sh timeout -k 5 180 bash -c '
      set -euo pipefail
      WB="$1"; BIN="$2"; TMP="$3"; CORPUS="$4"; PAD="$5"; RAD="$6"; HDR="$7"; CORP="$8"
      FL_RAD=(-w -O0 -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 "-DBUILD_GIT_HASH=\"5b0d5f6\"" -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I"$RAD/raddebugger/src" -I"$RAD/raddebugger/local" -I"$HDR/gui/freetype2" -I"$HDR/gui/libpng16" -isystem "$HDR/gui" -isystem "$HDR/clang" -isystem "$HDR/system")
      case "$CORPUS" in
        raddbg)  SRC="$RAD/raddebugger/src/raddbg/raddbg_main.c"; FL=("${FL_RAD[@]}") ;;
        radbin)  SRC="$RAD/raddebugger/src/radbin/radbin_main.c"; FL=("${FL_RAD[@]}") ;;
        lnk)     SRC="$RAD/raddebugger/src/linker/lnk.c";         FL=("${FL_RAD[@]}") ;;
        sqlite3) SRC="$CORP/sqlite/sqlite3.c";                    FL=(-w -O0 -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION) ;;
        shell)   SRC="$CORP/sqlite/shell.c";                      FL=(-w -O0 -I"$CORP/sqlite" -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION) ;;
      esac
      "$WB" --cpu 2 --reps 7 --repeat 2 --pair -- \
        base "$BIN/wf_base_p${PAD}" --bench-warm 5 "$SRC" "$TMP/wb.o" "${FL[@]}" ::: \
        head "$BIN/wf_head_p${PAD}" --bench-warm 5 "$SRC" "$TMP/wh.o" "${FL[@]}"
    ' _ "$WB" "$BIN" "$TMP" "$corpus" "$p" "$RAD" "$HDR" "$CORP" > "$RES/warm_p${p}_${corpus}.txt" 2>&1
    grep -E "^(pair |  (base|head))" "$RES/warm_p${p}_${corpus}.txt"
  done
done

# 4. --perf-stages 5 (raddbg at all 3 placements + radbin, lnk, sqlite3, shell at pad 0)
for p in "${PADS[@]}"; do
  for tag in base head; do
    echo "=== PS raddbg [pad=$p $tag] ==="
    env "${EXCL_ENV[@]}" ~/buster-fast-bench/exclusive.sh timeout -k 5 120 bash -c '
      set -euo pipefail
      RAD="$3"; HDR="$4"
      FL_RAD=(-w -O0 -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 "-DBUILD_GIT_HASH=\"5b0d5f6\"" -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I"$RAD/raddebugger/src" -I"$RAD/raddebugger/local" -I"$HDR/gui/freetype2" -I"$HDR/gui/libpng16" -isystem "$HDR/gui" -isystem "$HDR/clang" -isystem "$HDR/system")
      taskset -c 2 "$1" --perf-stages 5 "$RAD/raddebugger/src/raddbg/raddbg_main.c" "$2" "${FL_RAD[@]}"
    ' _ "$BIN/wf_${tag}_p${p}" "$TMP/ps.o" "$RAD" "$HDR" > "$RES/ps_raddbg_p${p}_${tag}.txt" 2>&1
    grep -E '^(uninstrumented_ref:|INTERN |PP |FUNC_BODY |SUM_STAGES )' "$RES/ps_raddbg_p${p}_${tag}.txt"
  done
done

# 5. Cold non-multiplexed perf stat (Pass 1 core HW + Pass 2 L1D/L2/L1I misses) across 3 placements on raddbg, radbin, lnk
for p in "${PADS[@]}"; do
  for corpus in raddbg radbin lnk; do
    echo "=== PERF STAT [pad=$p $corpus] ==="
    env "${EXCL_ENV[@]}" ~/buster-fast-bench/exclusive.sh timeout -k 5 120 bash -c '
      set -euo pipefail
      BIN="$1"; TMP="$2"; CORPUS="$3"; PAD="$4"; RAD="$5"; HDR="$6"
      FL_RAD=(-c -w -O0 -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 "-DBUILD_GIT_HASH=\"5b0d5f6\"" -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I"$RAD/raddebugger/src" -I"$RAD/raddebugger/local" -I"$HDR/gui/freetype2" -I"$HDR/gui/libpng16" -isystem "$HDR/gui" -isystem "$HDR/clang" -isystem "$HDR/system")
      case "$CORPUS" in
        raddbg) SRC="$RAD/raddebugger/src/raddbg/raddbg_main.c" ;;
        radbin) SRC="$RAD/raddebugger/src/radbin/radbin_main.c" ;;
        lnk)    SRC="$RAD/raddebugger/src/linker/lnk.c" ;;
      esac
      for tag in base head; do
        echo "--- $CORPUS pad=$PAD $tag (core) ---"
        taskset -c 2 perf stat -r 5 -e cycles:u,instructions:u,branches:u,branch-misses:u -- \
          "$BIN/cc_${tag}_p${PAD}" "${FL_RAD[@]}" "$SRC" -o "$TMP/st.o" 2>&1 | grep -E "cycles:u|instructions:u|branches:u|branch-misses:u|seconds time"
        echo "--- $CORPUS pad=$PAD $tag (cache) ---"
        taskset -c 2 perf stat -r 5 -e L1-dcache-loads:u,L1-dcache-load-misses:u,l2_cache_req_stat.ic_dc_miss_in_l2:u,L1-icache-load-misses:u -- \
          "$BIN/cc_${tag}_p${PAD}" "${FL_RAD[@]}" "$SRC" -o "$TMP/st.o" 2>&1 | grep -E "L1-dcache|l2_cache|L1-icache|seconds time"
      done
    ' _ "$BIN" "$TMP" "$corpus" "$p" "$RAD" "$HDR" > "$RES/pstat_p${p}_${corpus}.txt" 2>&1
    cat "$RES/pstat_p${p}_${corpus}.txt"
  done
done

echo "=== FINAL 3-PLACEMENT 7-CORPUS BENCHMARK COMPLETE ==="
