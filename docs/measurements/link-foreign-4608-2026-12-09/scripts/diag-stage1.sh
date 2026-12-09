#!/bin/bash
set -euo pipefail

MODE="${1:?usage: diag-stage1.sh perf|smt}"
ROOT="$HOME/buster-fast-bench/4608-antigravity"
LISTS="$HOME/buster-fast-bench/4273-antigravity/lists/wave5"
BIN="$ROOT/bin/buster-ld-main"
DIAG="$ROOT/diag"
SHM="/dev/shm/4608-antigravity"
mkdir -p "$DIAG" "$SHM"

cleanup() {
    rm -rf "$SHM" /tmp/perf-4608-*.data*
}
trap cleanup EXIT

extract_args() {
    local wl="$1"
    python3 - "$LISTS/${wl}.mt.list" "$BIN" "$SHM/${wl}.out" << 'PY'
import shlex, sys
list_path, new_bin, new_out = sys.argv[1:4]
with open(list_path) as f:
    for line in f:
        cols = line.rstrip("\n").split("\t")
        if cols and cols[0] == "buster_ld":
            cwd = cols[2]
            args = list(cols[3:])
            args[0] = new_bin
            for i in range(len(args) - 1):
                if args[i] == "-o":
                    args[i + 1] = new_out
            print(cwd)
            print("\0".join(args))
            sys.exit(0)
raise SystemExit(f"missing buster_ld in {list_path}")
PY
}

if [ "$MODE" = "perf" ]; then
    echo "=== Before Hold 2A ==="
    cat /proc/loadavg
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 8
    for wl in synthcpp_o synth_o buster_self synthcpp_g; do
        mapfile -t META < <(python3 - "$LISTS/${wl}.mt.list" "$BIN" "$SHM/${wl}.out" << 'PY'
import shlex, sys
list_path, new_bin, new_out = sys.argv[1:4]
with open(list_path) as f:
    for line in f:
        cols = line.rstrip("\n").split("\t")
        if cols and cols[0] == "buster_ld":
            print(cols[2])
            args = [new_bin] + cols[4:]
            for i in range(len(args) - 1):
                if args[i] == "-o":
                    args[i + 1] = new_out
            print(" ".join(shlex.quote(a) for a in args))
            sys.exit(0)
PY
)
        cwd="${META[0]}"
        cmdline="${META[1]}"
        pdata="/tmp/perf-4608-${wl}.data"
        rm -f "${pdata}"*
        # Warmup (creates output file in SHM and warms page cache)
        (cd "$cwd" && eval "$cmdline" > /dev/null 2>&1)
        # Repeat count tuned so dwarf perf.data stays fast and well-sampled
        rep=8
        if [ "$wl" = "synthcpp_g" ]; then
            rep=3
        fi
        # Try dwarf first (small 8192 stack dump), fallback to fp (-g)
        if ! (cd "$cwd" && perf record -q -F 12000 -g --call-graph dwarf,8192 -o "$pdata" -- bash -c "for i in \$(seq $rep); do $cmdline > /dev/null 2>&1; done"); then
            rm -f "${pdata}"*
            (cd "$cwd" && perf record -q -F 15000 -g -o "$pdata" -- bash -c "for i in \$(seq $rep); do $cmdline > /dev/null 2>&1; done")
        fi
        perf report -i "$pdata" --stdio -g graph,0.4,caller --no-children --percent-limit 0.4 > "$DIAG/${wl}.perf.txt" 2>/dev/null
        perf report -i "$pdata" --stdio -g graph,0.05,caller --no-children --percent-limit 0.01 --symbols=native_queued_spin_lock_slowpath,osq_lock,mod_memcg_lruvec_state,__css_rstat_updated,flush_tlb_func,native_flush_tlb_local,smp_call_function_many_cond,clear_page_erms,lane_wait,executable_chunks > "$DIAG/${wl}.callers.perf.txt" 2>/dev/null || true
        perf report -i "$pdata" --stdio -g graph,1.0,callee --children --percent-limit 1.0 | head -n 140 > "$DIAG/${wl}.children.perf.txt" 2>/dev/null || true
        rm -f "${pdata}"* "$SHM/${wl}.out"
        echo "perf captured: $wl (rep=$rep)"
    done
    echo "=== After Hold 2A ==="
    cat /proc/loadavg
elif [ "$MODE" = "smt" ]; then
    echo "=== Before Hold 2B ==="
    cat /proc/loadavg
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 8
    python3 "$ROOT/scripts/diag-smt.py" | tee "$DIAG/smt-variance.txt"
    echo "=== After Hold 2B ==="
    cat /proc/loadavg
else
    echo "unknown mode: $MODE" >&2
    exit 1
fi
