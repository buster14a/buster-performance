#!/usr/bin/env bash
# Stage 4: Measurement A — Complete compile + external link + runtime baselines on CPU 2:
#   - buster-wf-cc compile (stock)
#   - clang -no-pie (ld.bfd), clang -no-pie -fuse-ld=lld, direct ld.lld
#   - buster-ld cold (link-foreign)
#   - buster-ld daemon (#4610: warm0, touch1, edit1-exact, edit1-grow, full-relink, ctest-220 cold-first)
#   - runtime execution baselines for all workloads
set -euo pipefail
export LC_ALL=C

ROOT="$HOME/buster-fast-bench/census-5253-5255-5292"
CL="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"
LLD="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/ld.lld"
LOCK="$HOME/buster-fast-bench/exclusive.sh"

SQL_DIR="/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite"
LUA_SRC="$HOME/buster-fast-bench/census-5321-5287/corpora/lua-5.4.8/src"
LUA_SCRIPTS="$HOME/buster-fast-bench/census-5321-5287/corpora/lua_scripts"
RAD_ROOT="$HOME/buster-fast-bench/census-5254-5282-5289/corpora/rad"
RAD_BUILD="$RAD_ROOT/raddebugger/build"
CTEST_DIR="$HOME/buster-fast-bench/4332-claude/build/c-testsuite/tests/single-exec"

export EXCLUSIVE_OWNER="antigravity-5253-5255-5292"
export EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5253"

HLOG="$ROOT/raw/host_activity.txt"
WORK="$ROOT/work"
OUT="$ROOT/raw/baselines"
TMP="/dev/shm/wf5253_base"
rm -rf "$OUT" "$TMP"
mkdir -p "$OUT"/{compile,link_bfd,link_lld,link_lld_raw,link_bld_cold,link_bld_daemon,runtime,perf_json} "$TMP"/{lua_o,ctest_o,ctest_exe,daemon_work,rt_rad}

WFB="$ROOT/bin/wf_bench"
WDB="$ROOT/bin/wf_daemon_bench"
WFCC="$ROOT/bin/buster-wf-cc-stock"
BLD="$ROOT/bin/buster-ld"
BLDC="$ROOT/bin/buster-ldc"

run_snap_locked() {
    local title="$1"; shift
    EXCLUSIVE_TITLE="census s4 base: $title" "$LOCK" timeout -k 5 180 bash -c '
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
B3_OBJS=("$WORK/fixtures/b3_sse2.o" "$WORK/fixtures/b3_sse41.o" "$WORK/fixtures/b3_avx2.o" "$WORK/fixtures/b3_avx512.o")
RAD_LIBS=(-latomic -Wl,--end-group -lpthread -lm -lrt -ldl)
RADDBG_LIBS=(-latomic -Wl,--end-group -lpthread -lm -lrt -ldl -lX11 -lXext -lXfixes -lXrandr -lGL -lEGL -lfreetype)

# ---------------------------------------------------------------------------
# 1. Stock buster-wf-cc compile baselines (re-verified on origin/main 547ac4f1)
# ---------------------------------------------------------------------------
run_snap_locked "compile sqlite3+shell+empty" bash -c "
  set -euo pipefail
  '$WFB' --cpu 2 --reps 21 --perf-reps 5 --label wf_sqlite3 --perf-raw '$OUT/perf_json/cmp_sqlite3.json' -- '$WFCC' -c -w ${SQL_FLAGS[*]} '$SQL_DIR/sqlite3.c' -o '$TMP/s3.o' > '$OUT/compile/sqlite3.txt'
  '$WFB' --cpu 2 --reps 21 --perf-reps 5 --label wf_shell --perf-raw '$OUT/perf_json/cmp_shell.json' -- '$WFCC' -c -w ${SQL_FLAGS[*]} '$SQL_DIR/shell.c' -o '$TMP/sh.o' > '$OUT/compile/shell.txt'
  '$WFB' --cpu 2 --reps 21 --perf-reps 5 --label wf_empty --perf-raw '$OUT/perf_json/cmp_empty.json' -- '$WFCC' -c -w '$WORK/fixtures/empty.c' -o '$TMP/empty.o' > '$OUT/compile/empty.txt'
"

run_snap_locked "compile lua33 batch + lvm single" bash -c "
  set -euo pipefail
  mapfile -t LF < '$WORK/fixtures/lua33.list'
  '$WFB' --cpu 2 --reps 21 --perf-reps 5 -C '$TMP/lua_o' --label wf_lua33_batch --perf-raw '$OUT/perf_json/cmp_lua33_batch.json' -- '$WFCC' -c -w ${LUA_FLAGS[*]} \"\${LF[@]}\" > '$OUT/compile/lua33_batch.txt'
  '$WFB' --cpu 2 --reps 21 --perf-reps 5 --label wf_lua_lvm --perf-raw '$OUT/perf_json/cmp_lua_lvm.json' -- '$WFCC' -c -w ${LUA_FLAGS[*]} '$LUA_SRC/lvm.c' -o '$TMP/lvm.o' > '$OUT/compile/lua_lvm.txt'
"

# Lua 33 per-proc list
: > "$TMP/lua33_perproc.list"
while IFS= read -r f; do
    b=$(basename "$f" .c)
    echo "$WFCC -c -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -I$LUA_SRC $f -o $TMP/lua_o/${b}.o" >> "$TMP/lua33_perproc.list"
done < "$WORK/fixtures/lua33.list"
run_snap_locked "compile lua33 per-proc" \
    "$WFB" --cpu 2 --reps 9 --perf-reps 3 --label wf_lua33_perproc --perf-raw "$OUT/perf_json/cmp_lua33_perproc.json" --perproc-list "$TMP/lua33_perproc.list" > "$OUT/compile/lua33_perproc.txt"

run_snap_locked "compile radbin+lnk+raddbg" bash -c '
  set -euo pipefail
  WFB="$1"; WFCC="$2"; TMP="$3"; OUT="$4"; RB="$5"; shift 5
  "$WFB" --cpu 2 --reps 21 --perf-reps 5 -C "$RB" --label wf_radbin --perf-raw "$OUT/perf_json/cmp_radbin.json" -- "$WFCC" -c -w "$@" ../src/radbin/radbin_main.c -o "$TMP/rb.o" > "$OUT/compile/radbin.txt"
  "$WFB" --cpu 2 --reps 21 --perf-reps 5 -C "$RB" --label wf_lnk --perf-raw "$OUT/perf_json/cmp_lnk.json" -- "$WFCC" -c -w "$@" ../src/linker/lnk.c -o "$TMP/lnk.o" > "$OUT/compile/lnk.txt"
  "$WFB" --cpu 2 --reps 15 --perf-reps 5 -C "$RB" --label wf_raddbg --perf-raw "$OUT/perf_json/cmp_raddbg.json" -- "$WFCC" -c -w "$@" ../src/raddbg/raddbg_main.c -o "$TMP/rdbg.o" > "$OUT/compile/raddbg.txt"
' _ "$WFB" "$WFCC" "$TMP" "$OUT" "$RAD_BUILD" "${RAD_FLAGS[@]}"

# c-testsuite: 00001, 00100, 220 batch, 220 per-proc
: > "$TMP/ctest_perproc.list"
while IFS= read -r f; do
    b=$(basename "$f" .c)
    echo "$WFCC -c -w $f -o $TMP/ctest_o/${b}.o" >> "$TMP/ctest_perproc.list"
done < "$WORK/fixtures/ctest220.list"
run_snap_locked "compile ctest 00001 + 00100 + 220 batch + 220 per-proc" bash -c "
  set -euo pipefail
  mapfile -t CF < '$WORK/fixtures/ctest220.list'
  '$WFB' --cpu 2 --reps 21 --perf-reps 9 --label wf_ctest_00001 --perf-raw '$OUT/perf_json/cmp_ctest_00001.json' -- '$WFCC' -c -w '$CTEST_DIR/00001.c' -o '$TMP/c1.o' > '$OUT/compile/ctest_00001.txt'
  '$WFB' --cpu 2 --reps 21 --perf-reps 9 --label wf_ctest_00100 --perf-raw '$OUT/perf_json/cmp_ctest_00100.json' -- '$WFCC' -c -w '$CTEST_DIR/00100.c' -o '$TMP/c100.o' > '$OUT/compile/ctest_00100.txt'
  '$WFB' --cpu 2 --reps 21 --perf-reps 5 -C '$TMP/ctest_o' --label wf_ctest220_batch --perf-raw '$OUT/perf_json/cmp_ctest220_batch.json' -- '$WFCC' -c -w \"\${CF[@]}\" > '$OUT/compile/ctest220_batch.txt'
  '$WFB' --cpu 2 --reps 9 --perf-reps 3 --label wf_ctest220_perproc --perf-raw '$OUT/perf_json/cmp_ctest220_perproc.json' --perproc-list '$TMP/ctest_perproc.list' > '$OUT/compile/ctest220_perproc.txt'
"

# ---------------------------------------------------------------------------
# 2. External linkers: clang -no-pie (ld.bfd), clang -no-pie -fuse-ld=lld, direct ld.lld, buster-ld cold
# ---------------------------------------------------------------------------
mapfile -t LUA_O < "$WORK/fixtures/lua_obj_stock.list"

# 2a. clang -no-pie (ld.bfd)
run_snap_locked "link clang-bfd empty + sqlite + lua" bash -c "
  set -euo pipefail
  mapfile -t LO < '$WORK/fixtures/lua_obj_stock.list'
  '$WFB' --cpu 2 --reps 15 --perf-reps 5 --label bfd_empty_c --perf-raw '$OUT/perf_json/bfd_empty_c.json' -- '$CL' -no-pie '$WORK/obj_stock/empty.o' -lm -o '$TMP/ex' > '$OUT/link_bfd/empty_c.txt'
  '$WFB' --cpu 2 --reps 15 --perf-reps 5 --label bfd_sqlite3_shell --perf-raw '$OUT/perf_json/bfd_sqlite3_shell.json' -- '$CL' -no-pie '$WORK/obj_stock/sqlite3.o' '$WORK/obj_stock/shell.o' -lm -lpthread -ldl -o '$TMP/ex' > '$OUT/link_bfd/sqlite3_shell.txt'
  '$WFB' --cpu 2 --reps 15 --perf-reps 5 --label bfd_lua33 --perf-raw '$OUT/perf_json/bfd_lua33.json' -- '$CL' -no-pie \"\${LO[@]}\" -lm -ldl -o '$TMP/ex' > '$OUT/link_bfd/lua33.txt'
"

run_snap_locked "link clang-bfd radbin + lnk + raddbg + ctest1" bash -c "
  set -euo pipefail
  B3=('$WORK/fixtures/b3_sse2.o' '$WORK/fixtures/b3_sse41.o' '$WORK/fixtures/b3_avx2.o' '$WORK/fixtures/b3_avx512.o')
  '$WFB' --cpu 2 --reps 15 --perf-reps 5 --label bfd_radbin --perf-raw '$OUT/perf_json/bfd_radbin.json' -- '$CL' -no-pie -Wl,--start-group '$WORK/obj_stock/radbin.o' \"\${B3[@]}\" -latomic -Wl,--end-group -lpthread -lm -lrt -ldl -o '$TMP/ex' > '$OUT/link_bfd/radbin.txt'
  '$WFB' --cpu 2 --reps 15 --perf-reps 5 --label bfd_lnk --perf-raw '$OUT/perf_json/bfd_lnk.json' -- '$CL' -no-pie -Wl,--start-group '$WORK/obj_stock/lnk.o' \"\${B3[@]}\" -latomic -Wl,--end-group -lpthread -lm -lrt -ldl -o '$TMP/ex' > '$OUT/link_bfd/lnk.txt'
  '$WFB' --cpu 2 --reps 11 --perf-reps 5 --label bfd_raddbg --perf-raw '$OUT/perf_json/bfd_raddbg.json' -- '$CL' -no-pie -Wl,--start-group '$WORK/obj_stock/raddbg.o' \"\${B3[@]}\" -latomic -Wl,--end-group -lpthread -lm -lrt -ldl -lX11 -lXext -lXfixes -lXrandr -lGL -lEGL -lfreetype -o '$TMP/ex' > '$OUT/link_bfd/raddbg.txt'
  '$WFB' --cpu 2 --reps 15 --perf-reps 5 --label bfd_ctest_00001 --perf-raw '$OUT/perf_json/bfd_ctest_00001.json' -- '$CL' -no-pie '$WORK/obj_stock/ctest/00001.o' -lm -o '$TMP/ex' > '$OUT/link_bfd/ctest_00001.txt'
  '$WFB' --cpu 2 --reps 15 --perf-reps 5 --label bfd_ctest_00100 --perf-raw '$OUT/perf_json/bfd_ctest_00100.json' -- '$CL' -no-pie '$WORK/obj_stock/ctest/00100.o' -lm -o '$TMP/ex' > '$OUT/link_bfd/ctest_00100.txt'
"

# 2b. clang -no-pie -fuse-ld=lld
run_snap_locked "link clang-lld empty + sqlite + lua" bash -c "
  set -euo pipefail
  mapfile -t LO < '$WORK/fixtures/lua_obj_stock.list'
  '$WFB' --cpu 2 --reps 15 --perf-reps 5 --label lld_empty_c --perf-raw '$OUT/perf_json/lld_empty_c.json' -- '$CL' -no-pie -fuse-ld=lld '$WORK/obj_stock/empty.o' -lm -o '$TMP/ex' > '$OUT/link_lld/empty_c.txt'
  '$WFB' --cpu 2 --reps 15 --perf-reps 5 --label lld_sqlite3_shell --perf-raw '$OUT/perf_json/lld_sqlite3_shell.json' -- '$CL' -no-pie -fuse-ld=lld '$WORK/obj_stock/sqlite3.o' '$WORK/obj_stock/shell.o' -lm -lpthread -ldl -o '$TMP/ex' > '$OUT/link_lld/sqlite3_shell.txt'
  '$WFB' --cpu 2 --reps 15 --perf-reps 5 --label lld_lua33 --perf-raw '$OUT/perf_json/lld_lua33.json' -- '$CL' -no-pie -fuse-ld=lld \"\${LO[@]}\" -lm -ldl -o '$TMP/ex' > '$OUT/link_lld/lua33.txt'
"

run_snap_locked "link clang-lld radbin + lnk + raddbg + ctest1" bash -c "
  set -euo pipefail
  B3=('$WORK/fixtures/b3_sse2.o' '$WORK/fixtures/b3_sse41.o' '$WORK/fixtures/b3_avx2.o' '$WORK/fixtures/b3_avx512.o')
  '$WFB' --cpu 2 --reps 15 --perf-reps 5 --label lld_radbin --perf-raw '$OUT/perf_json/lld_radbin.json' -- '$CL' -no-pie -fuse-ld=lld -Wl,--start-group '$WORK/obj_stock/radbin.o' \"\${B3[@]}\" -latomic -Wl,--end-group -lpthread -lm -lrt -ldl -o '$TMP/ex' > '$OUT/link_lld/radbin.txt'
  '$WFB' --cpu 2 --reps 15 --perf-reps 5 --label lld_lnk --perf-raw '$OUT/perf_json/lld_lnk.json' -- '$CL' -no-pie -fuse-ld=lld -Wl,--start-group '$WORK/obj_stock/lnk.o' \"\${B3[@]}\" -latomic -Wl,--end-group -lpthread -lm -lrt -ldl -o '$TMP/ex' > '$OUT/link_lld/lnk.txt'
  '$WFB' --cpu 2 --reps 11 --perf-reps 5 --label lld_raddbg --perf-raw '$OUT/perf_json/lld_raddbg.json' -- '$CL' -no-pie -fuse-ld=lld -Wl,--start-group '$WORK/obj_stock/raddbg.o' \"\${B3[@]}\" -latomic -Wl,--end-group -lpthread -lm -lrt -ldl -lX11 -lXext -lXfixes -lXrandr -lGL -lEGL -lfreetype -o '$TMP/ex' > '$OUT/link_lld/raddbg.txt'
  '$WFB' --cpu 2 --reps 15 --perf-reps 5 --label lld_ctest_00001 --perf-raw '$OUT/perf_json/lld_ctest_00001.json' -- '$CL' -no-pie -fuse-ld=lld '$WORK/obj_stock/ctest/00001.o' -lm -o '$TMP/ex' > '$OUT/link_lld/ctest_00001.txt'
  '$WFB' --cpu 2 --reps 15 --perf-reps 5 --label lld_ctest_00100 --perf-raw '$OUT/perf_json/lld_ctest_00100.json' -- '$CL' -no-pie -fuse-ld=lld '$WORK/obj_stock/ctest/00100.o' -lm -o '$TMP/ex' > '$OUT/link_lld/ctest_00100.txt'
"

# 2c. Direct ld.lld (exposes clang driver overhead!)
run_snap_locked "link direct ld.lld all workloads" bash -c "
  set -euo pipefail
  for w in empty_c empty_sqlite empty_rad empty_raddbg sqlite3_shell lua33 radbin lnk raddbg; do
    '$WFB' --cpu 2 --reps 15 --perf-reps 5 --label lld_raw_\$w --perf-raw '$OUT/perf_json/lld_raw_'\"\${w}.json\" -- '$LLD' --threads=1 @'$WORK/rsp/'\"\${w}_stock.rsp\" > '$OUT/link_lld_raw/'\"\${w}.txt\"
  done
  '$WFB' --cpu 2 --reps 15 --perf-reps 5 --label lld_raw_ctest_00001 --perf-raw '$OUT/perf_json/lld_raw_ctest_00001.json' -- '$LLD' --threads=1 @'$WORK/rsp/ctest_stock/00001.rsp' > '$OUT/link_lld_raw/ctest_00001.txt'
"

# 2d. buster-ld cold (link-foreign, CPU 2 -> 1 lane)
run_snap_locked "link buster-ld cold empties + sqlite + lua" bash -c "
  set -euo pipefail
  for w in empty_c empty_sqlite empty_rad empty_raddbg sqlite3_shell lua33; do
    '$WFB' --cpu 2 --reps 21 --perf-reps 9 --label bld_cold_\$w --perf-raw '$OUT/perf_json/bld_cold_'\"\${w}.json\" -- '$BLD' @'$WORK/rsp/'\"\${w}_stock.rsp\" > '$OUT/link_bld_cold/'\"\${w}.txt\"
  done
"

run_snap_locked "link buster-ld cold radbin + lnk + raddbg + ctest1" bash -c "
  set -euo pipefail
  for w in radbin lnk raddbg; do
    '$WFB' --cpu 2 --reps 21 --perf-reps 9 --label bld_cold_\$w --perf-raw '$OUT/perf_json/bld_cold_'\"\${w}.json\" -- '$BLD' @'$WORK/rsp/'\"\${w}_stock.rsp\" > '$OUT/link_bld_cold/'\"\${w}.txt\"
  done
  '$WFB' --cpu 2 --reps 21 --perf-reps 9 --label bld_cold_ctest_00001 --perf-raw '$OUT/perf_json/bld_cold_ctest_00001.json' -- '$BLD' @'$WORK/rsp/ctest_stock/00001.rsp' > '$OUT/link_bld_cold/ctest_00001.txt'
  '$WFB' --cpu 2 --reps 21 --perf-reps 9 --label bld_cold_ctest_00100 --perf-raw '$OUT/perf_json/bld_cold_ctest_00100.json' -- '$BLD' @'$WORK/rsp/ctest_stock/00100.rsp' > '$OUT/link_bld_cold/ctest_00100.txt'
"

# 2e. c-testsuite 220 across all 4 cold linkers (separate lock holds so each is < 10s)
: > "$TMP/ctest_bfd.list"
: > "$TMP/ctest_lld.list"
: > "$TMP/ctest_lld_raw.list"
: > "$TMP/ctest_bld_cold.list"
for o in "$WORK/obj_stock/ctest"/*.o; do
    s=$(basename "$o" .o)
    echo "$CL -no-pie $o -lm -o $TMP/ctest_exe/bfd_$s" >> "$TMP/ctest_bfd.list"
    echo "$CL -no-pie -fuse-ld=lld $o -lm -o $TMP/ctest_exe/lld_$s" >> "$TMP/ctest_lld.list"
    echo "$LLD --threads=1 @$WORK/rsp/ctest_stock/${s}.rsp" >> "$TMP/ctest_lld_raw.list"
    echo "$BLD @$WORK/rsp/ctest_stock/${s}.rsp" >> "$TMP/ctest_bld_cold.list"
done

run_snap_locked "link ctest220 clang-bfd" "$WFB" --cpu 2 --reps 3 --perf-reps 1 --label bfd_ctest220 --perf-raw "$OUT/perf_json/bfd_ctest220.json" --perproc-list "$TMP/ctest_bfd.list" > "$OUT/link_bfd/ctest220.txt"
run_snap_locked "link ctest220 clang-lld" "$WFB" --cpu 2 --reps 3 --perf-reps 1 --label lld_ctest220 --perf-raw "$OUT/perf_json/lld_ctest220.json" --perproc-list "$TMP/ctest_lld.list" > "$OUT/link_lld/ctest220.txt"
run_snap_locked "link ctest220 direct ld.lld" "$WFB" --cpu 2 --reps 5 --perf-reps 3 --label lld_raw_ctest220 --perf-raw "$OUT/perf_json/lld_raw_ctest220.json" --perproc-list "$TMP/ctest_lld_raw.list" > "$OUT/link_lld_raw/ctest220.txt"
run_snap_locked "link ctest220 buster-ld cold" "$WFB" --cpu 2 --reps 9 --perf-reps 3 --label bld_cold_ctest220 --perf-raw "$OUT/perf_json/bld_cold_ctest220.json" --perproc-list "$TMP/ctest_bld_cold.list" > "$OUT/link_bld_cold/ctest220.txt"

# ---------------------------------------------------------------------------
# 3. Build REAL edit1-exact and edit1-grow .o variants for buster-ld daemon (#4610)
# ---------------------------------------------------------------------------
run_snap_locked "build real edit1-exact and edit1-grow .o variants" bash -c '
  set -euo pipefail
  WFCC="$1"; WORK="$2"; SQL_DIR="$3"; LUA_SRC="$4"; RAD_BUILD="$5"; CTEST_DIR="$6"
  ES="$WORK/edit_src"; EO="$WORK/edit_obj"
  mkdir -p "$ES" "$EO"

  # Helper: append a global probe function at end of unit
  # A: exact size 1, B: exact same size (different imm), G: grown (+48-64B .text)
  PROBE_A="int __wf_edit_probe(int x) { return x + 11; }"
  PROBE_B="int __wf_edit_probe(int x) { return x + 22; }"
  PROBE_G="int __wf_edit_probe(int x) { volatile int a = x + 11; volatile int b = a * 3; volatile int c = b ^ 99; volatile int d = c + a; return d + b; }"

  # sqlite3
  cat "$SQL_DIR/sqlite3.c" <(echo "$PROBE_A") > "$ES/sqlite3_a.c"
  cat "$SQL_DIR/sqlite3.c" <(echo "$PROBE_B") > "$ES/sqlite3_b.c"
  cat "$SQL_DIR/sqlite3.c" <(echo "$PROBE_G") > "$ES/sqlite3_g.c"
  for s in a b g; do
    taskset -c 2 "$WFCC" -c -w -I"$SQL_DIR" -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "$ES/sqlite3_${s}.c" -o "$EO/sqlite3_${s}.o"
  done

  # Lua lvm.c
  cat "$LUA_SRC/lvm.c" <(echo "$PROBE_A") > "$ES/lvm_a.c"
  cat "$LUA_SRC/lvm.c" <(echo "$PROBE_B") > "$ES/lvm_b.c"
  cat "$LUA_SRC/lvm.c" <(echo "$PROBE_G") > "$ES/lvm_g.c"
  for s in a b g; do
    taskset -c 2 "$WFCC" -c -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -I"$LUA_SRC" "$ES/lvm_${s}.c" -o "$EO/lvm_${s}.o"
  done

  # ctest 00001.c
  cat "$CTEST_DIR/00001.c" <(echo "$PROBE_A") > "$ES/ctest1_a.c"
  cat "$CTEST_DIR/00001.c" <(echo "$PROBE_B") > "$ES/ctest1_b.c"
  cat "$CTEST_DIR/00001.c" <(echo "$PROBE_G") > "$ES/ctest1_g.c"
  for s in a b g; do
    taskset -c 2 "$WFCC" -c -w "$ES/ctest1_${s}.c" -o "$EO/ctest1_${s}.o"
  done

  # RAD units (preserve unity first-64KB #include pattern and relative paths via -I../src/...)
  RAD_FLAGS=(
    -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES
    -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1
    "-DBUILD_GIT_HASH=\"5b0d5f6\""
    -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103
    -nostdinc -I../src -I../local
    -I../../headers/gui/freetype2 -I../../headers/gui/libpng16
    -isystem ../../headers/gui -isystem ../../headers/clang -isystem ../../headers/system
  )
  cd "$RAD_BUILD"
  for spec in "radbin:../src/radbin/radbin_main.c:-I../src/radbin" "lnk:../src/linker/lnk.c:-I../src/linker" "raddbg:../src/raddbg/raddbg_main.c:-I../src/raddbg"; do
    IFS=: read -r nm rel inc <<< "$spec"
    cat "$rel" <(echo "$PROBE_A") > "$ES/${nm}_a.c"
    cat "$rel" <(echo "$PROBE_B") > "$ES/${nm}_b.c"
    cat "$rel" <(echo "$PROBE_G") > "$ES/${nm}_g.c"
    for s in a b g; do
      taskset -c 2 "$WFCC" -c -w "${RAD_FLAGS[@]}" "$inc" "$ES/${nm}_${s}.c" -o "$EO/${nm}_${s}.o"
    done
  done
  ls -la "$EO/"
' _ "$WFCC" "$WORK" "$SQL_DIR" "$LUA_SRC" "$RAD_BUILD" "$CTEST_DIR"

# ---------------------------------------------------------------------------
# 4. buster-ld daemon (#4610) across warm0, touch1, edit1-exact, edit1-grow, full-relink, ctest-220
# ---------------------------------------------------------------------------
# Prepare daemon workspace (mutable copies of target .o + response files pointing into $TMP/daemon_work)
python3 - "$WORK" "$TMP/daemon_work" <<'PY'
import pathlib, shutil, sys
work = pathlib.Path(sys.argv[1])
dw = pathlib.Path(sys.argv[2])
dw.mkdir(parents=True, exist_ok=True)
(dw / "lua").mkdir(exist_ok=True)
for o in sorted((work / "obj_stock/lua").glob("*.o")):
    shutil.copy2(o, dw / "lua" / o.name)

specs = [
    ("sqlite3_shell", work / "rsp/sqlite3_shell_stock.rsp", str(work / "obj_stock/sqlite3.o"), str(dw / "sqlite3_mut.o")),
    ("lua33",         work / "rsp/lua33_stock.rsp",         str(work / "obj_stock/lua/lvm.o"), str(dw / "lua/lvm.o")),
    ("radbin",        work / "rsp/radbin_stock.rsp",        str(work / "obj_stock/radbin.o"), str(dw / "radbin_mut.o")),
    ("lnk",           work / "rsp/lnk_stock.rsp",           str(work / "obj_stock/lnk.o"), str(dw / "lnk_mut.o")),
    ("raddbg",        work / "rsp/raddbg_stock.rsp",        str(work / "obj_stock/raddbg.o"), str(dw / "raddbg_mut.o")),
    ("ctest_00001",   work / "rsp/ctest_stock/00001.rsp",   str(work / "obj_stock/ctest/00001.o"), str(dw / "ctest1_mut.o")),
]
for name, rsp_in, old_o, new_o in specs:
    lines = rsp_in.read_text().splitlines()
    out_plain = []
    i = 0
    while i < len(lines):
        if lines[i] == "-o":
            out_plain.append("-o")
            out_plain.append(str(dw / f"exe_{name}_plain"))
            i += 2
        elif lines[i] == old_o:
            out_plain.append(new_o)
            i += 1
        elif name == "lua33" and lines[i].startswith(str(work / "obj_stock/lua/")):
            out_plain.append(str(dw / "lua" / pathlib.Path(lines[i]).name))
            i += 1
        else:
            out_plain.append(lines[i])
            i += 1
    (dw / f"{name}_plain.rsp").write_text("\n".join(out_plain) + "\n")
    out_inc = [l if l != str(dw / f"exe_{name}_plain") else str(dw / f"exe_{name}_inc") for l in out_plain]
    out_inc.append("--incremental")
    (dw / f"{name}_inc.rsp").write_text("\n".join(out_inc) + "\n")
PY

for spec in \
    "sqlite3_shell:sqlite3_mut.o:sqlite3" \
    "lua33:lua/lvm.o:lvm" \
    "radbin:radbin_mut.o:radbin" \
    "lnk:lnk_mut.o:lnk" \
    "raddbg:raddbg_mut.o:raddbg" \
    "ctest_00001:ctest1_mut.o:ctest1"; do
    IFS=: read -r w mut_rel ep <<< "$spec"
    run_snap_locked "buster-ld daemon $w (warm0, touch1, edit1-exact, edit1-grow, full-relink)" bash -c "
      set -euo pipefail
      DW='$TMP/daemon_work'
      SOCK=\"\$DW/bld_${w}.sock\"
      rm -f \"\$SOCK\"
      taskset -c 2 '$BLD' --daemon --socket \"\$SOCK\" --lanes 1 >/dev/null 2>&1 &
      DPID=\$!
      trap 'kill \$DPID 2>/dev/null || true; wait \$DPID 2>/dev/null || true; rm -f \"\$SOCK\"' EXIT
      for _ in \$(seq 1 50); do [ -S \"\$SOCK\" ] && break; sleep 0.02; done
      cp '$WORK/edit_obj/${ep}_a.o' \"\$DW/$mut_rel\"

      # Seed incremental cache
      taskset -c 2 '$BLDC' --socket \"\$SOCK\" @\"\$DW/${w}_inc.rsp\"

      {
        # 1. warm0 (unchanged) + client perf stat + daemon perf stat
        '$WDB' --cpu 2 --reps 21 --warmups 2 --label daemon_${w}_warm0 --mode plain -- '$BLDC' --socket \"\$SOCK\" @\"\$DW/${w}_inc.rsp\"
        perf stat -p \$DPID -j -e cycles:u,cycles:k,instructions:u,minor-faults -- \
          '$WDB' --cpu 2 --reps 25 --warmups 0 --label daemon_${w}_warm0_srv --mode plain -- '$BLDC' --socket \"\$SOCK\" @\"\$DW/${w}_inc.rsp\" \
          >/dev/null 2> '$OUT/perf_json/daemon_${w}_warm0_srv.json'

        # 2. touch1 (bumped mtime, identical bytes)
        '$WDB' --cpu 2 --reps 21 --warmups 2 --label daemon_${w}_touch1 --mode touch --target \"\$DW/$mut_rel\" -- '$BLDC' --socket \"\$SOCK\" @\"\$DW/${w}_inc.rsp\"
        perf stat -p \$DPID -j -e cycles:u,cycles:k,instructions:u,minor-faults -- \
          '$WDB' --cpu 2 --reps 25 --warmups 0 --label daemon_${w}_touch1_srv --mode touch --target \"\$DW/$mut_rel\" -- '$BLDC' --socket \"\$SOCK\" @\"\$DW/${w}_inc.rsp\" \
          >/dev/null 2> '$OUT/perf_json/daemon_${w}_touch1_srv.json'

        # 3. edit1-exact (real 1-constant edit, same .text size, --incremental)
        '$WDB' --cpu 2 --reps 21 --warmups 2 --label daemon_${w}_edit1_exact --mode swap --target \"\$DW/$mut_rel\" --obj-a '$WORK/edit_obj/${ep}_a.o' --obj-b '$WORK/edit_obj/${ep}_b.o' -- '$BLDC' --socket \"\$SOCK\" @\"\$DW/${w}_inc.rsp\"
        perf stat -p \$DPID -j -e cycles:u,cycles:k,instructions:u,minor-faults -- \
          '$WDB' --cpu 2 --reps 21 --warmups 0 --label daemon_${w}_edit1_exact_srv --mode swap --target \"\$DW/$mut_rel\" --obj-a '$WORK/edit_obj/${ep}_a.o' --obj-b '$WORK/edit_obj/${ep}_b.o' -- '$BLDC' --socket \"\$SOCK\" @\"\$DW/${w}_inc.rsp\" \
          >/dev/null 2> '$OUT/perf_json/daemon_${w}_edit1_exact_srv.json'

        # 4. edit1-grow (real added function body growing .text, --incremental)
        '$WDB' --cpu 2 --reps 21 --warmups 2 --label daemon_${w}_edit1_grow --mode swap --target \"\$DW/$mut_rel\" --obj-a '$WORK/edit_obj/${ep}_a.o' --obj-b '$WORK/edit_obj/${ep}_g.o' -- '$BLDC' --socket \"\$SOCK\" @\"\$DW/${w}_inc.rsp\"
        perf stat -p \$DPID -j -e cycles:u,cycles:k,instructions:u,minor-faults -- \
          '$WDB' --cpu 2 --reps 21 --warmups 0 --label daemon_${w}_edit1_grow_srv --mode swap --target \"\$DW/$mut_rel\" --obj-a '$WORK/edit_obj/${ep}_a.o' --obj-b '$WORK/edit_obj/${ep}_g.o' -- '$BLDC' --socket \"\$SOCK\" @\"\$DW/${w}_inc.rsp\" \
          >/dev/null 2> '$OUT/perf_json/daemon_${w}_edit1_grow_srv.json'

        # 5. daemon full-relink (edited .o WITHOUT --incremental; cached CRT/libs + warm arenas)
        taskset -c 2 '$BLDC' --socket \"\$SOCK\" @\"\$DW/${w}_plain.rsp\"
        '$WDB' --cpu 2 --reps 21 --warmups 2 --label daemon_${w}_full_relink --mode swap --target \"\$DW/$mut_rel\" --obj-a '$WORK/edit_obj/${ep}_a.o' --obj-b '$WORK/edit_obj/${ep}_b.o' -- '$BLDC' --socket \"\$SOCK\" @\"\$DW/${w}_plain.rsp\"
        perf stat -p \$DPID -j -e cycles:u,cycles:k,instructions:u,minor-faults -- \
          '$WDB' --cpu 2 --reps 21 --warmups 0 --label daemon_${w}_full_relink_srv --mode swap --target \"\$DW/$mut_rel\" --obj-a '$WORK/edit_obj/${ep}_a.o' --obj-b '$WORK/edit_obj/${ep}_b.o' -- '$BLDC' --socket \"\$SOCK\" @\"\$DW/${w}_plain.rsp\" \
          >/dev/null 2> '$OUT/perf_json/daemon_${w}_full_relink_srv.json'
      } > '$OUT/link_bld_daemon/${w}.txt'

      # Measure buster-ldc client-side cycles/faults on warm0 (same client cost for all daemon modes)
      '$WFB' --cpu 2 --reps 21 --perf-reps 9 --label bldc_client_${w} --perf-raw '$OUT/perf_json/bldc_client_${w}.json' -- '$BLDC' --socket \"\$SOCK\" @\"\$DW/${w}_inc.rsp\" > '$OUT/link_bld_daemon/${w}_client.txt'

      # Verify runtime parity of the incremental-patched executable!
      if [ '$w' = sqlite3_shell ]; then
        \"\$DW/exe_${w}_inc\" :memory: < '$WORK/fixtures/smoke_min.sql' > \"\$DW/check_sql.out\"
        cmp -s \"\$DW/check_sql.out\" '$WORK/rt_check/bfd_stock/sql_smoke_min.out'
      elif [ '$w' = lua33 ]; then
        \"\$DW/exe_${w}_inc\" '$WORK/fixtures/unit_min.lua' > \"\$DW/check_lua.out\"
        cmp -s \"\$DW/check_lua.out\" '$WORK/rt_check/bfd_stock/lua_unit_min.out'
      elif [ '$w' = ctest_00001 ]; then
        \"\$DW/exe_${w}_inc\" > \"\$DW/check_c1.out\"
        cmp -s \"\$DW/check_c1.out\" '$CTEST_DIR/00001.c.expected'
      elif [ '$w' = radbin ]; then
        HOME=\"\$DW\" \"\$DW/exe_${w}_inc\" --rdi '$WORK/fixtures/rad_server_c0' --out:\"\$DW/check_rb.rdi\" --thread_count:1 >/dev/null 2>&1
        cmp -s \"\$DW/check_rb.rdi\" '$WORK/rt_check/bfd_stock/rb.rdi'
      elif [ '$w' = lnk ]; then
        SHW='$WORK/rt_check/win_shared'
        rm -f \"\$SHW/windows.exe\" \"\$SHW/windows.pdb\" \"\$SHW/windows.rdi\"
        (cd \"\$SHW\" && HOME=\"\$SHW\" \"\$DW/exe_${w}_inc\" /BREPRO /NODEFAULTLIB /ENTRY:mainCRTStartup /SUBSYSTEM:CONSOLE /DEBUG:FULL /RAD_DEBUG /RAD_WORKERS:1 /OUT:windows.exe u0.obj u1.obj u2.obj u3.obj u4.obj u5.obj u6.obj >/dev/null 2>&1)
        cmp -s \"\$SHW/windows.exe\" '$WORK/rt_check/bfd_stock/win/windows.exe'
      elif [ '$w' = raddbg ]; then
        HOME=\"\$DW\" \"\$DW/exe_${w}_inc\" --bin --rdi '$WORK/fixtures/rad_server_c0' --out:\"\$DW/check_rdbg.rdi\" --thread_count:1 >/dev/null 2>&1
        cmp -s \"\$DW/check_rdbg.rdi\" '$WORK/rt_check/bfd_stock/rdbg.rdi'
      fi
      echo \"DAEMON_PARITY\t$w\tPASS\" >> '$ROOT/raw/parity/runtime_parity.tsv'
    "
done

# c-testsuite 220 through buster-ld daemon (cold-first: 220 fresh tests with cached CRT/libc/libm, PLUS warm0!)
run_snap_locked "buster-ld daemon ctest220 (cold-first + warm0)" bash -c "
  set -euo pipefail
  DW='$TMP/daemon_work'
  SOCK=\"\$DW/bld_ctest220.sock\"
  rm -f \"\$SOCK\"
  mkdir -p \"\$DW/ctest_out\"
  : > \"\$DW/ctest220_bldc.list\"
  for o in '$WORK/obj_stock/ctest'/*.o; do
    s=\$(basename \"\$o\" .o)
    sed \"s|$WORK/exe/ctest/bld_stock/\$s|\$DW/ctest_out/\$s|g\" '$WORK/rsp/ctest_stock/'\"\${s}.rsp\" > \"\$DW/ctest_out/\${s}.rsp\"
    echo \"'$BLDC' --socket \$SOCK @\$DW/ctest_out/\${s}.rsp\" >> \"\$DW/ctest220_bldc.list\"
  done

  # Measure cold-first 220 distinct links across 5 fresh daemons (pre-warmed with 1 empty_c link so libc/CRT are cached)
  {
    for run_i in 1 2 3 4 5; do
      rm -f \"\$SOCK\" \"\$DW/ctest_out\"/0*
      taskset -c 2 '$BLD' --daemon --socket \"\$SOCK\" --lanes 1 >/dev/null 2>&1 &
      DPID=\$!
      for _ in \$(seq 1 50); do [ -S \"\$SOCK\" ] && break; sleep 0.02; done
      taskset -c 2 '$BLDC' --socket \"\$SOCK\" @'$WORK/rsp/empty_c_stock.rsp'
      t0=\$(date +%s%N)
      if [ \"\$run_i\" -eq 5 ]; then
        perf stat -p \$DPID -j -e cycles:u,cycles:k,instructions:u,minor-faults -- \
          '$WFB' --cpu 2 --run-list-once \"\$DW/ctest220_bldc.list\" \
          >/dev/null 2> '$OUT/perf_json/daemon_ctest220_coldfirst_srv.json'
      else
        taskset -c 2 '$WFB' --cpu 2 --run-list-once \"\$DW/ctest220_bldc.list\" >/dev/null
      fi
      t1=\$(date +%s%N)
      ms=\$(awk -v a=\"\$t0\" -v b=\"\$t1\" 'BEGIN{printf \"%.3f\", (b-a)/1e6}')
      echo \"DAEMON_CTEST220_COLDFIRST\trun=\$run_i\twall_ms=\$ms\"
      if [ \"\$run_i\" -eq 5 ]; then
        # Also measure warm0 on same daemon + client perf stat
        '$WFB' --cpu 2 --reps 9 --perf-reps 3 --label daemon_ctest220_warm0 --perf-raw '$OUT/perf_json/daemon_ctest220_warm0_cli.json' --perproc-list \"\$DW/ctest220_bldc.list\"
        perf stat -p \$DPID -j -e cycles:u,cycles:k,instructions:u,minor-faults -- \
          '$WFB' --cpu 2 --run-list-once \"\$DW/ctest220_bldc.list\" \
          >/dev/null 2> '$OUT/perf_json/daemon_ctest220_warm0_srv.json'
      fi
      kill \$DPID 2>/dev/null || true
      wait \$DPID 2>/dev/null || true
      rm -f \"\$SOCK\"
    done
  } > '$OUT/link_bld_daemon/ctest220.txt'

  # Verify all 220 daemon-built executables match .expected
  ok=0
  for o in '$WORK/obj_stock/ctest'/*.o; do
    s=\$(basename \"\$o\" .o)
    \"\$DW/ctest_out/\$s\" > \"\$DW/ct.out\"
    cmp -s \"\$DW/ct.out\" '$CTEST_DIR/'\"\${s}.c.expected\"
    ok=\$((ok + 1))
  done
  echo \"DAEMON_PARITY\tctest220\tPASS_\${ok}/220\" >> '$ROOT/raw/parity/runtime_parity.tsv'
"

# ---------------------------------------------------------------------------
# 5. Runtime execution baselines (buster-ld stock binaries on CPU 2)
# ---------------------------------------------------------------------------
ED="$WORK/exe/bld_stock"
run_snap_locked "runtime baselines sqlite + lua + ctest" bash -c "
  set -euo pipefail
  '$WFB' --cpu 2 --reps 21 --label run_sql_smoke_min -- '$ED/sqlite3_shell' :memory: '.read $WORK/fixtures/smoke_min.sql' > '$OUT/runtime/sql_smoke_min.txt'
  '$WFB' --cpu 2 --reps 21 --label run_sql_smoke_claude -- '$ED/sqlite3_shell' :memory: '.read $WORK/fixtures/smoke_claude.sql' > '$OUT/runtime/sql_smoke_claude.txt'
  '$WFB' --cpu 2 --reps 9 --label run_sql_bench -- '$ED/sqlite3_shell' :memory: '.read $WORK/fixtures/bench.sql' > '$OUT/runtime/sql_bench.txt'
  '$WFB' --cpu 2 --reps 21 --label run_lua_unit_min -- '$ED/lua33' '$WORK/fixtures/unit_min.lua' > '$OUT/runtime/lua_unit_min.txt'
  for sc in arithmetic calls closures strings tables; do
    '$WFB' --cpu 2 --reps 21 --label run_lua_\$sc -- '$ED/lua33' '$LUA_SCRIPTS/'\"\${sc}.lua\" > '$OUT/runtime/lua_'\"\${sc}.txt\"
  done
  '$WFB' --cpu 2 --reps 21 --label run_ctest_00001 -- '$WORK/exe/ctest/bld_stock/00001' > '$OUT/runtime/ctest_00001.txt'
  '$WFB' --cpu 2 --reps 21 --label run_ctest_00100 -- '$WORK/exe/ctest/bld_stock/00100' > '$OUT/runtime/ctest_00100.txt'
  : > '$TMP/ctest_run220.list'
  for o in '$WORK/obj_stock/ctest'/*.o; do
    s=\$(basename \"\$o\" .o)
    echo '$WORK/exe/ctest/bld_stock/'\"\$s\" >> '$TMP/ctest_run220.list'
  done
  '$WFB' --cpu 2 --reps 9 --label run_ctest220 --perproc-list '$TMP/ctest_run220.list' > '$OUT/runtime/ctest220.txt'
"

run_snap_locked "runtime baselines radbin + lnk + raddbg" bash -c "
  set -euo pipefail
  mkdir -p '$TMP/rt_rad/win'
  cp '$WORK/fixtures/win'/u*.obj '$TMP/rt_rad/win/'
  HOME='$TMP/rt_rad' '$WFB' --cpu 2 --reps 9 --label run_radbin_rdi -- '$ED/radbin' --rdi '$WORK/fixtures/rad_server_c0' --out:'$TMP/rt_rad/rb.rdi' --thread_count:1 > '$OUT/runtime/radbin_rdi.txt'
  HOME='$TMP/rt_rad' '$WFB' --cpu 2 --reps 15 -C '$TMP/rt_rad/win' --label run_lnk -- '$ED/lnk' /BREPRO /NODEFAULTLIB /ENTRY:mainCRTStartup /SUBSYSTEM:CONSOLE /DEBUG:FULL /RAD_DEBUG /RAD_WORKERS:1 /OUT:windows.exe u0.obj u1.obj u2.obj u3.obj u4.obj u5.obj u6.obj > '$OUT/runtime/lnk.txt'
  HOME='$TMP/rt_rad' '$WFB' --cpu 2 --reps 9 --label run_raddbg_rdi -- '$ED/raddbg' --bin --rdi '$WORK/fixtures/rad_server_c0' --out:'$TMP/rt_rad/rdbg.rdi' --thread_count:1 > '$OUT/runtime/raddbg_rdi.txt'
"

rm -rf "$TMP"
echo "STAGE 4 COMPLETE"
