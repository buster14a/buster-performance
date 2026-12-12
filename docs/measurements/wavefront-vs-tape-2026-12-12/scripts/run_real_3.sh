#!/usr/bin/env bash
set -euo pipefail
BASE="$HOME/buster-fast-bench/wf-vs-tape-agy"
TAPE="$BASE/bin/compiler-tape"
WF="$BASE/bin/buster-wf"
RUNLIST="$BASE/bin/runlist"
RES="$BASE/results"
CORPUS="/var/lib/buster-9700x/corpora/preprocessor-391e729af658"
RAD_ROOT="$BASE/rad/raddebugger-tape-5b0d5f6"
export EXCLUSIVE_OWNER=agy-wf-vs-tape
export EXCLUSIVE_LINK=antigravity-session-ca55cf90

SHM=$(mktemp -d /dev/shm/agy-real3.XXXXXX)
trap 'rm -rf "$SHM"' EXIT
mkdir -p "$SHM/musl_pp_t" "$SHM/musl_pp_w" "$SHM/musl_b_t" "$SHM/musl_b_w" "$SHM/musl_bw_t" "$SHM/musl_bw_w"

python3 - "$BASE" "$SHM" "$CORPUS" << 'PY'
import json, os, sys
base, shm, corpus = sys.argv[1:4]
tape = f"{base}/bin/compiler-tape"
wf = f"{base}/bin/buster-wf"
runlist = f"{base}/bin/runlist"
musl = f"{corpus}/libc/musl"
musl_files = [l.strip() for l in open(f"{base}/results/musl_all.files") if l.strip()]
musl_flags_w = [
    "-w", "-std=c99", "-nostdinc", "-ffreestanding", "-D_XOPEN_SOURCE=700",
    f"-I{musl}/arch/x86_64", f"-I{musl}/arch/generic",
    f"-I{corpus}/musl-generated/obj/src/internal",
    f"-I{musl}/src/include", f"-I{musl}/src/internal",
    f"-I{corpus}/musl-generated/obj/include", f"-I{musl}/include",
]
musl_flags_now = [x for x in musl_flags_w if x != "-w"]
with open(f"{shm}/musl_t.list", "w") as ft, open(f"{shm}/musl_w.list", "w") as fw:
    for f in musl_files:
        bn = os.path.basename(f)[:-2]
        ft.write(f"{tape} {' '.join(musl_flags_w)} -c {f} -o {bn}.o\n")
        fw.write(f"{wf} {' '.join(musl_flags_w)} -c {f} -o {bn}.o\n")

musl_total_bytes = 72750000
plan_r3 = {"benchmarks": [
    {
        "name": "musl_1336_perproc",
        "src_bytes": musl_total_bytes,
        "units": len(musl_files), "rounds": 5, "perf_reps": 2,
        "notes": "musl 1.2.5 (1,336/1,336 tape-native x86-64 C units, 1,336 separate processes, -w)",
        "variants": [
            {"id": "tape", "cmd": [runlist, "-C", f"{shm}/musl_pp_t", f"{shm}/musl_t.list"]},
            {"id": "wf",   "cmd": [runlist, "-C", f"{shm}/musl_pp_w", f"{shm}/musl_w.list"]},
        ],
    },
    {
        "name": "musl_1336_batch_w",
        "src_bytes": musl_total_bytes,
        "units": len(musl_files), "rounds": 7, "perf_reps": 3,
        "notes": "musl 1.2.5 (1,336 units, single-process 1-thread batch, -w)",
        "variants": [
            {"id": "tape", "cwd": f"{shm}/musl_b_t", "cmd": [tape, "--lanes", "1"] + musl_flags_w + ["-c"] + musl_files},
            {"id": "wf",   "cwd": f"{shm}/musl_b_w", "cmd": [wf] + musl_flags_w + ["-c"] + musl_files},
        ],
    },
    {
        "name": "musl_1336_batch_default_warnings",
        "src_bytes": musl_total_bytes,
        "units": len(musl_files), "rounds": 5, "perf_reps": 2,
        "notes": "musl 1.2.5 (1,336 units, batch WITHOUT -w: measures tape warning/reporting overhead vs wf silent)",
        "variants": [
            {"id": "tape", "cwd": f"{shm}/musl_bw_t", "cmd": [tape, "--lanes", "1"] + musl_flags_now + ["-c"] + musl_files},
            {"id": "wf",   "cwd": f"{shm}/musl_bw_w", "cmd": [wf] + musl_flags_now + ["-c"] + musl_files},
        ],
    },
]}
with open(f"{shm}/plan_real_3.json", "w") as f:
    json.dump(plan_r3, f, indent=2)
PY

echo "=== REAL HOLD 3: musl 1.2.5 (1,336 units) ==="
EXCLUSIVE_TITLE="Real Hold 3: musl 1.2.5 1336 units (A/B)" \
  "$HOME/buster-fast-bench/exclusive.sh" timeout -k 5 180 \
  bash -c "ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6
python3 \"$BASE/scripts/bench_ab.py\" --plan \"$SHM/plan_real_3.json\" --out \"$RES/real_3_musl.json\" --cpu 2
echo '=== WF warm --bench-batch breakdowns (Lua 33 + musl 1336) ==='
taskset -c 2 \"$WF\" --bench-batch 5 -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -- \$(ls \"$HOME/buster-fast-bench/wf-m1/corpora/lua-5.4.8/src\"/*.c | grep -v luac.c)
mapfile -t MF < \"$BASE/results/musl_all.files\"
taskset -c 2 \"$WF\" --bench-batch 3 -std=c99 -nostdinc -D_XOPEN_SOURCE=700 -I\"$CORPUS/libc/musl/arch/x86_64\" -I\"$CORPUS/libc/musl/arch/generic\" -I\"$CORPUS/musl-generated/obj/src/internal\" -I\"$CORPUS/libc/musl/src/include\" -I\"$CORPUS/libc/musl/src/internal\" -I\"$CORPUS/musl-generated/obj/include\" -I\"$CORPUS/libc/musl/include\" -- \"\${MF[@]}\"
ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6"

echo "=== BONUS HOLD: tape --tape-pipe (1 core, 2 SMT threads CPUs 3,11) on SQLite + RAD 5 ==="
EXCLUSIVE_TITLE="Bonus: tape --tape-pipe (1C/2T) on SQLite + RAD" \
  "$HOME/buster-fast-bench/exclusive.sh" timeout -k 5 120 \
  bash -c "
SHM2=\$(mktemp -d /dev/shm/agy-pipe.XXXXXX)
trap 'rm -rf \"\$SHM2\"' EXIT
python3 - \"$TAPE\" \"$WF\" \"$CORPUS\" \"$RAD_ROOT\" \"\$SHM2\" \"$RES/bonus_pipe.json\" << 'PY2'
import json, os, statistics, subprocess, sys, time
tape, wf, corpus, rad_root, shm, outp = sys.argv[1:7]
def med(cmd, cpus, rounds=7, cwd=None):
    subprocess.run([\"taskset\", \"-c\", cpus] + cmd, cwd=cwd, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, check=True)
    ts = []
    for _ in range(rounds):
        t0 = time.perf_counter_ns()
        subprocess.run([\"taskset\", \"-c\", cpus] + cmd, cwd=cwd, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, check=True)
        ts.append((time.perf_counter_ns() - t0) / 1e6)
    return {\"median_ms\": round(statistics.median(ts), 3), \"min_ms\": round(min(ts), 3), \"max_ms\": round(max(ts), 3)}

res = {}
sql_c = f\"{corpus}/sqlite/sqlite3.c\"
res[\"sqlite3_sys\"] = {
    \"tape_1t_c3\":      med([tape, \"-w\", \"-c\", f\"-I{corpus}/sqlite\", sql_c, \"-o\", f\"{shm}/s1.o\"], \"3\", 9),
    \"tape_pipe_1c2t\":  med([tape, \"--tape-pipe\", \"-w\", \"-c\", f\"-I{corpus}/sqlite\", sql_c, \"-o\", f\"{shm}/s2.o\"], \"3,11\", 9),
    \"wf_1t_c3\":        med([wf,   \"-w\", \"-c\", f\"-I{corpus}/sqlite\", sql_c, \"-o\", f\"{shm}/s3.o\"], \"3\", 9),
}
rad_build = f\"{rad_root}/raddebugger/build\"
rad_common = [\"-c\", \"-w\", \"-O0\", \"-mcx16\", \"-DBUILD_DEBUG=1\", \"-D_GNU_SOURCE\", \"-D_USE_MATH_DEFINES\", \"-Dstrdup=_strdup\", \"-Dgnu_printf=printf\", \"-DLNX_WM_ICON=1\", '-DBUILD_GIT_HASH=\"5b0d5f6\"', \"-DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103\", \"-nostdinc\", \"-I../src\", \"-I../local\", \"-I../../headers/gui/freetype2\", \"-I../../headers/gui/libpng16\", \"-isystem\", \"../../headers/gui\", \"-isystem\", \"../../headers/clang\", \"-isystem\", \"../../headers/system\"]
for u, bn in [(\"metagen/metagen_main\", \"metagen\"), (\"raddbg_server/raddbg_server_main\", \"server\"), (\"radbin/radbin_main\", \"radbin\"), (\"linker/lnk\", \"lnk\"), (\"raddbg/raddbg_main\", \"raddbg\")]:
    res[f\"rad_{bn}\"] = {
        \"tape_1t_c3\":     med([tape] + rad_common + [f\"../src/{u}.c\", \"-o\", f\"{shm}/{bn}1.o\"], \"3\", 5, cwd=rad_build),
        \"tape_pipe_1c2t\": med([tape, \"--tape-pipe\"] + rad_common + [f\"../src/{u}.c\", \"-o\", f\"{shm}/{bn}2.o\"], \"3,11\", 5, cwd=rad_build),
        \"wf_1t_c3\":       med([wf]   + rad_common + [f\"../src/{u}.c\", \"-o\", f\"{shm}/{bn}3.o\"], \"3\", 5, cwd=rad_build),
    }
with open(outp, \"w\") as f:
    json.dump(res, f, indent=2)
print(json.dumps(res, indent=2))
PY2"
echo "REAL_3_AND_BONUS_DONE"
