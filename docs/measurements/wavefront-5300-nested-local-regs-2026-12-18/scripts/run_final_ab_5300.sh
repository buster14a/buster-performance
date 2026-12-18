#!/usr/bin/env bash
set -euo pipefail
export LC_ALL=C

ROOT="$HOME/buster-fast-bench/5300-agy"
BIN="$ROOT/bin"
OUT="$ROOT/out"
LOCKS="$ROOT/locks"
WORK="$ROOT/work"
RTB="$WORK/bench_rt"

LOCK="$HOME/buster-fast-bench/exclusive.sh"
CORPUS="/var/lib/buster-9700x/corpora/preprocessor-391e729af658"
SQL_DIR="$CORPUS/sqlite"
LUA_SRC="$HOME/buster-fast-bench/census-5321-5287/corpora/lua-5.4.8/src"
MUSL_LIST="$HOME/buster-fast-bench/census-5321-5287/corpora/musl1336.list"
RAD_ROOT="$HOME/buster-fast-bench/census-5254-5282-5289/corpora/rad"
RAD_BUILD="$RAD_ROOT/raddebugger/build"
CENSUS_REF="$HOME/buster-fast-bench/census-5253-5255-5292"
FIX="$CENSUS_REF/work/fixtures"

export EXCLUSIVE_OWNER="agy-5300"
export EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5300"

run_locked() {
    local tag="$1"
    local tsec="$2"
    shift 2
    local log_base="$LOCKS/$tag"
    local cmd_script="$LOCKS/${tag}.cmd.sh"
    {
        printf '#!/usr/bin/env bash\nset -euo pipefail\n'
        printf '{ echo "=== BEFORE $(date -u +%%FT%%TZ) cpu10=$(cat /sys/devices/system/cpu/cpu10/online 2>/dev/null || echo ?) gov=$(cat /sys/devices/system/cpu/cpu2/cpufreq/scaling_governor 2>/dev/null || echo ?) ==="; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 10; } > %q\n' "${log_base}.host.txt"
        printf 'rc=0\n'
        printf '('
        printf ' %q' "$@"
        printf ' ) || rc=$?\n'
        printf '{ echo "=== AFTER $(date -u +%%FT%%TZ) rc=$rc ==="; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 10; } >> %q\n' "${log_base}.host.txt"
        printf 'exit "$rc"\n'
    } > "$cmd_script"
    chmod +x "$cmd_script"
    EXCLUSIVE_TITLE="Wavefront #5300: $tag" "$LOCK" timeout -k 5 "$tsec" "$cmd_script" \
        2> >(tee "${log_base}.exclusive.stderr" >&2)
    echo "[$(date -u +%H:%M:%S)] DONE: $tag"
}

SQL_FLAGS=(-I"$SQL_DIR" -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION)
LUA_FLAGS=(-std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -I"$LUA_SRC")
MUSL_FLAGS=(
    -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700
    "-I$CORPUS/libc/musl/arch/x86_64"
    "-I$CORPUS/libc/musl/arch/generic"
    "-I$CORPUS/musl-generated/obj/src/internal"
    "-I$CORPUS/libc/musl/src/include"
    "-I$CORPUS/libc/musl/src/internal"
    "-I$CORPUS/musl-generated/obj/include"
    "-I$CORPUS/libc/musl/include"
    -c
)
RAD_FLAGS=(
    -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES
    -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1
    '-DBUILD_GIT_HASH="5b0d5f6"'
    -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103
    -nostdinc -I../src -I../local
    -I../../headers/gui/freetype2 -I../../headers/gui/libpng16
    -isystem ../../headers/gui -isystem ../../headers/clang -isystem ../../headers/system
)

WFB="$BIN/wf_bench"
mapfile -t LUA_FILES < "$FIX/lua33.list"
mapfile -t MUSL_FILES < "$MUSL_LIST"

# 1. 3-placement paired cold compile A/B across all 7 corpora
for pad in 0 1040 2096; do
    CB="$BIN/base/buster-wf-cc-p${pad}"
    CH="$BIN/head/buster-wf-cc-p${pad}"

    for spec in "raddbg:../src/raddbg/raddbg_main.c" "radbin:../src/radbin/radbin_main.c" "lnk:../src/linker/lnk.c"; do
        IFS=: read -r c src_rel <<< "$spec"
        tmp="/dev/shm/wf5300_p_${c}_${pad}"
        rm -rf "$tmp" && mkdir -p "$tmp/b" "$tmp/h"
        run_locked "pair_compile_${c}_p${pad}" 180 "$WFB" --cpu 2 -C "$RAD_BUILD" --reps 19 --repeat 2 \
            --raw "$OUT/ab/pair_compile/${c}_p${pad}.raw" --pair -- \
            base "$CB" -c -w "${RAD_FLAGS[@]}" "$src_rel" -o "$tmp/b/o.o" ::: \
            head "$CH" -c -w "${RAD_FLAGS[@]}" "$src_rel" -o "$tmp/h/o.o" \
            > "$OUT/ab/pair_compile/${c}_p${pad}.txt"
        rm -rf "$tmp"
    done

    for sc in sqlite3 shell; do
        tmp="/dev/shm/wf5300_p_${sc}_${pad}"
        rm -rf "$tmp" && mkdir -p "$tmp/b" "$tmp/h"
        run_locked "pair_compile_${sc}_p${pad}" 180 "$WFB" --cpu 2 --reps 19 --repeat 2 \
            --raw "$OUT/ab/pair_compile/${sc}_p${pad}.raw" --pair -- \
            base "$CB" -c -w "${SQL_FLAGS[@]}" "$SQL_DIR/${sc}.c" -o "$tmp/b/o.o" ::: \
            head "$CH" -c -w "${SQL_FLAGS[@]}" "$SQL_DIR/${sc}.c" -o "$tmp/h/o.o" \
            > "$OUT/ab/pair_compile/${sc}_p${pad}.txt"
        rm -rf "$tmp"
    done

    tmp="/dev/shm/wf5300_p_lua33_${pad}"
    rm -rf "$tmp" && mkdir -p "$tmp"
    run_locked "pair_compile_lua33_p${pad}" 180 "$WFB" --cpu 2 -C "$tmp" --reps 19 --repeat 2 \
        --raw "$OUT/ab/pair_compile/lua33_p${pad}.raw" --pair -- \
        base "$CB" -c -w "${LUA_FLAGS[@]}" "${LUA_FILES[@]}" ::: \
        head "$CH" -c -w "${LUA_FLAGS[@]}" "${LUA_FILES[@]}" \
        > "$OUT/ab/pair_compile/lua33_p${pad}.txt"
    rm -rf "$tmp"

    tmp="/dev/shm/wf5300_p_musl1336_${pad}"
    rm -rf "$tmp" && mkdir -p "$tmp"
    run_locked "pair_compile_musl1336_p${pad}" 180 "$WFB" --cpu 2 -C "$tmp" --reps 19 --repeat 2 \
        --raw "$OUT/ab/pair_compile/musl1336_p${pad}.raw" --pair -- \
        base "$CB" "${MUSL_FLAGS[@]}" "${MUSL_FILES[@]}" ::: \
        head "$CH" "${MUSL_FLAGS[@]}" "${MUSL_FILES[@]}" \
        > "$OUT/ab/pair_compile/musl1336_p${pad}.txt"
    rm -rf "$tmp"
done

# 2. Non-multiplexed --perf-stages 5 (base vs head)
for arm in base head; do
    WF="$BIN/${arm}/buster-wf"
    tmp="/dev/shm/wf5300_stg_${arm}"
    rm -rf "$tmp" && mkdir -p "$tmp"
    run_locked "perf_stages_${arm}" 180 bash -euo pipefail -c '
        WF="$1"; SQL_DIR="$2"; RAD_BUILD="$3"; TMP="$4"; OUT="$5"; ARM="$6"
        SQL_FLAGS=(-I"$SQL_DIR" -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION)
        RAD_FLAGS=(-DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES
            -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1
            "-DBUILD_GIT_HASH=\"5b0d5f6\""
            -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103
            -nostdinc -I../src -I../local
            -I../../headers/gui/freetype2 -I../../headers/gui/libpng16
            -isystem ../../headers/gui -isystem ../../headers/clang -isystem ../../headers/system)
        taskset -c 2 "$WF" --perf-stages 5 "$SQL_DIR/sqlite3.c" "$TMP/s3.o" "${SQL_FLAGS[@]}" > "$OUT/ab/stages/sqlite3_${ARM}.txt"
        taskset -c 2 "$WF" --perf-stages 5 "$SQL_DIR/shell.c" "$TMP/sh.o" "${SQL_FLAGS[@]}" > "$OUT/ab/stages/shell_${ARM}.txt"
        (cd "$RAD_BUILD" && taskset -c 2 "$WF" --perf-stages 5 ../src/radbin/radbin_main.c "$TMP/rb.o" "${RAD_FLAGS[@]}" > "$OUT/ab/stages/radbin_${ARM}.txt")
        (cd "$RAD_BUILD" && taskset -c 2 "$WF" --perf-stages 5 ../src/linker/lnk.c "$TMP/lnk.o" "${RAD_FLAGS[@]}" > "$OUT/ab/stages/lnk_${ARM}.txt")
        (cd "$RAD_BUILD" && taskset -c 2 "$WF" --perf-stages 5 ../src/raddbg/raddbg_main.c "$TMP/rd.o" "${RAD_FLAGS[@]}" > "$OUT/ab/stages/raddbg_${ARM}.txt")
    ' _ "$WF" "$SQL_DIR" "$RAD_BUILD" "$tmp" "$OUT" "$arm"
    rm -rf "$tmp"
done

# 3. Paired runtime A/B + 4-PMC perf stat (SQLite speedtest1, Lua 5.4.8 suite + 5 scripts, radbin --rdi)
run_locked "pair_runtime_speedtest1" 180 "$WFB" --cpu 2 --reps 11 --repeat 2 \
    --raw "$OUT/ab/pair_runtime/speedtest1_s15.raw" --pair -- \
    base "$RTB/base/speedtest1" --size 15 --memdb ::: \
    head "$RTB/head/speedtest1" --size 15 --memdb \
    > "$OUT/ab/pair_runtime/speedtest1_s15.txt"

run_locked "pmc_runtime_speedtest1" 120 bash -euo pipefail -c '
    RTB="$1"; OUT="$2"
    ev="cycles:u,instructions:u,branches:u,branch-misses:u"
    for arm in base head; do
        taskset -c 2 perf stat -j -r 5 -e "$ev" -o "$OUT/ab/pmc_runtime/speedtest1_${arm}.json" \
            -- "$RTB/${arm}/speedtest1" --size 15 --memdb > /dev/null
    done
' _ "$RTB" "$OUT"

run_locked "pair_runtime_lua_suite" 180 "$WFB" --cpu 2 --reps 11 --repeat 2 \
    --raw "$OUT/ab/pair_runtime/lua_suite_400.raw" --pair -- \
    base "$RTB/base/lua54" "$RTB/lua_suite_400.lua" ::: \
    head "$RTB/head/lua54" "$RTB/lua_suite_400.lua" \
    > "$OUT/ab/pair_runtime/lua_suite_400.txt"

for sc in arithmetic calls closures strings tables; do
    run_locked "pair_runtime_lua_${sc}" 120 "$WFB" --cpu 2 --reps 11 --repeat 2 \
        --raw "$OUT/ab/pair_runtime/lua_${sc}_400.raw" --pair -- \
        base "$RTB/base/lua54" "$RTB/lua_${sc}_400.lua" ::: \
        head "$RTB/head/lua54" "$RTB/lua_${sc}_400.lua" \
        > "$OUT/ab/pair_runtime/lua_${sc}_400.txt"
done

run_locked "pmc_runtime_lua_suite" 120 bash -euo pipefail -c '
    RTB="$1"; OUT="$2"
    ev="cycles:u,instructions:u,branches:u,branch-misses:u"
    for arm in base head; do
        taskset -c 2 perf stat -j -r 5 -e "$ev" -o "$OUT/ab/pmc_runtime/lua_suite_${arm}.json" \
            -- "$RTB/${arm}/lua54" "$RTB/lua_suite_400.lua" > /dev/null
    done
' _ "$RTB" "$OUT"

# Also measure radbin --rdi runtime (modern C99 for-header-heavy RAD binary)
tmp_rb="/dev/shm/wf5300_rt_radbin"
rm -rf "$tmp_rb" && mkdir -p "$tmp_rb"
run_locked "pair_runtime_radbin_rdi" 180 "$WFB" --cpu 2 --reps 11 --repeat 2 \
    --raw "$OUT/ab/pair_runtime/radbin_rdi.raw" --pair -- \
    base "$RTB/base/radbin" --rdi "$FIX/rad_server_c0" --out:"$tmp_rb/b.rdi" --thread_count:1 ::: \
    head "$RTB/head/radbin" --rdi "$FIX/rad_server_c0" --out:"$tmp_rb/h.rdi" --thread_count:1 \
    > "$OUT/ab/pair_runtime/radbin_rdi.txt"

run_locked "pmc_runtime_radbin_rdi" 120 bash -euo pipefail -c '
    RTB="$1"; OUT="$2"; FIX="$3"; TMP="$4"
    ev="cycles:u,instructions:u,branches:u,branch-misses:u"
    for arm in base head; do
        taskset -c 2 perf stat -j -r 5 -e "$ev" -o "$OUT/ab/pmc_runtime/radbin_rdi_${arm}.json" \
            -- "$RTB/${arm}/radbin" --rdi "$FIX/rad_server_c0" --out:"$TMP/${arm}.rdi" --thread_count:1 > /dev/null 2>&1
    done
' _ "$RTB" "$OUT" "$FIX" "$tmp_rb"
rm -rf "$tmp_rb"

rm -rf "$RTB"
echo "=== FINAL_5300_9700X_COMPLETE ==="
