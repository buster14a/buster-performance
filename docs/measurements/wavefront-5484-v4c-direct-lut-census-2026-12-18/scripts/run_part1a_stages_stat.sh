#!/usr/bin/env bash
set -euo pipefail
source ~/buster-fast-bench/census-5484-v4c-direct-lut/scripts/common.sh

mkdir -p "$OUT/part1/stages" "$OUT/part1/stat"

# 1. --perf-stages 5 on all 5 single-TU corpora (individual short lock holds)
for spec in \
    "sqlite3:$CORPUS/sqlite/sqlite3.c:none:-I$CORPUS/sqlite" \
    "shell:$CORPUS/sqlite/shell.c:none:-I$CORPUS/sqlite" \
    "radbin:../src/radbin/radbin_main.c:rad:" \
    "lnk:../src/linker/lnk.c:rad:" \
    "raddbg:../src/raddbg/raddbg_main.c:rad:"
do
    IFS=: read -r c src_path mode extra <<< "$spec"
    run_locked "p1_stages_${c}" bash -euo pipefail -c '
        source ~/buster-fast-bench/census-5484-v4c-direct-lut/scripts/common.sh
        c="$1"; src_path="$2"; mode="$3"; extra="$4"
        out_o="/dev/shm/wf_v4c_stg_${c}_$$.o"
        if [ "$mode" = "rad" ]; then
            cd "$RAD_BUILD"
            taskset -c 2 "$BIN/stock/buster-wf" --perf-stages 5 "$src_path" "$out_o" \
                -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES \
                -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 \
                -DBUILD_GIT_HASH=\"5b0d5f6\" \
                -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 \
                -nostdinc -I../src -I../local \
                -I../../headers/gui/freetype2 -I../../headers/gui/libpng16 \
                -isystem ../../headers/gui -isystem ../../headers/clang -isystem ../../headers/system \
                > "$OUT/part1/stages/${c}_stages.txt"
        else
            taskset -c 2 "$BIN/stock/buster-wf" --perf-stages 5 "$src_path" "$out_o" "$extra" \
                > "$OUT/part1/stages/${c}_stages.txt"
        fi
        rm -f "$out_o"
        grep -E "PERF-STAGES|ENCODE|FUNC_BODY|TOTAL|min_running|running" "$OUT/part1/stages/${c}_stages.txt" | head -n 20
    ' _ "$c" "$src_path" "$mode" "$extra"
done

# 2. perf stat -j -r 5 (3 passes x 4 PMCs, 100.00% running share) on all 7 corpora
for c in sqlite3 shell lua33 musl1336 radbin lnk raddbg; do
    run_locked "p1_stat_${c}" bash -euo pipefail -c '
        source ~/buster-fast-bench/census-5484-v4c-direct-lut/scripts/common.sh
        c="$1"
        cc="$BIN/stock/buster-wf-cc-p0"
        tmp="/dev/shm/wf_v4c_stat_${c}_$$"
        mkdir -p "$tmp"
        run_stat_pass() {
            local ptag="$1"; local evs="$2"
            local outj="$OUT/part1/stat/${c}_${ptag}.json"
            case "$c" in
                sqlite3)
                    taskset -c 2 perf stat -j -r 5 -o "$outj" -e "$evs" -- "$cc" -w -c "-I$CORPUS/sqlite" "$CORPUS/sqlite/sqlite3.c" -o "$tmp/o.o"
                    ;;
                shell)
                    taskset -c 2 perf stat -j -r 5 -o "$outj" -e "$evs" -- "$cc" -w -c "-I$CORPUS/sqlite" "$CORPUS/sqlite/shell.c" -o "$tmp/o.o"
                    ;;
                lua33)
                    mapfile -t f < "$LUA_LIST"
                    (cd "$tmp" && taskset -c 2 perf stat -j -r 5 -o "$outj" -e "$evs" -- "$cc" "${LUA_FLAGS[@]}" "${f[@]}")
                    ;;
                musl1336)
                    mapfile -t f < "$MUSL_LIST"
                    (cd "$tmp" && taskset -c 2 perf stat -j -r 5 -o "$outj" -e "$evs" -- "$cc" "${MUSL_FLAGS[@]}" "${f[@]}")
                    ;;
                radbin)
                    (cd "$RAD_BUILD" && taskset -c 2 perf stat -j -r 5 -o "$outj" -e "$evs" -- "$cc" "${RAD_FLAGS[@]}" ../src/radbin/radbin_main.c -o "$tmp/o.o")
                    ;;
                lnk)
                    (cd "$RAD_BUILD" && taskset -c 2 perf stat -j -r 5 -o "$outj" -e "$evs" -- "$cc" "${RAD_FLAGS[@]}" ../src/linker/lnk.c -o "$tmp/o.o")
                    ;;
                raddbg)
                    (cd "$RAD_BUILD" && taskset -c 2 perf stat -j -r 5 -o "$outj" -e "$evs" -- "$cc" "${RAD_FLAGS[@]}" ../src/raddbg/raddbg_main.c -o "$tmp/o.o")
                    ;;
            esac
        }
        # Warmup once
        compile_corpus_one "$cc" "$c" "$tmp"
        run_stat_pass p1 "cycles:u,instructions:u,branches:u,branch-misses:u"
        run_stat_pass p2 "L1-dcache-loads:u,L1-dcache-load-misses:u,l2_request_g1.rd_blk_x:u,l2_cache_req_stat.ls_rd_blk_c:u"
        run_stat_pass p3 "ls_dispatch.store_dispatch:u,L1-icache-load-misses:u,op_cache_hit_miss.op_cache_miss:u,cycles:k"
        rm -rf "$tmp"
    ' _ "$c"
done

echo "PART1A_COMPLETE"
