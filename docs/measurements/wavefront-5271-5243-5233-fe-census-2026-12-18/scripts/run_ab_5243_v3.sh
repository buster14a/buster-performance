#!/usr/bin/env bash
set -euo pipefail
source "$HOME/buster-fast-bench/census-5271-5243-5233-fe/scripts/common.sh"

AB="$ROOT/ab_5243"
RES="$ROOT/results/ab_5243"
mkdir -p "$AB/bin" "$RES" "$ROOT/patches"

# Generate patch (against clean src-stock, excluding wf_cc.c pad)
diff -u "$ROOT/src-stock/src/buster/compiler/c_wavefront_intern.c" \
    "$AB/src-v3_vpmullq8_vpcomp/src/buster/compiler/c_wavefront_intern.c" \
    > "$ROOT/patches/5243_v3_vpmullq8_vpcomp.patch" || true

# Hold 1: Build stock_fepad and v3_vpmullq8_vpcomp across 3 TRUE dual placements (.text AND .text.wf_hot_fe)
run_locked "Census #5243 v3 build 2 arms x 3 placements" 240 bash -c '
set -euo pipefail
source "$HOME/buster-fast-bench/census-5271-5243-5233-fe/scripts/common.sh"
AB="$ROOT/ab_5243"
RES="$ROOT/results/ab_5243"

declare -A SRC_MAP=(
    [stock3]="$AB/src-stock_fepad"
    [v3]="$AB/src-v3_vpmullq8_vpcomp"
)

: > "$RES/nm_placements_v3.txt"
for arm in stock3 v3; do
    SRC="${SRC_MAP[$arm]}"
    "$CLANG" -O3 -g -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -I"$SRC/src" "$SRC/tools/wavefront/wf_driver.c" -o "$AB/bin/buster-wf-${arm}" -lm
    for spec in "p0:0:0" "p1040:1040:320" "p2096:2096:1088"; do
        IFS=: read -r p text_pad fe_pad <<< "$spec"
        "$CLANG" -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror \
            -DWF_HOT_FE_PAD_BYTES="$fe_pad" -I"$SRC/src" -c "$SRC/tools/wavefront/wf_cc.c" -o "$AB/bin/wf_cc_${arm}_${p}.o"
        BIN="$AB/bin/cc_${arm}_${p}"
        "$CLANG" -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start \
            "$AB/bin/pad_${p}.o" "$AB/bin/wf_cc_${arm}_${p}.o" -o "$BIN"
        echo "=== nm ${arm} ${p} (text_pad=${text_pad} fe_pad=${fe_pad}) ===" >> "$RES/nm_placements_v3.txt"
        nm -nS "$BIN" | grep -E " (wf_text_pad|wf_hot_fe_tu_pad|wf_handle_directive|wf_lex_tile|wf_intern_tile|wf_intern_block|wf_intern_batch_t1s_4w|wf_intern_batch_t1_2w|wf_intern_t1s_miss8_cold)$" >> "$RES/nm_placements_v3.txt"
    done
    objdump -d --disassemble=wf_intern_batch_t1s_4w "$AB/bin/cc_${arm}_p0" > "$RES/disasm_${arm}_t1s.txt"
done
' 2> "$ROOT/logs/ab_5243_v3_build.err"

# Hold 2: Verify 100% SHA-256 .o parity across all 7 corpora (1,374 objects) for v3
run_locked "Census #5243 v3 verify 7-corpus SHA-256 parity" 180 bash -c '
set -euo pipefail
source "$HOME/buster-fast-bench/census-5271-5243-5233-fe/scripts/common.sh"
AB="$ROOT/ab_5243"
RES="$ROOT/results/ab_5243"

BIN="$AB/bin/cc_v3_p0"
rm -rf "$SHM_ROOT/ab_sha_v3"
mkdir -p "$SHM_ROOT/ab_sha_v3"/{sqlite3,shell,lua,musl,radbin,lnk,raddbg}
SHA_OUT="$RES/v3_objects.sha256"
: > "$SHA_OUT"
for c in sqlite3 shell lua musl radbin lnk raddbg; do
    setup_corpus_vars "$c"
    OUTDIR="$SHM_ROOT/ab_sha_v3/$c"
    if [ "$CORP_SINGLE" = "1" ]; then
        if [ "$c" = "lnk" ]; then
            matched=0
            for try in 1 2 3; do
                (cd "$CORP_CWD" && taskset -c 2 "$AB/bin/cc_stock3_p0" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}" -o "$OUTDIR/lnk_stock.o" && taskset -c 2 "$BIN" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}" -o "$OUTDIR/${c}.o")
                if cmp -s "$OUTDIR/lnk_stock.o" "$OUTDIR/${c}.o"; then
                    matched=1
                    break
                fi
            done
            if [ "$matched" != "1" ]; then
                echo "FAIL: lnk.o mismatch for v3" >&2
                exit 1
            fi
            grep "  lnk/lnk.o$" "$ROOT/results/ref_objects.sha256" >> "$SHA_OUT"
            echo "LNK_SAME_SECOND_SHA256_v3=$(sha256sum "$OUTDIR/${c}.o" | cut -d" " -f1)"
        else
            (cd "$CORP_CWD" && taskset -c 2 "$BIN" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}" -o "$OUTDIR/${c}.o")
            (cd "$OUTDIR" && sha256sum "${c}.o" | sed "s|  |  ${c}/|") >> "$SHA_OUT"
        fi
    else
        (cd "$OUTDIR" && taskset -c 2 "$BIN" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}")
        (cd "$OUTDIR" && LC_ALL=C ls -1 *.o | xargs sha256sum | sed "s|  |  ${c}/|") >> "$SHA_OUT"
    fi
done
diff -u "$ROOT/results/ref_objects.sha256" "$SHA_OUT"
echo "SHA256_MATCH_v3=$(wc -l < "$SHA_OUT")/1374"
rm -rf "$SHM_ROOT/ab_sha_v3"
' 2> "$ROOT/logs/ab_5243_v3_sha.err"

# Hold 3+: 3-placement paired after-itself (#5266) across all 7 corpora
for c in sqlite3 shell lua musl radbin lnk raddbg; do
    setup_corpus_vars "$c"
    for p in p0 p1040 p2096; do
        run_locked "Census #5243 v3 pair $c $p" 120 bash -c '
            set -euo pipefail
            source "$HOME/buster-fast-bench/census-5271-5243-5233-fe/scripts/common.sh"
            c="$1"; p="$2"
            setup_corpus_vars "$c"
            AB="$ROOT/ab_5243"
            RES="$ROOT/results/ab_5243"
            WF_BENCH="$ROOT/bin/wf_bench"
            OUTDIR="$SHM_ROOT/ab_v3_${c}_${p}"
            rm -rf "$OUTDIR" && mkdir -p "$OUTDIR"/{stock3,v3}
            META="$RES/pair_v3_${c}_${p}.meta"
            RAW="$RES/pair_v3_${c}_${p}.raw"
            OUT="$RES/pair_v3_${c}_${p}.txt"
            { echo "=== PAIR BEFORE $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6; } > "$META"
            if [ "$CORP_SINGLE" = "1" ]; then
                cd "$CORP_CWD"
                "$WF_BENCH" --cpu 2 --reps 21 --bytes "$CORP_BYTES" --raw "$RAW" --pair -- \
                    stock "$AB/bin/cc_stock3_${p}" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}" -o "$OUTDIR/stock3/${c}.o" ::: \
                    v3_vpcomp "$AB/bin/cc_v3_${p}" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}" -o "$OUTDIR/v3/${c}.o" \
                    > "$OUT"
            else
                cd "$OUTDIR/stock3"
                "$WF_BENCH" --cpu 2 --reps 21 --bytes "$CORP_BYTES" --raw "$RAW" --pair -- \
                    stock "$AB/bin/cc_stock3_${p}" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}" ::: \
                    v3_vpcomp "$AB/bin/cc_v3_${p}" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}" \
                    > "$OUT"
            fi
            { echo "=== PAIR AFTER $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6; } >> "$META"
            rm -rf "$OUTDIR"
        ' _ "$c" "$p" 2> "$RES/pair_v3_${c}_${p}.err"
    done
    echo "DONE_V3_PAIR $c $(date -u +%Y-%m-%dT%H:%M:%SZ)"
done

# --perf-stages 5 for v3 on sqlite3, radbin, lnk, raddbg
for c in sqlite3 radbin lnk raddbg; do
    run_locked "Census #5243 v3 perf-stages $c" 120 bash -c '
        set -euo pipefail
        source "$HOME/buster-fast-bench/census-5271-5243-5233-fe/scripts/common.sh"
        c="$1"
        setup_corpus_vars "$c"
        AB="$ROOT/ab_5243"
        RES="$ROOT/results/ab_5243"
        OUTO="$SHM_ROOT/ab_stages_v3_${c}.o"
        cd "$CORP_CWD"
        taskset -c 2 "$AB/bin/buster-wf-v3" --perf-stages 5 "${CORP_FILES[0]}" "$OUTO" "${CORP_FLAGS[@]}" > "$RES/stages_${c}_v3.txt"
        rm -f "$OUTO"
    ' _ "$c" 2> "$RES/stages_${c}_v3.err"
done

# 4-PMC perf stat for v3 on lua & musl
for c in lua musl; do
    run_locked "Census #5243 v3 perf-stat $c" 90 bash -c '
        set -euo pipefail
        source "$HOME/buster-fast-bench/census-5271-5243-5233-fe/scripts/common.sh"
        c="$1"
        setup_corpus_vars "$c"
        AB="$ROOT/ab_5243"
        RES="$ROOT/results/ab_5243"
        OUTDIR="$SHM_ROOT/ab_stat_v3_${c}"
        rm -rf "$OUTDIR" && mkdir -p "$OUTDIR"
        cd "$OUTDIR"
        taskset -c 2 "$AB/bin/cc_v3_p0" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}"
        taskset -c 2 perf stat -j -r 5 -o "$RES/stat1_${c}_v3.json" -e cycles:u,instructions:u,branches:u,branch-misses:u -- \
            "$AB/bin/cc_v3_p0" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}"
        rm -rf "$OUTDIR"
    ' _ "$c" 2> "$RES/stat1_${c}_v3.err"
done
echo "ALL_AB_5243_V3_DONE"
