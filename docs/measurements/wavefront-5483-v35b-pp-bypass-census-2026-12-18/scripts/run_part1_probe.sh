#!/usr/bin/env bash
set -euo pipefail
source "$HOME/buster-fast-bench/census-5483-v35b-pp-bypass/scripts/common.sh"

# Hold 1: Build probe binary
run_locked "Census #5483 V3.5-B build Part 1 probe binary" 120 bash -c '
set -euo pipefail
source "$HOME/buster-fast-bench/census-5483-v35b-pp-bypass/scripts/common.sh"
SRC="$ROOT/src-probe"
BIN="$ROOT/bin"
"$CLANG" -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -I"$SRC/src" -c "$SRC/tools/wavefront/wf_cc.c" -o "$BIN/wf_cc_probe.o"
"$CLANG" -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start "$BIN/wf_cc_probe.o" -o "$BIN/buster-wf-cc-probe"
' 2> "$ROOT/logs/build_probe.err"

# Hold 2: Run probe on all 7 corpora + verify 1,374/1,374 exact SHA-256 parity
run_locked "Census #5483 V3.5-B Part 1 passive probe + 1374 SHA-256 parity" 180 bash -c '
set -euo pipefail
source "$HOME/buster-fast-bench/census-5483-v35b-pp-bypass/scripts/common.sh"
BIN="$ROOT/bin/buster-wf-cc-probe"
PDIR="$ROOT/results/part1_probe"
mkdir -p "$PDIR"
rm -rf "$SHM_ROOT/probe_o"
mkdir -p "$SHM_ROOT/probe_o"/{sqlite3,shell,lua,musl,radbin,lnk,raddbg}
: > "$PDIR/probe_objects.sha256"

for c in sqlite3 shell lua musl radbin lnk raddbg; do
    setup_corpus_vars "$c"
    OUTDIR="$SHM_ROOT/probe_o/$c"
    if [ "$CORP_SINGLE" = "1" ]; then
        (cd "$CORP_CWD" && taskset -c 2 "$BIN" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}" -o "$OUTDIR/${c}.o") 2> "$PDIR/${c}.probe.txt"
        (cd "$OUTDIR" && sha256sum "${c}.o" | sed "s|  |  ${c}/|") >> "$PDIR/probe_objects.sha256"
    else
        (cd "$OUTDIR" && taskset -c 2 "$BIN" "${CORP_FLAGS[@]}" "${CORP_FILES[@]}") 2> "$PDIR/${c}.probe.txt"
        (cd "$OUTDIR" && LC_ALL=C ls -1 *.o | xargs sha256sum | sed "s|  |  ${c}/|") >> "$PDIR/probe_objects.sha256"
    fi
done

diff -u "$ROOT/results/ref_objects.sha256" "$PDIR/probe_objects.sha256"
echo "PROBE_SHA256_MATCH=$(wc -l < "$PDIR/probe_objects.sha256")/1374" | tee "$PDIR/parity.txt"
rm -rf "$SHM_ROOT/probe_o"
' 2> "$ROOT/logs/run_part1_probe.err"
