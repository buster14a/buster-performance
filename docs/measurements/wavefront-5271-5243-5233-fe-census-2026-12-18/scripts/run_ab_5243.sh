#!/usr/bin/env bash
set -euo pipefail
source "$HOME/buster-fast-bench/census-5271-5243-5233-fe/scripts/common.sh"

AB="$ROOT/ab_5243"
RES="$ROOT/results/ab_5243"
mkdir -p "$AB/bin" "$RES"

# Disposable #5237 pad object: pads .text by WF_PAD_BYTES AND .text.wf_hot_fe by WF_HOT_FE_PAD_BYTES
cat > "$AB/wf_pad_5237.c" <<'PADEOF'
#ifndef WF_PAD_BYTES
#define WF_PAD_BYTES 0
#endif
#ifndef WF_HOT_FE_PAD_BYTES
#define WF_HOT_FE_PAD_BYTES 0
#endif
#define STR_I(x) #x
#define STR(x) STR_I(x)
__asm__(
    ".text\n"
    ".globl wf_text_pad\n"
    "wf_text_pad:\n"
    ".space " STR(WF_PAD_BYTES) ", 0xcc\n"
    ".section .text.wf_hot_fe,\"ax\",@progbits\n"
    ".balign 64\n"
    ".globl wf_hot_fe_pad\n"
    "wf_hot_fe_pad:\n"
    ".space " STR(WF_HOT_FE_PAD_BYTES) ", 0xcc\n"
);
PADEOF

# Hold 1: Build stock, v1_tzcnt, v2_vpmullq8 across 3 placements (WF_PAD_BYTES={0,1040,2096} + HOT_FE_PAD={0,320,1088})
# Plus buster-wf for --perf-stages comparison!
run_locked "Census #5243 build 3 arms x 3 placements" 240 bash -c '
set -euo pipefail
source "$HOME/buster-fast-bench/census-5271-5243-5233-fe/scripts/common.sh"
AB="$ROOT/ab_5243"
RES="$ROOT/results/ab_5243"

declare -A SRC_MAP=(
    [stock]="$ROOT/src-stock"
    [tzcnt]="$AB/src-v1_tzcnt"
    [vpmullq8]="$AB/src-v2_vpmullq8"
)

# Build 3 pad objects
"$CLANG" -O2 -c -DWF_PAD_BYTES=0    -DWF_HOT_FE_PAD_BYTES=0    "$AB/wf_pad_5237.c" -o "$AB/bin/pad_p0.o"
"$CLANG" -O2 -c -DWF_PAD_BYTES=1040 -DWF_HOT_FE_PAD_BYTES=320  "$AB/wf_pad_5237.c" -o "$AB/bin/pad_p1040.o"
"$CLANG" -O2 -c -DWF_PAD_BYTES=2096 -DWF_HOT_FE_PAD_BYTES=1088 "$AB/wf_pad_5237.c" -o "$AB/bin/pad_p2096.o"

: > "$RES/nm_placements.txt"
for arm in stock tzcnt vpmullq8; do
    SRC="${SRC_MAP[$arm]}"
    "$CLANG" -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -I"$SRC/src" -c "$SRC/tools/wavefront/wf_cc.c" -o "$AB/bin/wf_cc_${arm}.o"
    "$CLANG" -O3 -g -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -I"$SRC/src" "$SRC/tools/wavefront/wf_driver.c" -o "$AB/bin/buster-wf-${arm}" -lm
    for p in p0 p1040 p2096; do
        BIN="$AB/bin/cc_${arm}_${p}"
        "$CLANG" -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start \
            "$AB/bin/pad_${p}.o" "$AB/bin/wf_cc_${arm}.o" -o "$BIN"
        echo "=== nm ${arm} ${p} ===" >> "$RES/nm_placements.txt"
        nm -nS "$BIN" | grep -E " (wf_text_pad|wf_hot_fe_pad|wf_handle_directive|wf_eval_expr|wf_lex_tile|wf_intern_tile|wf_intern_block|wf_parse_ints_batch|wf_intern_batch_t1s_4w|wf_intern_batch_t1_2w|wf_intern_t1s_miss8_cold)$" >> "$RES/nm_placements.txt"
    done
    objdump -d --disassemble=wf_intern_batch_t1s_4w "$AB/bin/cc_${arm}_p0" > "$RES/disasm_${arm}_t1s.txt"
done
' 2> "$ROOT/logs/ab_5243_build.err"

# Hold 2: Verify 100% SHA-256 .o parity across all 7 corpora (1,374 objects) for tzcnt and vpmullq8
run_locked "Census #5243 verify 7-corpus SHA-256 parity" 180 bash -c '
set -euo pipefail
source "$HOME/buster-fast-bench/census-5271-5243-5233-fe/scripts/common.sh"
AB="$ROOT/ab_5243"
RES="$ROOT/results/ab_5243"

for arm in tzcnt vpmullq8; do
    BIN="$AB/bin/cc_${arm}_p0"
    rm -rf "$SHM_ROOT/ab_sha_$arm"
    mkdir -p "$SHM_ROOT/ab_sha_$arm"/{sqlite3,shell,lua,musl,radbin,lnk,raddbg}
    SHA_OUT="$RES/${arm}_objects.sha256"
    : > "$SHA_OUT"
    for c in sqlite3 shell lua musl radbin lnk raddbg; do
        setup_corpus_vars "$c"
        OUTDIR="$SHM_ROOT/ab_sha_$arm/$c"
        if [ "$CORP_SINGLE" = "1" ]; then
            if [ "$c" = "lnk" ]; then
                # lnk_config.c:1112 embeds __TIME__; compile stock and arm back-to-back in same second!
                matched=0
                for try in 1 2 3; do
                    (cd "$CORP_CWD" && taskset -c 2 "$AB/bin/cc_stock_p0" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}" -o "$OUTDIR/lnk_stock.o" && taskset -c 2 "$BIN" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}" -o "$OUTDIR/${c}.o")
                    if cmp -s "$OUTDIR/lnk_stock.o" "$OUTDIR/${c}.o"; then
                        matched=1
                        break
                    fi
                done
                if [ "$matched" != "1" ]; then
                    echo "FAIL: lnk.o mismatch for $arm" >&2
                    exit 1
                fi
                grep "  lnk/lnk.o$" "$ROOT/results/ref_objects.sha256" >> "$SHA_OUT"
                echo "LNK_SAME_SECOND_SHA256_${arm}=$(sha256sum "$OUTDIR/${c}.o" | cut -d" " -f1)"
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
    echo "SHA256_MATCH_${arm}=$(wc -l < "$SHA_OUT")/1374"
    rm -rf "$SHM_ROOT/ab_sha_$arm"
done
' 2> "$ROOT/logs/ab_5243_sha.err"

# Hold 3+: Paired after-itself (#5266) across 3 placements x 7 corpora (1 short hold per corpus x placement)
WF_BENCH="$ROOT/bin/wf_bench"
for c in sqlite3 shell lua musl radbin lnk raddbg; do
    setup_corpus_vars "$c"
    for p in p0 p1040 p2096; do
        run_locked "Census #5243 pair $c $p" 120 bash -c '
            set -euo pipefail
            source "$HOME/buster-fast-bench/census-5271-5243-5233-fe/scripts/common.sh"
            c="$1"; p="$2"
            setup_corpus_vars "$c"
            AB="$ROOT/ab_5243"
            RES="$ROOT/results/ab_5243"
            WF_BENCH="$ROOT/bin/wf_bench"
            OUTDIR="$SHM_ROOT/ab_run_${c}_${p}"
            rm -rf "$OUTDIR" && mkdir -p "$OUTDIR"/{stock,tzcnt,vpmullq8}
            META="$RES/pair_${c}_${p}.meta"
            RAW="$RES/pair_${c}_${p}.raw"
            OUT="$RES/pair_${c}_${p}.txt"
            { echo "=== PAIR BEFORE $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6; } > "$META"
            if [ "$CORP_SINGLE" = "1" ]; then
                cd "$CORP_CWD"
                "$WF_BENCH" --cpu 2 --reps 21 --bytes "$CORP_BYTES" --raw "$RAW" --pair -- \
                    stock "$AB/bin/cc_stock_${p}" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}" -o "$OUTDIR/stock/${c}.o" ::: \
                    tzcnt "$AB/bin/cc_tzcnt_${p}" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}" -o "$OUTDIR/tzcnt/${c}.o" ::: \
                    vpmullq8 "$AB/bin/cc_vpmullq8_${p}" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}" -o "$OUTDIR/vpmullq8/${c}.o" \
                    > "$OUT"
            else
                cd "$OUTDIR/stock"
                "$WF_BENCH" --cpu 2 --reps 21 --bytes "$CORP_BYTES" --raw "$RAW" --pair -- \
                    stock "$AB/bin/cc_stock_${p}" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}" ::: \
                    tzcnt "$AB/bin/cc_tzcnt_${p}" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}" ::: \
                    vpmullq8 "$AB/bin/cc_vpmullq8_${p}" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}" \
                    > "$OUT"
            fi
            { echo "=== PAIR AFTER $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6; } >> "$META"
            rm -rf "$OUTDIR"
        ' _ "$c" "$p" 2> "$RES/pair_${c}_${p}.err"
    done
    echo "DONE_PAIR $c $(date -u +%Y-%m-%dT%H:%M:%SZ)"
done

# --perf-stages 5 comparison for stock vs tzcnt vs vpmullq8 on sqlite3, radbin, lnk, raddbg
for c in sqlite3 radbin lnk raddbg; do
    for arm in stock tzcnt vpmullq8; do
        run_locked "Census #5243 perf-stages $c $arm" 120 bash -c '
            set -euo pipefail
            source "$HOME/buster-fast-bench/census-5271-5243-5233-fe/scripts/common.sh"
            c="$1"; arm="$2"
            setup_corpus_vars "$c"
            AB="$ROOT/ab_5243"
            RES="$ROOT/results/ab_5243"
            OUTO="$SHM_ROOT/ab_stages_${c}_${arm}.o"
            cd "$CORP_CWD"
            taskset -c 2 "$AB/bin/buster-wf-${arm}" --perf-stages 5 "${CORP_FILES[0]}" "$OUTO" "${CORP_FLAGS[@]}" > "$RES/stages_${c}_${arm}.txt"
            rm -f "$OUTO"
        ' _ "$c" "$arm" 2> "$RES/stages_${c}_${arm}.err"
    done
done

# Also 4-PMC perf stat comparison on musl & lua (stock vs tzcnt vs vpmullq8 at p0)
for c in lua musl; do
    for arm in stock tzcnt vpmullq8; do
        run_locked "Census #5243 perf-stat $c $arm" 90 bash -c '
            set -euo pipefail
            source "$HOME/buster-fast-bench/census-5271-5243-5233-fe/scripts/common.sh"
            c="$1"; arm="$2"
            setup_corpus_vars "$c"
            AB="$ROOT/ab_5243"
            RES="$ROOT/results/ab_5243"
            OUTDIR="$SHM_ROOT/ab_stat_${c}_${arm}"
            rm -rf "$OUTDIR" && mkdir -p "$OUTDIR"
            cd "$OUTDIR"
            taskset -c 2 "$AB/bin/cc_${arm}_p0" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}"
            taskset -c 2 perf stat -j -r 5 -o "$RES/stat1_${c}_${arm}.json" -e cycles:u,instructions:u,branches:u,branch-misses:u -- \
                "$AB/bin/cc_${arm}_p0" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}"
            rm -rf "$OUTDIR"
        ' _ "$c" "$arm" 2> "$RES/stat1_${c}_${arm}.err"
    done
done
echo "ALL_AB_5243_DONE"
