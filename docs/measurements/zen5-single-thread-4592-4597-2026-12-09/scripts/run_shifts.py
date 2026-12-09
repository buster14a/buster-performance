import os, shlex, statistics, subprocess, sys, time

sm, sf, shm = sys.argv[1], sys.argv[2], sys.argv[3]
lua_args = shlex.split(sys.argv[4])
musl_args = shlex.split(sys.argv[5])
shifts = ["0", "1024", "2048"]
bins = [(f"main-{s}", f"{sm}/compiler-{s}") for s in shifts] + [(f"final-{s}", f"{sf}/compiler-{s}") for s in shifts]

corpus = "/var/lib/buster-9700x/corpora/preprocessor-391e729af658"
sql_args = [
    "-c",
    "--predefines", f"{corpus}/provenance/gnu17-pinned-predefines.txt", "--clang-features",
    "--target=x86_64-linux-gnu", "-march=znver5", "-std=gnu17", "-nostdinc",
    "-isystem", f"{corpus}/headers/usr/lib/clang/23/include",
    "-isystem", f"{corpus}/headers/usr/local/include",
    "-isystem", f"{corpus}/headers/usr/include",
    "-DSQLITE_OMIT_LOAD_EXTENSION", "-DSQLITE_THREADSAFE=0",
    "-DSQLITE_ENABLE_MEMSYS5", "-DSQLITE_ENABLE_RTREE",
    f"-I{corpus}/sqlite", f"{corpus}/sqlite/sqlite3.c", "-o", f"{shm}/sql.o"
]

rad_dir = "/home/david/buster-fast-bench/tape-9700x-codex-YQxyEjQG/freeze/raddebugger/build"
out = subprocess.check_output(
    ["bash", "-c", f"cd {rad_dir} && source ../../options.sh && printf '%s\\0' \"${{rad_flags[@]}}\" && printf '===UNITS===\\0' && printf '%s\\0' \"${{rad_units[@]}}\""]
)
parts = out.split(b"===UNITS===\0")
rad_flags = [x.decode() for x in parts[0].split(b"\0") if x]
rad_units = [x.decode() for x in parts[1].split(b"\0") if x]

def run_ms(cmd, cwd=None):
    t0 = time.perf_counter_ns()
    subprocess.run(["taskset", "-c", "2"] + cmd, cwd=cwd, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, check=True)
    return (time.perf_counter_ns() - t0) / 1e6

def summarize(title, res, mb):
    print(f"=== {title} ===")
    m_meds, f_meds = [], []
    for s in shifts:
        mm = statistics.median(res[f"main-{s}"])
        fm = statistics.median(res[f"final-{s}"])
        m_meds.append(mm)
        f_meds.append(fm)
        print(f"  shift {s:>4s}: main={mm:7.3f} ms  final={fm:7.3f} ms  delta={(fm-mm)/mm*100:+6.2f}%")
    m_all = statistics.median(m_meds)
    f_all = statistics.median(f_meds)
    m_span = (max(m_meds) - min(m_meds)) / m_all * 100.0
    f_span = (max(f_meds) - min(f_meds)) / f_all * 100.0
    print(f"  MEDIAN-OF-3: main={m_all:7.3f} ms [{min(m_meds):.3f}..{max(m_meds):.3f}, span {m_span:.2f}%]  final={f_all:7.3f} ms [{min(f_meds):.3f}..{max(f_meds):.3f}, span {f_span:.2f}%]  delta={(f_all-m_all)/m_all*100:+6.2f}%  ({mb/m_all:.2f} -> {mb/f_all:.2f} GB/s)")

# 1. SQLite (1 warmup + 9 interleaved)
for _, b in bins: run_ms([b] + sql_args)
sql_res = {k: [] for k, _ in bins}
for r in range(9):
    seq = bins if r % 2 == 0 else list(reversed(bins))
    for k, b in seq: sql_res[k].append(run_ms([b] + sql_args))
summarize("SQLite (sqlite3.c, 9.51 MB)", sql_res, 9.507)

# 2. RAD Debugger 5 units (1 warmup + 3 interleaved)
for _, b in bins:
    for u in rad_units: run_ms([b, *rad_flags, f"../src/{u}.c", "-o", f"{shm}/rad.o"], cwd=rad_dir)
rad_tot = {k: [] for k, _ in bins}
rad_main = {k: [] for k, _ in bins}
for r in range(3):
    seq = bins if r % 2 == 0 else list(reversed(bins))
    for k, b in seq:
        s = 0.0
        for u in rad_units:
            dt = run_ms([b, *rad_flags, f"../src/{u}.c", "-o", f"{shm}/rad.o"], cwd=rad_dir)
            s += dt
            if u.endswith("raddbg_main"): rad_main[k].append(dt)
        rad_tot[k].append(s)
summarize("RAD Debugger 5-unit total (74.20 MB)", rad_tot, 74.20)
summarize("RAD raddbg_main alone", rad_main, 34.45)

# 3. Lua --lanes 1 (1 warmup + 7 interleaved)
lua_out = f"{shm}/lua"; os.makedirs(lua_out, exist_ok=True)
for _, b in bins: run_ms([b] + lua_args, cwd=lua_out)
lua_res = {k: [] for k, _ in bins}
for r in range(7):
    seq = bins if r % 2 == 0 else list(reversed(bins))
    for k, b in seq: lua_res[k].append(run_ms([b] + lua_args, cwd=lua_out))
summarize("Lua 5.4.8 --lanes 1 (33 units, 13.81 MB)", lua_res, 13.81)

# 4. musl --lanes 1 (1 warmup + 3 interleaved)
musl_out = f"{shm}/musl"; os.makedirs(musl_out, exist_ok=True)
for _, b in bins: run_ms([b] + musl_args, cwd=musl_out)
musl_res = {k: [] for k, _ in bins}
for r in range(3):
    seq = bins if r % 2 == 0 else list(reversed(bins))
    for k, b in seq: musl_res[k].append(run_ms([b] + musl_args, cwd=musl_out))
summarize("musl 1.2.5 --lanes 1 (1336 units, 72.75 MB)", musl_res, 72.75)
