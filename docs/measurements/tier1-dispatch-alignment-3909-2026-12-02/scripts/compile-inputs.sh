#!/usr/bin/env bash
set -euo pipefail

compiler="$PWD/source/build/compiler"
input="$PWD/inputs"
lua="$input/lua/lua-5.4.8/src"
flags=(--tier1 --lanes 1 -fno-asynchronous-unwind-tables)
lua_flags=(-std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX)
sqlite_flags=(-DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE)
mkdir -p original
snapshot() {
    date -u +%FT%TZ
    cat /proc/loadavg
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -8 || true
}
snapshot
unset CPATH C_INCLUDE_PATH
sha256sum "$compiler" > compiler.sha256
find inputs -type f \( -name '*.c' -o -name '*.h' -o -name '*.lua' -o -name '*.out' \) | sort | xargs sha256sum > inputs.sha256

case "${1:-}" in
    sqlite)
        for mode in -c -S; do
            suffix=o; [[ $mode == -S ]] && suffix=s
            "$compiler" "${flags[@]}" "${sqlite_flags[@]}" -I"$input/sqlite" "$mode"                 "$input/st/speedtest1-unity.c" -o "original/speedtest1.$suffix"
        done
        ;;
    lua)
        for file in "$lua"/*.c; do
            unit=$(basename "$file" .c)
            [[ $unit == luac ]] && continue
            "$compiler" "${flags[@]}" "${lua_flags[@]}" -c "$file" -o "original/$unit.o"
        done
        "$compiler" "${flags[@]}" "${lua_flags[@]}" -S "$lua/lvm.c" -o original/lvm.s
        ;;
    *) exit 2 ;;
esac
snapshot
