#!/usr/bin/env bash
set -euo pipefail
WORK="$HOME/buster-fast-bench/5505-agy"
BIN="$WORK/bin"
RAW="$WORK/raw/part2b"
CORP="/var/lib/buster-9700x/corpora/preprocessor-391e729af658"
RAD="$WORK/corpora/rad/raddebugger"
HDR="$WORK/corpora/rad/headers"
mapfile -t LUA_FILES < "$WORK/corpora/lua33.list"
mapfile -t MUSL_FILES < "$WORK/corpora/musl1336.list"
RADF=(-c -w -O0 -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I"$RAD/src" -I"$RAD/local" -I"$HDR/gui/freetype2" -I"$HDR/gui/libpng16" -isystem "$HDR/gui" -isystem "$HDR/clang" -isystem "$HDR/system")
LUAF=(-w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c)
MUSLF=(-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I"$CORP/libc/musl/arch/x86_64" -I"$CORP/libc/musl/arch/generic" -I"$CORP/musl-generated/obj/src/internal" -I"$CORP/libc/musl/src/include" -I"$CORP/libc/musl/src/internal" -I"$CORP/musl-generated/obj/include" -I"$CORP/libc/musl/include" -c)

TMP="/dev/shm/c5505_b_rest_$$"
mkdir -p "$TMP/lua" "$TMP/musl" "$RAW/lnk" "$RAW/lua33" "$RAW/musl1336"
trap 'rm -rf "$TMP"' EXIT

# 1. lnk.c (3 placements + 4-PMC)
LNK_SRC="$RAD/src/linker/lnk.c"
for P in 0 1040 2096; do
  "$BIN/wf_bench" --pair --cpu 2 --reps 15 --repeat 2 --raw "$RAW/lnk/pair_p${P}.tsv" -- \
    stock "$BIN/buster-wf-cc-stock-p${P}" "${RADF[@]}" "$LNK_SRC" -o "$TMP/lnk_stock.o" \
    ::: pA2 "$BIN/buster-wf-cc-pA2-p${P}" "${RADF[@]}" "$LNK_SRC" -o "$TMP/lnk_pA2.o" \
    ::: pB2 "$BIN/buster-wf-cc-pB2-p${P}" "${RADF[@]}" "$LNK_SRC" -o "$TMP/lnk_pB2.o" \
    ::: pC  "$BIN/buster-wf-cc-pC-p${P}"  "${RADF[@]}" "$LNK_SRC" -o "$TMP/lnk_pC.o" \
    > "$RAW/lnk/pair_p${P}.txt" 2>&1
done
for arm in stock pA2 pB2 pC; do
  exe="$BIN/buster-wf-cc-${arm}-p0"
  out="$TMP/lnk_perf_${arm}.o"
  taskset -c 2 "$exe" "${RADF[@]}" "$LNK_SRC" -o "$out"
  taskset -c 2 perf stat -j -r 7 -e cycles:u,cycles:k,instructions:u,branch-misses:u,minor-faults \
    -o "$RAW/lnk/perfA_${arm}.json" -- "$exe" "${RADF[@]}" "$LNK_SRC" -o "$out"
  taskset -c 2 perf stat -j -r 7 -e L1-icache-load-misses:u,op_cache_hit_miss.op_cache_miss:u,L1-dcache-load-misses:u,r1000001a0:u \
    -o "$RAW/lnk/perfB_${arm}.json" -- "$exe" "${RADF[@]}" "$LNK_SRC" -o "$out"
done

# 2. lua33 (p0 + 4-PMC)
(
  cd "$TMP/lua"
  "$BIN/wf_bench" --pair --cpu 2 --reps 15 --repeat 2 --raw "$RAW/lua33/pair_p0.tsv" -- \
    stock "$BIN/buster-wf-cc-stock-p0" "${LUAF[@]}" "${LUA_FILES[@]}" \
    ::: pA2 "$BIN/buster-wf-cc-pA2-p0" "${LUAF[@]}" "${LUA_FILES[@]}" \
    ::: pB2 "$BIN/buster-wf-cc-pB2-p0" "${LUAF[@]}" "${LUA_FILES[@]}" \
    ::: pC  "$BIN/buster-wf-cc-pC-p0"  "${LUAF[@]}" "${LUA_FILES[@]}" \
    > "$RAW/lua33/pair_p0.txt" 2>&1
  for arm in stock pA2 pB2 pC; do
    exe="$BIN/buster-wf-cc-${arm}-p0"
    taskset -c 2 "$exe" "${LUAF[@]}" "${LUA_FILES[@]}"
    taskset -c 2 perf stat -j -r 7 -e cycles:u,cycles:k,instructions:u,branch-misses:u,minor-faults \
      -o "$RAW/lua33/perfA_${arm}.json" -- "$exe" "${LUAF[@]}" "${LUA_FILES[@]}"
    taskset -c 2 perf stat -j -r 7 -e L1-icache-load-misses:u,op_cache_hit_miss.op_cache_miss:u,L1-dcache-load-misses:u,r1000001a0:u \
      -o "$RAW/lua33/perfB_${arm}.json" -- "$exe" "${LUAF[@]}" "${LUA_FILES[@]}"
  done
)

# 3. musl1336 (p0 + 4-PMC)
(
  cd "$TMP/musl"
  "$BIN/wf_bench" --pair --cpu 2 --reps 9 --repeat 2 --raw "$RAW/musl1336/pair_p0.tsv" -- \
    stock "$BIN/buster-wf-cc-stock-p0" "${MUSLF[@]}" "${MUSL_FILES[@]}" \
    ::: pA2 "$BIN/buster-wf-cc-pA2-p0" "${MUSLF[@]}" "${MUSL_FILES[@]}" \
    ::: pB2 "$BIN/buster-wf-cc-pB2-p0" "${MUSLF[@]}" "${MUSL_FILES[@]}" \
    ::: pC  "$BIN/buster-wf-cc-pC-p0"  "${MUSLF[@]}" "${MUSL_FILES[@]}" \
    > "$RAW/musl1336/pair_p0.txt" 2>&1
  for arm in stock pA2 pB2 pC; do
    exe="$BIN/buster-wf-cc-${arm}-p0"
    taskset -c 2 "$exe" "${MUSLF[@]}" "${MUSL_FILES[@]}"
    taskset -c 2 perf stat -j -r 5 -e cycles:u,cycles:k,instructions:u,branch-misses:u,minor-faults \
      -o "$RAW/musl1336/perfA_${arm}.json" -- "$exe" "${MUSLF[@]}" "${MUSL_FILES[@]}"
    taskset -c 2 perf stat -j -r 5 -e L1-icache-load-misses:u,op_cache_hit_miss.op_cache_miss:u,L1-dcache-load-misses:u,r1000001a0:u \
      -o "$RAW/musl1336/perfB_${arm}.json" -- "$exe" "${MUSLF[@]}" "${MUSL_FILES[@]}"
  done
)

python3 "$WORK/scripts/summarize_corpus.py" "$RAW/lnk" "$BIN" stock,pA2,pB2,pC "" 0,1040,2096 | tee "$RAW/lnk/summary.txt"
python3 "$WORK/scripts/summarize_corpus.py" "$RAW/lua33" "$BIN" stock,pA2,pB2,pC "" 0 | tee "$RAW/lua33/summary.txt"
python3 "$WORK/scripts/summarize_corpus.py" "$RAW/musl1336" "$BIN" stock,pA2,pB2,pC "" 0 | tee "$RAW/musl1336/summary.txt"
echo "BENCH_REST_OK"
