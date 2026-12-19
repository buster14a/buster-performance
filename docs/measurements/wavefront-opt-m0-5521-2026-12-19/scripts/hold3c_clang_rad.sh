#!/usr/bin/env bash
set -euo pipefail
DIR="$HOME/buster-fast-bench/5521-m0-agy"
BIN="$DIR/bin"
OUT="$DIR/out"
CI_CLANG="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"
RAD_ROOT="$HOME/buster-fast-bench/census-5241-5244-5223-backend/corpora/rad"
RAD_BUILD="$RAD_ROOT/raddebugger/build"
mkdir -p "$OUT/compile_clang" /dev/shm/wf_m02_rad

echo "=== PRE-HOLD HYGIENE ==="
cat /proc/loadavg
ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 8

RAD_BASE=(-c -w -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I../src -I../local -I../../headers/gui/freetype2 -I../../headers/gui/libpng16 -isystem ../../headers/gui -isystem ../../headers/clang -isystem ../../headers/system)

{
    cd "$RAD_BUILD"
    for march in x86-64 znver5; do
        for opt in -O0 -O2 -O3; do
            r_big=2
            [ "$opt" = "-O0" ] && r_big=3
            echo ">>> clang $opt -march=$march raddbg"
            "$BIN/wf_bench" --cpu 2 --reps "$r_big" --bytes 44272 -- \
                "$CI_CLANG" "$opt" "-march=$march" "${RAD_BASE[@]}" ../src/raddbg/raddbg_main.c -o /dev/shm/wf_m02_rad/raddbg.o
            echo ">>> clang $opt -march=$march lnk"
            "$BIN/wf_bench" --cpu 2 --reps 3 --bytes 324871 -- \
                "$CI_CLANG" "$opt" "-march=$march" "${RAD_BASE[@]}" ../src/linker/lnk.c -o /dev/shm/wf_m02_rad/lnk.o
            echo ">>> clang $opt -march=$march radbin"
            "$BIN/wf_bench" --cpu 2 --reps 3 --bytes 2597 -- \
                "$CI_CLANG" "$opt" "-march=$march" "${RAD_BASE[@]}" ../src/radbin/radbin_main.c -o /dev/shm/wf_m02_rad/radbin.o
        done
    done
} | tee "$OUT/compile_clang/part2_rad.txt"

rm -rf /dev/shm/wf_m02_rad
echo "=== POST-HOLD HYGIENE ==="
cat /proc/loadavg
ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 8
