#!/usr/bin/env bash
set -euo pipefail
source ~/buster-fast-bench/census-5241-5244-5223-backend/scripts/common.sh

mkdir -p "$OUT/stock_perf"

# Throttle-free flat perf record (-c 200003 => ~27.5 kHz max at 5.5 GHz, well below 63,300 Hz max_sample_rate)
run_locked "stock_rec_flat_nonrad_nt" bash -euo pipefail -c '
source ~/buster-fast-bench/census-5241-5244-5223-backend/scripts/common.sh
cc="$BIN/stock/buster-wf-cc-p0-g1"
for spec in "sqlite3:70" "shell:120" "lua33:70" "musl1336:35"; do
    IFS=: read -r c nreps <<< "$spec"
    tmp="/dev/shm/wf_rec_flat_${c}_$$"
    mkdir -p "$tmp"
    pd="$tmp/perf.data"
    case "$c" in
        sqlite3)  taskset -c 2 perf record -e cycles:u -c 200003 -o "$pd" -- bash -c "for i in \$(seq 1 $nreps); do \"\$1\" -w -c \"-I\$2/sqlite\" \"\$2/sqlite/sqlite3.c\" -o \"\$3/o.o\"; done" _ "$cc" "$CORPUS" "$tmp" ;;
        shell)    taskset -c 2 perf record -e cycles:u -c 200003 -o "$pd" -- bash -c "for i in \$(seq 1 $nreps); do \"\$1\" -w -c \"-I\$2/sqlite\" \"\$2/sqlite/shell.c\" -o \"\$3/o.o\"; done" _ "$cc" "$CORPUS" "$tmp" ;;
        lua33)    (cd "$tmp" && taskset -c 2 perf record -e cycles:u -c 200003 -o "$pd" -- bash -c "source $ROOT/scripts/common.sh; mapfile -t f < \"\$LUA_LIST\"; for i in \$(seq 1 $nreps); do \"\$1\" \"\${LUA_FLAGS[@]}\" \"\${f[@]}\"; done" _ "$cc") ;;
        musl1336) (cd "$tmp" && taskset -c 2 perf record -e cycles:u -c 200003 -o "$pd" -- bash -c "source $ROOT/scripts/common.sh; mapfile -t f < \"\$MUSL_LIST\"; for i in \$(seq 1 $nreps); do \"\$1\" \"\${MUSL_FLAGS[@]}\" \"\${f[@]}\"; done" _ "$cc") ;;
    esac
    thr=$(perf report -i "$pd" -D 2>/dev/null | grep -c PERF_RECORD_THROTTLE || true)
    echo "PERF_RECORD_THROTTLE=$thr" > "$OUT/stock_perf/flat_${c}_throttle.txt"
    perf report -i "$pd" --stdio --no-children --percent-limit 0.05 > "$OUT/stock_perf/flat_${c}_report.txt" 2>/dev/null
    perf script -i "$pd" -F comm,ip,sym 2>/dev/null | awk "\$1~/buster-wf-cc/ {cnt[\$2]++} END {for (k in cnt) printf \"%s %d\\n\", k, cnt[k]}" | sort -k2 -nr > "$OUT/stock_perf/flat_${c}_ip_hist.txt"
    rm -rf "$tmp"
done
'

run_locked "stock_rec_flat_rad_nt" bash -euo pipefail -c '
source ~/buster-fast-bench/census-5241-5244-5223-backend/scripts/common.sh
cc="$BIN/stock/buster-wf-cc-p0-g1"
for spec in "radbin:60:../src/radbin/radbin_main.c" "lnk:50:../src/linker/lnk.c" "raddbg:35:../src/raddbg/raddbg_main.c"; do
    IFS=: read -r c nreps src_rel <<< "$spec"
    tmp="/dev/shm/wf_rec_flat_${c}_$$"
    mkdir -p "$tmp"
    pd="$tmp/perf.data"
    (cd "$RAD_BUILD" && taskset -c 2 perf record -e cycles:u -c 200003 -o "$pd" -- bash -c "source $ROOT/scripts/common.sh; for i in \$(seq 1 $nreps); do \"\$1\" \"\${RAD_FLAGS[@]}\" \"\$2\" -o \"\$3/o.o\"; done" _ "$cc" "$src_rel" "$tmp")
    thr=$(perf report -i "$pd" -D 2>/dev/null | grep -c PERF_RECORD_THROTTLE || true)
    echo "PERF_RECORD_THROTTLE=$thr" > "$OUT/stock_perf/flat_${c}_throttle.txt"
    perf report -i "$pd" --stdio --no-children --percent-limit 0.05 > "$OUT/stock_perf/flat_${c}_report.txt" 2>/dev/null
    perf script -i "$pd" -F comm,ip,sym 2>/dev/null | awk "\$1~/buster-wf-cc/ {cnt[\$2]++} END {for (k in cnt) printf \"%s %d\\n\", k, cnt[k]}" | sort -k2 -nr > "$OUT/stock_perf/flat_${c}_ip_hist.txt"
    rm -rf "$tmp"
done
'

# Throttle-free DWARF callgraph (-c 250007 => ~22 kHz max)
run_locked "stock_rec_cg_nonrad_nt" bash -euo pipefail -c '
source ~/buster-fast-bench/census-5241-5244-5223-backend/scripts/common.sh
cc="$BIN/stock/buster-wf-cc-p0-g1"
for spec in "sqlite3:50" "shell:80" "lua33:50" "musl1336:25"; do
    IFS=: read -r c nreps <<< "$spec"
    tmp="/dev/shm/wf_rec_cg_${c}_$$"
    mkdir -p "$tmp"
    pd="$tmp/perf.data"
    case "$c" in
        sqlite3)  taskset -c 2 perf record -e cycles:u -c 250007 --call-graph dwarf,8192 -o "$pd" -- bash -c "for i in \$(seq 1 $nreps); do \"\$1\" -w -c \"-I\$2/sqlite\" \"\$2/sqlite/sqlite3.c\" -o \"\$3/o.o\"; done" _ "$cc" "$CORPUS" "$tmp" ;;
        shell)    taskset -c 2 perf record -e cycles:u -c 250007 --call-graph dwarf,8192 -o "$pd" -- bash -c "for i in \$(seq 1 $nreps); do \"\$1\" -w -c \"-I\$2/sqlite\" \"\$2/sqlite/shell.c\" -o \"\$3/o.o\"; done" _ "$cc" "$CORPUS" "$tmp" ;;
        lua33)    (cd "$tmp" && taskset -c 2 perf record -e cycles:u -c 250007 --call-graph dwarf,8192 -o "$pd" -- bash -c "source $ROOT/scripts/common.sh; mapfile -t f < \"\$LUA_LIST\"; for i in \$(seq 1 $nreps); do \"\$1\" \"\${LUA_FLAGS[@]}\" \"\${f[@]}\"; done" _ "$cc") ;;
        musl1336) (cd "$tmp" && taskset -c 2 perf record -e cycles:u -c 250007 --call-graph dwarf,8192 -o "$pd" -- bash -c "source $ROOT/scripts/common.sh; mapfile -t f < \"\$MUSL_LIST\"; for i in \$(seq 1 $nreps); do \"\$1\" \"\${MUSL_FLAGS[@]}\" \"\${f[@]}\"; done" _ "$cc") ;;
    esac
    thr=$(perf report -i "$pd" -D 2>/dev/null | grep -c PERF_RECORD_THROTTLE || true)
    echo "PERF_RECORD_THROTTLE=$thr" > "$OUT/stock_perf/cg_${c}_throttle.txt"
    perf script -i "$pd" --no-inline 2>/dev/null | python3 "$ROOT/scripts/parse_cg_struct.py" > "$OUT/stock_perf/cg_${c}_struct_callers.txt"
    rm -rf "$tmp"
done
'

run_locked "stock_rec_cg_rad_nt" bash -euo pipefail -c '
source ~/buster-fast-bench/census-5241-5244-5223-backend/scripts/common.sh
cc="$BIN/stock/buster-wf-cc-p0-g1"
for spec in "radbin:50:../src/radbin/radbin_main.c" "lnk:40:../src/linker/lnk.c" "raddbg:30:../src/raddbg/raddbg_main.c"; do
    IFS=: read -r c nreps src_rel <<< "$spec"
    tmp="/dev/shm/wf_rec_cg_${c}_$$"
    mkdir -p "$tmp"
    pd="$tmp/perf.data"
    (cd "$RAD_BUILD" && taskset -c 2 perf record -e cycles:u -c 250007 --call-graph dwarf,8192 -o "$pd" -- bash -c "source $ROOT/scripts/common.sh; for i in \$(seq 1 $nreps); do \"\$1\" \"\${RAD_FLAGS[@]}\" \"\$2\" -o \"\$3/o.o\"; done" _ "$cc" "$src_rel" "$tmp")
    thr=$(perf report -i "$pd" -D 2>/dev/null | grep -c PERF_RECORD_THROTTLE || true)
    echo "PERF_RECORD_THROTTLE=$thr" > "$OUT/stock_perf/cg_${c}_throttle.txt"
    perf script -i "$pd" --no-inline 2>/dev/null | python3 "$ROOT/scripts/parse_cg_struct.py" > "$OUT/stock_perf/cg_${c}_struct_callers.txt"
    rm -rf "$tmp"
done
'

# Check throttle count across all 14 captures!
echo "=== THROTTLE CHECK ==="
grep . "$OUT/stock_perf/"*_throttle.txt

# Offline DWARF inline attribution (no lock needed)
python3 "$ROOT/scripts/analyze_stock_perf.py" "$BIN/stock/buster-wf-cc-p0-g1" "$OUT/stock_perf" "$OUT/stock_perf/inline_attribution.tsv"
cat "$OUT/stock_perf/inline_attribution.tsv"
echo "STOCK_PERF_NOTHROTTLE_COMPLETE"
