#!/usr/bin/env bash
# Stage 3: #5292 (0C in-contract) compile ELF_WRITE + fresh-proc + buster-ld/clang link A/B benchmarks
# and 100.00% running-share perf stat / --perf-stages 5 measurements on CPU 2.
set -euo pipefail
export LC_ALL=C

ROOT="$HOME/buster-fast-bench/census-5253-5255-5292"
CL="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"
LOCK="$HOME/buster-fast-bench/exclusive.sh"

SQL_DIR="/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite"
LUA_SRC="$HOME/buster-fast-bench/census-5321-5287/corpora/lua-5.4.8/src"
RAD_ROOT="$HOME/buster-fast-bench/census-5254-5282-5289/corpora/rad"
RAD_BUILD="$RAD_ROOT/raddebugger/build"

export EXCLUSIVE_OWNER="antigravity-5253-5255-5292"
export EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5292"

HLOG="$ROOT/raw/host_activity.txt"
WORK="$ROOT/work"
OUT="$ROOT/raw/perf_5292"
TMP="/dev/shm/wf5292_bench"
rm -rf "$OUT" "$TMP"
mkdir -p "$OUT"/{stages,pair_compile,pair_link,perf_stat,bld_time} "$TMP/lua_a"

run_snap_locked() {
    local title="$1"; shift
    EXCLUSIVE_TITLE="census s3 #5292: $title" "$LOCK" timeout -k 5 180 bash -c '
      set -euo pipefail
      HLOG="$1"; TITLE="$2"; shift 2
      {
        echo "=== PRE [$TITLE] utc=$(date -u +%FT%TZ) cpu10=$(cat /sys/devices/system/cpu/cpu10/online 2>/dev/null || echo ?) load=$(cat /proc/loadavg) ==="
        ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 8
      } >> "$HLOG"
      set +e
      "$@"
      rc=$?
      set -e
      {
        echo "=== POST [$TITLE] utc=$(date -u +%FT%TZ) load=$(cat /proc/loadavg) rc=$rc ==="
        ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 8
      } >> "$HLOG"
      exit "$rc"
    ' _ "$HLOG" "$title" "$@"
    echo "[s3 $(date -u +%H:%M:%S)] DONE: $title"
}

SQL_FLAGS=(-I"$SQL_DIR" -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION)
LUA_FLAGS=(-std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -I"$LUA_SRC")
RAD_FLAGS=(
  -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES
  -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1
  '-DBUILD_GIT_HASH="5b0d5f6"'
  -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103
  -nostdinc -I../src -I../local
  -I../../headers/gui/freetype2 -I../../headers/gui/libpng16
  -isystem ../../headers/gui -isystem ../../headers/clang -isystem ../../headers/system
)

# 1. Hardware-counter --perf-stages 5 (stock vs 5292) for exact ELF_WRITE cycle delta
for tag in stock 5292; do
    WF="$ROOT/bin/buster-wf-$tag"
    run_snap_locked "perf-stages sqlite3+shell ($tag)" bash -c '
      set -euo pipefail
      WF="$1"; SQL_DIR="$2"; TMP="$3"; OUT="$4"; TAG="$5"; shift 5
      taskset -c 2 "$WF" --perf-stages 5 "$SQL_DIR/sqlite3.c" "$TMP/s3.o" "$@" > "$OUT/stages/sqlite3_${TAG}.txt"
      taskset -c 2 "$WF" --perf-stages 5 "$SQL_DIR/shell.c" "$TMP/sh.o" "$@" > "$OUT/stages/shell_${TAG}.txt"
    ' _ "$WF" "$SQL_DIR" "$TMP" "$OUT" "$tag" "${SQL_FLAGS[@]}"

    run_snap_locked "perf-stages radbin+lnk+raddbg ($tag)" bash -c '
      set -euo pipefail
      WF="$1"; TMP="$2"; OUT="$3"; TAG="$4"; RB="$5"; shift 5
      cd "$RB"
      taskset -c 2 "$WF" --perf-stages 5 ../src/radbin/radbin_main.c "$TMP/rb.o" "$@" > "$OUT/stages/radbin_${TAG}.txt"
      taskset -c 2 "$WF" --perf-stages 5 ../src/linker/lnk.c "$TMP/lnk.o" "$@" > "$OUT/stages/lnk_${TAG}.txt"
      taskset -c 2 "$WF" --perf-stages 5 ../src/raddbg/raddbg_main.c "$TMP/rdbg.o" "$@" > "$OUT/stages/raddbg_${TAG}.txt"
    ' _ "$WF" "$TMP" "$OUT" "$tag" "$RAD_BUILD" "${RAD_FLAGS[@]}"

    run_snap_locked "perf-stages lua key units ($tag)" bash -c '
      set -euo pipefail
      WF="$1"; LUA_SRC="$2"; TMP="$3"; OUT="$4"; TAG="$5"; shift 5
      for u in lparser lcode lgc lvm; do
        taskset -c 2 "$WF" --perf-stages 5 "$LUA_SRC/${u}.c" "$TMP/lua_u.o" "$@" > "$OUT/stages/lua_${u}_${TAG}.txt"
      done
    ' _ "$WF" "$LUA_SRC" "$TMP" "$OUT" "$tag" "${LUA_FLAGS[@]}"
done

# 2. Paired fresh-process compile wall-time (wf_bench --pair, stock vs 5292)
WFB="$ROOT/bin/wf_bench"
WFS="$ROOT/bin/buster-wf-cc-stock"
WF5="$ROOT/bin/buster-wf-cc-5292"

run_snap_locked "pair compile sqlite3" "$WFB" --cpu 2 --reps 21 --bytes 9507037 --pair -- \
    stock "$WFS" -c -w "${SQL_FLAGS[@]}" "$SQL_DIR/sqlite3.c" -o "$TMP/s3_a.o" ::: \
    fold5292 "$WF5" -c -w "${SQL_FLAGS[@]}" "$SQL_DIR/sqlite3.c" -o "$TMP/s3_b.o" \
    > "$OUT/pair_compile/sqlite3.txt"

run_snap_locked "pair compile raddbg" "$WFB" --cpu 2 --reps 15 -C "$RAD_BUILD" --pair -- \
    stock "$WFS" -c -w "${RAD_FLAGS[@]}" ../src/raddbg/raddbg_main.c -o "$TMP/rdbg_a.o" ::: \
    fold5292 "$WF5" -c -w "${RAD_FLAGS[@]}" ../src/raddbg/raddbg_main.c -o "$TMP/rdbg_b.o" \
    > "$OUT/pair_compile/raddbg.txt"

run_snap_locked "pair compile radbin" "$WFB" --cpu 2 --reps 21 -C "$RAD_BUILD" --pair -- \
    stock "$WFS" -c -w "${RAD_FLAGS[@]}" ../src/radbin/radbin_main.c -o "$TMP/rb_a.o" ::: \
    fold5292 "$WF5" -c -w "${RAD_FLAGS[@]}" ../src/radbin/radbin_main.c -o "$TMP/rb_b.o" \
    > "$OUT/pair_compile/radbin.txt"

run_snap_locked "pair compile lnk" "$WFB" --cpu 2 --reps 21 -C "$RAD_BUILD" --pair -- \
    stock "$WFS" -c -w "${RAD_FLAGS[@]}" ../src/linker/lnk.c -o "$TMP/lnk_a.o" ::: \
    fold5292 "$WF5" -c -w "${RAD_FLAGS[@]}" ../src/linker/lnk.c -o "$TMP/lnk_b.o" \
    > "$OUT/pair_compile/lnk.txt"

mapfile -t LF < "$WORK/fixtures/lua33.list"
run_snap_locked "pair compile lua33 batch" "$WFB" --cpu 2 --reps 21 -C "$TMP/lua_a" --pair -- \
    stock "$WFS" -c -w "${LUA_FLAGS[@]}" "${LF[@]}" ::: \
    fold5292 "$WF5" -c -w "${LUA_FLAGS[@]}" "${LF[@]}" \
    > "$OUT/pair_compile/lua33_batch.txt"

# 3. Paired fresh-process buster-ld link wall-time + wf_bench perf-stat + --time (stock .o vs #5292 .o)
BLD="$ROOT/bin/buster-ld"
for w in sqlite3_shell lua33 radbin lnk raddbg; do
    run_snap_locked "pair link buster-ld $w (stock vs 5292)" "$WFB" --cpu 2 --reps 25 --pair -- \
        stock "$BLD" @"$WORK/rsp/${w}_stock.rsp" ::: \
        fold5292 "$BLD" @"$WORK/rsp/${w}_5292.rsp" \
        > "$OUT/pair_link/bld_${w}.txt"

    run_snap_locked "wf_bench perf + --time buster-ld $w (stock+5292)" bash -c '
      set -euo pipefail
      WFB="$1"; BLD="$2"; WORK="$3"; OUT="$4"; W="$5"
      for tag in stock 5292; do
        "$WFB" --cpu 2 --reps 21 --perf-reps 9 --label "bld_${W}_${tag}" \
          --perf-raw "$OUT/perf_stat/bld_${W}_${tag}.json" \
          -- "$BLD" @"$WORK/rsp/${W}_${tag}.rsp" \
          > "$OUT/perf_stat/bld_${W}_${tag}.txt"
        : > "$OUT/bld_time/${W}_${tag}.txt"
        for ((i=0;i<11;i++)); do
          taskset -c 2 "$BLD" --time @"$WORK/rsp/${W}_${tag}.rsp" 2>> "$OUT/bld_time/${W}_${tag}.txt"
        done
      done
    ' _ "$WFB" "$BLD" "$WORK" "$OUT" "$w"
done

# 4. Paired link with clang -no-pie (ld.bfd and lld) on sqlite3_shell and raddbg
B3_OBJS=("$WORK/fixtures/b3_sse2.o" "$WORK/fixtures/b3_sse41.o" "$WORK/fixtures/b3_avx2.o" "$WORK/fixtures/b3_avx512.o")
RADDBG_LIBS=(-latomic -Wl,--end-group -lpthread -lm -lrt -ldl -lX11 -lXext -lXfixes -lXrandr -lGL -lEGL -lfreetype)

run_snap_locked "pair link clang-bfd sqlite3_shell" "$WFB" --cpu 2 --reps 15 --pair -- \
    stock "$CL" -no-pie "$WORK/obj_stock/sqlite3.o" "$WORK/obj_stock/shell.o" -lm -lpthread -ldl -o "$TMP/sq_bfd_a" ::: \
    fold5292 "$CL" -no-pie "$WORK/obj_5292/sqlite3.o" "$WORK/obj_5292/shell.o" -lm -lpthread -ldl -o "$TMP/sq_bfd_b" \
    > "$OUT/pair_link/bfd_sqlite3_shell.txt"

run_snap_locked "pair link clang-lld sqlite3_shell" "$WFB" --cpu 2 --reps 15 --pair -- \
    stock "$CL" -no-pie -fuse-ld=lld "$WORK/obj_stock/sqlite3.o" "$WORK/obj_stock/shell.o" -lm -lpthread -ldl -o "$TMP/sq_lld_a" ::: \
    fold5292 "$CL" -no-pie -fuse-ld=lld "$WORK/obj_5292/sqlite3.o" "$WORK/obj_5292/shell.o" -lm -lpthread -ldl -o "$TMP/sq_lld_b" \
    > "$OUT/pair_link/lld_sqlite3_shell.txt"

run_snap_locked "pair link clang-bfd raddbg" "$WFB" --cpu 2 --reps 15 --pair -- \
    stock "$CL" -no-pie -Wl,--start-group "$WORK/obj_stock/raddbg.o" "${B3_OBJS[@]}" "${RADDBG_LIBS[@]}" -o "$TMP/rd_bfd_a" ::: \
    fold5292 "$CL" -no-pie -Wl,--start-group "$WORK/obj_5292/raddbg.o" "${B3_OBJS[@]}" "${RADDBG_LIBS[@]}" -o "$TMP/rd_bfd_b" \
    > "$OUT/pair_link/bfd_raddbg.txt"

run_snap_locked "pair link clang-lld raddbg" "$WFB" --cpu 2 --reps 15 --pair -- \
    stock "$CL" -no-pie -fuse-ld=lld -Wl,--start-group "$WORK/obj_stock/raddbg.o" "${B3_OBJS[@]}" "${RADDBG_LIBS[@]}" -o "$TMP/rd_lld_a" ::: \
    fold5292 "$CL" -no-pie -fuse-ld=lld -Wl,--start-group "$WORK/obj_5292/raddbg.o" "${B3_OBJS[@]}" "${RADDBG_LIBS[@]}" -o "$TMP/rd_lld_b" \
    > "$OUT/pair_link/lld_raddbg.txt"

rm -rf "$TMP"
echo "STAGE 3 COMPLETE"
