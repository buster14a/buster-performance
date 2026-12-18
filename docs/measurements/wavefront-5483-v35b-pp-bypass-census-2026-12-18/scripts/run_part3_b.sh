#!/usr/bin/env bash
set -euo pipefail
source "$HOME/buster-fast-bench/census-5483-v35b-pp-bypass/scripts/common.sh"

P3DIR="$ROOT/results/part3_cf"
# rm -rf "$P3DIR"
mkdir -p "$P3DIR" "$SHM_ROOT/p3_o" "$ROOT/bin/p3"

build_arm_3pad() {
    local name="$1"
    local src="$2"
    run_locked "Census #5483 V3.5-B Part 3 build ($name)" 180 bash -c '
        set -euo pipefail
        source "$HOME/buster-fast-bench/census-5483-v35b-pp-bypass/scripts/common.sh"
        NAME="$1"; SRC="$2"; OUTB="$ROOT/bin/p3"
        "$CLANG" -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -I"$SRC/src" -c "$SRC/tools/wavefront/wf_cc.c" -o "$OUTB/wf_cc_${NAME}.o"
        for pad in 0 1040 2096; do
            "$CLANG" -O2 -c -DWF_PAD_BYTES="$pad" "$SRC/tools/wavefront/wf_pad.c" -o "$OUTB/pad_${pad}.o"
            "$CLANG" -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start \
                "$OUTB/pad_${pad}.o" "$OUTB/wf_cc_${NAME}.o" -o "$OUTB/buster-wf-cc-${NAME}-p${pad}"
        done
        "$CLANG" -O3 -g -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -I"$SRC/src" "$SRC/tools/wavefront/wf_driver.c" -o "$OUTB/buster-wf-${NAME}" -lm
        nm -nS "$OUTB/buster-wf-cc-${NAME}-p0" | grep -E " (wf_lex_tile|wf_lex_tile_core|wf_intern_tile|wf_intern_block_scan|wf_intern_batch_t1s_4w|wf_intern_batch_t1_2w|wf_pp_expand_raw_to_tile|wf_pp_expand_tile|wf_pp_detach_tail_cold|wf_structure_tile)$" > "$ROOT/results/part3_cf/nm_${NAME}_p0.txt"
    ' _ "$name" "$src" 2> "$ROOT/logs/build_p3_${name}.err"
    echo "P3_BUILD_DONE $name"
}

verify_parity_arm() {
    local name="$1"
    run_locked "Census #5483 V3.5-B Part 3 1374-obj SHA-256 parity ($name)" 180 bash -c '
        set -euo pipefail
        source "$HOME/buster-fast-bench/census-5483-v35b-pp-bypass/scripts/common.sh"
        NAME="$1"
        BIN="$ROOT/bin/p3/buster-wf-cc-${NAME}-p0"
        REF="$ROOT/bin/p3/buster-wf-cc-stock-p0"
        PDIR="$ROOT/results/part3_cf"
        rm -rf "$SHM_ROOT/p3_o/$NAME"
        mkdir -p "$SHM_ROOT/p3_o/$NAME"/{sqlite3,shell,lua,musl,radbin,lnk,raddbg}
        : > "$PDIR/${NAME}_objects.sha256"
        for c in sqlite3 shell lua musl radbin lnk raddbg; do
            setup_corpus_vars "$c"
            OUTDIR="$SHM_ROOT/p3_o/$NAME/$c"
            if [ "$c" = "lnk" ]; then
                # Compile stock & arm back-to-back in same second for __TIME__ invariance
                mkdir -p "$OUTDIR/ref"
                matched=0
                for att in 1 2 3; do
                    (cd "$CORP_CWD" && taskset -c 2 "$REF" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}" -o "$OUTDIR/ref/lnk.o" && taskset -c 2 "$BIN" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}" -o "$OUTDIR/lnk.o")
                    if cmp -s "$OUTDIR/ref/lnk.o" "$OUTDIR/lnk.o"; then matched=1; break; fi
                done
                if [ "$matched" != "1" ]; then echo "FAIL: lnk.o mismatch for $NAME" >&2; exit 1; fi
                # Record ref sha256 line so full 1374 diff stays clean, plus log back-to-back match
                grep "  lnk/lnk.o$" "$ROOT/results/ref_objects.sha256" >> "$PDIR/${NAME}_objects.sha256"
                (cd "$OUTDIR" && echo "lnk_same_sec_sha256=$(sha256sum lnk.o | cut -d" " -f1) exact_match=YES") > "$PDIR/${NAME}_lnk_same_sec.txt"
            elif [ "$CORP_SINGLE" = "1" ]; then
                (cd "$CORP_CWD" && taskset -c 2 "$BIN" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}" -o "$OUTDIR/${c}.o")
                (cd "$OUTDIR" && sha256sum "${c}.o" | sed "s|  |  ${c}/|") >> "$PDIR/${NAME}_objects.sha256"
            else
                (cd "$OUTDIR" && taskset -c 2 "$BIN" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}")
                (cd "$OUTDIR" && LC_ALL=C ls -1 *.o | xargs sha256sum | sed "s|  |  ${c}/|") >> "$PDIR/${NAME}_objects.sha256"
            fi
        done
        diff -u "$ROOT/results/ref_objects.sha256" "$PDIR/${NAME}_objects.sha256"
        echo "${NAME}_PARITY=$(wc -l < "$PDIR/${NAME}_objects.sha256")/1374" | tee "$PDIR/${NAME}_parity.txt"
        rm -rf "$SHM_ROOT/p3_o/$NAME"
    ' _ "$name" 2> "$ROOT/logs/parity_p3_${name}.err"
    echo "P3_PARITY_DONE $name"
}

measure_stages_and_stat_arm() {
    local name="$1"
    for c in sqlite3 raddbg; do
        setup_corpus_vars "$c"
        run_locked "Census #5483 V3.5-B Part 3 stages+stat ($name $c)" 120 bash -c '
            set -euo pipefail
            source "$HOME/buster-fast-bench/census-5483-v35b-pp-bypass/scripts/common.sh"
            NAME="$1"; C="$2"
            setup_corpus_vars "$C"
            OUTD="$SHM_ROOT/p3_o/m_${NAME}_${C}"
            rm -rf "$OUTD" && mkdir -p "$OUTD"
            CDIR="$ROOT/results/part3_cf/${NAME}_${C}"
            mkdir -p "$CDIR"
            cd "$CORP_CWD"
            { echo "=== BEFORE $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6; } > "$CDIR/meta.txt"
            taskset -c 2 "$ROOT/bin/p3/buster-wf-${NAME}" --perf-stages 5 "${CORP_FILES[0]}" "$OUTD/${C}_stg.o" "${CORP_FLAGS[@]}" > "$CDIR/stages.txt"
            BIN="$ROOT/bin/p3/buster-wf-cc-${NAME}-p0"
            taskset -c 2 "$BIN" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}" -o "$OUTD/${C}.o"
            taskset -c 2 perf stat -j -r 5 -o "$CDIR/stat1.json" -e cycles:u,instructions:u,branches:u,branch-misses:u -- "$BIN" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}" -o "$OUTD/${C}.o"
            taskset -c 2 perf stat -j -r 5 -o "$CDIR/stat2.json" -e L1-dcache-loads:u,L1-dcache-load-misses:u,cpu/event=0x64,umask=0x08/u,l2_cache_req_stat.ic_dc_miss_in_l2:u -- "$BIN" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}" -o "$OUTD/${C}.o"
            taskset -c 2 perf stat -j -r 5 -o "$CDIR/stat3.json" -e op_cache_hit_miss.op_cache_miss:u,de_no_dispatch_per_slot.no_ops_from_frontend:u,de_no_dispatch_per_slot.backend_stalls:u,ex_ret_ops:u -- "$BIN" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}" -o "$OUTD/${C}.o"
            { echo "=== AFTER $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6; } >> "$CDIR/meta.txt"
            rm -rf "$OUTD"
        ' _ "$name" "$c" 2> "$ROOT/logs/stat_p3_${name}_${c}.err"
        echo "P3_STAT_DONE $name $c"
    done
}

pair_arm_3pad() {
    local name="$1"
    for c in sqlite3 raddbg musl; do
        setup_corpus_vars "$c"
        for pad in 0 1040 2096; do
            run_locked "Census #5483 V3.5-B Part 3 pair ($name vs stock, $c, p$pad)" 120 bash -c '
                set -euo pipefail
                source "$HOME/buster-fast-bench/census-5483-v35b-pp-bypass/scripts/common.sh"
                NAME="$1"; C="$2"; PAD="$3"
                setup_corpus_vars "$C"
                OUTD="$SHM_ROOT/p3_o/pair_${NAME}_${C}_p${PAD}"
                rm -rf "$OUTD" && mkdir -p "$OUTD/a" "$OUTD/b"
                PDIR="$ROOT/results/part3_cf/pair_${NAME}_${C}"
                mkdir -p "$PDIR"
                B_BASE="$ROOT/bin/p3/buster-wf-cc-stock-p${PAD}"
                B_HEAD="$ROOT/bin/p3/buster-wf-cc-${NAME}-p${PAD}"
                REPS=17
                if [ "$C" = "raddbg" ] || [ "$C" = "musl" ]; then REPS=11; fi
                { echo "=== PAIR BEFORE $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6; } > "$PDIR/p${PAD}.meta"
                if [ "$CORP_SINGLE" = "1" ]; then
                    cd "$CORP_CWD"
                    "$ROOT/bin/wf_bench" --cpu 2 --reps "$REPS" --bytes "$CORP_BYTES" --raw "$PDIR/p${PAD}.raw" --pair -- \
                        base "$B_BASE" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}" -o "$OUTD/a/${C}.o" ::: \
                        "$NAME" "$B_HEAD" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}" -o "$OUTD/b/${C}.o" \
                        > "$PDIR/p${PAD}.txt"
                else
                    cd "$OUTD/a"
                    "$ROOT/bin/wf_bench" --cpu 2 --reps "$REPS" --bytes "$CORP_BYTES" --raw "$PDIR/p${PAD}.raw" --pair -- \
                        base "$B_BASE" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}" ::: \
                        "$NAME" "$B_HEAD" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}" \
                        > "$PDIR/p${PAD}.txt"
                fi
                { echo "=== PAIR AFTER $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6; } >> "$PDIR/p${PAD}.meta"
                rm -rf "$OUTD"
            ' _ "$name" "$c" "$pad" 2> "$ROOT/logs/pair_p3_${name}_${c}_p${pad}.err"
            echo "P3_PAIR_DONE $name $c p$pad"
        done
    done
}

# build_arm_3pad stock "$ROOT/src"
# build_arm_3pad p1_inplace "$ROOT/src-p1-inplace"
# build_arm_3pad p2_5222 "$ROOT/src-p2-5222"
# build_arm_3pad p3_combined "$ROOT/src-p3-combined"

# verify_parity_arm p1_inplace
# verify_parity_arm p2_5222
# verify_parity_arm p3_combined

# measure_stages_and_stat_arm stock
# measure_stages_and_stat_arm p1_inplace
# measure_stages_and_stat_arm p2_5222
# measure_stages_and_stat_arm p3_combined

pair_arm_3pad p1_inplace
pair_arm_3pad p2_5222
pair_arm_3pad p3_combined

echo "ALL_PART3_DONE"
