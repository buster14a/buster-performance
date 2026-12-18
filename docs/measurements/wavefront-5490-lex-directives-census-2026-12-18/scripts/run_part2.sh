#!/usr/bin/env bash
set -euo pipefail
source "$HOME/buster-fast-bench/census-5490-lex-directives/scripts/common.sh"

PROBE_SRC="$ROOT/src_probe"
PROBE="$ROOT/bin/buster-wf-cc-probe"
STOCK="$ROOT/bin/buster-wf-cc-stock"
P2DIR="$ROOT/results/part2"
OUTDIR="$SHM_ROOT/p2_objs"
rm -rf "$PROBE_SRC" "$P2DIR" "$OUTDIR"
mkdir -p "$P2DIR" "$OUTDIR"

# Copy clean src tree and apply passive read-only probe
cp -a "$ROOT/src" "$PROBE_SRC"
cp "$ROOT/patches/probe_dir_5490.h" "$PROBE_SRC/src/buster/compiler/"
python3 "$ROOT/patches/apply_probe_5490.py" "$PROBE_SRC"

# Hold 1: Build probe binary + wf_cc.o (to record exact .text.wf_hot_fe / .text.wf_warm_fe byte budgets)
CC_FLAGS=(-O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror
          -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start
          "-I$PROBE_SRC/src")
OBJ_FLAGS=(-O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -c "-I$ROOT/src/src")

run_locked "Census #5490 build probe + section-budget wf_cc.o" 90 bash -c '
set -euo pipefail
CLANG="$1"; PROBE_SRC="$2"; PROBE="$3"; ROOT="$4"; SHM_ROOT="$5"
"$CLANG" -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror \
    -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start \
    "-I$PROBE_SRC/src" "$PROBE_SRC/tools/wavefront/wf_cc.c" -o "$PROBE"
"$CLANG" -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror \
    -c "-I$ROOT/src/src" "$ROOT/src/tools/wavefront/wf_cc.c" -o "$SHM_ROOT/wf_cc_stock.o"
' _ "$CLANG" "$PROBE_SRC" "$PROBE" "$ROOT" "$SHM_ROOT" 2> "$ROOT/logs/build_probe.err"

# Offline: record exact .text.wf_* section byte sizes from stock wf_cc.o
readelf -SW "$SHM_ROOT/wf_cc_stock.o" | grep -E '\.text' > "$ROOT/results/wf_cc_sections.txt"
rm -f "$SHM_ROOT/wf_cc_stock.o"

# Hold 2: Run passive probe across all 7 corpora + verify 1,374/1,374 exact .o parity (incl same-second lnk.o)
run_locked "Census #5490 Part 2 passive probe 7-corpus + 1,374 parity" 90 bash -c '
set -euo pipefail
source "$HOME/buster-fast-bench/census-5490-lex-directives/scripts/common.sh"
PROBE="$1"; STOCK="$2"; P2DIR="$3"; OUTDIR="$4"
{ echo "=== PART2 BEFORE $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6; } > "$P2DIR/part2.meta"
for c in sqlite3 shell lua musl radbin lnk raddbg; do
    setup_corpus_vars "$c"
    mkdir -p "$OUTDIR/$c"
    if [ "$CORP_SINGLE" = "1" ]; then
        (cd "$CORP_CWD" && D5490_PROBE_OUT="$P2DIR/${c}.tsv" taskset -c 2 "$PROBE" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}" -o "$OUTDIR/$c/${c}.o")
    else
        (cd "$OUTDIR/$c" && D5490_PROBE_OUT="$P2DIR/${c}.tsv" taskset -c 2 "$PROBE" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}")
    fi
done

# Same-second lnk.o exact match verification (__TIME__ in lnk_config.c)
setup_corpus_vars lnk
mkdir -p "$OUTDIR/lnk_samesec"
(
    cd "$CORP_CWD"
    for try in 1 2 3 4 5; do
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
{ echo "=== PART2 AFTER $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6; } >> "$P2DIR/part2.meta"
' _ "$PROBE" "$STOCK" "$P2DIR" "$OUTDIR" 2> "$ROOT/logs/part2.err"

# Offline: verify 1,374/1,374 exact .o SHA-256 parity vs ref_objects.sha256
(cd "$OUTDIR" && find . -type f -name '*.o' | sed 's|^\./||' | LC_ALL=C sort | xargs sha256sum) > "$P2DIR/probe_objects.sha256"
echo "PROBE_OBJECTS_COUNT=$(wc -l < "$P2DIR/probe_objects.sha256")"
diff -u "$ROOT/results/ref_objects.sha256" "$P2DIR/probe_objects.sha256" > "$P2DIR/parity.diff" || true
cat "$P2DIR/parity.diff"
cat "$P2DIR/lnk_samesec.txt" 2>/dev/null || true
rm -rf "$OUTDIR" "$PROBE_SRC"
echo "PART2_ALL_DONE"
