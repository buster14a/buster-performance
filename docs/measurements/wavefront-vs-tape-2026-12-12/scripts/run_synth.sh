#!/usr/bin/env bash
set -euo pipefail
BASE="$HOME/buster-fast-bench/wf-vs-tape-agy"
TAPE="$BASE/bin/compiler-tape"
WF="$BASE/bin/buster-wf"
RUNLIST="$BASE/bin/runlist"
SYN="$BASE/synth"
RES="$BASE/results"
export EXCLUSIVE_OWNER=agy-wf-vs-tape
export EXCLUSIVE_LINK=antigravity-session-ca55cf90

SHM=$(mktemp -d /dev/shm/agy-synth.XXXXXX)
trap 'rm -rf "$SHM"' EXIT
mkdir -p "$SHM/e_pp_t" "$SHM/e_pp_w" "$SHM/e_b_t" "$SHM/e_b_w" "$SHM/h_pp_t" "$SHM/h_pp_w" "$SHM/h_b_t" "$SHM/h_b_w"

# Build runlist files for empty_500 and headers_200
: > "$SHM/empty_tape.list"
: > "$SHM/empty_wf.list"
for f in "$SYN"/syn_empty_500/*.c; do
    bn=$(basename "$f" .c)
    echo "$TAPE -w -c $f -o $bn.o" >> "$SHM/empty_tape.list"
    echo "$WF -w -c $f -o $bn.o" >> "$SHM/empty_wf.list"
done

: > "$SHM/hdr_tape.list"
: > "$SHM/hdr_wf.list"
for f in "$SYN"/syn_headers_200/*.c; do
    bn=$(basename "$f" .c)
    echo "$TAPE -w -I$SYN/syn_headers_200/inc -c $f -o $bn.o" >> "$SHM/hdr_tape.list"
    echo "$WF -w -I$SYN/syn_headers_200/inc -c $f -o $bn.o" >> "$SHM/hdr_wf.list"
done

python3 - "$BASE" "$SHM" << 'PY'
import glob, json, os, sys
base, shm = sys.argv[1], sys.argv[2]
tape = f"{base}/bin/compiler-tape"
wf = f"{base}/bin/buster-wf"
runlist = f"{base}/bin/runlist"
syn = f"{base}/synth"

single_files = [
    ("wf_9m5", "wf_9m5.c", 9, 5, "Wavefront M1 dense corpus (~35% comments, 6513 funcs)"),
    ("wf_sqlite_9m5", "wf_sqlite_9m5.c", 9, 5, "Wavefront SQLite-density corpus (3676 funcs)"),
    ("wf_sqlite_exact_9m5", "wf_sqlite_exact_9m5.c", 9, 5, "Wavefront SQLite-exact density corpus (3682 funcs)"),
    ("wf_sqlite_1x_9m5", "wf_sqlite_1x_9m5.c", 9, 5, "Wavefront SQLite-1x density corpus (2699 funcs)"),
    ("syn_dense_arith", "syn_dense_arith.c", 7, 3, "Pure dense arithmetic/switch/loops (0% comments, 9143 funcs)"),
    ("syn_comments_ifdef", "syn_comments_ifdef.c", 9, 5, "~75% block/line comments + #if 0 skipped blocks (5465 funcs)"),
    ("syn_macros_heavy", "syn_macros_heavy.c", 7, 3, "Heavy macros, ## pasting, X-macros, M_OPT tables (2131 blocks)"),
    ("syn_tables_init", "syn_tables_init.c", 9, 5, "5 MB hex byte arrays + 5 MB Zydis-style bitfield tables"),
    ("syn_fp_struct_abi", "syn_fp_struct_abi.c", 9, 5, "SSE2 float/double, 16B+32B sret structs, 10-arg calls (2914 funcs)"),
]

plan_a = {"benchmarks": []}
for name, fn, rounds, preps, note in single_files:
    p = f"{syn}/{fn}"
    sz = os.path.getsize(p)
    plan_a["benchmarks"].append({
        "name": name,
        "src_bytes": sz,
        "units": 1,
        "rounds": rounds,
        "perf_reps": preps,
        "notes": note,
        "variants": [
            {"id": "tape", "cmd": [tape, "-w", "-c", p, "-o", f"{shm}/{name}.tape.o"]},
            {"id": "wf",   "cmd": [wf,   "-w", "-c", p, "-o", f"{shm}/{name}.wf.o"]},
        ],
    })
with open(f"{shm}/plan_synth_a.json", "w") as f:
    json.dump(plan_a, f, indent=2)

empty_files = sorted(glob.glob(f"{syn}/syn_empty_500/*.c"))
empty_bytes = sum(os.path.getsize(x) for x in empty_files)
hdr_files = sorted(glob.glob(f"{syn}/syn_headers_200/*.c"))
hdr_inc_bytes = sum(os.path.getsize(x) for x in glob.glob(f"{syn}/syn_headers_200/inc/*.h"))
hdr_total_bytes = sum(os.path.getsize(x) for x in hdr_files) + hdr_inc_bytes * len(hdr_files)

plan_b = {"benchmarks": [
    {
        "name": "syn_empty_500_perproc",
        "src_bytes": empty_bytes,
        "units": 500,
        "rounds": 7,
        "perf_reps": 3,
        "notes": "500 empty-ish TUs, 500 separate processes via runlist",
        "variants": [
            {"id": "tape", "cmd": [runlist, "-C", f"{shm}/e_pp_t", f"{shm}/empty_tape.list"]},
            {"id": "wf",   "cmd": [runlist, "-C", f"{shm}/e_pp_w", f"{shm}/empty_wf.list"]},
        ],
    },
    {
        "name": "syn_empty_500_batch",
        "src_bytes": empty_bytes,
        "units": 500,
        "rounds": 9,
        "perf_reps": 5,
        "notes": "500 empty-ish TUs, single-process 1-thread batch (--lanes 1 vs wf -c)",
        "variants": [
            {"id": "tape", "cwd": f"{shm}/e_b_t", "cmd": [tape, "--lanes", "1", "-w", "-c"] + empty_files},
            {"id": "wf",   "cwd": f"{shm}/e_b_w", "cmd": [wf, "-w", "-c"] + empty_files},
        ],
    },
    {
        "name": "syn_headers_200_perproc",
        "src_bytes": hdr_total_bytes,
        "units": 200,
        "rounds": 7,
        "perf_reps": 3,
        "notes": "200 small TUs each including 111 KB 3-level shared headers (200 processes)",
        "variants": [
            {"id": "tape", "cmd": [runlist, "-C", f"{shm}/h_pp_t", f"{shm}/hdr_tape.list"]},
            {"id": "wf",   "cmd": [runlist, "-C", f"{shm}/h_pp_w", f"{shm}/hdr_wf.list"]},
        ],
    },
    {
        "name": "syn_headers_200_batch",
        "src_bytes": hdr_total_bytes,
        "units": 200,
        "rounds": 9,
        "perf_reps": 5,
        "notes": "200 small TUs each including 111 KB shared headers (single-process batch: c_tape_cache vs WfHdrReplayPool)",
        "variants": [
            {"id": "tape", "cwd": f"{shm}/h_b_t", "cmd": [tape, "--lanes", "1", "-w", f"-I{syn}/syn_headers_200/inc", "-c"] + hdr_files},
            {"id": "wf",   "cwd": f"{shm}/h_b_w", "cmd": [wf, "-w", f"-I{syn}/syn_headers_200/inc", "-c"] + hdr_files},
        ],
    },
]}
with open(f"{shm}/plan_synth_b.json", "w") as f:
    json.dump(plan_b, f, indent=2)
PY

echo "=== HOLD A: Synthetic Single-TU Suite (9 workloads) ==="
EXCLUSIVE_TITLE="Synth Hold A: 9 single-TU benchmarks" \
  "$HOME/buster-fast-bench/exclusive.sh" timeout -k 5 240 \
  bash -c "ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6; python3 \"$BASE/scripts/bench_ab.py\" --plan \"$SHM/plan_synth_a.json\" --out \"$RES/synth_a.json\" --cpu 2; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6"

echo "=== HOLD B: Synthetic Multi-TU Suite + Wavefront Warm Breakdown ==="
EXCLUSIVE_TITLE="Synth Hold B: Multi-TU & WF warm breakdown" \
  "$HOME/buster-fast-bench/exclusive.sh" timeout -k 5 240 \
  bash -c "ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6
python3 \"$BASE/scripts/bench_ab.py\" --plan \"$SHM/plan_synth_b.json\" --out \"$RES/synth_b.json\" --cpu 2
echo '=== WF --bench-warm stage breakdowns (10 reps, CPU 2) ==='
for fn in wf_9m5.c wf_sqlite_9m5.c wf_sqlite_exact_9m5.c wf_sqlite_1x_9m5.c syn_dense_arith.c syn_comments_ifdef.c syn_macros_heavy.c syn_tables_init.c syn_fp_struct_abi.c; do
    echo \"--- \$fn ---\"
    taskset -c 2 \"$WF\" --bench-warm 10 \"$SYN/\$fn\" \"$SHM/w.o\"
done | tee \"$RES/synth_wf_warm.txt\"
ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6"

echo "SYNTH_ALL_DONE"
