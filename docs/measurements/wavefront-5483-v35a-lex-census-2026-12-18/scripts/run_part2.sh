#!/usr/bin/env bash
set -euo pipefail
source ~/buster-fast-bench/census-5483-v35a-lex/scripts/common.sh

PROBE="$ROOT/bin/buster-wf-cc-probe"
STOCK="$ROOT/bin/buster-wf-cc-stock"
P2DIR="$ROOT/results/part2"
OUTDIR="$SHM_ROOT/p2_objs"
rm -rf "$P2DIR" "$OUTDIR"
mkdir -p "$P2DIR" "$OUTDIR"

run_locked "V3.5-A Part 2 passive probe 7-corpus + 1,374 parity" 90 bash -c '
set -euo pipefail
source ~/buster-fast-bench/census-5483-v35a-lex/scripts/common.sh
PROBE="$1"; STOCK="$2"; P2DIR="$3"; OUTDIR="$4"
for c in sqlite3 shell lua musl radbin lnk raddbg; do
    setup_corpus_vars "$c"
    mkdir -p "$OUTDIR/$c"
    if [ "$CORP_SINGLE" = "1" ]; then
        if [ "$c" = "raddbg" ]; then
            (cd "$CORP_CWD" && V35A_PROBE_OUT="$P2DIR/${c}.tsv" V35A_DUMP_SRC="$SHM_ROOT/raddbg_expanded_lexed.c" taskset -c 2 "$PROBE" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}" -o "$OUTDIR/$c/${c}.o")
        else
            (cd "$CORP_CWD" && V35A_PROBE_OUT="$P2DIR/${c}.tsv" taskset -c 2 "$PROBE" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}" -o "$OUTDIR/$c/${c}.o")
        fi
    else
        (cd "$OUTDIR/$c" && V35A_PROBE_OUT="$P2DIR/${c}.tsv" taskset -c 2 "$PROBE" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}")
    fi
done

# Also verify same-second lnk.o exact match (since lnk_config.c embeds __TIME__)
setup_corpus_vars lnk
mkdir -p "$OUTDIR/lnk_samesec"
(
    cd "$CORP_CWD"
    for try in 1 2 3; do
        t0=$(date +%s)
        taskset -c 2 "$STOCK" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}" -o "$OUTDIR/lnk_samesec/stock.o"
        taskset -c 2 "$PROBE" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}" -o "$OUTDIR/lnk_samesec/probe.o"
        t1=$(date +%s)
        if [ "$t0" = "$t1" ]; then
            if cmp -s "$OUTDIR/lnk_samesec/stock.o" "$OUTDIR/lnk_samesec/probe.o"; then
                echo "LNK_SAMESEC_EXACT_MATCH=YES (try=$try epoch=$t0 sha256=$(sha256sum "$OUTDIR/lnk_samesec/probe.o" | awk "{print \$1}"))" > "$P2DIR/lnk_samesec.txt"
                break
            else
                echo "LNK_SAMESEC_EXACT_MATCH=NO (try=$try)" > "$P2DIR/lnk_samesec.txt"
                exit 1
            fi
        fi
    done
)
rm -rf "$OUTDIR/lnk_samesec"
' _ "$PROBE" "$STOCK" "$P2DIR" "$OUTDIR" 2>&1 | tee "$ROOT/logs/part2.log"

# Compare all 1,374 .o SHA-256 hashes vs ref_objects.sha256
(cd "$OUTDIR" && find . -type f -name '*.o' | sed 's|^\./||' | LC_ALL=C sort | xargs sha256sum) > "$P2DIR/probe_objects.sha256"
echo "PROBE_OBJECTS_COUNT=$(wc -l < "$P2DIR/probe_objects.sha256")"
diff -u "$ROOT/results/ref_objects.sha256" "$P2DIR/probe_objects.sha256" > "$P2DIR/parity.diff" || true
cat "$P2DIR/parity.diff"
cat "$P2DIR/lnk_samesec.txt" 2>/dev/null || true
ls -lh "$SHM_ROOT/raddbg_expanded_lexed.c"
rm -rf "$OUTDIR"
