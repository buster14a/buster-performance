#!/usr/bin/env bash
set -euo pipefail
source ~/buster-fast-bench/census-5484-v4c-direct-lut/scripts/common.sh

mkdir -p "$BIN/tracer" "$OUT/part1/census" "$OUT/part2/traces"

# 1. Re-run raddbg ibs1 with period 400009 so PERF_RECORD_THROTTLE=0 across all 23 captures!
run_locked "p1_rec_raddbg_ibs1_nt" bash -euo pipefail -c '
    source ~/buster-fast-bench/census-5484-v4c-direct-lut/scripts/common.sh
    cc="$BIN/stock/buster-wf-cc-p0-g1"
    tmp="/dev/shm/wf_v4c_ibs1_rad_$$"
    mkdir -p "$tmp"
    cat > "$tmp/run.sh" << RUNEOF
#!/usr/bin/env bash
set -euo pipefail
source ~/buster-fast-bench/census-5484-v4c-direct-lut/scripts/common.sh
cd "$RAD_BUILD"
for i in \$(seq 1 25); do "$cc" "\${RAD_FLAGS[@]}" ../src/raddbg/raddbg_main.c -o "$tmp/o.o"; done
RUNEOF
    chmod +x "$tmp/run.sh"
    compile_corpus_one "$cc" raddbg "$tmp"
    pd="$tmp/ibs1.perf.data"
    taskset -c 2 perf record -q -e "ibs_op/cnt_ctl=1/" -c 400009 -o "$pd" -- "$tmp/run.sh"
    thr=$(perf report -i "$pd" -D 2>/dev/null | grep -c PERF_RECORD_THROTTLE || true)
    echo "PERF_RECORD_THROTTLE=$thr" > "$OUT/part1/rec/raddbg_ibs1_throttle.txt"
    perf report -i "$pd" --stdio --no-children --percent-limit 0.05 -n > "$OUT/part1/rec/raddbg_ibs1_report.txt" 2>/dev/null
    perf script -i "$pd" -F comm,ip,sym 2>/dev/null | awk "\$1~/buster-wf-cc/ {cnt[\$2]++} END {for (k in cnt) printf \"%s %d\\n\", k, cnt[k]}" | sort -k2 -nr > "$OUT/part1/rec/raddbg_ibs1_ip_hist.txt"
    rm -rf "$tmp"
    cat "$OUT/part1/rec/raddbg_ibs1_throttle.txt"
'

# 2. Generate and build disposable tracer binary (buster-wf-tracer)
python3 "$ROOT/scripts/make_mop_tracer.py" "$SRC" "$ROOT/tracer_src"
run_locked "build_mop_tracer" "$CLANG" -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Wno-unused-function -I"$ROOT/tracer_src/src" \
    "$ROOT/tracer_src/tools/wavefront/wf_driver.c" -o "$BIN/tracer/buster-wf-tracer" -lm

# 3. Verify 1,374/1,374 .o SHA-256 byte-identity against stock buster-wf-cc-p0!
run_locked "tracer_parity_1374" bash -euo pipefail -c '
    source ~/buster-fast-bench/census-5484-v4c-direct-lut/scripts/common.sh
    verify_o_parity_all7 "$BIN/stock/buster-wf-cc-p0" "$BIN/tracer/buster-wf-tracer" "tracer" | tee "$OUT/part1/census/tracer_parity_1374.txt"
'

# 4. Run 7-corpus passive mop census + capture exact sqlite3 & raddbg traces!
run_locked "tracer_census_and_traces" bash -euo pipefail -c '
    source ~/buster-fast-bench/census-5484-v4c-direct-lut/scripts/common.sh
    tr="$BIN/tracer/buster-wf-tracer"
    tmp="/dev/shm/wf_v4c_tr_$$"
    mkdir -p "$tmp"
    for c in sqlite3 shell lua33 musl1336 radbin lnk raddbg; do
        export WF_V4C_CENSUS_OUT="$OUT/part1/census/${c}_mop_census.json"
        if [ "$c" = "sqlite3" ] || [ "$c" = "raddbg" ]; then
            export WF_V4C_TRACE_OUT="$OUT/part2/traces/${c}"
        else
            unset WF_V4C_TRACE_OUT || true
        fi
        compile_corpus_one "$tr" "$c" "$tmp/$c"
    done
    unset WF_V4C_CENSUS_OUT WF_V4C_TRACE_OUT || true
    rm -rf "$tmp"
    ls -lh "$OUT/part1/census/"*.json "$OUT/part2/traces/"*
'

echo "PART1C_COMPLETE"
