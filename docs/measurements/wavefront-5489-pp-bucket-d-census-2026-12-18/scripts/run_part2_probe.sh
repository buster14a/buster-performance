#!/usr/bin/env bash
set -euo pipefail
source "$HOME/buster-fast-bench/census-5489-pp-bucket-d/scripts/common.sh"

PDIR="$ROOT/results/part2_probe"
rm -rf "$PDIR" "$SHM_ROOT/p2probe_o"
mkdir -p "$PDIR" "$SHM_ROOT/p2probe_o"/{sqlite3,shell,lua,musl,radbin,lnk,raddbg}

# Hold 1: Compile passive probe binary from disposable src-probe
run_locked "Census #5489 build passive probe binary" 120 bash -c '
set -euo pipefail
source "$HOME/buster-fast-bench/census-5489-pp-bucket-d/scripts/common.sh"
"$CLANG" -O2 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -Wno-unused-function -I"$ROOT/src-probe/src" "$ROOT/src-probe/tools/wavefront/wf_cc.c" -o "$ROOT/bin/buster-wf-cc-probe"
' 2> "$PDIR/build_probe.err"

# Hold 2: Run passive probe across all 7 corpora + compute 1,374 SHA-256 hashes + same-sec lnk parity
run_locked "Census #5489 Part 2 passive probe 7 corpora + 1,374 parity" 180 bash -c '
set -euo pipefail
source "$HOME/buster-fast-bench/census-5489-pp-bucket-d/scripts/common.sh"
PDIR="$ROOT/results/part2_probe"
BIN="$ROOT/bin/buster-wf-cc-probe"
STOCK="$ROOT/bin/buster-wf-cc-stock"
: > "$PDIR/probe_objects.sha256"

for c in sqlite3 shell lua musl radbin lnk raddbg; do
    setup_corpus_vars "$c"
    OUTDIR="$SHM_ROOT/p2probe_o/$c"
    if [ "$CORP_SINGLE" = "1" ]; then
        (cd "$CORP_CWD" && BUSTER_WF_PROBE_OUT="$PDIR/probe_${c}.tsv" taskset -c 2 "$BIN" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}" -o "$OUTDIR/${c}.o")
        (cd "$OUTDIR" && sha256sum "${c}.o" | sed "s|  |  ${c}/|") >> "$PDIR/probe_objects.sha256"
    else
        (cd "$OUTDIR" && BUSTER_WF_PROBE_OUT="$PDIR/probe_${c}.tsv" taskset -c 2 "$BIN" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}")
        (cd "$OUTDIR" && LC_ALL=C ls -1 *.o | xargs sha256sum | sed "s|  |  ${c}/|") >> "$PDIR/probe_objects.sha256"
    fi
    echo "PROBE_DONE $c"
done

# Same-second back-to-back check for lnk.o (which expands __TIME__)
setup_corpus_vars lnk
mkdir -p "$SHM_ROOT/p2probe_o/lnk_sec"
for try in 1 2 3 4 5; do
    t0=$(date +%s)
    (cd "$CORP_CWD" && taskset -c 2 "$STOCK" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}" -o "$SHM_ROOT/p2probe_o/lnk_sec/stock.o")
    (cd "$CORP_CWD" && BUSTER_WF_PROBE_OUT="" taskset -c 2 "$BIN" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}" -o "$SHM_ROOT/p2probe_o/lnk_sec/probe.o")
    t1=$(date +%s)
    if [ "$t0" = "$t1" ]; then
        s0=$(sha256sum "$SHM_ROOT/p2probe_o/lnk_sec/stock.o" | awk "{print \$1}")
        s1=$(sha256sum "$SHM_ROOT/p2probe_o/lnk_sec/probe.o" | awk "{print \$1}")
        echo "t0=$t0 t1=$t1 stock=$s0 probe=$s1 match=$([ "$s0" = "$s1" ] && echo YES || echo NO)" > "$PDIR/lnk_same_sec_parity.txt"
        break
    fi
done
rm -rf "$SHM_ROOT/p2probe_o"
' 2> "$PDIR/run_probe.err"

# Offline parity check
diff -u "$ROOT/results/ref_objects.sha256" "$PDIR/probe_objects.sha256" > "$PDIR/parity_diff.txt" || true
echo "=== PARITY DIFF ==="
cat "$PDIR/parity_diff.txt"
echo "=== LNK SAME SEC ==="
cat "$PDIR/lnk_same_sec_parity.txt"
echo "=== PROBE FILES ==="
wc -l "$PDIR"/probe_*.tsv "$PDIR/probe_objects.sha256"
