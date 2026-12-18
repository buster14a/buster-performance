#!/usr/bin/env bash
set -euo pipefail
source ~/buster-fast-bench/census-5483-v35a-lex/scripts/common.sh

BIN="$ROOT/bin/v35a_lex_microbench"
P3DIR="$ROOT/results/part3"
rm -rf "$P3DIR"
mkdir -p "$P3DIR"

# Pre-extract active-only files to /dev/shm so timed runs have zero extraction overhead
SQL_FULL="$CORP/sqlite/sqlite3.c"
RAD_FULL="$SHM_ROOT/raddbg_expanded_lexed.c"
SQL_ACT="$SHM_ROOT/sqlite3_active_only.c"
RAD_ACT="$SHM_ROOT/raddbg_active_only.c"

python3 - "$SQL_FULL" "$SQL_ACT" "$RAD_FULL" "$RAD_ACT" <<'PY'
import sys
def strip_active(in_p, out_p):
    data = open(in_p, "rb").read()
    n = len(data)
    out = bytearray()
    p = 0
    in_bc = False
    sol = True
    while p < n:
        c = data[p]
        if in_bc:
            if c == 42 and p + 1 < n and data[p + 1] == 47:
                p += 2; in_bc = False; continue
            if c == 10: sol = True
            p += 1; continue
        if c == 47 and p + 1 < n and data[p + 1] == 42:
            in_bc = True; p += 2; continue
        if c == 47 and p + 1 < n and data[p + 1] == 47:
            nl = data.find(b"\n", p + 2)
            if nl < 0: break
            p = nl; continue
        if c == 35 and sol:
            p += 1
            while p < n:
                nl = data.find(b"\n", p)
                if nl < 0: p = n; break
                p = nl + 1
                if nl >= 1 and data[nl - 1] == 92: continue
                if nl >= 2 and data[nl - 1] == 13 and data[nl - 2] == 92: continue
                break
            sol = True; continue
        if c == 34 or c == 39:
            q = c; start = p; p += 1
            while p < n:
                d = data[p]; p += 1
                if d == 92 and p < n: p += 1; continue
                if d == q or d == 10: break
            out.extend(data[start:p])
            sol = False; continue
        out.append(c)
        if c == 10: sol = True
        elif c not in (32, 9, 13): sol = False
        p += 1
    open(out_p, "wb").write(out)
    print(f"EXTRACTED {out_p}: {len(out)} B ({100.0*len(out)/n:.2f}% of {n} B)")

strip_active(sys.argv[1], sys.argv[2])
strip_active(sys.argv[3], sys.argv[4])
PY

run_wl() {
    local tag="$1" fpath="$2" reps="$3"
    shift 3
    local kers=("$@")
    local wdir="$P3DIR/$tag"
    mkdir -p "$wdir"

    # Measure reps=0 setup baseline once (mmap+read overhead)
    run_locked "V3.5-A Part 3 $tag setup+kernels" 120 bash -c '
        set -euo pipefail
        BIN="$1"; FPATH="$2"; REPS="$3"; WDIR="$4"; shift 4
        { echo "=== BEFORE $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6; } > "$WDIR/run.meta"
        taskset -c 2 perf stat -j -r 3 -o "$WDIR/base_p1.json" \
            -e cycles:u,instructions:u,branches:u,branch-misses:u \
            -- "$BIN" "$FPATH" k0_read 0 0 > "$WDIR/base.out"
        taskset -c 2 perf stat -j -r 3 -o "$WDIR/base_p2.json" \
            -e L1-dcache-loads:u,L1-dcache-load-misses:u,cpu/event=0x64,umask=0x08/u,de_no_dispatch_per_slot.backend_stalls:u \
            -- "$BIN" "$FPATH" k0_read 0 0 > /dev/null
        for ker in "$@"; do
            taskset -c 2 perf stat -j -r 3 -o "$WDIR/${ker}_p1.json" \
                -e cycles:u,instructions:u,branches:u,branch-misses:u \
                -- "$BIN" "$FPATH" "$ker" "$REPS" 0 > "$WDIR/${ker}.out"
            taskset -c 2 perf stat -j -r 3 -o "$WDIR/${ker}_p2.json" \
                -e L1-dcache-loads:u,L1-dcache-load-misses:u,cpu/event=0x64,umask=0x08/u,de_no_dispatch_per_slot.backend_stalls:u \
                -- "$BIN" "$FPATH" "$ker" "$REPS" 0 > /dev/null
        done
        { echo "=== AFTER $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6; } >> "$WDIR/run.meta"
    ' _ "$BIN" "$fpath" "$reps" "$wdir" "${kers[@]}" 2> "$wdir/run.err"
    echo "DONE_P3 $tag"
}

run_wl sqlite3_full   "$SQL_FULL" 160 k0_read kA1_warp64 kA2_cand128 kB1_stock kB2_tokmask kB3_compact_vpermt kB4_compact_fp03
run_wl sqlite3_active "$SQL_ACT"  240 k0_read kB0_pure_active kB1_stock kB2_tokmask kB3_compact_vpermt kB4_compact_fp03
run_wl raddbg_full    "$RAD_FULL"  40 k0_read kA1_warp64 kA2_cand128 kB1_stock kB2_tokmask kB3_compact_vpermt kB4_compact_fp03
run_wl raddbg_active  "$RAD_ACT"   45 k0_read kB0_pure_active kB1_stock kB2_tokmask kB3_compact_vpermt kB4_compact_fp03

echo "PART3_ALL_DONE"
