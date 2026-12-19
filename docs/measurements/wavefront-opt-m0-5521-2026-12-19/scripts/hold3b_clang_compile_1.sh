#!/usr/bin/env bash
set -euo pipefail
DIR="$HOME/buster-fast-bench/5521-m0-agy"
BIN="$DIR/bin"
OUT="$DIR/out"
CI_CLANG="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"
CORPUS="/var/lib/buster-9700x/corpora/preprocessor-391e729af658"
LUA_SRC="$HOME/buster-fast-bench/census-5321-5287/corpora/lua-5.4.8/src"
mkdir -p "$OUT/compile_clang" /dev/shm/wf_m02_c1/lua33

echo "=== PRE-HOLD HYGIENE ==="
cat /proc/loadavg
ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 8

SQ_WF_FLAGS=(-DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I"$CORPUS/sqlite")
SQ_136_FLAGS=(-DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I"$CORPUS/sqlite")
LUA_UNITS=(lapi lauxlib lbaselib lcode lcorolib lctype ldblib ldebug ldo ldump lfunc lgc linit liolib llex lmathlib lmem loadlib lobject lopcodes loslib lparser lstate lstring lstrlib ltable ltablib ltm lua lundump lutf8lib lvm lzio)
LUA_FILES=()
for u in "${LUA_UNITS[@]}"; do LUA_FILES+=("$LUA_SRC/$u.c"); done

{
    for march in x86-64 znver5; do
        for opt in -O0 -O2 -O3; do
            reps_sq=3
            [ "$opt" = "-O0" ] && reps_sq=5
            echo ">>> clang $opt -march=$march sqlite3_wf"
            "$BIN/wf_bench" --cpu 2 --reps "$reps_sq" --bytes 9507037 -- \
                "$CI_CLANG" "$opt" "-march=$march" -w -c "${SQ_WF_FLAGS[@]}" "$CORPUS/sqlite/sqlite3.c" -o /dev/shm/wf_m02_c1/sq_wf.o
            echo ">>> clang $opt -march=$march sqlite3_136"
            "$BIN/wf_bench" --cpu 2 --reps "$reps_sq" --bytes 9507037 -- \
                "$CI_CLANG" "$opt" "-march=$march" -w -c "${SQ_136_FLAGS[@]}" "$CORPUS/sqlite/sqlite3.c" -o /dev/shm/wf_m02_c1/sq_136.o
            echo ">>> clang $opt -march=$march shell"
            "$BIN/wf_bench" --cpu 2 --reps 5 --bytes 1182638 -- \
                "$CI_CLANG" "$opt" "-march=$march" -w -c -I"$CORPUS/sqlite" "$CORPUS/sqlite/shell.c" -o /dev/shm/wf_m02_c1/shell.o
            echo ">>> clang $opt -march=$march lua33_single_inv"
            (cd /dev/shm/wf_m02_c1/lua33 && "$BIN/wf_bench" --cpu 2 --reps 3 --bytes 702440 -- \
                "$CI_CLANG" "$opt" "-march=$march" -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${LUA_FILES[@]}")
        done
    done
} | tee "$OUT/compile_clang/part1_sq_shell_lua.txt"

rm -rf /dev/shm/wf_m02_c1
echo "=== POST-HOLD HYGIENE ==="
cat /proc/loadavg
ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 8
