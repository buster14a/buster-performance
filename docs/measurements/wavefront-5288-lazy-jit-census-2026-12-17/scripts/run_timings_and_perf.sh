#!/usr/bin/env bash
# Step 5: CPU-2 pinned wall-time measurements (wf_bench) and 100.00% running-share perf-stages / perf-stat.
# Every individual measurement runs under its own exclusive.sh hold with before/after host activity snapshots.
set -euo pipefail
export LC_ALL=C

ROOT="$HOME/buster-fast-bench/census-5288"
CL="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"
LOCK="$HOME/buster-fast-bench/exclusive.sh"
SQL_DIR="/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite"
SPEEDTEST_C="$HOME/buster-fast-bench/wf-ceiling-agy/corpora/speedtest1.c"
LUA_LIST="$HOME/buster-fast-bench/wf-ceiling-agy/corpora/lua33.list"
LUA_SCRIPTS="$HOME/buster-fast-bench/4961-fable52/corpora/lua"
RAD_ROOT="$HOME/buster-fast-bench/wf-ceiling-agy/corpora/rad"
RAD_BUILD="$RAD_ROOT/raddebugger/build"
CTEST_DIR="$HOME/buster-fast-bench/wf-ceiling-agy/corpora/ctest/tests/single-exec"

export EXCLUSIVE_OWNER="antigravity-5288"
export EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5288"

PDIR="$ROOT/raw/perf_stages"
TDIR="$ROOT/raw/timings"
HLOG="$ROOT/raw/host_activity.txt"
TMP="/dev/shm/wf5288_bench"
rm -rf "$PDIR" "$TDIR" "$TMP"
mkdir -p "$PDIR" "$TDIR" "$TMP/lua_o" "$TMP/ctest_o" "$TMP/rad_run"
: > "$HLOG"

run_snap_locked() {
    local title="$1"; shift
    EXCLUSIVE_TITLE="5288 perf/time: $title" "$LOCK" timeout -k 5 120 bash -c '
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
}

# ---------------------------------------------------------------------------
# A. Hardware-counter stage profiles (--perf-stages 5, verify 100.00% running share!)
# ---------------------------------------------------------------------------
SQL_FLAGS=(-I"$SQL_DIR" -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION)
RAD_FLAGS=(
  -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES
  -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1
  '-DBUILD_GIT_HASH="5b0d5f6"'
  -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103
  -nostdinc -I../src -I../local
  -I../../headers/gui/freetype2 -I../../headers/gui/libpng16
  -isystem ../../headers/gui -isystem ../../headers/clang -isystem ../../headers/system
)

run_snap_locked "perf-stages sqlite3.c" bash -c "taskset -c 2 '$ROOT/bin/buster-wf-stock' --perf-stages 5 '$SQL_DIR/sqlite3.c' '$TMP/s3.o' ${SQL_FLAGS[*]} > '$PDIR/sqlite3.txt'"
run_snap_locked "perf-stages shell.c" bash -c "taskset -c 2 '$ROOT/bin/buster-wf-stock' --perf-stages 5 '$SQL_DIR/shell.c' '$TMP/sh.o' ${SQL_FLAGS[*]} > '$PDIR/shell.txt'"
run_snap_locked "perf-stages speedtest1.c" bash -c "taskset -c 2 '$ROOT/bin/buster-wf-stock' --perf-stages 5 '$SPEEDTEST_C' '$TMP/st1.o' ${SQL_FLAGS[*]} > '$PDIR/speedtest1.txt'"
run_snap_locked "perf-stages smoke_claude.c" bash -c "taskset -c 2 '$ROOT/bin/buster-wf-stock' --perf-stages 5 '$ROOT/work/sqlite/smoke_claude.c' '$TMP/sc.o' ${SQL_FLAGS[*]} > '$PDIR/smoke_claude.txt'"

run_snap_locked "perf-stages radbin_main.c" bash -c 'cd "$1"; shift; exec taskset -c 2 "$@" > "'"$PDIR"'/radbin.txt"' _ "$RAD_BUILD" "$ROOT/bin/buster-wf-stock" --perf-stages 5 ../src/radbin/radbin_main.c "$TMP/rb.o" "${RAD_FLAGS[@]}"
run_snap_locked "perf-stages lnk.c" bash -c 'cd "$1"; shift; exec taskset -c 2 "$@" > "'"$PDIR"'/lnk.txt"' _ "$RAD_BUILD" "$ROOT/bin/buster-wf-stock" --perf-stages 5 ../src/linker/lnk.c "$TMP/lnk.o" "${RAD_FLAGS[@]}"
run_snap_locked "perf-stages raddbg_main.c" bash -c 'cd "$1"; shift; exec taskset -c 2 "$@" > "'"$PDIR"'/raddbg.txt"' _ "$RAD_BUILD" "$ROOT/bin/buster-wf-stock" --perf-stages 5 ../src/raddbg/raddbg_main.c "$TMP/rdbg.o" "${RAD_FLAGS[@]}"

# Lua 33: per-unit --perf-stages 5 in 3 small holds (11 units each) so we have exact stage cycles for ALL 33 units!
mapfile -t LUA_SRCS < <(sort "$LUA_LIST")
for chunk in 0 11 22; do
    run_snap_locked "perf-stages lua33 chunk $chunk" bash -c "
      set -euo pipefail
      mapfile -t LS < <(sort '$LUA_LIST')
      for ((i=$chunk; i<$((chunk+11)) && i<\${#LS[@]}; i++)); do
        b=\$(basename \"\${LS[\$i]}\" .c)
        taskset -c 2 '$ROOT/bin/buster-wf-stock' --perf-stages 5 \"\${LS[\$i]}\" '$TMP/lua_o/'\"\$b\".o -DLUA_COMPAT_5_3 -DLUA_USE_LINUX > '$PDIR/lua_'\"\$b\".txt
      done
    "
done

# ---------------------------------------------------------------------------
# B. Fresh-process wall times + perf stat -j (100.00% running share) via wf_bench --cpu 2
# ---------------------------------------------------------------------------
# 1. SQLite compile, link, run
run_snap_locked "wf_bench compile sqlite3.c" bash -c "'$ROOT/bin/wf_bench' --cpu 2 --reps 15 --perf-reps 5 --perf-raw '$TDIR/perf_sqlite3.json' --label compile_sqlite3 -- '$ROOT/bin/buster-wf-cc-stock' -c -w -I'$SQL_DIR' -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION '$SQL_DIR/sqlite3.c' -o '$TMP/s3_b.o' > '$TDIR/compile_sqlite3.txt'"
run_snap_locked "wf_bench compile shell.c" bash -c "'$ROOT/bin/wf_bench' --cpu 2 --reps 15 --perf-reps 5 --perf-raw '$TDIR/perf_shell.json' --label compile_shell -- '$ROOT/bin/buster-wf-cc-stock' -c -w -I'$SQL_DIR' -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION '$SQL_DIR/shell.c' -o '$TMP/sh_b.o' > '$TDIR/compile_shell.txt'"
run_snap_locked "wf_bench compile speedtest1.c" bash -c "'$ROOT/bin/wf_bench' --cpu 2 --reps 15 --perf-reps 5 --perf-raw '$TDIR/perf_speedtest1.json' --label compile_speedtest1 -- '$ROOT/bin/buster-wf-cc-stock' -c -w -I'$SQL_DIR' -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION '$SPEEDTEST_C' -o '$TMP/st1_b.o' > '$TDIR/compile_speedtest1.txt'"
run_snap_locked "wf_bench compile smoke_claude.c" bash -c "'$ROOT/bin/wf_bench' --cpu 2 --reps 15 --label compile_smoke_claude -- '$ROOT/bin/buster-wf-cc-stock' -c -w -I'$SQL_DIR' -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION '$ROOT/work/sqlite/smoke_claude.c' -o '$TMP/sc_b.o' > '$TDIR/compile_smoke_claude.txt'"

run_snap_locked "wf_bench link sqlite3+shell" bash -c "'$ROOT/bin/wf_bench' --cpu 2 --reps 11 --label link_sqlite_shell -- '$CL' -no-pie '$ROOT/work/sqlite/sqlite3_stock.o' '$ROOT/work/sqlite/shell_stock.o' -lm -ldl -lpthread -o '$TMP/sql_sh_bin' > '$TDIR/link_sqlite_shell.txt'"
run_snap_locked "wf_bench link sqlite3+speedtest1" bash -c "'$ROOT/bin/wf_bench' --cpu 2 --reps 11 --label link_sqlite_speedtest1 -- '$CL' -no-pie '$ROOT/work/sqlite/sqlite3_stock.o' '$ROOT/work/sqlite/speedtest1_stock.o' -lm -ldl -lpthread -o '$TMP/sql_st_bin' > '$TDIR/link_sqlite_speedtest1.txt'"
run_snap_locked "wf_bench link sqlite3+smoke_claude" bash -c "'$ROOT/bin/wf_bench' --cpu 2 --reps 11 --label link_sqlite_smoke_c -- '$CL' -no-pie '$ROOT/work/sqlite/sqlite3_stock.o' '$ROOT/work/sqlite/smoke_claude_stock.o' -lm -ldl -lpthread -o '$TMP/sql_sc_bin' > '$TDIR/link_sqlite_smoke_c.txt'"

run_snap_locked "wf_bench run sqlite smoke_min" bash -c "'$ROOT/bin/wf_bench' --cpu 2 --reps 15 --label run_sql_smoke_min -- '$ROOT/work/sqlite/sqlite_shell_stock' :memory: '.read $ROOT/work/sqlite/smoke_min.sql' > '$TDIR/run_sql_smoke_min.txt'"
run_snap_locked "wf_bench run sqlite smoke_claude shell" bash -c "'$ROOT/bin/wf_bench' --cpu 2 --reps 15 --label run_sql_smoke_claude -- '$ROOT/work/sqlite/sqlite_shell_stock' :memory: '.read $ROOT/work/sqlite/smoke_claude.sql' > '$TDIR/run_sql_smoke_claude.txt'"
run_snap_locked "wf_bench run sqlite smoke_claude C" bash -c "'$ROOT/bin/wf_bench' --cpu 2 --reps 15 --label run_sql_smoke_c -- '$ROOT/work/sqlite/smoke_claude_stock' > '$TDIR/run_sql_smoke_c.txt'"
run_snap_locked "wf_bench run sqlite bench.sql" bash -c "'$ROOT/bin/wf_bench' --cpu 2 --reps 11 --label run_sql_bench -- '$ROOT/work/sqlite/sqlite_shell_stock' :memory: '.read $ROOT/work/sqlite/bench.sql' > '$TDIR/run_sql_bench.txt'"
run_snap_locked "wf_bench run sqlite speedtest1 sz5" bash -c "'$ROOT/bin/wf_bench' --cpu 2 --reps 11 --label run_sql_speedtest1 -- '$ROOT/work/sqlite/speedtest1_stock' --memdb --size 5 --testset main > '$TDIR/run_sql_speedtest1.txt'"

# 2. Lua 33 compile (batch + single unit lvm.c), link, and 6 script runs
run_snap_locked "wf_bench compile lua33 batch" bash -c "'$ROOT/bin/wf_bench' --cpu 2 --reps 15 --perf-reps 5 --perf-raw '$TDIR/perf_lua33.json' -C '$TMP/lua_o' --label compile_lua33_batch -- '$ROOT/bin/buster-wf-cc-stock' -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c ${LUA_SRCS[*]} > '$TDIR/compile_lua33_batch.txt'"
run_snap_locked "wf_bench compile lua lvm.c single" bash -c "'$ROOT/bin/wf_bench' --cpu 2 --reps 15 --perf-reps 5 --perf-raw '$TDIR/perf_lua_lvm.json' --label compile_lua_lvm -- '$ROOT/bin/buster-wf-cc-stock' -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c '$HOME/buster-fast-bench/wf-ceiling-agy/corpora/lua/lua-5.4.8/src/lvm.c' -o '$TMP/lvm_b.o' > '$TDIR/compile_lua_lvm.txt'"
run_snap_locked "wf_bench link lua33" bash -c "'$ROOT/bin/wf_bench' --cpu 2 --reps 11 --label link_lua33 -- '$CL' -no-pie '$ROOT/work/lua/obj_stock'/*.o -lm -ldl -o '$TMP/lua_bin' > '$TDIR/link_lua33.txt'"
for name in arithmetic calls closures strings tables; do
    run_snap_locked "wf_bench run lua $name" bash -c "'$ROOT/bin/wf_bench' --cpu 2 --reps 15 --label run_lua_${name} -- '$ROOT/work/lua/lua_stock' '$LUA_SCRIPTS/${name}.lua' > '$TDIR/run_lua_${name}.txt'"
done
run_snap_locked "wf_bench run lua unit_min" bash -c "'$ROOT/bin/wf_bench' --cpu 2 --reps 15 --label run_lua_unit_min -- '$ROOT/work/lua/lua_stock' '$ROOT/work/lua/unit_min.lua' > '$TDIR/run_lua_unit_min.txt'"

# 3. RAD Debugger (radbin, lnk, raddbg) compile, link, run
RAD_CC_FLAGS=(-c -w -O0 -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I../src -I../local -I../../headers/gui/freetype2 -I../../headers/gui/libpng16 -isystem ../../headers/gui -isystem ../../headers/clang -isystem ../../headers/system)
run_snap_locked "wf_bench compile radbin" bash -c 'exec "$@" > "'"$TDIR"'/compile_radbin.txt"' _ "$ROOT/bin/wf_bench" --cpu 2 --reps 15 --perf-reps 5 --perf-raw "$TDIR/perf_radbin.json" -C "$RAD_BUILD" --label compile_radbin -- "$ROOT/bin/buster-wf-cc-stock" "${RAD_CC_FLAGS[@]}" ../src/radbin/radbin_main.c -o "$TMP/radbin_b.o"
run_snap_locked "wf_bench compile lnk" bash -c 'exec "$@" > "'"$TDIR"'/compile_lnk.txt"' _ "$ROOT/bin/wf_bench" --cpu 2 --reps 15 --perf-reps 5 --perf-raw "$TDIR/perf_lnk.json" -C "$RAD_BUILD" --label compile_lnk -- "$ROOT/bin/buster-wf-cc-stock" "${RAD_CC_FLAGS[@]}" ../src/linker/lnk.c -o "$TMP/lnk_b.o"
run_snap_locked "wf_bench compile raddbg" bash -c 'exec "$@" > "'"$TDIR"'/compile_raddbg.txt"' _ "$ROOT/bin/wf_bench" --cpu 2 --reps 11 --perf-reps 5 --perf-raw "$TDIR/perf_raddbg.json" -C "$RAD_BUILD" --label compile_raddbg -- "$ROOT/bin/buster-wf-cc-stock" "${RAD_CC_FLAGS[@]}" ../src/raddbg/raddbg_main.c -o "$TMP/raddbg_b.o"

run_snap_locked "wf_bench link radbin" bash -c "'$ROOT/bin/wf_bench' --cpu 2 --reps 11 --label link_radbin -- '$CL' -no-pie -Wl,--start-group '$ROOT/work/rad/radbin_stock.o' '$ROOT/work/rad/b3_sse2.o' '$ROOT/work/rad/b3_sse41.o' '$ROOT/work/rad/b3_avx2.o' '$ROOT/work/rad/b3_avx512.o' -latomic -Wl,--end-group -lpthread -lm -lrt -ldl -o '$TMP/radbin_bin' > '$TDIR/link_radbin.txt'"
run_snap_locked "wf_bench link lnk" bash -c "'$ROOT/bin/wf_bench' --cpu 2 --reps 11 --label link_lnk -- '$CL' -no-pie -Wl,--start-group '$ROOT/work/rad/lnk_stock.o' '$ROOT/work/rad/b3_sse2.o' '$ROOT/work/rad/b3_sse41.o' '$ROOT/work/rad/b3_avx2.o' '$ROOT/work/rad/b3_avx512.o' -latomic -Wl,--end-group -lpthread -lm -lrt -ldl -o '$TMP/lnk_bin' > '$TDIR/link_lnk.txt'"
run_snap_locked "wf_bench link raddbg" bash -c "'$ROOT/bin/wf_bench' --cpu 2 --reps 11 --label link_raddbg -- '$CL' -no-pie -Wl,--start-group '$ROOT/work/rad/raddbg_stock.o' '$ROOT/work/rad/b3_sse2.o' '$ROOT/work/rad/b3_sse41.o' '$ROOT/work/rad/b3_avx2.o' '$ROOT/work/rad/b3_avx512.o' -latomic -Wl,--end-group -lpthread -lm -lrt -ldl -lX11 -lXext -lXfixes -lXrandr -lGL -lEGL -lfreetype -o '$TMP/raddbg_bin' > '$TDIR/link_raddbg.txt'"

run_snap_locked "wf_bench run radbin --rdi" bash -c "HOME='$TMP/rad_run' '$ROOT/bin/wf_bench' --cpu 2 --reps 11 -C '$TMP/rad_run' --label run_radbin_rdi -- '$ROOT/work/rad/radbin_stock' --rdi '$ROOT/work/rad/rad_server_c0' --out:'$TMP/rad_run/rb.rdi' --thread_count:1 > '$TDIR/run_radbin_rdi.txt'"
run_snap_locked "wf_bench run radbin --breakpad" bash -c "HOME='$TMP/rad_run' '$ROOT/bin/wf_bench' --cpu 2 --reps 11 -C '$TMP/rad_run' --label run_radbin_breakpad -- '$ROOT/work/rad/radbin_stock' --breakpad '$ROOT/work/rad/rad_server_c0' --out:'$TMP/rad_run/rb.sym' --thread_count:1 > '$TDIR/run_radbin_breakpad.txt'"
run_snap_locked "wf_bench run lnk /BREPRO" bash -c "HOME='$TMP/rad_run' '$ROOT/bin/wf_bench' --cpu 2 --reps 11 -C '$ROOT/work/rad/win' --label run_lnk_brepro -- '$ROOT/work/rad/lnk_stock' /BREPRO /NODEFAULTLIB /ENTRY:mainCRTStartup /SUBSYSTEM:CONSOLE /DEBUG:FULL /RAD_DEBUG /RAD_WORKERS:1 /OUT:bench_win.exe u0.obj u1.obj u2.obj u3.obj u4.obj u5.obj u6.obj > '$TDIR/run_lnk_brepro.txt'"
run_snap_locked "wf_bench run raddbg --bin --rdi" bash -c "HOME='$TMP/rad_run' '$ROOT/bin/wf_bench' --cpu 2 --reps 11 -C '$TMP/rad_run' --label run_raddbg_bin_rdi -- '$ROOT/work/rad/raddbg_stock' --bin --rdi '$ROOT/work/rad/rad_server_c0' --out:'$TMP/rad_run/rdbg.rdi' --thread_count:1 > '$TDIR/run_raddbg_bin_rdi.txt'"

# 4. c-testsuite 220 compile (batch + single-process list), link, run (uninstrumented stock!)
mapfile -t CT_SRCS < <(find "$CTEST_DIR" -maxdepth 1 -name '[0-9]*.c' | sort)
run_snap_locked "wf_bench compile ctest220 batch" bash -c "'$ROOT/bin/wf_bench' --cpu 2 --reps 15 --perf-reps 5 --perf-raw '$TDIR/perf_ctest_batch.json' -C '$TMP/ctest_o' --label compile_ctest_batch -- '$ROOT/bin/buster-wf-cc-stock' -w -c ${CT_SRCS[*]} > '$TDIR/compile_ctest_batch.txt'"
: > "$TMP/ctest_perproc.list"
for s in "${CT_SRCS[@]}"; do
    b=$(basename "$s" .c)
    echo "$ROOT/bin/buster-wf-cc-stock -w -c $s -o $TMP/ctest_o/$b.o" >> "$TMP/ctest_perproc.list"
done
run_snap_locked "wf_bench compile ctest220 perproc" bash -c "'$ROOT/bin/wf_bench' --cpu 2 --reps 7 --perf-reps 3 --perf-raw '$TDIR/perf_ctest_perproc.json' --perproc-list '$TMP/ctest_perproc.list' --label compile_ctest_perproc > '$TDIR/compile_ctest_perproc.txt'"

mkdir -p "$TMP/ctest_stock_exe"
run_snap_locked "build stock ctest exes part1" bash -c "
  set -euo pipefail
  mapfile -t ALL < <(find '$CTEST_DIR' -maxdepth 1 -name '[0-9]*.c' | sort)
  for ((i=0; i<110; i++)); do
    b=\$(basename \"\${ALL[\$i]}\" .c)
    '$CL' -no-pie '$ROOT/work/ctest/obj_stock/'\"\$b\".o -lm -o '$TMP/ctest_stock_exe/'\"\$b\"
  done
"
run_snap_locked "build stock ctest exes part2" bash -c "
  set -euo pipefail
  mapfile -t ALL < <(find '$CTEST_DIR' -maxdepth 1 -name '[0-9]*.c' | sort)
  for ((i=110; i<\${#ALL[@]}; i++)); do
    b=\$(basename \"\${ALL[\$i]}\" .c)
    '$CL' -no-pie '$ROOT/work/ctest/obj_stock/'\"\$b\".o -lm -o '$TMP/ctest_stock_exe/'\"\$b\"
  done
"
run_snap_locked "wf_bench link ctest single 00100" bash -c "'$ROOT/bin/wf_bench' --cpu 2 --reps 11 --label link_ctest_one -- '$CL' -no-pie '$ROOT/work/ctest/obj_stock/00100.o' -lm -o '$TMP/ct_one' > '$TDIR/link_ctest_one.txt'"
run_snap_locked "wf_bench run ctest single 00100" bash -c "'$ROOT/bin/wf_bench' --cpu 2 --reps 15 --label run_ctest_one -- '$TMP/ct_one' > '$TDIR/run_ctest_one.txt'"
: > "$TMP/ctest_run.list"
for s in "${CT_SRCS[@]}"; do
    b=$(basename "$s" .c)
    echo "$TMP/ctest_stock_exe/$b" >> "$TMP/ctest_run.list"
done
run_snap_locked "wf_bench run ctest220 stock all" bash -c "'$ROOT/bin/wf_bench' --cpu 2 --reps 5 --perproc-list '$TMP/ctest_run.list' --label run_ctest220_all > '$TDIR/run_ctest220_all.txt'"

rm -rf "$TMP"
echo "ALL_TIMINGS_AND_PERF_DONE"
