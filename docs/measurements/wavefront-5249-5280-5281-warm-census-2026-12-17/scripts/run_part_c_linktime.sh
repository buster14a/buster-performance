#!/usr/bin/env bash
set -euo pipefail
BASE=~/buster-fast-bench/census-5249-warm-stack
SHM=/dev/shm/census_clua_time_$$
trap "rm -rf \"$SHM\"" EXIT
mkdir -p "$SHM/obj"
LUA_SRC=~/buster-fast-bench/census-5321-5287/corpora/lua-5.4.8/src
OBJS=()
for f in "$LUA_SRC"/*.c; do
    bn=$(basename "$f")
    [ "$bn" = "luac.c" ] && continue
    o="$SHM/obj/${bn%.c}.o"
    "$BASE/bin/buster-wf-cc" -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "$f" -o "$o"
    OBJS+=("$o")
done
CRT1=$(gcc -print-file-name=crt1.o)
CRTI=$(gcc -print-file-name=crti.o)
CRTB=$(gcc -print-file-name=crtbegin.o)
CRTE=$(gcc -print-file-name=crtend.o)
CRTN=$(gcc -print-file-name=crtn.o)
GCCDIR=$(dirname "$CRTB")
echo "=== CLEAN LUA 33 buster-ld --time (1 lane, CPU 2) ==="
for i in 1 2 3 4 5; do
    echo "--- run $i ---"
    taskset -c 2 "$BASE/bin/buster-ld" --lanes 1 --time -no-pie --dynamic-linker /lib64/ld-linux-x86-64.so.2 \
        -o "$SHM/lua_1l" "$CRT1" "$CRTI" "$CRTB" "${OBJS[@]}" \
        -L/usr/lib -L"$GCCDIR" -lm -ldl -lc "$CRTE" "$CRTN" 2>&1
done
echo "=== CLEAN LUA 33 buster-ld --time (8 lanes, CPUs 0-7) ==="
for i in 1 2 3 4 5; do
    echo "--- run $i ---"
    taskset -c 0-7 "$BASE/bin/buster-ld" --lanes 8 --time -no-pie --dynamic-linker /lib64/ld-linux-x86-64.so.2 \
        -o "$SHM/lua_8l" "$CRT1" "$CRTI" "$CRTB" "${OBJS[@]}" \
        -L/usr/lib -L"$GCCDIR" -lm -ldl -lc "$CRTE" "$CRTN" 2>&1
done
echo "=== CLEAN LUA 33 VERIFY ==="
"$SHM/lua_8l" -e "print(21+21)"
