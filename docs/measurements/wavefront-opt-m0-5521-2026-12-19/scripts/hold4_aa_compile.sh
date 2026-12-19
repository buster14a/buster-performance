#!/usr/bin/env bash
set -euo pipefail
DIR="$HOME/buster-fast-bench/5521-m0-agy"
BIN="$DIR/bin"
OUT="$DIR/out"
CI_CLANG="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"
CORPUS="/var/lib/buster-9700x/corpora/preprocessor-391e729af658"
LUA_SRC="$HOME/buster-fast-bench/census-5321-5287/corpora/lua-5.4.8/src"
RAD_BUILD="$HOME/buster-fast-bench/census-5241-5244-5223-backend/corpora/rad/raddebugger/build"
mkdir -p "$OUT/aa_compile" /dev/shm/wf_aa_bins /dev/shm/wf_aa_out/lua33 /dev/shm/wf_aa_out/musl1336

echo "=== PRE-HOLD HYGIENE ==="
cat /proc/loadavg
ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 8

# Rebuild wf_opt_bench with fixed wf_bench --raw parser
"$CI_CLANG" -O2 -Wall -Wextra -Werror -std=c17 "$DIR/repo/tools/wavefront/wf_opt_bench.c" -lm -o "$BIN/wf_opt_bench"
"$BIN/wf_opt_bench" --self-test

# Create two identical independent binary copies per placement (p0, p1040, p2096)
for p in 0 1040 2096; do
    cp "$BIN/buster-wf-cc-p$p" "/dev/shm/wf_aa_bins/wf_p${p}_A"
    cp "$BIN/buster-wf-cc-p$p" "/dev/shm/wf_aa_bins/wf_p${p}_B"
done
sha256sum /dev/shm/wf_aa_bins/wf_p* | tee "$OUT/aa_compile/binary_sha256.txt"

LUA_UNITS=(lapi lauxlib lbaselib lcode lcorolib lctype ldblib ldebug ldo ldump lfunc lgc linit liolib llex lmathlib lmem loadlib lobject lopcodes loslib lparser lstate lstring lstrlib ltable ltablib ltm lua lundump lutf8lib lvm lzio)
LUA_FILES=()
for u in "${LUA_UNITS[@]}"; do LUA_FILES+=("$LUA_SRC/$u.c"); done

mapfile -t MUSL_FILES < <(python3 -c '
import os
root = "/var/lib/buster-9700x/corpora/preprocessor-391e729af658/libc/musl/src"
seen, out = set(), []
for sd in sorted(os.listdir(root)):
    d = os.path.join(root, sd)
    if not os.path.isdir(d): continue
    for fn in sorted(os.listdir(d)):
        if fn.endswith(".c") and fn not in seen:
            seen.add(fn); out.append(os.path.join(d, fn))
print("\n".join(out))
')
MUSL_FLAGS=(-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 \
    "-I$CORPUS/libc/musl/arch/x86_64" \
    "-I$CORPUS/libc/musl/arch/generic" \
    "-I$CORPUS/musl-generated/obj/src/internal" \
    "-I$CORPUS/libc/musl/src/include" \
    "-I$CORPUS/libc/musl/src/internal" \
    "-I$CORPUS/musl-generated/obj/include" \
    "-I$CORPUS/libc/musl/include" -c)

RAD_FLAGS=(-c -w -O0 -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I../src -I../local -I../../headers/gui/freetype2 -I../../headers/gui/libpng16 -isystem ../../headers/gui -isystem ../../headers/clang -isystem ../../headers/system)

{
    for p in 0 1040 2096; do
        A="/dev/shm/wf_aa_bins/wf_p${p}_A"
        B="/dev/shm/wf_aa_bins/wf_p${p}_B"

        echo "=== sqlite3_wf p${p} ==="
        "$BIN/wf_bench" --pair --cpu 2 --reps 25 --bytes 9515836 --raw "$OUT/aa_compile/sqlite3_wf_p${p}.raw" -- \
            armA "$A" -c -w -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I"$CORPUS/sqlite" "$CORPUS/sqlite/sqlite3.c" -o /dev/shm/wf_aa_out/sq.o \
            ::: armB "$B" -c -w -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I"$CORPUS/sqlite" "$CORPUS/sqlite/sqlite3.c" -o /dev/shm/wf_aa_out/sq.o
        "$BIN/wf_opt_bench" --wf-bench-aa "$OUT/aa_compile/sqlite3_wf_p${p}.raw"

        echo "=== shell p${p} ==="
        "$BIN/wf_bench" --pair --cpu 2 --reps 25 --bytes 1277396 --raw "$OUT/aa_compile/shell_p${p}.raw" -- \
            armA "$A" -c -w -I"$CORPUS/sqlite" "$CORPUS/sqlite/shell.c" -o /dev/shm/wf_aa_out/shell.o \
            ::: armB "$B" -c -w -I"$CORPUS/sqlite" "$CORPUS/sqlite/shell.c" -o /dev/shm/wf_aa_out/shell.o
        "$BIN/wf_opt_bench" --wf-bench-aa "$OUT/aa_compile/shell_p${p}.raw"

        echo "=== lua33 p${p} ==="
        (cd /dev/shm/wf_aa_out/lua33 && "$BIN/wf_bench" --pair --cpu 2 --reps 25 --bytes 711472 --raw "$OUT/aa_compile/lua33_p${p}.raw" -- \
            armA "$A" -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${LUA_FILES[@]}" \
            ::: armB "$B" -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${LUA_FILES[@]}")
        "$BIN/wf_opt_bench" --wf-bench-aa "$OUT/aa_compile/lua33_p${p}.raw"

        echo "=== musl1336 p${p} ==="
        (cd /dev/shm/wf_aa_out/musl1336 && "$BIN/wf_bench" --pair --cpu 2 --reps 25 --bytes 1464170 --raw "$OUT/aa_compile/musl1336_p${p}.raw" -- \
            armA "$A" "${MUSL_FLAGS[@]}" "${MUSL_FILES[@]}" \
            ::: armB "$B" "${MUSL_FLAGS[@]}" "${MUSL_FILES[@]}")
        "$BIN/wf_opt_bench" --wf-bench-aa "$OUT/aa_compile/musl1336_p${p}.raw"

        echo "=== raddbg p${p} ==="
        (cd "$RAD_BUILD" && "$BIN/wf_bench" --pair --cpu 2 --reps 25 --bytes 44272 --raw "$OUT/aa_compile/raddbg_p${p}.raw" -- \
            armA "$A" "${RAD_FLAGS[@]}" ../src/raddbg/raddbg_main.c -o /dev/shm/wf_aa_out/raddbg.o \
            ::: armB "$B" "${RAD_FLAGS[@]}" ../src/raddbg/raddbg_main.c -o /dev/shm/wf_aa_out/raddbg.o)
        "$BIN/wf_opt_bench" --wf-bench-aa "$OUT/aa_compile/raddbg_p${p}.raw"

        echo "=== lnk p${p} ==="
        (cd "$RAD_BUILD" && "$BIN/wf_bench" --pair --cpu 2 --reps 25 --bytes 324871 --raw "$OUT/aa_compile/lnk_p${p}.raw" -- \
            armA "$A" "${RAD_FLAGS[@]}" ../src/linker/lnk.c -o /dev/shm/wf_aa_out/lnk.o \
            ::: armB "$B" "${RAD_FLAGS[@]}" ../src/linker/lnk.c -o /dev/shm/wf_aa_out/lnk.o)
        "$BIN/wf_opt_bench" --wf-bench-aa "$OUT/aa_compile/lnk_p${p}.raw"

        echo "=== radbin p${p} ==="
        (cd "$RAD_BUILD" && "$BIN/wf_bench" --pair --cpu 2 --reps 25 --bytes 2597 --raw "$OUT/aa_compile/radbin_p${p}.raw" -- \
            armA "$A" "${RAD_FLAGS[@]}" ../src/radbin/radbin_main.c -o /dev/shm/wf_aa_out/radbin.o \
            ::: armB "$B" "${RAD_FLAGS[@]}" ../src/radbin/radbin_main.c -o /dev/shm/wf_aa_out/radbin.o)
        "$BIN/wf_opt_bench" --wf-bench-aa "$OUT/aa_compile/radbin_p${p}.raw"
    done
} | tee "$OUT/aa_compile/summary.txt"

rm -rf /dev/shm/wf_aa_bins /dev/shm/wf_aa_out
echo "=== POST-HOLD HYGIENE ==="
cat /proc/loadavg
ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 8
