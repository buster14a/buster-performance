#!/usr/bin/env bash
set -euo pipefail
DIR="$HOME/buster-fast-bench/5521-m0-agy"
REPO="$DIR/repo"
BIN="$DIR/bin"
OUT="$DIR/out"
CI_CLANG="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"
CI_OBJDUMP="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/llvm-objdump"
CORPUS="/var/lib/buster-9700x/corpora/preprocessor-391e729af658"
LUA_SRC="$HOME/buster-fast-bench/census-5321-5287/corpora/lua-5.4.8/src"
SPEEDTEST="$HOME/buster-fast-bench/census-5321-5287/corpora/speedtest1.c"
RAD_ROOT="$HOME/buster-fast-bench/census-5241-5244-5223-backend/corpora/rad"
RAD_BUILD="$RAD_ROOT/raddebugger/build"
mkdir -p "$OUT/census" /dev/shm/wf_m03_objs "$RAD_BUILD"

echo "=== PRE-HOLD HYGIENE ==="
cat /proc/loadavg
ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 8

echo "=== FULL M0.1 CHECK (ALL 4 SUITES: array_loops, track2, speedtest1, lua 33u x 3 orders x 5 scripts) ==="
"$BIN/wf_opt_bench" --check-m0 --repo "$REPO" --clang "$CI_CLANG" --wf-cc "$BIN/buster-wf-cc" \
    --host-arch znver5 --sqlite "$CORPUS/sqlite" --speedtest "$SPEEDTEST" --lua "$LUA_SRC" \
    --tmp /dev/shm/wf_m01_full | tee "$OUT/m01_check_full.txt"

echo "=== M0.3 CENSUS + LOGICAL X86 INSTRUCTIONS ==="
count_obj_insns() {
    # Count disassembled instructions in .text (lines starting with hex offset + colon).
    "$CI_OBJDUMP" -d --no-show-raw-insn "$@" | awk '/^[[:space:]]+[0-9a-f]+:/ { n++ } END { print n+0 }'
}
count_obj_text_bytes() {
    readelf -SW "$@" | awk '$2 == ".text" { sum += strtonum("0x" $6) } END { print sum+0 }'
}

# 1a. sqlite3.c (plain -I flags, matching #5505 / wf_bench)
"$BIN/buster-wf" --census --census-json "$OUT/census/sqlite3_plain.json" --census-fns "$OUT/census/sqlite3_plain_fns.tsv" \
    --no-write -c -w -I"$CORPUS/sqlite" "$CORPUS/sqlite/sqlite3.c" > "$OUT/census/sqlite3_plain.txt"
"$BIN/buster-wf-cc" -c -w -I"$CORPUS/sqlite" "$CORPUS/sqlite/sqlite3.c" -o /dev/shm/wf_m03_objs/sqlite3_plain.o
SQ_PLAIN_INSNS=$(count_obj_insns /dev/shm/wf_m03_objs/sqlite3_plain.o)
SQ_PLAIN_TEXT=$(count_obj_text_bytes /dev/shm/wf_m03_objs/sqlite3_plain.o)

# 1b. sqlite3.c (#136 speedtest1 flags, matching 10097b6735 / #5505)
SQ_FLAGS=(-DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I"$CORPUS/sqlite")
"$BIN/buster-wf" --census --census-json "$OUT/census/sqlite3_136.json" --census-fns "$OUT/census/sqlite3_136_fns.tsv" \
    --no-write -c -w "${SQ_FLAGS[@]}" "$CORPUS/sqlite/sqlite3.c" > "$OUT/census/sqlite3_136.txt"
"$BIN/buster-wf-cc" -c -w "${SQ_FLAGS[@]}" "$CORPUS/sqlite/sqlite3.c" -o /dev/shm/wf_m03_objs/sqlite3_136.o
SQ_136_INSNS=$(count_obj_insns /dev/shm/wf_m03_objs/sqlite3_136.o)
SQ_136_TEXT=$(count_obj_text_bytes /dev/shm/wf_m03_objs/sqlite3_136.o)

# 1c. shell.c
"$BIN/buster-wf" --census --census-json "$OUT/census/shell.json" --census-fns "$OUT/census/shell_fns.tsv" \
    --no-write -c -w -I"$CORPUS/sqlite" "$CORPUS/sqlite/shell.c" > "$OUT/census/shell.txt"
"$BIN/buster-wf-cc" -c -w -I"$CORPUS/sqlite" "$CORPUS/sqlite/shell.c" -o /dev/shm/wf_m03_objs/shell.o
SHELL_INSNS=$(count_obj_insns /dev/shm/wf_m03_objs/shell.o)
SHELL_TEXT=$(count_obj_text_bytes /dev/shm/wf_m03_objs/shell.o)

# 2. Lua 5.4.8 (33 units)
LUA_UNITS=(lapi lauxlib lbaselib lcode lcorolib lctype ldblib ldebug ldo ldump lfunc lgc linit liolib llex lmathlib lmem loadlib lobject lopcodes loslib lparser lstate lstring lstrlib ltable ltablib ltm lua lundump lutf8lib lvm lzio)
LUA_FILES=()
for u in "${LUA_UNITS[@]}"; do LUA_FILES+=("$LUA_SRC/$u.c"); done
"$BIN/buster-wf" --census --census-json "$OUT/census/lua33.json" --census-fns "$OUT/census/lua33_fns.tsv" \
    --no-write -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${LUA_FILES[@]}" > "$OUT/census/lua33.txt"
mkdir -p /dev/shm/wf_m03_objs/lua33
(cd /dev/shm/wf_m03_objs/lua33 && "$BIN/buster-wf-cc" -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${LUA_FILES[@]}")
LUA_INSNS=$(count_obj_insns /dev/shm/wf_m03_objs/lua33/*.o)
LUA_TEXT=$(count_obj_text_bytes /dev/shm/wf_m03_objs/lua33/*.o)

# 3. musl 1.2.5 (1,336 basename-unique units matching wf_gates.c)
mapfile -t MUSL_FILES < <(python3 -c '
import os
root = "/var/lib/buster-9700x/corpora/preprocessor-391e729af658/libc/musl/src"
seen, out = set(), []
for sd in sorted(os.listdir(root)):
    d = os.path.join(root, sd)
    if not os.path.isdir(d): continue
    for fn in sorted(os.listdir(d)):
        if fn.endswith(".c") and fn not in seen:
            seen.add(fn)
            out.append(os.path.join(d, fn))
print("\n".join(out))
')
echo "musl unit count: ${#MUSL_FILES[@]}"
MUSL_FLAGS=(-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 \
    -I"$CORPUS/libc/musl/arch/x86_64" -I"$CORPUS/libc/musl/arch/generic" \
    -I"$CORPUS/musl-generated/obj/src/internal" -I"$CORPUS/libc/musl/src/include" \
    -I"$CORPUS/libc/musl/src/internal" -I"$CORPUS/musl-generated/obj/include" \
    -I"$CORPUS/libc/musl/include")
"$BIN/buster-wf" --census --census-json "$OUT/census/musl1336.json" --census-fns "$OUT/census/musl1336_fns.tsv" \
    --no-write "${MUSL_FLAGS[@]}" -c "${MUSL_FILES[@]}" > "$OUT/census/musl1336.txt"
mkdir -p /dev/shm/wf_m03_objs/musl1336
(cd /dev/shm/wf_m03_objs/musl1336 && "$BIN/buster-wf-cc" "${MUSL_FLAGS[@]}" -c "${MUSL_FILES[@]}")
MUSL_INSNS=$(count_obj_insns /dev/shm/wf_m03_objs/musl1336/*.o)
MUSL_TEXT=$(count_obj_text_bytes /dev/shm/wf_m03_objs/musl1336/*.o)

# 4. RAD Debugger (raddbg_main.c, lnk.c, radbin_main.c)
RAD_FLAGS=(-c -w -O0 -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I../src -I../local -I../../headers/gui/freetype2 -I../../headers/gui/libpng16 -isystem ../../headers/gui -isystem ../../headers/clang -isystem ../../headers/system)
for spec in "raddbg:../src/raddbg/raddbg_main.c" "lnk:../src/linker/lnk.c" "radbin:../src/radbin/radbin_main.c"; do
    name="${spec%%:*}"
    src="${spec#*:}"
    (cd "$RAD_BUILD" && "$BIN/buster-wf" --census --census-json "$OUT/census/${name}.json" --census-fns "$OUT/census/${name}_fns.tsv" --no-write "${RAD_FLAGS[@]}" "$src") > "$OUT/census/${name}.txt"
    (cd "$RAD_BUILD" && "$BIN/buster-wf-cc" "${RAD_FLAGS[@]}" "$src" -o "/dev/shm/wf_m03_objs/${name}.o")
done
RADDBG_INSNS=$(count_obj_insns /dev/shm/wf_m03_objs/raddbg.o)
RADDBG_TEXT=$(count_obj_text_bytes /dev/shm/wf_m03_objs/raddbg.o)
LNK_INSNS=$(count_obj_insns /dev/shm/wf_m03_objs/lnk.o)
LNK_TEXT=$(count_obj_text_bytes /dev/shm/wf_m03_objs/lnk.o)
RADBIN_INSNS=$(count_obj_insns /dev/shm/wf_m03_objs/radbin.o)
RADBIN_TEXT=$(count_obj_text_bytes /dev/shm/wf_m03_objs/radbin.o)

cat > "$OUT/census/logical_insns.tsv" <<TSV
corpus	text_bytes	logical_x86_insns
sqlite3_plain	$SQ_PLAIN_TEXT	$SQ_PLAIN_INSNS
sqlite3_136	$SQ_136_TEXT	$SQ_136_INSNS
shell	$SHELL_TEXT	$SHELL_INSNS
lua33	$LUA_TEXT	$LUA_INSNS
musl1336	$MUSL_TEXT	$MUSL_INSNS
raddbg	$RADDBG_TEXT	$RADDBG_INSNS
lnk	$LNK_TEXT	$LNK_INSNS
radbin	$RADBIN_TEXT	$RADBIN_INSNS
TSV
cat "$OUT/census/logical_insns.tsv"

for name in sqlite3_plain sqlite3_136 shell lua33 musl1336 raddbg lnk radbin; do
    echo "=== CENSUS $name ==="
    grep -E "^(===|0\.|10\. cfg)" "$OUT/census/${name}.txt" || head -n 4 "$OUT/census/${name}.txt"
    grep -E "10\. cfg" "$OUT/census/${name}.txt"
done

rm -rf /dev/shm/wf_m03_objs
echo "=== POST-HOLD HYGIENE ==="
cat /proc/loadavg
ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 8
