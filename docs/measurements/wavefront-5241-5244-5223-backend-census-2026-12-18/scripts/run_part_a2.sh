#!/usr/bin/env bash
set -euo pipefail
source ~/buster-fast-bench/census-5241-5244-5223-backend/scripts/common.sh

mkdir -p "$OUT/part_a2" "$OUT/stock_perf"

# 1. Generate & build disposable src_a2 probe
python3 "$ROOT/scripts/make_probe_a2.py" "$SRC" "$ROOT/src_a2"
run_locked "a2_build_probe" bash -euo pipefail -c '
source ~/buster-fast-bench/census-5241-5244-5223-backend/scripts/common.sh
build_wf_cc_variant "$ROOT/src_a2" "$BIN/a2_probe" "" 0
'

# 2. Verify 100% SHA-256 .o parity across all 7 corpora + capture A2 probe counts (~3s hold)
run_locked "a2_parity_and_probe" bash -euo pipefail -c '
source ~/buster-fast-bench/census-5241-5244-5223-backend/scripts/common.sh
verify_o_parity_all7 "$BIN/stock/buster-wf-cc-p0" "$BIN/a2_probe/buster-wf-cc" "a2_probe" | tee "$OUT/part_a2/parity.txt"
tmp="/dev/shm/wf_a2_probe_$$"
mkdir -p "$tmp"
> "$OUT/part_a2/a2_probe_all7.txt"
for c in sqlite3 shell lua33 musl1336 radbin lnk raddbg; do
    echo "=== CORPUS $c ===" >> "$OUT/part_a2/a2_probe_all7.txt"
    compile_corpus_one "$BIN/a2_probe/buster-wf-cc" "$c" "$tmp/$c" 2>> "$OUT/part_a2/a2_probe_all7.txt"
done
rm -rf "$tmp"
'
cat "$OUT/part_a2/a2_probe_all7.txt"

# 3. Stock perf stat (<=4 PMCs, 100.00% running share) across all 7 corpora (~4s total -> 2 holds)
run_locked "stock_stat_nonrad" bash -euo pipefail -c '
source ~/buster-fast-bench/census-5241-5244-5223-backend/scripts/common.sh
tmp="/dev/shm/wf_st_stat_nr_$$"
mkdir -p "$tmp"
ev="cycles:u,cycles:k,instructions:u,minor-faults"
cc="$BIN/stock/buster-wf-cc-p0"
taskset -c 2 perf stat -j -r 7 -e "$ev" -o "$OUT/stock_perf/stat_sqlite3.json" -- "$cc" -w -c "-I$CORPUS/sqlite" "$CORPUS/sqlite/sqlite3.c" -o "$tmp/s.o"
taskset -c 2 perf stat -j -r 7 -e "$ev" -o "$OUT/stock_perf/stat_shell.json"   -- "$cc" -w -c "-I$CORPUS/sqlite" "$CORPUS/sqlite/shell.c"   -o "$tmp/sh.o"
mapfile -t lfiles < "$LUA_LIST"
mkdir -p "$tmp/lua"
(cd "$tmp/lua" && taskset -c 2 perf stat -j -r 7 -e "$ev" -o "$OUT/stock_perf/stat_lua33.json" -- "$cc" "${LUA_FLAGS[@]}" "${lfiles[@]}")
mapfile -t mfiles < "$MUSL_LIST"
mkdir -p "$tmp/musl"
(cd "$tmp/musl" && taskset -c 2 perf stat -j -r 7 -e "$ev" -o "$OUT/stock_perf/stat_musl1336.json" -- "$cc" "${MUSL_FLAGS[@]}" "${mfiles[@]}")
rm -rf "$tmp"
'

run_locked "stock_stat_rad" bash -euo pipefail -c '
source ~/buster-fast-bench/census-5241-5244-5223-backend/scripts/common.sh
tmp="/dev/shm/wf_st_stat_rad_$$"
mkdir -p "$tmp"
ev="cycles:u,cycles:k,instructions:u,minor-faults"
cc="$BIN/stock/buster-wf-cc-p0"
(cd "$RAD_BUILD" && taskset -c 2 perf stat -j -r 7 -e "$ev" -o "$OUT/stock_perf/stat_radbin.json" -- "$cc" "${RAD_FLAGS[@]}" ../src/radbin/radbin_main.c -o "$tmp/rb.o")
(cd "$RAD_BUILD" && taskset -c 2 perf stat -j -r 7 -e "$ev" -o "$OUT/stock_perf/stat_lnk.json"    -- "$cc" "${RAD_FLAGS[@]}" ../src/linker/lnk.c           -o "$tmp/lnk.o")
(cd "$RAD_BUILD" && taskset -c 2 perf stat -j -r 7 -e "$ev" -o "$OUT/stock_perf/stat_raddbg.json" -- "$cc" "${RAD_FLAGS[@]}" ../src/raddbg/raddbg_main.c -o "$tmp/rd.o")
rm -rf "$tmp"
'

# 4. Stock perf record (-e cycles:u -c 25013) on byte-identical-.text buster-wf-cc-p0-g1 (2 short holds)
run_locked "stock_rec_flat_nonrad" bash -euo pipefail -c '
source ~/buster-fast-bench/census-5241-5244-5223-backend/scripts/common.sh
cc="$BIN/stock/buster-wf-cc-p0-g1"
for spec in "sqlite3:35" "shell:50" "lua33:35" "musl1336:15"; do
    IFS=: read -r c nreps <<< "$spec"
    tmp="/dev/shm/wf_rec_flat_${c}_$$"
    mkdir -p "$tmp"
    pd="$tmp/perf.data"
    case "$c" in
        sqlite3)  taskset -c 2 perf record -e cycles:u -c 25013 -o "$pd" -- bash -c "for i in \$(seq 1 $nreps); do \"\$1\" -w -c \"-I\$2/sqlite\" \"\$2/sqlite/sqlite3.c\" -o \"\$3/o.o\"; done" _ "$cc" "$CORPUS" "$tmp" ;;
        shell)    taskset -c 2 perf record -e cycles:u -c 25013 -o "$pd" -- bash -c "for i in \$(seq 1 $nreps); do \"\$1\" -w -c \"-I\$2/sqlite\" \"\$2/sqlite/shell.c\" -o \"\$3/o.o\"; done" _ "$cc" "$CORPUS" "$tmp" ;;
        lua33)    (cd "$tmp" && taskset -c 2 perf record -e cycles:u -c 25013 -o "$pd" -- bash -c "source $ROOT/scripts/common.sh; mapfile -t f < \"\$LUA_LIST\"; for i in \$(seq 1 $nreps); do \"\$1\" \"\${LUA_FLAGS[@]}\" \"\${f[@]}\"; done" _ "$cc") ;;
        musl1336) (cd "$tmp" && taskset -c 2 perf record -e cycles:u -c 25013 -o "$pd" -- bash -c "source $ROOT/scripts/common.sh; mapfile -t f < \"\$MUSL_LIST\"; for i in \$(seq 1 $nreps); do \"\$1\" \"\${MUSL_FLAGS[@]}\" \"\${f[@]}\"; done" _ "$cc") ;;
    esac
    thr=$(perf report -i "$pd" -D 2>/dev/null | grep -c PERF_RECORD_THROTTLE || true)
    echo "PERF_RECORD_THROTTLE=$thr" > "$OUT/stock_perf/flat_${c}_throttle.txt"
    perf report -i "$pd" --stdio --no-children --percent-limit 0.05 > "$OUT/stock_perf/flat_${c}_report.txt" 2>/dev/null
    perf script -i "$pd" -F comm,ip,sym 2>/dev/null | awk "\$1~/buster-wf-cc/ {cnt[\$2]++} END {for (k in cnt) printf \"%s %d\\n\", k, cnt[k]}" | sort -k2 -nr > "$OUT/stock_perf/flat_${c}_ip_hist.txt"
    rm -rf "$tmp"
done
'

run_locked "stock_rec_flat_rad" bash -euo pipefail -c '
source ~/buster-fast-bench/census-5241-5244-5223-backend/scripts/common.sh
cc="$BIN/stock/buster-wf-cc-p0-g1"
for spec in "radbin:30:../src/radbin/radbin_main.c" "lnk:25:../src/linker/lnk.c" "raddbg:15:../src/raddbg/raddbg_main.c"; do
    IFS=: read -r c nreps src_rel <<< "$spec"
    tmp="/dev/shm/wf_rec_flat_${c}_$$"
    mkdir -p "$tmp"
    pd="$tmp/perf.data"
    (cd "$RAD_BUILD" && taskset -c 2 perf record -e cycles:u -c 25013 -o "$pd" -- bash -c "source $ROOT/scripts/common.sh; for i in \$(seq 1 $nreps); do \"\$1\" \"\${RAD_FLAGS[@]}\" \"\$2\" -o \"\$3/o.o\"; done" _ "$cc" "$src_rel" "$tmp")
    thr=$(perf report -i "$pd" -D 2>/dev/null | grep -c PERF_RECORD_THROTTLE || true)
    echo "PERF_RECORD_THROTTLE=$thr" > "$OUT/stock_perf/flat_${c}_throttle.txt"
    perf report -i "$pd" --stdio --no-children --percent-limit 0.05 > "$OUT/stock_perf/flat_${c}_report.txt" 2>/dev/null
    perf script -i "$pd" -F comm,ip,sym 2>/dev/null | awk "\$1~/buster-wf-cc/ {cnt[\$2]++} END {for (k in cnt) printf \"%s %d\\n\", k, cnt[k]}" | sort -k2 -nr > "$OUT/stock_perf/flat_${c}_ip_hist.txt"
    rm -rf "$tmp"
done
'

# 5. Stock perf record DWARF call-graph (--call-graph dwarf,8192 -c 50021) for wf_structure_tile caller split (2 short holds)
CG_PY='
import sys
rec = []
tot = 0
st_callers = {}
def flush(r):
    global tot
    if not r: return
    hdr = r[0]
    if "buster-wf-cc" not in hdr: return
    tot += 1
    frames = [ln.strip() for ln in r[1:] if ln.strip()]
    if not frames: return
    leaf = frames[0]
    if "wf_structure_tile" in leaf or "wf_structure_tail_cold" in leaf:
        caller = "UNKNOWN"
        for fr in frames[1:]:
            if "wf_structure_tile" not in fr and "wf_structure_tail_cold" not in fr:
                caller = fr
                break
        key = ("tail" if "tail_cold" in leaf else "main") + " <- " + caller
        st_callers[key] = st_callers.get(key, 0) + 1
for line in sys.stdin:
    if not line.strip():
        flush(rec)
        rec = []
    else:
        rec.append(line)
flush(rec)
print(f"TOTAL_SAMPLES\t{tot}")
for k, v in sorted(st_callers.items(), key=lambda kv: -kv[1]):
    print(f"{v}\t{k}")
'
printf '%s\n' "$CG_PY" > "$ROOT/scripts/parse_cg_struct.py"

run_locked "stock_rec_cg_nonrad" bash -euo pipefail -c '
source ~/buster-fast-bench/census-5241-5244-5223-backend/scripts/common.sh
cc="$BIN/stock/buster-wf-cc-p0-g1"
for spec in "sqlite3:20" "shell:30" "lua33:20" "musl1336:10"; do
    IFS=: read -r c nreps <<< "$spec"
    tmp="/dev/shm/wf_rec_cg_${c}_$$"
    mkdir -p "$tmp"
    pd="$tmp/perf.data"
    case "$c" in
        sqlite3)  taskset -c 2 perf record -e cycles:u -c 50021 --call-graph dwarf,8192 -o "$pd" -- bash -c "for i in \$(seq 1 $nreps); do \"\$1\" -w -c \"-I\$2/sqlite\" \"\$2/sqlite/sqlite3.c\" -o \"\$3/o.o\"; done" _ "$cc" "$CORPUS" "$tmp" ;;
        shell)    taskset -c 2 perf record -e cycles:u -c 50021 --call-graph dwarf,8192 -o "$pd" -- bash -c "for i in \$(seq 1 $nreps); do \"\$1\" -w -c \"-I\$2/sqlite\" \"\$2/sqlite/shell.c\" -o \"\$3/o.o\"; done" _ "$cc" "$CORPUS" "$tmp" ;;
        lua33)    (cd "$tmp" && taskset -c 2 perf record -e cycles:u -c 50021 --call-graph dwarf,8192 -o "$pd" -- bash -c "source $ROOT/scripts/common.sh; mapfile -t f < \"\$LUA_LIST\"; for i in \$(seq 1 $nreps); do \"\$1\" \"\${LUA_FLAGS[@]}\" \"\${f[@]}\"; done" _ "$cc") ;;
        musl1336) (cd "$tmp" && taskset -c 2 perf record -e cycles:u -c 50021 --call-graph dwarf,8192 -o "$pd" -- bash -c "source $ROOT/scripts/common.sh; mapfile -t f < \"\$MUSL_LIST\"; for i in \$(seq 1 $nreps); do \"\$1\" \"\${MUSL_FLAGS[@]}\" \"\${f[@]}\"; done" _ "$cc") ;;
    esac
    thr=$(perf report -i "$pd" -D 2>/dev/null | grep -c PERF_RECORD_THROTTLE || true)
    echo "PERF_RECORD_THROTTLE=$thr" > "$OUT/stock_perf/cg_${c}_throttle.txt"
    perf script -i "$pd" --no-inline 2>/dev/null | python3 "$ROOT/scripts/parse_cg_struct.py" > "$OUT/stock_perf/cg_${c}_struct_callers.txt"
    rm -rf "$tmp"
done
'

run_locked "stock_rec_cg_rad" bash -euo pipefail -c '
source ~/buster-fast-bench/census-5241-5244-5223-backend/scripts/common.sh
cc="$BIN/stock/buster-wf-cc-p0-g1"
for spec in "radbin:20:../src/radbin/radbin_main.c" "lnk:15:../src/linker/lnk.c" "raddbg:10:../src/raddbg/raddbg_main.c"; do
    IFS=: read -r c nreps src_rel <<< "$spec"
    tmp="/dev/shm/wf_rec_cg_${c}_$$"
    mkdir -p "$tmp"
    pd="$tmp/perf.data"
    (cd "$RAD_BUILD" && taskset -c 2 perf record -e cycles:u -c 50021 --call-graph dwarf,8192 -o "$pd" -- bash -c "source $ROOT/scripts/common.sh; for i in \$(seq 1 $nreps); do \"\$1\" \"\${RAD_FLAGS[@]}\" \"\$2\" -o \"\$3/o.o\"; done" _ "$cc" "$src_rel" "$tmp")
    thr=$(perf report -i "$pd" -D 2>/dev/null | grep -c PERF_RECORD_THROTTLE || true)
    echo "PERF_RECORD_THROTTLE=$thr" > "$OUT/stock_perf/cg_${c}_throttle.txt"
    perf script -i "$pd" --no-inline 2>/dev/null | python3 "$ROOT/scripts/parse_cg_struct.py" > "$OUT/stock_perf/cg_${c}_struct_callers.txt"
    rm -rf "$tmp"
done
'

# 6. Run offline DWARF inline attribution (no lock needed!)
python3 "$ROOT/scripts/analyze_stock_perf.py" "$BIN/stock/buster-wf-cc-p0-g1" "$OUT/stock_perf" "$OUT/stock_perf/inline_attribution.tsv"
cat "$OUT/stock_perf/inline_attribution.tsv"

echo "PART_A2_AND_STOCK_PERF_COMPLETE"
