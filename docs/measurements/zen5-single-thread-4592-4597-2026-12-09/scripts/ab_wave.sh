#!/usr/bin/env bash
set -euo pipefail
CAND="${1:?usage: ab_wave.sh <cand-bin> [base-bin] [mode:core|all]}"
BASE="${2:-/home/david/buster-fast-bench/antigravity-perf/bin/compiler-main}"
MODE="${3:-core}"
SHM=$(mktemp -d /dev/shm/ag-ab.XXXXXX)
trap 'rm -rf "$SHM"' EXIT

SQL_FLAGS=(--predefines "/var/lib/buster-9700x/corpora/preprocessor-391e729af658/provenance/gnu17-pinned-predefines.txt" --clang-features --target=x86_64-linux-gnu -march=znver5 -std=gnu17 -nostdinc -isystem "/var/lib/buster-9700x/corpora/preprocessor-391e729af658/headers/usr/lib/clang/23/include" -isystem "/var/lib/buster-9700x/corpora/preprocessor-391e729af658/headers/usr/local/include" -isystem "/var/lib/buster-9700x/corpora/preprocessor-391e729af658/headers/usr/include" -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE "-I/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite" "/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite/sqlite3.c")

EVENTS1="cycles:u,instructions:u,ex_ret_ops:u,ex_ret_brn_misp:u,ex_ret_brn_ind_misp:u,ex_ret_ucode_ops:u,cycles:k,page-faults"
EVENTS2="cycles:u,de_no_dispatch_per_slot.no_ops_from_frontend:u,de_no_dispatch_per_slot.backend_stalls:u"

echo "=== LOAD BEFORE: $(cat /proc/loadavg) ==="
echo "BASE=$BASE"
echo "CAND=$CAND"

# 1. Parity checks: SQLite + RAD 5 units
taskset -c 2 "$BASE" -c "${SQL_FLAGS[@]}" -o "$SHM/sql_base.o"
taskset -c 2 "$CAND" -c "${SQL_FLAGS[@]}" -o "$SHM/sql_cand.o"
cmp "$SHM/sql_base.o" "$SHM/sql_cand.o" && echo "PARITY sqlite3.o: IDENTICAL ($(stat -c%s "$SHM/sql_cand.o") B)" || echo "PARITY sqlite3.o: DIFFERS ($(stat -c%s "$SHM/sql_base.o") vs $(stat -c%s "$SHM/sql_cand.o"))"

cd "/home/david/buster-fast-bench/tape-9700x-codex-YQxyEjQG/freeze/raddebugger/build"
source ../../options.sh
for u in "${rad_units[@]}"; do
    b=$(basename "$u")
    taskset -c 2 "$BASE" "${rad_flags[@]}" "../src/${u}.c" -o "$SHM/${b}_base.o"
    taskset -c 2 "$CAND" "${rad_flags[@]}" "../src/${u}.c" -o "$SHM/${b}_cand.o"
    cmp "$SHM/${b}_base.o" "$SHM/${b}_cand.o" && echo "PARITY ${b}.o: IDENTICAL ($(stat -c%s "$SHM/${b}_cand.o") B)" || echo "PARITY ${b}.o: DIFFERS ($(stat -c%s "$SHM/${b}_base.o") vs $(stat -c%s "$SHM/${b}_cand.o"))"
done

# 2. Interleaved timing (wall ms via python3 perf_counter_ns) + perf stat
python3 - "$BASE" "$CAND" "$SHM" "${SQL_FLAGS[@]}" <<'PY'
import os, statistics, subprocess, sys, time

base, cand, shm = sys.argv[1], sys.argv[2], sys.argv[3]
sql_flags = sys.argv[4:]

def bench_interleaved(label, cmd_base, cmd_cand, rounds, cwd=None, bytes_total=None):
    subprocess.run(cmd_base, cwd=cwd, check=True)
    subprocess.run(cmd_cand, cwd=cwd, check=True)
    tb, tc = [], []
    for i in range(rounds):
        order = [(base, cmd_base, tb), (cand, cmd_cand, tc)]
        if i % 2 == 1:
            order.reverse()
        for _, cmd, arr in order:
            t0 = time.perf_counter_ns()
            subprocess.run(cmd, cwd=cwd, check=True)
            t1 = time.perf_counter_ns()
            arr.append((t1 - t0) / 1e6)
    mb, mc = statistics.median(tb), statistics.median(tc)
    pct = (mc - mb) / mb * 100.0
    extra = ""
    if bytes_total:
        extra = f"  ({bytes_total / (mb * 1e6):.2f} -> {bytes_total / (mc * 1e6):.2f} GB/s)"
    print(f"AB {label:22s}: base={mb:7.3f} ms  cand={mc:7.3f} ms  delta={pct:+6.2f}%{extra}  [min {min(tb):.3f}/{min(tc):.3f}]")

bench_interleaved(
    "sqlite3.c",
    ["taskset", "-c", "2", base, "-c", *sql_flags, "-o", f"{shm}/sql_b.o"],
    ["taskset", "-c", "2", cand, "-c", *sql_flags, "-o", f"{shm}/sql_c.o"],
    rounds=15,
    bytes_total=9507037,
)
PY

echo "--- SQLITE PERF BASE ---"
taskset -c 2 perf stat -r 7 -e "$EVENTS1" "$BASE" -c "${SQL_FLAGS[@]}" -o "$SHM/sql_b.o" 2>&1 | grep -E 'cycles|instructions|ex_ret_|page-faults|seconds time'
taskset -c 2 perf stat -r 5 -e "$EVENTS2" "$BASE" -c "${SQL_FLAGS[@]}" -o "$SHM/sql_b.o" 2>&1 | grep -E 'cycles|de_no_dispatch'
echo "--- SQLITE PERF CAND ---"
taskset -c 2 perf stat -r 7 -e "$EVENTS1" "$CAND" -c "${SQL_FLAGS[@]}" -o "$SHM/sql_c.o" 2>&1 | grep -E 'cycles|instructions|ex_ret_|page-faults|seconds time'
taskset -c 2 perf stat -r 5 -e "$EVENTS2" "$CAND" -c "${SQL_FLAGS[@]}" -o "$SHM/sql_c.o" 2>&1 | grep -E 'cycles|de_no_dispatch'

# 3. RAD 5 units interleaved
python3 - "$BASE" "$CAND" "$SHM" <<'PY'
import os, statistics, subprocess, sys, time

base, cand, shm = sys.argv[1], sys.argv[2], sys.argv[3]
rad_dir = "/home/david/buster-fast-bench/tape-9700x-codex-YQxyEjQG/freeze/raddebugger/build"
out = subprocess.check_output(
    ["bash", "-c", f"cd {rad_dir} && source ../../options.sh && printf '%s\\0' \"${{rad_flags[@]}}\" && printf '===UNITS===\\0' && printf '%s\\0' \"${{rad_units[@]}}\""]
)
parts = out.split(b"===UNITS===\0")
rad_flags = [x.decode() for x in parts[0].split(b"\0") if x]
rad_units = [x.decode() for x in parts[1].split(b"\0") if x]

def run_rad_unit(binp, u, tag):
    b = os.path.basename(u)
    t0 = time.perf_counter_ns()
    subprocess.run(["taskset", "-c", "2", binp, *rad_flags, f"../src/{u}.c", "-o", f"{shm}/{b}_{tag}.o"], cwd=rad_dir, check=True)
    return (time.perf_counter_ns() - t0) / 1e6

for u in rad_units:
    run_rad_unit(base, u, "b")
    run_rad_unit(cand, u, "c")

per_b = {u: [] for u in rad_units}
per_c = {u: [] for u in rad_units}
tot_b, tot_c = [], []
for r in range(5):
    order = [("b", base, per_b, tot_b), ("c", cand, per_c, tot_c)]
    if r % 2 == 1:
        order.reverse()
    for tag, binp, per, tot in order:
        s = 0.0
        for u in rad_units:
            dt = run_rad_unit(binp, u, tag)
            per[u].append(dt)
            s += dt
        tot.append(s)

for u in rad_units:
    b = os.path.basename(u)
    mb, mc = statistics.median(per_b[u]), statistics.median(per_c[u])
    print(f"AB rad/{b:18s}: base={mb:7.3f} ms  cand={mc:7.3f} ms  delta={(mc-mb)/mb*100:+6.2f}%")
mb, mc = statistics.median(tot_b), statistics.median(tot_c)
print(f"AB {'rad-total (74.20MB)':22s}: base={mb:7.3f} ms  cand={mc:7.3f} ms  delta={(mc-mb)/mb*100:+6.2f}%  ({74.20/(mb/1000)/1000:.2f} -> {74.20/(mc/1000)/1000:.2f} GB/s)")
PY

echo "--- RAD raddbg_main PERF BASE ---"
taskset -c 2 perf stat -r 3 -e "$EVENTS1" "$BASE" "${rad_flags[@]}" "../src/raddbg/raddbg_main.c" -o "$SHM/raddbg_main_b.o" 2>&1 | grep -E 'cycles|instructions|ex_ret_|page-faults|seconds time'
echo "--- RAD raddbg_main PERF CAND ---"
taskset -c 2 perf stat -r 3 -e "$EVENTS1" "$CAND" "${rad_flags[@]}" "../src/raddbg/raddbg_main.c" -o "$SHM/raddbg_main_c.o" 2>&1 | grep -E 'cycles|instructions|ex_ret_|page-faults|seconds time'

if [ "$MODE" = "all" ]; then
    mkdir -p "$SHM/lua_b" "$SHM/lua_c" "$SHM/musl_b" "$SHM/musl_c"
    LUA_CMD=$(grep -m1 ' --lanes 1 -std=gnu99 ' /home/david/buster-fast-bench/antigravity-perf/results/final/hold2.sh | sed 's|.*compiler-final" ||; s| 2>&1||')
    MUSL_CMD=$(grep -m1 'musl/src/unistd/writev.c' /home/david/buster-fast-bench/antigravity-perf/results/final/hold2.sh | sed 's|.*compiler-final" ||; s| 2>&1||')
    python3 - "$BASE" "$CAND" "$SHM" "$LUA_CMD" "$MUSL_CMD" <<'PY'
import shlex, statistics, subprocess, sys, time
base, cand, shm, lua_args, musl_args = sys.argv[1], sys.argv[2], sys.argv[3], shlex.split(sys.argv[4]), shlex.split(sys.argv[5])
def ab(label, args, cwd_b, cwd_c, rounds, mb_entered):
    subprocess.run(["taskset", "-c", "2", base, *args], cwd=cwd_b, check=True)
    subprocess.run(["taskset", "-c", "2", cand, *args], cwd=cwd_c, check=True)
    tb, tc = [], []
    for i in range(rounds):
        order = [(base, cwd_b, tb), (cand, cwd_c, tc)]
        if i % 2 == 1:
            order.reverse()
        for binp, cwd, arr in order:
            t0 = time.perf_counter_ns()
            subprocess.run(["taskset", "-c", "2", binp, *args], cwd=cwd, stderr=subprocess.DEVNULL, check=True)
            arr.append((time.perf_counter_ns() - t0) / 1e6)
    mb, mc = statistics.median(tb), statistics.median(tc)
    print(f"AB {label:22s}: base={mb:7.3f} ms  cand={mc:7.3f} ms  delta={(mc-mb)/mb*100:+6.2f}%  ({mb_entered/(mb/1000)/1000:.2f} -> {mb_entered/(mc/1000)/1000:.2f} GB/s)")

ab("lua --lanes 1", lua_args, f"{shm}/lua_b", f"{shm}/lua_c", 9, 13.81)
ab("musl --lanes 1", musl_args, f"{shm}/musl_b", f"{shm}/musl_c", 5, 72.75)
PY
fi
echo "=== LOAD AFTER: $(cat /proc/loadavg) ==="
