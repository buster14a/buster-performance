#!/usr/bin/env bash
set -euo pipefail
DIR="$HOME/buster-fast-bench/5521-m0-agy"
BIN="$DIR/bin"
OUT="$DIR/out"
OBJDUMP="$(command -v llvm-objdump || command -v objdump)"
CORPUS="/var/lib/buster-9700x/corpora/preprocessor-391e729af658"
LUA_SRC="$HOME/buster-fast-bench/census-5321-5287/corpora/lua-5.4.8/src"
RAD_ROOT="$HOME/buster-fast-bench/census-5241-5244-5223-backend/corpora/rad"
RAD_BUILD="$RAD_ROOT/raddebugger/build"
mkdir -p "$OUT/silicon" /dev/shm/wf_m02_o

echo "=== PRE-HOLD HYGIENE ==="
cat /proc/loadavg
ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 8
echo "perf_event_max_sample_rate=$(cat /proc/sys/kernel/perf_event_max_sample_rate)"
echo "cpu2_gov=$(cat /sys/devices/system/cpu/cpu2/cpufreq/scaling_governor) epp=$(cat /sys/devices/system/cpu/cpu2/cpufreq/energy_performance_preference) sib=$(cat /sys/devices/system/cpu/cpu2/topology/thread_siblings_list)"

# 1. Reconcile exact wf_gates sqlite3 flags (-DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION) + exact .text bytes for all corpora
SQ_WF_FLAGS=(-DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I"$CORPUS/sqlite")
"$BIN/buster-wf" --census --census-json "$OUT/census/sqlite3_wf.json" --census-fns "$OUT/census/sqlite3_wf_fns.tsv" \
    --no-write -c -w "${SQ_WF_FLAGS[@]}" "$CORPUS/sqlite/sqlite3.c" > "$OUT/census/sqlite3_wf.txt"
"$BIN/buster-wf-cc" -c -w "${SQ_WF_FLAGS[@]}" "$CORPUS/sqlite/sqlite3.c" -o /dev/shm/wf_m02_o/sqlite3_wf.o
SQ_WF_INSNS=$("$OBJDUMP" -d --no-show-raw-insn /dev/shm/wf_m02_o/sqlite3_wf.o | awk '/^[[:space:]]+[0-9a-f]+:/ { n++ } END { print n+0 }')
SQ_WF_TEXT=$(readelf -SW /dev/shm/wf_m02_o/sqlite3_wf.o | awk '/\.text / { print strtonum("0x" $6) }' | head -n 1)
echo "sqlite3_wf: text_bytes=$SQ_WF_TEXT logical_insns=$SQ_WF_INSNS"
head -n 3 "$OUT/census/sqlite3_wf.txt"
grep -E "10\. cfg" "$OUT/census/sqlite3_wf.txt"

# Fix exact .text bytes for all corpora via clean readelf -SW
get_text_bytes() {
    readelf -SW "$@" | awk '{ for (i=1; i<=NF; i++) if ($i == ".text") { sum += strtonum("0x" $(i+4)); break } } END { print sum+0 }'
}
"$BIN/buster-wf-cc" -c -w -I"$CORPUS/sqlite" "$CORPUS/sqlite/sqlite3.c" -o /dev/shm/wf_m02_o/sq_plain.o
"$BIN/buster-wf-cc" -c -w -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I"$CORPUS/sqlite" "$CORPUS/sqlite/sqlite3.c" -o /dev/shm/wf_m02_o/sq_136.o
"$BIN/buster-wf-cc" -c -w -I"$CORPUS/sqlite" "$CORPUS/sqlite/shell.c" -o /dev/shm/wf_m02_o/shell.o
LUA_UNITS=(lapi lauxlib lbaselib lcode lcorolib lctype ldblib ldebug ldo ldump lfunc lgc linit liolib llex lmathlib lmem loadlib lobject lopcodes loslib lparser lstate lstring lstrlib ltable ltablib ltm lua lundump lutf8lib lvm lzio)
LUA_FILES=()
for u in "${LUA_UNITS[@]}"; do LUA_FILES+=("$LUA_SRC/$u.c"); done
mkdir -p /dev/shm/wf_m02_o/lua33 /dev/shm/wf_m02_o/musl1336
(cd /dev/shm/wf_m02_o/lua33 && "$BIN/buster-wf-cc" -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${LUA_FILES[@]}")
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
MUSL_FLAGS=(-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 \
    -I"$CORPUS/libc/musl/arch/x86_64" -I"$CORPUS/libc/musl/arch/generic" \
    -I"$CORPUS/musl-generated/obj/src/internal" -I"$CORPUS/libc/musl/src/include" \
    -I"$CORPUS/libc/musl/src/internal" -I"$CORPUS/musl-generated/obj/include" \
    -I"$CORPUS/libc/musl/include")
(cd /dev/shm/wf_m02_o/musl1336 && "$BIN/buster-wf-cc" "${MUSL_FLAGS[@]}" -c "${MUSL_FILES[@]}")
RAD_FLAGS=(-c -w -O0 -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I../src -I../local -I../../headers/gui/freetype2 -I../../headers/gui/libpng16 -isystem ../../headers/gui -isystem ../../headers/clang -isystem ../../headers/system)
(cd "$RAD_BUILD" && "$BIN/buster-wf-cc" "${RAD_FLAGS[@]}" ../src/raddbg/raddbg_main.c -o /dev/shm/wf_m02_o/raddbg.o)
(cd "$RAD_BUILD" && "$BIN/buster-wf-cc" "${RAD_FLAGS[@]}" ../src/linker/lnk.c -o /dev/shm/wf_m02_o/lnk.o)
(cd "$RAD_BUILD" && "$BIN/buster-wf-cc" "${RAD_FLAGS[@]}" ../src/radbin/radbin_main.c -o /dev/shm/wf_m02_o/radbin.o)

cat > "$OUT/census/text_bytes.tsv" <<TSV
corpus	text_bytes	obj_bytes
sqlite3_wf	$(get_text_bytes /dev/shm/wf_m02_o/sqlite3_wf.o)	$(stat -c%s /dev/shm/wf_m02_o/sqlite3_wf.o)
sqlite3_plain	$(get_text_bytes /dev/shm/wf_m02_o/sq_plain.o)	$(stat -c%s /dev/shm/wf_m02_o/sq_plain.o)
sqlite3_136	$(get_text_bytes /dev/shm/wf_m02_o/sq_136.o)	$(stat -c%s /dev/shm/wf_m02_o/sq_136.o)
shell	$(get_text_bytes /dev/shm/wf_m02_o/shell.o)	$(stat -c%s /dev/shm/wf_m02_o/shell.o)
lua33	$(get_text_bytes /dev/shm/wf_m02_o/lua33/*.o)	$(du -sb /dev/shm/wf_m02_o/lua33 | awk '{print $1}')
musl1336	$(get_text_bytes /dev/shm/wf_m02_o/musl1336/*.o)	$(du -sb /dev/shm/wf_m02_o/musl1336 | awk '{print $1}')
raddbg	$(get_text_bytes /dev/shm/wf_m02_o/raddbg.o)	$(stat -c%s /dev/shm/wf_m02_o/raddbg.o)
lnk	$(get_text_bytes /dev/shm/wf_m02_o/lnk.o)	$(stat -c%s /dev/shm/wf_m02_o/lnk.o)
radbin	$(get_text_bytes /dev/shm/wf_m02_o/radbin.o)	$(stat -c%s /dev/shm/wf_m02_o/radbin.o)
TSV
cat "$OUT/census/text_bytes.tsv"

# 2. sqlite3.c (-DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION) 4 non-multiplexed cold perf stat passes (<=4 HW events/pass)
echo "=== COLD PERF STAT (sqlite3.c wf flags, 15 reps, cpu2, <=4 HW events/pass) ==="
"$BIN/buster-wf-cc-p0" -c -w "${SQ_WF_FLAGS[@]}" "$CORPUS/sqlite/sqlite3.c" -o /dev/shm/wf_m02_o/sq_perf.o
for pspec in \
    "p1_core:cycles:u,cycles:k,instructions:u,branches:u" \
    "p2_l1:branch-misses:u,L1-dcache-loads:u,L1-dcache-load-misses:u,L1-icache-load-misses:u" \
    "p3_oc_l2dc:op_cache_hit_miss.all_op_cache_accesses:u,op_cache_hit_miss.op_cache_miss:u,l2_cache_req_stat.dc_access_in_l2:u,l2_cache_req_stat.dc_hit_in_l2:u" \
    "p4_l2ic_tlb:l2_cache_req_stat.ic_access_in_l2:u,l2_cache_req_stat.ic_hit_in_l2:u,l2_cache_req_stat.ic_dc_miss_in_l2:u,dTLB-load-misses:u"; do
    pname="${pspec%%:*}"
    pevs="${pspec#*:}"
    echo "--- $pname ($pevs) ---"
    taskset -c 2 perf stat -j -r 15 -e "$pevs" -- \
        "$BIN/buster-wf-cc-p0" -c -w "${SQ_WF_FLAGS[@]}" "$CORPUS/sqlite/sqlite3.c" -o /dev/shm/wf_m02_o/sq_perf.o \
        2>&1 | tee "$OUT/silicon/sqlite3_${pname}.json"
done

# 3. Warm --perf-stages 5 on sqlite3.c
echo "=== WARM --perf-stages 5 (sqlite3.c wf flags) ==="
taskset -c 2 "$BIN/buster-wf" --perf-stages 5 "$CORPUS/sqlite/sqlite3.c" /dev/shm/wf_m02_o/sq_stg.o -w "${SQ_WF_FLAGS[@]}" \
    | tee "$OUT/silicon/sqlite3_perf_stages.txt"

# 4. Cold 3-placement wall for sqlite3.c + all 7 corpora (Wavefront -O0)
echo "=== WAVEFRONT -O0 COLD 3-PLACEMENT COMPILE BASELINES ==="
{
    for pad in 0 1040 2096; do
        echo ">>> sqlite3_wf p${pad}"
        "$BIN/wf_bench" --cpu 2 --reps 25 --bytes 9507037 -- "$BIN/buster-wf-cc-p${pad}" -c -w "${SQ_WF_FLAGS[@]}" "$CORPUS/sqlite/sqlite3.c" -o /dev/shm/wf_m02_o/sq_w_${pad}.o
        echo ">>> sqlite3_136 p${pad}"
        "$BIN/wf_bench" --cpu 2 --reps 15 --bytes 9507037 -- "$BIN/buster-wf-cc-p${pad}" -c -w -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I"$CORPUS/sqlite" "$CORPUS/sqlite/sqlite3.c" -o /dev/shm/wf_m02_o/sq136_w_${pad}.o
        echo ">>> shell p${pad}"
        "$BIN/wf_bench" --cpu 2 --reps 15 --bytes 1182638 -- "$BIN/buster-wf-cc-p${pad}" -c -w -I"$CORPUS/sqlite" "$CORPUS/sqlite/shell.c" -o /dev/shm/wf_m02_o/sh_w_${pad}.o
        echo ">>> lua33_batch p${pad}"
        (cd /dev/shm/wf_m02_o/lua33 && "$BIN/wf_bench" --cpu 2 --reps 15 --bytes 702440 -- "$BIN/buster-wf-cc-p${pad}" -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${LUA_FILES[@]}")
        echo ">>> musl1336_batch p${pad}"
        (cd /dev/shm/wf_m02_o/musl1336 && "$BIN/wf_bench" --cpu 2 --reps 9 --bytes 1464170 -- "$BIN/buster-wf-cc-p${pad}" "${MUSL_FLAGS[@]}" -c "${MUSL_FILES[@]}")
        echo ">>> raddbg p${pad}"
        (cd "$RAD_BUILD" && "$BIN/wf_bench" --cpu 2 --reps 9 --bytes 44272 -- "$BIN/buster-wf-cc-p${pad}" "${RAD_FLAGS[@]}" ../src/raddbg/raddbg_main.c -o /dev/shm/wf_m02_o/raddbg_w_${pad}.o)
        echo ">>> lnk p${pad}"
        (cd "$RAD_BUILD" && "$BIN/wf_bench" --cpu 2 --reps 9 --bytes 324871 -- "$BIN/buster-wf-cc-p${pad}" "${RAD_FLAGS[@]}" ../src/linker/lnk.c -o /dev/shm/wf_m02_o/lnk_w_${pad}.o)
        echo ">>> radbin p${pad}"
        (cd "$RAD_BUILD" && "$BIN/wf_bench" --cpu 2 --reps 9 --bytes 2597 -- "$BIN/buster-wf-cc-p${pad}" "${RAD_FLAGS[@]}" ../src/radbin/radbin_main.c -o /dev/shm/wf_m02_o/radbin_w_${pad}.o)
    done
    echo ">>> floor_sqlite3_no_write (buster-wf --no-write)"
    "$BIN/wf_bench" --cpu 2 --reps 15 --bytes 9507037 -- "$BIN/buster-wf" --no-write -c -w "${SQ_WF_FLAGS[@]}" "$CORPUS/sqlite/sqlite3.c"
    echo ">>> floor_empty_unit (int x;)"
    printf 'int x;\n' > /dev/shm/wf_m02_o/empty.c
    "$BIN/wf_bench" --cpu 2 --reps 25 --bytes 7 -- "$BIN/buster-wf-cc-p0" -c /dev/shm/wf_m02_o/empty.c -o /dev/shm/wf_m02_o/empty.o
    echo ">>> floor_read_sqlite3_wc"
    "$BIN/wf_bench" --cpu 2 --reps 25 --bytes 9507037 -- wc -c "$CORPUS/sqlite/sqlite3.c"
} | tee "$OUT/silicon/wf_compile_baselines.txt"

rm -rf /dev/shm/wf_m02_o
echo "=== POST-HOLD HYGIENE ==="
cat /proc/loadavg
ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 8
