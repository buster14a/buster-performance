#!/usr/bin/env bash
set -euo pipefail
BASE="$HOME/buster-fast-bench/wf-vs-tape-agy"
TAPE="$BASE/bin/compiler-tape"
WF="$BASE/bin/buster-wf"
RUNLIST="$BASE/bin/runlist"
RES="$BASE/results"
CORPUS="/var/lib/buster-9700x/corpora/preprocessor-391e729af658"
LUA_SRC="$HOME/buster-fast-bench/wf-m1/corpora/lua-5.4.8/src"
RAD_ROOT="$BASE/rad/raddebugger-tape-5b0d5f6"
CTEST="$HOME/buster-fast-bench/wf-c-testsuite/tests/single-exec"
export EXCLUSIVE_OWNER=agy-wf-vs-tape
export EXCLUSIVE_LINK=antigravity-session-ca55cf90

SHM=$(mktemp -d /dev/shm/agy-real.XXXXXX)
trap 'rm -rf "$SHM"' EXIT
mkdir -p "$SHM/lua_pp_t" "$SHM/lua_pp_w" "$SHM/lua_b_t" "$SHM/lua_b_w" \
         "$SHM/ct_pp_t" "$SHM/ct_pp_w" "$SHM/ct_b_t" "$SHM/ct_b_w" \
         "$SHM/musl_pp_t" "$SHM/musl_pp_w" "$SHM/musl_b_t" "$SHM/musl_b_w" \
         "$SHM/musl_bw_t" "$SHM/musl_bw_w"

# Generate JSON plans and command lists cleanly in Python
python3 - "$BASE" "$SHM" "$CORPUS" "$LUA_SRC" "$RAD_ROOT" "$CTEST" << 'PY'
import glob, json, os, sys
base, shm, corpus, lua_src, rad_root, ctest = sys.argv[1:7]
tape = f"{base}/bin/compiler-tape"
wf = f"{base}/bin/buster-wf"
runlist = f"{base}/bin/runlist"

# --- Real Hold 1: SQLite + RAD Debugger ---
sql_c = f"{corpus}/sqlite/sqlite3.c"
shell_c = f"{corpus}/sqlite/shell.c"
sql_bytes = os.path.getsize(sql_c)
shell_bytes = os.path.getsize(shell_c)

sql_sys = ["-w", f"-I{corpus}/sqlite"]
sql_ci4 = [
    "-w", "-nostdinc",
    "-isystem", f"{corpus}/headers/usr/lib/clang/23/include",
    "-isystem", f"{corpus}/headers/usr/local/include",
    "-isystem", f"{corpus}/headers/usr/include",
    "-DSQLITE_OMIT_LOAD_EXTENSION", "-DSQLITE_THREADSAFE=0",
    "-DSQLITE_ENABLE_MEMSYS5", "-DSQLITE_ENABLE_RTREE",
    f"-I{corpus}/sqlite",
]
sql_sh14 = [
    "-w",
    "-DSQLITE_ENABLE_FTS4", "-DSQLITE_ENABLE_FTS5", "-DSQLITE_ENABLE_GEOPOLY",
    "-DSQLITE_ENABLE_MATH_FUNCTIONS", "-DSQLITE_ENABLE_DBPAGE_VTAB",
    "-DSQLITE_ENABLE_DBSTAT_VTAB", "-DSQLITE_ENABLE_BYTECODE_VTAB",
    "-DSQLITE_ENABLE_OFFSET_SQL_FUNC", "-DSQLITE_ENABLE_STMTVTAB",
    "-DSQLITE_ENABLE_EXPLAIN_COMMENTS", "-DSQLITE_ENABLE_UNKNOWN_SQL_FUNCTION",
    "-DSQLITE_ENABLE_RTREE", "-DSQLITE_THREADSAFE=0", "-DSQLITE_OMIT_LOAD_EXTENSION",
    f"-I{corpus}/sqlite",
]

rad_build = f"{rad_root}/raddebugger/build"
rad_common = [
    "-c", "-w", "-O0", "-mcx16",
    "-DBUILD_DEBUG=1", "-D_GNU_SOURCE", "-D_USE_MATH_DEFINES",
    "-Dstrdup=_strdup", "-Dgnu_printf=printf", "-DLNX_WM_ICON=1",
    '-DBUILD_GIT_HASH="5b0d5f6"',
    "-DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103",
    "-nostdinc", "-I../src", "-I../local",
    "-I../../headers/gui/freetype2", "-I../../headers/gui/libpng16",
    "-isystem", "../../headers/gui",
    "-isystem", "../../headers/clang",
    "-isystem", "../../headers/system",
]

# Read exact RAD distinct bytes from units.tsv
rad_bytes = {}
with open(f"{rad_root}/units.tsv") as f:
    for line in f.readlines()[1:]:
        parts = line.strip().split("\t")
        if len(parts) >= 3:
            rad_bytes[parts[0]] = int(parts[2])

plan_r1 = {"benchmarks": [
    {
        "name": "sqlite3_sys_default",
        "src_bytes": sql_bytes,
        "units": 1, "rounds": 11, "perf_reps": 5,
        "notes": "SQLite 3.53.2 sqlite3.c with host system headers, default flags (-w)",
        "variants": [
            {"id": "tape", "cmd": [tape, "-c"] + sql_sys + [sql_c, "-o", f"{shm}/sql_sys.t.o"]},
            {"id": "wf",   "cmd": [wf,   "-c"] + sql_sys + [sql_c, "-o", f"{shm}/sql_sys.w.o"]},
        ],
    },
    {
        "name": "sqlite3_ci4_frozen",
        "src_bytes": sql_bytes,
        "units": 1, "rounds": 11, "perf_reps": 5,
        "notes": "SQLite 3.53.2 sqlite3.c with frozen CI headers + 4 CI -D flags (-w)",
        "variants": [
            {"id": "tape", "cmd": [tape, "-c"] + sql_ci4 + [sql_c, "-o", f"{shm}/sql_ci4.t.o"]},
            {"id": "wf",   "cmd": [wf,   "-c"] + sql_ci4 + [sql_c, "-o", f"{shm}/sql_ci4.w.o"]},
        ],
    },
    {
        "name": "sqlite3_sh14_flags",
        "src_bytes": sql_bytes,
        "units": 1, "rounds": 11, "perf_reps": 5,
        "notes": "SQLite 3.53.2 sqlite3.c with 14 CLI shell -D flags (-w)",
        "variants": [
            {"id": "tape", "cmd": [tape, "-c"] + sql_sh14 + [sql_c, "-o", f"{shm}/sql_sh14.t.o"]},
            {"id": "wf",   "cmd": [wf,   "-c"] + sql_sh14 + [sql_c, "-o", f"{shm}/sql_sh14.w.o"]},
        ],
    },
    {
        "name": "sqlite3_shell_c",
        "src_bytes": shell_bytes,
        "units": 1, "rounds": 11, "perf_reps": 5,
        "notes": "SQLite 3.53.2 shell.c (1.18 MB)",
        "variants": [
            {"id": "tape", "cmd": [tape, "-c"] + sql_sys + [shell_c, "-o", f"{shm}/shell.t.o"]},
            {"id": "wf",   "cmd": [wf,   "-c"] + sql_sys + [shell_c, "-o", f"{shm}/shell.w.o"]},
        ],
    },
]}

for u, bn, rounds, preps in [
    ("metagen/metagen_main", "metagen_main", 9, 5),
    ("raddbg_server/raddbg_server_main", "raddbg_server_main", 9, 5),
    ("radbin/radbin_main", "radbin_main", 7, 3),
    ("linker/lnk", "lnk", 7, 3),
    ("raddbg/raddbg_main", "raddbg_main", 7, 3),
]:
    plan_r1["benchmarks"].append({
        "name": f"rad_{bn}",
        "src_bytes": rad_bytes.get(bn, 0),
        "units": 1, "rounds": rounds, "perf_reps": preps,
        "cwd": rad_build,
        "notes": f"RAD Debugger 5b0d5f6 unity build {u}.c (frozen headers)",
        "variants": [
            {"id": "tape", "cmd": [tape] + rad_common + [f"../src/{u}.c", "-o", f"{shm}/{bn}.t.o"]},
            {"id": "wf",   "cmd": [wf]   + rad_common + [f"../src/{u}.c", "-o", f"{shm}/{bn}.w.o"]},
        ],
    })

assets_c = f"{rad_root}/raddbg-assets.c"
if os.path.exists(assets_c):
    plan_r1["benchmarks"].append({
        "name": "rad_assets",
        "src_bytes": os.path.getsize(assets_c),
        "units": 1, "rounds": 9, "perf_reps": 5,
        "notes": "RAD Debugger raddbg-assets.c (4 large byte-array initializers from raddbg.meta.h)",
        "variants": [
            {"id": "tape", "cmd": [tape, "-c", "-w", assets_c, "-o", f"{shm}/assets.t.o"]},
            {"id": "wf",   "cmd": [wf,   "-c", "-w", assets_c, "-o", f"{shm}/assets.w.o"]},
        ],
    })

with open(f"{shm}/plan_real_1.json", "w") as f:
    json.dump(plan_r1, f, indent=2)

# --- Real Hold 2: Lua 5.4.8 + c-testsuite ---
lua_files = sorted(f for f in glob.glob(f"{lua_src}/*.c") if os.path.basename(f) != "luac.c")
lua_flags = ["-w", "-std=gnu99", "-DLUA_COMPAT_5_3", "-DLUA_USE_LINUX"]
with open(f"{shm}/lua_t.list", "w") as ft, open(f"{shm}/lua_w.list", "w") as fw:
    for f in lua_files:
        bn = os.path.basename(f)[:-2]
        ft.write(f"{tape} {' '.join(lua_flags)} -c {f} -o {bn}.o\n")
        fw.write(f"{wf} {' '.join(lua_flags)} -c {f} -o {bn}.o\n")

ct_nat = [l.strip() for l in open(f"{base}/results/ctest_both_native.files") if l.strip()]
ct_all = sorted(glob.glob(f"{ctest}/[0-9]*.c"))
with open(f"{shm}/ct_nat_t.list", "w") as ft, open(f"{shm}/ct_nat_w.list", "w") as fw:
    for f in ct_nat:
        bn = os.path.basename(f)[:-2]
        ft.write(f"{tape} -w -c {f} -o {bn}.o\n")
        fw.write(f"{wf} -w -c {f} -o {bn}.o\n")

lua_total_bytes = 13810000  # canonical distinct+included bytes from #4599 record
ct_nat_bytes = sum(os.path.getsize(f) for f in ct_nat)

plan_r2 = {"benchmarks": [
    {
        "name": "lua_33_perproc",
        "src_bytes": lua_total_bytes,
        "units": len(lua_files), "rounds": 9, "perf_reps": 5,
        "notes": "Lua 5.4.8 (33 units, 33 separate processes via runlist, -w)",
        "variants": [
            {"id": "tape", "cmd": [runlist, "-C", f"{shm}/lua_pp_t", f"{shm}/lua_t.list"]},
            {"id": "wf",   "cmd": [runlist, "-C", f"{shm}/lua_pp_w", f"{shm}/lua_w.list"]},
        ],
    },
    {
        "name": "lua_33_batch",
        "src_bytes": lua_total_bytes,
        "units": len(lua_files), "rounds": 11, "perf_reps": 5,
        "notes": "Lua 5.4.8 (33 units, single-process 1-thread batch: --lanes 1 vs wf -c)",
        "variants": [
            {"id": "tape", "cwd": f"{shm}/lua_b_t", "cmd": [tape, "--lanes", "1"] + lua_flags + ["-c"] + lua_files},
            {"id": "wf",   "cwd": f"{shm}/lua_b_w", "cmd": [wf] + lua_flags + ["-c"] + lua_files},
        ],
    },
    {
        "name": "ctest_209_perproc",
        "src_bytes": ct_nat_bytes,
        "units": len(ct_nat), "rounds": 7, "perf_reps": 3,
        "notes": "c-testsuite (209 shared tape-native raw tests, 209 separate processes)",
        "variants": [
            {"id": "tape", "cmd": [runlist, "-C", f"{shm}/ct_pp_t", f"{shm}/ct_nat_t.list"]},
            {"id": "wf",   "cmd": [runlist, "-C", f"{shm}/ct_pp_w", f"{shm}/ct_nat_w.list"]},
        ],
    },
    {
        "name": "ctest_209_batch",
        "src_bytes": ct_nat_bytes,
        "units": len(ct_nat), "rounds": 9, "perf_reps": 5,
        "notes": "c-testsuite (209 shared tape-native raw tests, single-process 1-thread batch)",
        "variants": [
            {"id": "tape", "cwd": f"{shm}/ct_b_t", "cmd": [tape, "--lanes", "1", "-w", "-c"] + ct_nat},
            {"id": "wf",   "cwd": f"{shm}/ct_b_w", "cmd": [wf, "-w", "-c"] + ct_nat},
        ],
    },
]}
with open(f"{shm}/plan_real_2.json", "w") as f:
    json.dump(plan_r2, f, indent=2)

# --- Real Hold 3: musl 1.2.5 (1,336/1,336 100% tape-native!) ---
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

musl_total_bytes = 72750000  # canonical from #4599 record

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

echo "=== REAL HOLD 1: SQLite 3.53.2 & RAD Debugger 5b0d5f6 ==="
EXCLUSIVE_TITLE="Real Hold 1: SQLite + RAD Debugger (A/B)" \
  "$HOME/buster-fast-bench/exclusive.sh" timeout -k 5 240 \
  bash -c "ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6
python3 \"$BASE/scripts/bench_ab.py\" --plan \"$SHM/plan_real_1.json\" --out \"$RES/real_1_sqlite_rad.json\" --cpu 2
echo '=== WF warm stage breakdowns (SQLite + RAD) ==='
taskset -c 2 \"$WF\" --bench-warm 10 \"$CORPUS/sqlite/sqlite3.c\" \"$SHM/w.o\" -I\"$CORPUS/sqlite\"
taskset -c 2 \"$WF\" --bench-warm 10 \"$CORPUS/sqlite/sqlite3.c\" \"$SHM/w.o\" -DSQLITE_ENABLE_FTS4 -DSQLITE_ENABLE_FTS5 -DSQLITE_ENABLE_GEOPOLY -DSQLITE_ENABLE_MATH_FUNCTIONS -DSQLITE_ENABLE_DBPAGE_VTAB -DSQLITE_ENABLE_DBSTAT_VTAB -DSQLITE_ENABLE_BYTECODE_VTAB -DSQLITE_ENABLE_OFFSET_SQL_FUNC -DSQLITE_ENABLE_STMTVTAB -DSQLITE_ENABLE_EXPLAIN_COMMENTS -DSQLITE_ENABLE_UNKNOWN_SQL_FUNCTION -DSQLITE_ENABLE_RTREE -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I\"$CORPUS/sqlite\"
(cd \"$RAD_ROOT/raddebugger/build\" && for u in metagen/metagen_main raddbg_server/raddbg_server_main radbin/radbin_main linker/lnk raddbg/raddbg_main; do
  echo \"--- RAD \$u ---\"
  taskset -c 2 \"$WF\" --bench-warm 5 \"../src/\${u}.c\" \"$SHM/w.o\" -nostdinc -I../src -I../local -I../../headers/gui/freetype2 -I../../headers/gui/libpng16 -isystem ../../headers/gui -isystem ../../headers/clang -isystem ../../headers/system -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH=\"5b0d5f6\"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103
done) | tee \"$RES/real_wf_warm.txt\"
ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6"

echo "=== REAL HOLD 2: Lua 5.4.8 & c-testsuite ==="
EXCLUSIVE_TITLE="Real Hold 2: Lua 5.4.8 + c-testsuite (A/B)" \
  "$HOME/buster-fast-bench/exclusive.sh" timeout -k 5 180 \
  bash -c "ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6
python3 \"$BASE/scripts/bench_ab.py\" --plan \"$SHM/plan_real_2.json\" --out \"$RES/real_2_lua_ctest.json\" --cpu 2
ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6"

echo "=== REAL HOLD 3: musl 1.2.5 (1,336 units) ==="
EXCLUSIVE_TITLE="Real Hold 3: musl 1.2.5 1336 units (A/B)" \
  "$HOME/buster-fast-bench/exclusive.sh" timeout -k 5 240 \
  bash -c "ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6
python3 \"$BASE/scripts/bench_ab.py\" --plan \"$SHM/plan_real_3.json\" --out \"$RES/real_3_musl.json\" --cpu 2
ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6"

echo "REAL_ALL_DONE"
