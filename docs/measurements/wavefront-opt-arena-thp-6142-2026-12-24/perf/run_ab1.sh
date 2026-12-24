#!/bin/bash
set -euo pipefail
D="$HOME/buster-fast-bench/6142-agy"
IN="$D/wf-inputs"
C="$IN/corpus"
OUT="/dev/shm/agy-6142-ab1"
rm -rf "$OUT" && mkdir -p "$OUT"/{m,h}/{sqlite,lua,musl,rad}
mkdir -p "$IN/raddebugger/build"

echo "=== ENV ==="
date -u
cat /proc/loadavg
ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 10

LUA_FILES=()
for f in "$IN"/lua/src/*.c; do
    [ "$(basename "$f")" = "luac.c" ] && continue
    LUA_FILES+=("$f")
done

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

RDIR=$(clang -print-resource-dir)
FT_CFLAGS=($(pkg-config --cflags freetype2))
RAD_FLAGS=(-w -O2 -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I../src -I../local "${FT_CFLAGS[@]}" -isystem "$RDIR/include" -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include -c)
SQLITE_FLAGS=(-w -O2 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I"$C/sqlite")
SHELL_FLAGS=(-w -O2 -c -I"$C/sqlite")
LUA_FLAGS=(-w -O2 -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c)
MUSL_FLAGS=(-w -O2 -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I"$C/libc/musl/arch/x86_64" -I"$C/libc/musl/arch/generic" -I"$C/musl-generated/obj/src/internal" -I"$C/libc/musl/src/include" -I"$C/libc/musl/src/internal" -I"$C/musl-generated/obj/include" -I"$C/libc/musl/include" -c)

# 1. Bit-for-bit object equivalence across all corpora
echo "=== OBJECT IDENTITY CHECK ==="
for arm in m h; do
    BIN="$D/bin/main-opt"
    [ "$arm" = "h" ] && BIN="$D/bin/head-opt"
    (cd "$OUT/$arm/lua" && taskset -c 2 "$BIN" "${LUA_FLAGS[@]}" "${LUA_FILES[@]}")
    (cd "$OUT/$arm/sqlite" && taskset -c 2 "$BIN" "${SQLITE_FLAGS[@]}" "$C/sqlite/sqlite3.c" -o "$OUT/$arm/sqlite/sqlite3.o")
    (cd "$OUT/$arm/sqlite" && taskset -c 2 "$BIN" "${SHELL_FLAGS[@]}" "$C/sqlite/shell.c" -o "$OUT/$arm/sqlite/shell.o")
    (cd "$IN/raddebugger/build" && taskset -c 2 "$BIN" "${RAD_FLAGS[@]}" ../src/radbin/radbin_main.c -o "$OUT/$arm/rad/radbin.o")
    (cd "$IN/raddebugger/build" && taskset -c 2 "$BIN" "${RAD_FLAGS[@]}" ../src/linker/lnk.c -o "$OUT/$arm/rad/lnk.o")
    (cd "$IN/raddebugger/build" && taskset -c 2 "$BIN" "${RAD_FLAGS[@]}" ../src/raddbg/raddbg_main.c -o "$OUT/$arm/rad/raddbg.o")
    (cd "$OUT/$arm/musl" && taskset -c 2 "$BIN" "${MUSL_FLAGS[@]}" "${MUSL_FILES[@]}")
done
diff -rq "$OUT/m" "$OUT/h" && echo "ALL OBJECTS BYTE-IDENTICAL ($(find "$OUT/h" -name '*.o' | wc -l) files)"

# 2. THP fault count per compile (main vs head)
echo "=== THP FAULTS PER COMPILE ==="
thp_one() {
    local label="$1" bin="$2" dir="$3"
    shift 3
    local a0 f0 a1 f1
    a0=$(awk '$1=="thp_fault_alloc"{print $2}' /proc/vmstat)
    f0=$(awk '$1=="thp_fault_fallback"{print $2}' /proc/vmstat)
    (cd "$dir" && taskset -c 2 "$bin" "$@")
    a1=$(awk '$1=="thp_fault_alloc"{print $2}' /proc/vmstat)
    f1=$(awk '$1=="thp_fault_fallback"{print $2}' /proc/vmstat)
    echo "$label thp_alloc=$((a1 - a0)) thp_fallback=$((f1 - f0))"
}
for arm in main head; do
    BIN="$D/bin/${arm}-opt"
    thp_one "lapi-$arm" "$BIN" "$OUT/h/lua" "${LUA_FLAGS[@]}" "$IN/lua/src/lapi.c" -o "$OUT/h/lua/lapi.o"
    thp_one "lua33-$arm" "$BIN" "$OUT/h/lua" "${LUA_FLAGS[@]}" "${LUA_FILES[@]}"
    thp_one "sqlite-$arm" "$BIN" "$OUT/h/sqlite" "${SQLITE_FLAGS[@]}" "$C/sqlite/sqlite3.c" -o "$OUT/h/sqlite/sqlite3.o"
    thp_one "shell-$arm" "$BIN" "$OUT/h/sqlite" "${SHELL_FLAGS[@]}" "$C/sqlite/shell.c" -o "$OUT/h/sqlite/shell.o"
    thp_one "radbin-$arm" "$BIN" "$IN/raddebugger/build" "${RAD_FLAGS[@]}" ../src/radbin/radbin_main.c -o "$OUT/h/rad/radbin.o"
    thp_one "lnk-$arm" "$BIN" "$IN/raddebugger/build" "${RAD_FLAGS[@]}" ../src/linker/lnk.c -o "$OUT/h/rad/lnk.o"
    thp_one "raddbg-$arm" "$BIN" "$IN/raddebugger/build" "${RAD_FLAGS[@]}" ../src/raddbg/raddbg_main.c -o "$OUT/h/rad/raddbg.o"
done

# 3. Interleaved perf stat (main, nothp-main, head), 5 reps
echo "=== INTERLEAVED PERF STAT (5 reps) ==="
EV="cycles:u,cycles:k,instructions:u,page-faults,dTLB-load-misses:u"
run_ab() {
    local label="$1" dir="$2"
    shift 2
    for arm in main nothp head; do
        local cmd=()
        case "$arm" in
            main)  cmd=("$D/bin/main-opt") ;;
            nothp) cmd=("$D/bin/nothp" "$D/bin/main-opt") ;;
            head)  cmd=("$D/bin/head-opt") ;;
        esac
        local res
        res=$(cd "$dir" && taskset -c 2 perf stat -r 5 -x, -e "$EV" "${cmd[@]}" "$@" 2>&1 >/dev/null | awk -F, '{printf "%s=%s ", $3, $1}')
        echo "$label $arm $res"
    done
}

run_ab lapi "$OUT/h/lua" "${LUA_FLAGS[@]}" "$IN/lua/src/lapi.c" -o "$OUT/h/lua/lapi.o"
run_ab lua33 "$OUT/h/lua" "${LUA_FLAGS[@]}" "${LUA_FILES[@]}"
run_ab sqlite "$OUT/h/sqlite" "${SQLITE_FLAGS[@]}" "$C/sqlite/sqlite3.c" -o "$OUT/h/sqlite/sqlite3.o"
run_ab shell "$OUT/h/sqlite" "${SHELL_FLAGS[@]}" "$C/sqlite/shell.c" -o "$OUT/h/sqlite/shell.o"
run_ab radbin "$IN/raddebugger/build" "${RAD_FLAGS[@]}" ../src/radbin/radbin_main.c -o "$OUT/h/rad/radbin.o"
run_ab lnk "$IN/raddebugger/build" "${RAD_FLAGS[@]}" ../src/linker/lnk.c -o "$OUT/h/rad/lnk.o"
run_ab raddbg "$IN/raddebugger/build" "${RAD_FLAGS[@]}" ../src/raddbg/raddbg_main.c -o "$OUT/h/rad/raddbg.o"
run_ab musl1336 "$OUT/h/musl" "${MUSL_FLAGS[@]}" "${MUSL_FILES[@]}"

rm -rf "$OUT"
echo "=== DONE ==="
cat /proc/loadavg
