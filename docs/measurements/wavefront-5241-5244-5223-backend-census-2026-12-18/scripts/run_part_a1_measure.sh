#!/usr/bin/env bash
set -euo pipefail
source ~/buster-fast-bench/census-5241-5244-5223-backend/scripts/common.sh

mkdir -p "$OUT/part_a1"

# 1. 3-placement paired after-itself cold wall via wf_bench --pair (all 5 arms interleaved per placement!)
run_pair_corpus() {
    local corpus="$1"
    local pad="$2"
    local reps="$3"
    local tmp="/dev/shm/wf_a1_pair_${corpus}_p${pad}"
    mkdir -p "$tmp/stock" "$tmp/m2048" "$tmp/m1024" "$tmp/m512" "$tmp/m256"
    local b_st="$BIN/stock/buster-wf-cc-p${pad}"
    local b_2048="$BIN/a1_m2048/buster-wf-cc-p${pad}"
    local b_1024="$BIN/a1_m1024/buster-wf-cc-p${pad}"
    local b_512="$BIN/a1_m512/buster-wf-cc-p${pad}"
    local b_256="$BIN/a1_m256/buster-wf-cc-p${pad}"
    local out_txt="$OUT/part_a1/pair_${corpus}_p${pad}.txt"
    local out_raw="$OUT/part_a1/pair_${corpus}_p${pad}.raw"

    case "$corpus" in
        sqlite3)
            run_locked "a1_pair_${corpus}_p${pad}" "$BIN/wf_bench" --cpu 2 --reps "$reps" --repeat 2 --bytes 9507037 --raw "$out_raw" --pair -- \
                stock "$b_st" -w -c "-I$CORPUS/sqlite" "$CORPUS/sqlite/sqlite3.c" -o "$tmp/stock/sqlite3.o" ::: \
                m2048 "$b_2048" -w -c "-I$CORPUS/sqlite" "$CORPUS/sqlite/sqlite3.c" -o "$tmp/m2048/sqlite3.o" ::: \
                m1024 "$b_1024" -w -c "-I$CORPUS/sqlite" "$CORPUS/sqlite/sqlite3.c" -o "$tmp/m1024/sqlite3.o" ::: \
                m512  "$b_512"  -w -c "-I$CORPUS/sqlite" "$CORPUS/sqlite/sqlite3.c" -o "$tmp/m512/sqlite3.o" ::: \
                m256  "$b_256"  -w -c "-I$CORPUS/sqlite" "$CORPUS/sqlite/sqlite3.c" -o "$tmp/m256/sqlite3.o" \
                | tee "$out_txt"
            ;;
        raddbg)
            run_locked "a1_pair_${corpus}_p${pad}" "$BIN/wf_bench" --cpu 2 -C "$RAD_BUILD" --reps "$reps" --repeat 2 --raw "$out_raw" --pair -- \
                stock "$b_st" "${RAD_FLAGS[@]}" ../src/raddbg/raddbg_main.c -o "$tmp/stock/raddbg.o" ::: \
                m2048 "$b_2048" "${RAD_FLAGS[@]}" ../src/raddbg/raddbg_main.c -o "$tmp/m2048/raddbg.o" ::: \
                m1024 "$b_1024" "${RAD_FLAGS[@]}" ../src/raddbg/raddbg_main.c -o "$tmp/m1024/raddbg.o" ::: \
                m512  "$b_512"  "${RAD_FLAGS[@]}" ../src/raddbg/raddbg_main.c -o "$tmp/m512/raddbg.o" ::: \
                m256  "$b_256"  "${RAD_FLAGS[@]}" ../src/raddbg/raddbg_main.c -o "$tmp/m256/raddbg.o" \
                | tee "$out_txt"
            ;;
        radbin)
            run_locked "a1_pair_${corpus}_p${pad}" "$BIN/wf_bench" --cpu 2 -C "$RAD_BUILD" --reps "$reps" --repeat 2 --raw "$out_raw" --pair -- \
                stock "$b_st" "${RAD_FLAGS[@]}" ../src/radbin/radbin_main.c -o "$tmp/stock/radbin.o" ::: \
                m2048 "$b_2048" "${RAD_FLAGS[@]}" ../src/radbin/radbin_main.c -o "$tmp/m2048/radbin.o" ::: \
                m1024 "$b_1024" "${RAD_FLAGS[@]}" ../src/radbin/radbin_main.c -o "$tmp/m1024/radbin.o" ::: \
                m512  "$b_512"  "${RAD_FLAGS[@]}" ../src/radbin/radbin_main.c -o "$tmp/m512/radbin.o" ::: \
                m256  "$b_256"  "${RAD_FLAGS[@]}" ../src/radbin/radbin_main.c -o "$tmp/m256/radbin.o" \
                | tee "$out_txt"
            ;;
        lnk)
            run_locked "a1_pair_${corpus}_p${pad}" "$BIN/wf_bench" --cpu 2 -C "$RAD_BUILD" --reps "$reps" --repeat 2 --raw "$out_raw" --pair -- \
                stock "$b_st" "${RAD_FLAGS[@]}" ../src/linker/lnk.c -o "$tmp/stock/lnk.o" ::: \
                m2048 "$b_2048" "${RAD_FLAGS[@]}" ../src/linker/lnk.c -o "$tmp/m2048/lnk.o" ::: \
                m1024 "$b_1024" "${RAD_FLAGS[@]}" ../src/linker/lnk.c -o "$tmp/m1024/lnk.o" ::: \
                m512  "$b_512"  "${RAD_FLAGS[@]}" ../src/linker/lnk.c -o "$tmp/m512/lnk.o" ::: \
                m256  "$b_256"  "${RAD_FLAGS[@]}" ../src/linker/lnk.c -o "$tmp/m256/lnk.o" \
                | tee "$out_txt"
            ;;
        lua33)
            mapfile -t files < "$LUA_LIST"
            run_locked "a1_pair_${corpus}_p${pad}" "$BIN/wf_bench" --cpu 2 -C "$tmp/stock" --reps "$reps" --repeat 2 --raw "$out_raw" --pair -- \
                stock "$b_st" "${LUA_FLAGS[@]}" "${files[@]}" ::: \
                m2048 "$b_2048" "${LUA_FLAGS[@]}" "${files[@]}" ::: \
                m1024 "$b_1024" "${LUA_FLAGS[@]}" "${files[@]}" ::: \
                m512  "$b_512"  "${LUA_FLAGS[@]}" "${files[@]}" ::: \
                m256  "$b_256"  "${LUA_FLAGS[@]}" "${files[@]}" \
                | tee "$out_txt"
            ;;
        musl1336)
            mapfile -t files < "$MUSL_LIST"
            run_locked "a1_pair_${corpus}_p${pad}" "$BIN/wf_bench" --cpu 2 -C "$tmp/stock" --reps "$reps" --repeat 2 --raw "$out_raw" --pair -- \
                stock "$b_st" "${MUSL_FLAGS[@]}" "${files[@]}" ::: \
                m2048 "$b_2048" "${MUSL_FLAGS[@]}" "${files[@]}" ::: \
                m1024 "$b_1024" "${MUSL_FLAGS[@]}" "${files[@]}" ::: \
                m512  "$b_512"  "${MUSL_FLAGS[@]}" "${files[@]}" ::: \
                m256  "$b_256"  "${MUSL_FLAGS[@]}" "${files[@]}" \
                | tee "$out_txt"
            ;;
    esac
    rm -rf "$tmp"
}

for pad in 0 1040 2096; do
    run_pair_corpus sqlite3 "$pad" 19
    run_pair_corpus raddbg "$pad" 15
    run_pair_corpus radbin "$pad" 15
    run_pair_corpus lnk "$pad" 15
    run_pair_corpus lua33 "$pad" 15
    run_pair_corpus musl1336 "$pad" 13
done

# 2. --perf-stages (FUNC_BODY, ENCODE) per variant (4 corpora = ~4s hold per variant!)
for v in stock m2048 m1024 m512 m256; do
    drv="$BIN/stock/buster-wf"
    [ "$v" != "stock" ] && drv="$BIN/a1_${v}/buster-wf"
    run_locked "a1_stages_${v}" bash -euo pipefail -c "
        source $ROOT/scripts/common.sh
        tmp=/dev/shm/wf_a1_stg_${v}_\$\$
        mkdir -p \"\$tmp\"
        taskset -c 2 '$drv' --perf-stages 5 \"\$CORPUS/sqlite/sqlite3.c\" \"\$tmp/s.o\" \"-I\$CORPUS/sqlite\" > '$OUT/part_a1/stages_${v}_sqlite3.txt'
        (cd \"\$RAD_BUILD\" && taskset -c 2 '$drv' --perf-stages 5 ../src/raddbg/raddbg_main.c \"\$tmp/rd.o\" \"\${RAD_FLAGS[@]}\") > '$OUT/part_a1/stages_${v}_raddbg.txt'
        (cd \"\$RAD_BUILD\" && taskset -c 2 '$drv' --perf-stages 5 ../src/radbin/radbin_main.c \"\$tmp/rb.o\" \"\${RAD_FLAGS[@]}\") > '$OUT/part_a1/stages_${v}_radbin.txt'
        (cd \"\$RAD_BUILD\" && taskset -c 2 '$drv' --perf-stages 5 ../src/linker/lnk.c \"\$tmp/lnk.o\" \"\${RAD_FLAGS[@]}\") > '$OUT/part_a1/stages_${v}_lnk.txt'
        rm -rf \"\$tmp\"
    "
done

# 3. perf stat <=4 PMCs (100.00% running share): cycles:u, instructions:u, L1-dcache-load-misses:u, cpu/event=0x64,umask=0x08/u (L2-DC-miss)
#    Grouped by variant (6 corpora x 7 reps = ~4s hold per variant!)
for v in stock m2048 m1024 m512 m256; do
    cc="$BIN/stock/buster-wf-cc-p0"
    [ "$v" != "stock" ] && cc="$BIN/a1_${v}/buster-wf-cc-p0"
    run_locked "a1_pmc_${v}" bash -euo pipefail -c "
        source $ROOT/scripts/common.sh
        tmp=/dev/shm/wf_a1_pmc_${v}_\$\$
        mkdir -p \"\$tmp\" \"\$tmp/lua\" \"\$tmp/musl\"
        ev='cycles:u,instructions:u,L1-dcache-load-misses:u,cpu/event=0x64,umask=0x08/u'
        taskset -c 2 perf stat -j -r 7 -e \"\$ev\" -o '$OUT/part_a1/pmc_${v}_sqlite3.json' -- '$cc' -w -c \"-I\$CORPUS/sqlite\" \"\$CORPUS/sqlite/sqlite3.c\" -o \"\$tmp/s.o\"
        (cd \"\$RAD_BUILD\" && taskset -c 2 perf stat -j -r 7 -e \"\$ev\" -o '$OUT/part_a1/pmc_${v}_raddbg.json' -- '$cc' \"\${RAD_FLAGS[@]}\" ../src/raddbg/raddbg_main.c -o \"\$tmp/rd.o\")
        (cd \"\$RAD_BUILD\" && taskset -c 2 perf stat -j -r 7 -e \"\$ev\" -o '$OUT/part_a1/pmc_${v}_radbin.json' -- '$cc' \"\${RAD_FLAGS[@]}\" ../src/radbin/radbin_main.c -o \"\$tmp/rb.o\")
        (cd \"\$RAD_BUILD\" && taskset -c 2 perf stat -j -r 7 -e \"\$ev\" -o '$OUT/part_a1/pmc_${v}_lnk.json'    -- '$cc' \"\${RAD_FLAGS[@]}\" ../src/linker/lnk.c -o \"\$tmp/lnk.o\")
        mapfile -t lfiles < \"\$LUA_LIST\"
        (cd \"\$tmp/lua\" && taskset -c 2 perf stat -j -r 7 -e \"\$ev\" -o '$OUT/part_a1/pmc_${v}_lua33.json' -- '$cc' \"\${LUA_FLAGS[@]}\" \"\${lfiles[@]}\")
        mapfile -t mfiles < \"\$MUSL_LIST\"
        (cd \"\$tmp/musl\" && taskset -c 2 perf stat -j -r 7 -e \"\$ev\" -o '$OUT/part_a1/pmc_${v}_musl1336.json' -- '$cc' \"\${MUSL_FLAGS[@]}\" \"\${mfiles[@]}\")
        rm -rf \"\$tmp\"
    "
done

echo "PART_A1_MEASURE_COMPLETE"
