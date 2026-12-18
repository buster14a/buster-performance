#!/usr/bin/env bash
set -euo pipefail
DIR="$HOME/buster-fast-bench/census-5276-5245-5278-funcbody"
CORP="/var/lib/buster-9700x/corpora/preprocessor-391e729af658"
STAGED="$HOME/buster-fast-bench/census-5254-5282-5289/corpora"
RAD="$STAGED/rad/raddebugger"
HDR="$STAGED/rad/headers"
RADF=(-D_GNU_SOURCE -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 -I"$RAD/src" -I"$HDR/clang" -I"$HDR/gui" -I"$HDR/gui/freetype2" -I"$HDR/gui/libpng16" -I"$HDR/system")

TMP="/dev/shm/wf_b1_lbr_ann"
rm -rf "$TMP"
mkdir -p "$TMP" "$DIR/out/perf_cmov" "$DIR/out/perf_stock/raddbg"
trap 'rm -rf "$TMP"' EXIT

check_throttle() {
  local label="$1" df="$2" log="$3"
  local th
  th=$(perf report -D -i "$df" 2>/dev/null | grep -c "PERF_RECORD_THROTTLE" || true)
  printf "THROTTLE\t%s\t%s\n" "$label" "$th" >> "$log"
  if [ "$th" != "0" ]; then
    echo "ERROR: PERF_RECORD_THROTTLE=$th on $label!" >&2
    exit 1
  fi
}

parse_lbr() {
  local df="$1" out="$2"
  perf script -F brstack -i "$df" 2>/dev/null > "$TMP/brstack.txt" || true
  python3 - "$TMP/brstack.txt" "$out" <<'EOF'
import sys
from collections import defaultdict
topm = defaultdict(int)
allm = defaultdict(int)
tot = defaultdict(int)
with open(sys.argv[1]) as f:
    for line in f:
        found = False
        for tok in line.split():
            parts = tok.split("/")
            if len(parts) >= 3:
                pc = parts[0]
                tot[pc] += 1
                if parts[2] == "M":
                    allm[pc] += 1
                    if not found:
                        topm[pc] += 1
                        found = True
rows = sorted(allm.keys(), key=lambda k: (-topm[k], -allm[k], k))
with open(sys.argv[2], "w") as f:
    f.write("pc\ttop_misp\tall_misp\tall_taken\n")
    for pc in rows:
        f.write(f"{pc}\t{topm[pc]}\t{allm[pc]}\t{tot[pc]}\n")
EOF
}

LOG="$DIR/out/perf_cmov/throttle.tsv"
META="$DIR/out/perf_cmov/meta.txt"
: > "$LOG"
{
  echo "=== BEFORE $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="
  cat /proc/loadavg
  ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | awk 'NR<=8'
} > "$META"

# 1. Per-PC LBR + branch-misses:u perf annotate for cmov, cmov-v2, cmov-s2 on sqlite3 (40x) and raddbg (12x)
for VAR in cmov cmov-v2 cmov-s2; do
  BIN="$DIR/bin/buster-wf-${VAR}-g"
  for CORPUS in sqlite3 raddbg; do
    ODIR="$DIR/out/perf_cmov/${CORPUS}_${VAR}"
    mkdir -p "$ODIR"
    if [ "$CORPUS" = "sqlite3" ]; then
      CMD=("$BIN" --bench-warm 40 "$CORP/sqlite/sqlite3.c" "$TMP/out.o" -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION)
    else
      CMD=("$BIN" --bench-warm 12 "$RAD/src/raddbg/raddbg_main.c" "$TMP/out.o" "${RADF[@]}" -DBUILD_CLI=0 "-DBUILD_TITLE_STRING_LITERAL=\"raddbg\"")
    fi

    taskset -c 2 perf record -q -e branch-misses:u -c 2003 -o "$TMP/bm.data" -- "${CMD[@]}" >/dev/null
    check_throttle "${CORPUS}_${VAR}_bmiss" "$TMP/bm.data" "$LOG"
    perf report --stdio --no-children --percent-limit 0.05 -i "$TMP/bm.data" > "$ODIR/report_bmiss.txt" 2>/dev/null || true
    perf annotate --stdio -s wf_eval_expr -i "$TMP/bm.data" > "$ODIR/annotate_bmiss_eval_expr.txt" 2>/dev/null || true
    perf annotate --stdio -s wf_eval_direct_call_hot -i "$TMP/bm.data" > "$ODIR/annotate_bmiss_direct_call.txt" 2>/dev/null || true

    taskset -c 2 perf record -q -b -e ex_ret_brn_misp:u -c 2003 -o "$TMP/lbr.data" -- "${CMD[@]}" >/dev/null
    check_throttle "${CORPUS}_${VAR}_lbr" "$TMP/lbr.data" "$LOG"
    parse_lbr "$TMP/lbr.data" "$ODIR/lbr_misp_pcs.tsv"
  done
done

# 2. Stock raddbg cycles:u (12x warm) perf annotate for Part B2 & Part C1/C2 cold functions
BIN="$DIR/bin/buster-wf-stock-g"
CMD=("$BIN" --bench-warm 12 "$RAD/src/raddbg/raddbg_main.c" "$TMP/out.o" "${RADF[@]}" -DBUILD_CLI=0 "-DBUILD_TITLE_STRING_LITERAL=\"raddbg\"")
taskset -c 2 perf record -q -e cycles:u -c 100003 -o "$TMP/cyc_rad.data" -- "${CMD[@]}" >/dev/null
check_throttle "raddbg_stock_cold_cycles" "$TMP/cyc_rad.data" "$LOG"
perf annotate --stdio -s wf_infer_expr_type_cold -i "$TMP/cyc_rad.data" > "$DIR/out/perf_stock/raddbg/annotate_cycles_infer_type_cold.txt" 2>/dev/null || true
perf annotate --stdio -s wf_eval_sizeof_size_cold -i "$TMP/cyc_rad.data" > "$DIR/out/perf_stock/raddbg/annotate_cycles_sizeof_cold.txt" 2>/dev/null || true
perf annotate --stdio -s wf_scan_addr_taken_cold -i "$TMP/cyc_rad.data" > "$DIR/out/perf_stock/raddbg/annotate_cycles_scan_addr_cold.txt" 2>/dev/null || true
perf annotate --stdio -s wf_expr_binop_io_cold -i "$TMP/cyc_rad.data" > "$DIR/out/perf_stock/raddbg/annotate_cycles_binop_cold.txt" 2>/dev/null || true

{
  echo "=== AFTER $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="
  cat /proc/loadavg
  ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | awk 'NR<=8'
} >> "$META"

cat "$LOG"
echo "DONE lbr_and_cold_annotate"
