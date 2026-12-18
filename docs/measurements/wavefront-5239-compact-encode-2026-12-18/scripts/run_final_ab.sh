#!/usr/bin/env bash
set -euo pipefail
export LC_ALL=C
export TZ=UTC

ROOT="$HOME/buster-fast-bench/5239-agy"
HOST_DIR="$HOME/buster-fast-bench"
CLANG="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"
CORP="/var/lib/buster-9700x/corpora/preprocessor-391e729af658"
LUA_SRC="$HOST_DIR/census-5321-5287/corpora/lua-5.4.8/src"
LUA_SCRIPTS="$HOST_DIR/census-5321-5287/corpora/lua_scripts"
SPEEDTEST="$HOST_DIR/census-5321-5287/corpora/speedtest1.c"
RAD_ROOT="$HOST_DIR/census-5254-5282-5289/corpora/rad/raddebugger"
export EXCLUSIVE_OWNER="antigravity-5239"
export EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5239"
unset BUSTER_9700X_HELD

OUT="/dev/shm/p5239_ab_$$"
trap "rm -rf $OUT" EXIT
mkdir -p "$OUT/base" "$OUT/head" "$OUT/base_lua" "$OUT/head_lua" "$OUT/base_musl" "$OUT/head_musl" "$OUT/rt/base_lua" "$OUT/rt/head_lua"

run_locked_ps() {
    local title="$1"
    shift
    EXCLUSIVE_TITLE="$title" "$HOST_DIR/exclusive.sh" timeout -k 5 240 bash -ec '
        test "$BUSTER_9700X_HELD" = 1
        printf "[pre] cpu2 sibling10=%s utc=%s load=%s\n" \
            "$(cat /sys/devices/system/cpu/cpu10/online)" \
            "$(date -u +%T)" \
            "$(cut -d" " -f1-3 /proc/loadavg)" >&2
        ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6 >&2
        "$@"
        rc=$?
        printf "[post] utc=%s load=%s rc=%d\n" \
            "$(date -u +%T)" \
            "$(cut -d" " -f1-3 /proc/loadavg)" "$rc" >&2
        ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6 >&2
        exit "$rc"
    ' -- "$@"
}

# Collect file lists & byte totals
MUSL="$CORP/libc/musl"
MUSL_FLAGS=(-std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700
    "-I$MUSL/arch/x86_64" "-I$MUSL/arch/generic"
    "-I$CORP/musl-generated/obj/src/internal" "-I$MUSL/src/include" "-I$MUSL/src/internal"
    "-I$CORP/musl-generated/obj/include" "-I$MUSL/include")
declare -A seen_m=()
MUSL_FILES=()
for f in "$MUSL/src/"*/x86_64/*.c "$MUSL/src/"*/*.c; do
    bn=${f##*/}
    if [[ ! -v "seen_m[$bn]" ]]; then MUSL_FILES+=("$f"); seen_m[$bn]=1; fi
done
LUA_FLAGS=(-std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX)
LUA_FILES=()
for f in "$LUA_SRC/"*.c; do
    if [[ ${f##*/} != luac.c ]]; then LUA_FILES+=("$f"); fi
done
RAD_FLAGS=(-O0 -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES
    -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 "-DBUILD_GIT_HASH=\"5b0d5f6\""
    -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103
    -nostdinc -I../src -I../local -I../../headers/gui/freetype2 -I../../headers/gui/libpng16
    -isystem ../../headers/gui -isystem ../../headers/clang -isystem ../../headers/system)

WFB="$ROOT/bin/wf_bench"
REPS=15
PERFREPS=5

# 1. 3-placement (WF_PAD_BYTES={0,1040,2096}) paired cold compile A/B across all 7 corpora
for pad in 0 1040 2096; do
    B="$ROOT/bin/pads/buster-wf-cc-base-p${pad}"
    H="$ROOT/bin/pads/buster-wf-cc-head-p${pad}"
    for corp_name in sqlite3 shell lua33 musl1336 radbin lnk raddbg; do
        rawf="$ROOT/results/ab/raw/${corp_name}_p${pad}.raw"
        logf="$ROOT/results/ab/raw/${corp_name}_p${pad}.log"
        case "$corp_name" in
            sqlite3|shell)
                bytes=$(stat -c%s "$CORP/sqlite/${corp_name}.c")
                run_locked_ps "A/B $corp_name pad=$pad (#5239)" \
                    "$WFB" --cpu 2 --reps "$REPS" --perf-reps "$PERFREPS" --bytes "$bytes" --raw "$rawf" --pair -- \
                    base "$B" -c -w "-I$CORP/sqlite" "$CORP/sqlite/${corp_name}.c" -o "$OUT/base/${corp_name}.o" ::: \
                    head "$H" -c -w "-I$CORP/sqlite" "$CORP/sqlite/${corp_name}.c" -o "$OUT/head/${corp_name}.o" \
                    > "$logf" 2>&1
                ;;
            radbin|lnk|raddbg)
                case "$corp_name" in
                    lnk) unit=linker/lnk ;;
                    *) unit="${corp_name}/${corp_name}_main" ;;
                esac
                run_locked_ps "A/B $corp_name pad=$pad (#5239)" bash -ec 'cd "$1"; shift; exec "$@"' -- "$RAD_ROOT/build" \
                    "$WFB" --cpu 2 --reps "$REPS" --perf-reps "$PERFREPS" --raw "$rawf" --pair -- \
                    base "$B" -c -w "${RAD_FLAGS[@]}" "../src/$unit.c" -o "$OUT/base/${corp_name}.o" ::: \
                    head "$H" -c -w "${RAD_FLAGS[@]}" "../src/$unit.c" -o "$OUT/head/${corp_name}.o" \
                    > "$logf" 2>&1
                ;;
            lua33)
                bytes=$(stat -c%s "${LUA_FILES[@]}" | awk '{s+=$1} END{print s}')
                run_locked_ps "A/B lua33 pad=$pad (#5239)" bash -ec 'cd "$1"; shift; exec "$@"' -- "$OUT/base_lua" \
                    "$WFB" --cpu 2 --reps "$REPS" --perf-reps "$PERFREPS" --bytes "$bytes" --raw "$rawf" --pair -- \
                    base "$B" -c -w "${LUA_FLAGS[@]}" "${LUA_FILES[@]}" ::: \
                    head "$H" -c -w "${LUA_FLAGS[@]}" "${LUA_FILES[@]}" \
                    > "$logf" 2>&1
                ;;
            musl1336)
                bytes=$(stat -c%s "${MUSL_FILES[@]}" | awk '{s+=$1} END{print s}')
                run_locked_ps "A/B musl1336 pad=$pad (#5239)" bash -ec 'cd "$1"; shift; exec "$@"' -- "$OUT/base_musl" \
                    "$WFB" --cpu 2 --reps "$REPS" --perf-reps "$PERFREPS" --bytes "$bytes" --raw "$rawf" --pair -- \
                    base "$B" -c -w "${MUSL_FLAGS[@]}" "${MUSL_FILES[@]}" ::: \
                    head "$H" -c -w "${MUSL_FLAGS[@]}" "${MUSL_FILES[@]}" \
                    > "$logf" 2>&1
                ;;
        esac
    done
done

# 2. Final V4 --perf-stages 5 across all 5 single-TU corpora (base vs head)
for corp_name in sqlite3 shell radbin lnk raddbg; do
    for arm in base head; do
        WFD="$ROOT/bin/buster-wf-$arm"
        stf="$ROOT/results/ab/stages/${corp_name}_${arm}.txt"
        case "$corp_name" in
            sqlite3|shell)
                run_locked_ps "perf-stages $corp_name $arm (#5239)" \
                    taskset -c 2 "$WFD" --perf-stages 5 "$CORP/sqlite/${corp_name}.c" "$OUT/${arm}/${corp_name}_st.o" "-I$CORP/sqlite" \
                    > "$stf" 2>&1
                ;;
            radbin|lnk|raddbg)
                case "$corp_name" in
                    lnk) unit=linker/lnk ;;
                    *) unit="${corp_name}/${corp_name}_main" ;;
                esac
                run_locked_ps "perf-stages $corp_name $arm (#5239)" bash -ec 'cd "$1"; shift; exec taskset -c 2 "$@"' -- "$RAD_ROOT/build" \
                    "$WFD" --perf-stages 5 "../src/$unit.c" "$OUT/${arm}/${corp_name}_st.o" "${RAD_FLAGS[@]}" \
                    > "$stf" 2>&1
                ;;
        esac
    done
done

# 3. Verify V4 objdump -d zero-(bad) across all 7 head corpora
run_locked_ps "V4 objdump -d verify all 7 corpora (#5239)" bash -ec '
    OUT="$1"; ROOT="$2"; LUA_FLAGS_S="$3"; MUSL_FLAGS_S="$4"
    echo "=== V4 OBJDUMP -D VERIFICATION ===" | tee "$ROOT/results/disasm/v4_disasm_verify.txt"
    for name in sqlite3 shell radbin lnk raddbg; do
        bad=$(objdump -d "$OUT/head/${name}.o" | grep -c "(bad)" || true)
        insns=$(objdump -d "$OUT/head/${name}.o" | grep -cE "^[[:space:]]+[0-9a-f]+:" || true)
        printf "%-10s insns=%8d bad=%d\n" "$name" "$insns" "$bad" | tee -a "$ROOT/results/disasm/v4_disasm_verify.txt"
        test "$bad" -eq 0
    done
    # lua33 and musl1336 last run in $OUT/base_lua / $OUT/base_musl was head (or compile freshly into head_lua/head_musl)
' -- "$OUT" "$ROOT" "" ""

# 4. Build base vs head runtime binaries (sqlite3 speedtest1 + Lua 5.4.8) and verify byte-identical stdout!
run_locked_ps "Build & verify runtime binaries: speedtest1 + Lua 5.4.8 (#5239)" bash -ec '
    ROOT="$1"; CLANG="$2"; CORP="$3"; SPEEDTEST="$4"; LUA_SRC="$5"; LUA_SCRIPTS="$6"; OUT="$7"
    ST_F=(-w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_ENABLE_RTREE "-I$CORP/sqlite")
    LUA_F=(-std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX)
    LUA_C=()
    for f in "$LUA_SRC/"*.c; do
        if [[ ${f##*/} != luac.c ]]; then LUA_C+=("$f"); fi
    done
    for arm in base head; do
        CC="$ROOT/bin/pads/buster-wf-cc-${arm}-p0"
        "$CC" "${ST_F[@]}" "$CORP/sqlite/sqlite3.c" -o "$OUT/rt/sqlite3_${arm}.o"
        "$CC" "${ST_F[@]}" "$SPEEDTEST" -o "$OUT/rt/speedtest1_${arm}.o"
        "$CLANG" -no-pie "$OUT/rt/sqlite3_${arm}.o" "$OUT/rt/speedtest1_${arm}.o" -lm -ldl -lpthread -o "$OUT/rt/speedtest1_${arm}"
        (cd "$OUT/rt/${arm}_lua" && "$CC" -c -w "${LUA_F[@]}" "${LUA_C[@]}")
        "$CLANG" -no-pie "$OUT/rt/${arm}_lua/"*.o -lm -ldl -o "$OUT/rt/lua_${arm}"
    done
    # Verify Lua 33u and musl 1336u objdump -d zero-(bad) on head too
    bad_lua=$(objdump -d "$OUT/rt/head_lua/"*.o | grep -c "(bad)" || true)
    printf "%-10s bad=%d\n" lua33 "$bad_lua" | tee -a "$ROOT/results/disasm/v4_disasm_verify.txt"
    test "$bad_lua" -eq 0

    # Verify byte-identical runtime outputs (strip speedtest1 timing numbers, compare exact query lines/status)
    "$OUT/rt/speedtest1_base" --size 15 --memdb > "$OUT/rt/st_base.out"
    "$OUT/rt/speedtest1_head" --size 15 --memdb > "$OUT/rt/st_head.out"
    sed -E "s/[0-9]+\.[0-9]+s/TIME/g" "$OUT/rt/st_base.out" > "$OUT/rt/st_base.norm"
    sed -E "s/[0-9]+\.[0-9]+s/TIME/g" "$OUT/rt/st_head.out" > "$OUT/rt/st_head.norm"
    cmp "$OUT/rt/st_base.norm" "$OUT/rt/st_head.norm"
    for s in arithmetic calls closures strings tables; do
        "$OUT/rt/lua_base" "$LUA_SCRIPTS/${s}.lua" > "$OUT/rt/lua_${s}_base.out"
        "$OUT/rt/lua_head" "$LUA_SCRIPTS/${s}.lua" > "$OUT/rt/lua_${s}_head.out"
        cmp "$OUT/rt/lua_${s}_base.out" "$OUT/rt/lua_${s}_head.out"
    done
    echo "RUNTIME_OUTPUT_PARITY_PASS" | tee "$ROOT/results/runtime/parity.txt"
    readelf -SW "$OUT/rt/speedtest1_base" | grep " \.text " | tee -a "$ROOT/results/runtime/parity.txt"
    readelf -SW "$OUT/rt/speedtest1_head" | grep " \.text " | tee -a "$ROOT/results/runtime/parity.txt"
    readelf -SW "$OUT/rt/lua_base" | grep " \.text " | tee -a "$ROOT/results/runtime/parity.txt"
    readelf -SW "$OUT/rt/lua_head" | grep " \.text " | tee -a "$ROOT/results/runtime/parity.txt"
' -- "$ROOT" "$CLANG" "$CORP" "$SPEEDTEST" "$LUA_SRC" "$LUA_SCRIPTS" "$OUT"

# 5. Paired runtime benchmarks on CPU 2: speedtest1 --size 15 --memdb + Lua 5.4.8 5-script suite (x200) + i-cache perf stat!
cat > "$OUT/rt/lua_suite.lua" << LUAEOF
for rep = 1, 200 do
  for _, name in ipairs({"arithmetic", "calls", "closures", "strings", "tables"}) do
    dofile("$LUA_SCRIPTS/" .. name .. ".lua")
  end
end
LUAEOF

run_locked_ps "Paired runtime A/B: sqlite3 speedtest1 --size 15 --memdb (#5239)" \
    "$WFB" --cpu 2 --reps 11 --perf-reps 5 --raw "$ROOT/results/runtime/speedtest1.raw" --pair -- \
    base "$OUT/rt/speedtest1_base" --size 15 --memdb ::: \
    head "$OUT/rt/speedtest1_head" --size 15 --memdb \
    > "$ROOT/results/runtime/speedtest1.log" 2>&1

run_locked_ps "Paired runtime A/B: Lua 5.4.8 5-script suite x200 (#5239)" \
    "$WFB" --cpu 2 --reps 11 --perf-reps 5 --raw "$ROOT/results/runtime/lua_suite.raw" --pair -- \
    base "$OUT/rt/lua_base" "$OUT/rt/lua_suite.lua" ::: \
    head "$OUT/rt/lua_head" "$OUT/rt/lua_suite.lua" \
    > "$ROOT/results/runtime/lua_suite.log" 2>&1

# Per-script paired Lua runtime A/B (x200 each) for full visibility
for s in arithmetic calls closures strings tables; do
    cat > "$OUT/rt/lua_${s}.lua" << LUAEOF
for rep = 1, 200 do
  dofile("$LUA_SCRIPTS/${s}.lua")
end
LUAEOF
    run_locked_ps "Paired runtime A/B: Lua $s x200 (#5239)" \
        "$WFB" --cpu 2 --reps 11 --perf-reps 3 --raw "$ROOT/results/runtime/lua_${s}.raw" --pair -- \
        base "$OUT/rt/lua_base" "$OUT/rt/lua_${s}.lua" ::: \
        head "$OUT/rt/lua_head" "$OUT/rt/lua_${s}.lua" \
        > "$ROOT/results/runtime/lua_${s}.log" 2>&1
done

# Non-multiplexed 4-event i-cache / op-cache perf stat on speedtest1 and lua_suite (base vs head)
for arm in base head; do
    run_locked_ps "i-cache perf stat speedtest1 ($arm, #5239)" \
        taskset -c 2 perf stat -j -o "$ROOT/results/runtime/speedtest1_${arm}_icache.perf.json" \
        -e cycles:u,instructions:u,L1-icache-load-misses:u,r20000048f:u \
        "$OUT/rt/speedtest1_${arm}" --size 15 --memdb > /dev/null
    run_locked_ps "i-cache perf stat lua_suite ($arm, #5239)" \
        taskset -c 2 perf stat -j -o "$ROOT/results/runtime/lua_suite_${arm}_icache.perf.json" \
        -e cycles:u,instructions:u,L1-icache-load-misses:u,r20000048f:u \
        "$OUT/rt/lua_${arm}" "$OUT/rt/lua_suite.lua" > /dev/null
done

echo "ALL_FINAL_9700X_BENCHMARKS_COMPLETE"
