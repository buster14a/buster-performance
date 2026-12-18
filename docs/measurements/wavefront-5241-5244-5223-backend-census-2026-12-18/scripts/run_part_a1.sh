#!/usr/bin/env bash
set -euo pipefail
source ~/buster-fast-bench/census-5241-5244-5223-backend/scripts/common.sh

# Prepare src_a1 with #ifndef guards on BUSTER_WF_MOP_RING_CAP / BUSTER_WF_MOP_FLUSH_AT
rm -rf "$ROOT/src_a1"
cp -a "$SRC" "$ROOT/src_a1"
python3 - "$ROOT/src_a1/src/buster/compiler/c_wavefront_base.h" <<'PY'
import sys
p = sys.argv[1]
s = open(p).read()
old = "#define BUSTER_WF_MOP_RING_CAP 8192u\n#define BUSTER_WF_MOP_FLUSH_AT 6144u\n"
new = (
    "#ifndef BUSTER_WF_MOP_RING_CAP\n"
    "#define BUSTER_WF_MOP_RING_CAP 8192u\n"
    "#endif\n"
    "#ifndef BUSTER_WF_MOP_FLUSH_AT\n"
    "#define BUSTER_WF_MOP_FLUSH_AT 6144u\n"
    "#endif\n"
)
assert old in s, "target define not found"
open(p, "w").write(s.replace(old, new, 1))
PY

mkdir -p "$OUT/part_a1"

# Variants: name flush_at ring_cap
VARIANTS=(
    "m256:256u:768u"
    "m512:512u:1024u"
    "m1024:1024u:1536u"
    "m2048:2048u:2560u"
)

# 1. Build 4 disposable variants (3 placements each + buster-wf for --perf-stages)
for spec in "${VARIANTS[@]}"; do
    IFS=: read -r name fl cap <<< "$spec"
    flags="-DBUSTER_WF_MOP_FLUSH_AT=$fl -DBUSTER_WF_MOP_RING_CAP=$cap"
    run_locked "a1_build_${name}_cc" bash -c "source $ROOT/scripts/common.sh && build_wf_cc_variant '$ROOT/src_a1' '$BIN/a1_${name}' '$flags' 1"
    run_locked "a1_build_${name}_drv" bash -c "source $ROOT/scripts/common.sh && build_wf_driver_variant '$ROOT/src_a1' '$BIN/a1_${name}/buster-wf' '$flags'"
done

# 2. Verify 100% SHA-256 .o parity across ALL 7 corpora for every variant
for spec in "${VARIANTS[@]}"; do
    IFS=: read -r name fl cap <<< "$spec"
    run_locked "a1_parity_${name}" bash -c "source $ROOT/scripts/common.sh && verify_o_parity_all7 '$BIN/stock/buster-wf-cc-p0' '$BIN/a1_${name}/buster-wf-cc-p0' 'a1_${name}'" \
        | tee "$OUT/part_a1/parity_${name}.txt"
done

# 3. 3-placement paired after-itself cold wall via wf_bench --pair (all 5 arms interleaved per placement!)
# Corpora: sqlite3, raddbg, radbin, lnk, lua33, musl1336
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
    run_pair_corpus sqlite3 "$pad" 21
    run_pair_corpus raddbg "$pad" 17
    run_pair_corpus radbin "$pad" 17
    run_pair_corpus lnk "$pad" 17
    run_pair_corpus lua33 "$pad" 17
    run_pair_corpus musl1336 "$pad" 15
done

# 4. --perf-stages (FUNC_BODY, ENCODE) on single-unit corpora (one short lock per variant x corpus)
for v in stock m2048 m1024 m512 m256; do
    drv="$BIN/stock/buster-wf"
    [ "$v" != "stock" ] && drv="$BIN/a1_${v}/buster-wf"
    for c in sqlite3 raddbg radbin lnk; do
        run_locked "a1_stages_${v}_${c}" bash -euo pipefail -c "
            source $ROOT/scripts/common.sh
            tmp=/dev/shm/wf_a1_stg_${v}_${c}
            mkdir -p \"\$tmp\"
            case '$c' in
                sqlite3) taskset -c 2 '$drv' --perf-stages 5 \"\$CORPUS/sqlite/sqlite3.c\" \"\$tmp/o.o\" \"-I\$CORPUS/sqlite\" > '$OUT/part_a1/stages_${v}_sqlite3.txt' ;;
                raddbg)  (cd \"\$RAD_BUILD\" && taskset -c 2 '$drv' --perf-stages 5 ../src/raddbg/raddbg_main.c \"\$tmp/o.o\" \"\${RAD_FLAGS[@]}\") > '$OUT/part_a1/stages_${v}_raddbg.txt' ;;
                radbin)  (cd \"\$RAD_BUILD\" && taskset -c 2 '$drv' --perf-stages 5 ../src/radbin/radbin_main.c \"\$tmp/o.o\" \"\${RAD_FLAGS[@]}\") > '$OUT/part_a1/stages_${v}_radbin.txt' ;;
                lnk)     (cd \"\$RAD_BUILD\" && taskset -c 2 '$drv' --perf-stages 5 ../src/linker/lnk.c \"\$tmp/o.o\" \"\${RAD_FLAGS[@]}\") > '$OUT/part_a1/stages_${v}_lnk.txt' ;;
            esac
            rm -rf \"\$tmp\"
        "
    done
done

# 5. perf stat <=4 PMCs (100.00% running share): cycles:u, instructions:u, L1-dcache-load-misses:u, cpu/event=0x64,umask=0x08/u (L2-DC-miss)
for v in stock m2048 m1024 m512 m256; do
    cc="$BIN/stock/buster-wf-cc-p0"
    [ "$v" != "stock" ] && cc="$BIN/a1_${v}/buster-wf-cc-p0"
    for c in sqlite3 raddbg radbin lnk lua33 musl1336; do
        run_locked "a1_pmc_${v}_${c}" bash -c "
            set -euo pipefail
            source $ROOT/scripts/common.sh
            tmp=/dev/shm/wf_a1_pmc_${v}_${c}
            mkdir -p \"\$tmp\"
            ev='cycles:u,instructions:u,L1-dcache-load-misses:u,cpu/event=0x64,umask=0x08/u'
            case '$c' in
                sqlite3)
                    taskset -c 2 perf stat -j -r 7 -e \"\$ev\" -o '$OUT/part_a1/pmc_${v}_${c}.json' -- '$cc' -w -c \"-I\$CORPUS/sqlite\" \"\$CORPUS/sqlite/sqlite3.c\" -o \"\$tmp/o.o\"
                    ;;
                raddbg)
                    (cd \"\$RAD_BUILD\" && taskset -c 2 perf stat -j -r 7 -e \"\$ev\" -o '$OUT/part_a1/pmc_${v}_${c}.json' -- '$cc' \"\${RAD_FLAGS[@]}\" ../src/raddbg/raddbg_main.c -o \"\$tmp/o.o\")
                    ;;
                radbin)
                    (cd \"\$RAD_BUILD\" && taskset -c 2 perf stat -j -r 7 -e \"\$ev\" -o '$OUT/part_a1/pmc_${v}_${c}.json' -- '$cc' \"\${RAD_FLAGS[@]}\" ../src/radbin/radbin_main.c -o \"\$tmp/o.o\")
                    ;;
                lnk)
                    (cd \"\$RAD_BUILD\" && taskset -c 2 perf stat -j -r 7 -e \"\$ev\" -o '$OUT/part_a1/pmc_${v}_${c}.json' -- '$cc' \"\${RAD_FLAGS[@]}\" ../src/linker/lnk.c -o \"\$tmp/o.o\")
                    ;;
                lua33)
                    mapfile -t files < \"\$LUA_LIST\"
                    (cd \"\$tmp\" && taskset -c 2 perf stat -j -r 7 -e \"\$ev\" -o '$OUT/part_a1/pmc_${v}_${c}.json' -- '$cc' \"\${LUA_FLAGS[@]}\" \"\${files[@]}\")
                    ;;
                musl1336)
                    mapfile -t files < \"\$MUSL_LIST\"
                    (cd \"\$tmp\" && taskset -c 2 perf stat -j -r 7 -e \"\$ev\" -o '$OUT/part_a1/pmc_${v}_${c}.json' -- '$cc' \"\${MUSL_FLAGS[@]}\" \"\${files[@]}\")
                    ;;
            esac
            rm -rf \"\$tmp\"
        "
    done
done

echo "PART_A1_COMPLETE"
