#!/bin/bash
set -euo pipefail
D="$HOME/buster-fast-bench/6142-agy"
IN="$D/wf-inputs"
C="$IN/corpus"
OUT="/dev/shm/agy-6142-out"
rm -rf "$OUT" && mkdir -p "$OUT"/{sqlite,lua,musl,ctest,rad}
mkdir -p "$IN/raddebugger/build"

echo "=== ENV ==="
date -u
uname -a
cat /proc/loadavg
ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 12
cat /sys/kernel/mm/transparent_hugepage/enabled /sys/kernel/mm/transparent_hugepage/defrag

# Build file lists
LUA_FILES=()
for f in "$IN"/lua/src/*.c; do
    [ "$(basename "$f")" = "luac.c" ] && continue
    LUA_FILES+=("$f")
done

# musl: x86_64 preferred over generic
MUSL_FILES=()
declare -A MUSL_SEEN=()
for pass in 0 1; do
    for sub in "$C"/libc/musl/src/*/; do
        dir="$sub"
        [ "$pass" -eq 0 ] && dir="${sub}x86_64/"
        [ -d "$dir" ] || continue
        for f in "$dir"*.c; do
            [ -f "$f" ] || continue
            b=$(basename "$f")
            if [ -z "${MUSL_SEEN[$b]:-}" ]; then
                MUSL_SEEN[$b]=1
                MUSL_FILES+=("$f")
            fi
        done
    done
done
echo "Lua files: ${#LUA_FILES[@]}, musl files: ${#MUSL_FILES[@]}"

RDIR=$(clang -print-resource-dir)
FT_CFLAGS=($(pkg-config --cflags freetype2))
RAD_FLAGS=(-w -O2 -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I../src -I../local "${FT_CFLAGS[@]}" -isystem "$RDIR/include" -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include -c)
SQLITE_FLAGS=(-w -O2 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I"$C/sqlite")
SHELL_FLAGS=(-w -O2 -c -I"$C/sqlite")
LUA_FLAGS=(-w -O2 -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c)
MUSL_FLAGS=(-w -O2 -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I"$C/libc/musl/arch/x86_64" -I"$C/libc/musl/arch/generic" -I"$C/musl-generated/obj/src/internal" -I"$C/libc/musl/src/include" -I"$C/libc/musl/src/internal" -I"$C/musl-generated/obj/include" -I"$C/libc/musl/include" -c)

# 1. THP state probe around 10 runs of lapi.c
echo "=== THP PROBE ==="
grep -E 'thp_fault_alloc|thp_fault_fallback' /proc/vmstat
for i in $(seq 10); do
    taskset -c 2 "$D/bin/main-opt" "${LUA_FLAGS[@]}" "$IN/lua/src/lapi.c" -o "$OUT/lua/lapi.o"
done
grep -E 'thp_fault_alloc|thp_fault_fallback' /proc/vmstat

# 2. Census (THP on and THP off)
echo "=== CENSUS (THP=on) ==="
run_census() {
    local label="$1" mode="$2" dir="$3"
    shift 3
    local pre=()
    [ "$mode" = "nothp" ] && pre=("$D/bin/nothp")
    echo "--- census $label $mode ---"
    (cd "$dir" && WF_OPT_CENSUS=1 taskset -c 2 "${pre[@]}" "$D/bin/census-opt" "$@" 2>&1) | head -n 40
}

run_census lapi thp "$OUT/lua" "${LUA_FLAGS[@]}" "$IN/lua/src/lapi.c" -o "$OUT/lua/lapi.o"
run_census lapi nothp "$OUT/lua" "${LUA_FLAGS[@]}" "$IN/lua/src/lapi.c" -o "$OUT/lua/lapi.o"
run_census lua33 thp "$OUT/lua" "${LUA_FLAGS[@]}" "${LUA_FILES[@]}"
run_census lua33 nothp "$OUT/lua" "${LUA_FLAGS[@]}" "${LUA_FILES[@]}"
run_census sqlite thp "$OUT/sqlite" "${SQLITE_FLAGS[@]}" "$C/sqlite/sqlite3.c" -o "$OUT/sqlite/sqlite3.o"
run_census sqlite nothp "$OUT/sqlite" "${SQLITE_FLAGS[@]}" "$C/sqlite/sqlite3.c" -o "$OUT/sqlite/sqlite3.o"
run_census shell thp "$OUT/sqlite" "${SHELL_FLAGS[@]}" "$C/sqlite/shell.c" -o "$OUT/sqlite/shell.o"
run_census shell nothp "$OUT/sqlite" "${SHELL_FLAGS[@]}" "$C/sqlite/shell.c" -o "$OUT/sqlite/shell.o"
run_census radbin thp "$IN/raddebugger/build" "${RAD_FLAGS[@]}" ../src/radbin/radbin_main.c -o "$OUT/rad/radbin.o"
run_census radbin nothp "$IN/raddebugger/build" "${RAD_FLAGS[@]}" ../src/radbin/radbin_main.c -o "$OUT/rad/radbin.o"
run_census lnk thp "$IN/raddebugger/build" "${RAD_FLAGS[@]}" ../src/linker/lnk.c -o "$OUT/rad/lnk.o"
run_census lnk nothp "$IN/raddebugger/build" "${RAD_FLAGS[@]}" ../src/linker/lnk.c -o "$OUT/rad/lnk.o"
run_census raddbg thp "$IN/raddebugger/build" "${RAD_FLAGS[@]}" ../src/raddbg/raddbg_main.c -o "$OUT/rad/raddbg.o"
run_census raddbg nothp "$IN/raddebugger/build" "${RAD_FLAGS[@]}" ../src/raddbg/raddbg_main.c -o "$OUT/rad/raddbg.o"

# 3. Quick perf stat baseline (THP vs nothp, 3 reps)
echo "=== PERF STAT BASELINE ==="
EV="cycles:u,cycles:k,instructions:u,page-faults,dTLB-load-misses:u"
run_perf() {
    local label="$1" dir="$2"
    shift 2
    for mode in with without; do
        local pre=()
        [ "$mode" = "without" ] && pre=("$D/bin/nothp")
        local res
        res=$(cd "$dir" && taskset -c 2 perf stat -r 3 -x, -e "$EV" "${pre[@]}" "$D/bin/main-opt" "$@" 2>&1 >/dev/null | awk -F, '{printf "%s=%s ", $3, $1}')
        echo "$label $mode $res"
    done
}

run_perf lapi "$OUT/lua" "${LUA_FLAGS[@]}" "$IN/lua/src/lapi.c" -o "$OUT/lua/lapi.o"
run_perf lua33 "$OUT/lua" "${LUA_FLAGS[@]}" "${LUA_FILES[@]}"
run_perf sqlite "$OUT/sqlite" "${SQLITE_FLAGS[@]}" "$C/sqlite/sqlite3.c" -o "$OUT/sqlite/sqlite3.o"
run_perf shell "$OUT/sqlite" "${SHELL_FLAGS[@]}" "$C/sqlite/shell.c" -o "$OUT/sqlite/shell.o"
run_perf radbin "$IN/raddebugger/build" "${RAD_FLAGS[@]}" ../src/radbin/radbin_main.c -o "$OUT/rad/radbin.o"
run_perf lnk "$IN/raddebugger/build" "${RAD_FLAGS[@]}" ../src/linker/lnk.c -o "$OUT/rad/lnk.o"
run_perf raddbg "$IN/raddebugger/build" "${RAD_FLAGS[@]}" ../src/raddbg/raddbg_main.c -o "$OUT/rad/raddbg.o"
run_perf musl1336 "$OUT/musl" "${MUSL_FLAGS[@]}" "${MUSL_FILES[@]}"

rm -rf "$OUT"
echo "=== DONE ==="
cat /proc/loadavg
