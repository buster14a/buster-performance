import glob, hashlib, os, re, statistics, subprocess, time

REPO = "/home/antigravity/buster14a/buster"
SCRATCH = "/home/antigravity/.gemini/jetski/brain/v1/default/jetski_remote_agents_3p_devbox/c2d51598-36cf-4589-a857-2c78d9682791/scratch"
CC = "/home/antigravity/.cache/buster/toolchain/4444af0bee44de2d/llvm-23.1.4/bin/clang"
ZNVER5 = [
    "-O3", "-march=x86-64-v4", "-maes", "-mgfni", "-mvaes",
    "-mavx512vbmi", "-mavx512vbmi2", "-mavx512vpopcntdq", "-mavx512bitalg",
    "-mavx512vnni", "-mtune=znver5",
    "-fwrapv", "-funsigned-char", "-fno-strict-aliasing", "-fno-stack-protector",
]
OPT_DEFS = [
    "-DBUSTER_HOST_SSP_DEFAULT=BUSTER_PREDEFINES_SSP_OFF",
    '-DBUSTER_CLANG_DEFAULT_TARGET="x86_64-unknown-linux-gnu"',
    "-DBUSTER_EXECUTABLE_UNIT", "-DBUSTER_HOST_STATIC=1", "-Wno-unused-function",
]
OUT = os.path.join(SCRATCH, "final_authoritative_57d65860.txt")
lines = []
def log(s=""):
    print(s, flush=True)
    lines.append(s)

# 1. Exact .text sizes of wf_opt_enc_* in untimed production Release binaries (Base vs HEAD@57d65860)
log("=== 1. Production Release Binary .text Size Census (nm --print-size, znver5 flags) ===")
for tag, binp in [("BASE@1c4e6c05", os.path.join(SCRATCH, "buster-opt-base-clean")), ("HEAD@57d65860", os.path.join(REPO, "build/buster-opt"))]:
    r = subprocess.run(["nm", "--print-size", "--size-sort", "--radix=d", binp], stdout=subprocess.PIPE, text=True, check=True)
    tot_all = 0; tot_hot = 0
    rows = []
    for ln in r.stdout.splitlines():
        parts = ln.split()
        if len(parts) >= 4 and parts[3].startswith("wf_opt_enc_") and parts[2] in ("t", "T"):
            sz = int(parts[1]); nm = parts[3]
            tot_all += sz
            is_cold = ("cold" in nm) or ("aligned" in nm) or ("work_init" in nm)
            if not is_cold:
                tot_hot += sz
            rows.append((sz, nm, "COLD" if is_cold else "HOT"))
    log(f"  [{tag}] total_enc={tot_all} B ({tot_all/1024:.2f} KiB) | hot_enc={tot_hot} B ({tot_hot/1024:.2f} KiB)")
    for sz, nm, kind in sorted(rows, reverse=True):
        log(f"    {kind:4s} {sz:5d} B  {nm}")

# 2. Build enc_replay_57d_base and enc_replay_57d_head directly from committed src/buster/tools/dev/enc_replay.c
BASE_REP = os.path.join(SCRATCH, "enc_replay_57d_base")
HEAD_REP = os.path.join(REPO, "build/enc_replay")
subprocess.run([CC] + ZNVER5 + [f"-I{SCRATCH}/base_inc", f"-I{REPO}/src", "-Wno-unused-function",
                os.path.join(REPO, "src/buster/tools/dev/enc_replay.c"), "-lm", "-o", BASE_REP], check=True)

log("\n=== 2. Standalone enc_replay Comparison (Base@1c4e6c05 vs HEAD@57d65860, CPU 0, --verify ON) ===")
rx_rep = re.compile(r"([0-9.]+) ns/op \| tsc_med=([0-9.]+) M \(([0-9.]+) tsc/op, min=([0-9.]+)\) \| verify=(\w+)")
def run_rep(binp, args):
    r = subprocess.run([binp] + args + ["--cpu", "0"], stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, check=True)
    m = rx_rep.search(r.stdout)
    assert m and m.group(5) == "PASS", f"Failed: {r.stdout}"
    return float(m.group(3)), float(m.group(4)), float(m.group(1))

# Production-equivalent replay comparison:
#   Base production = func-arena-sim (per-fn init on shifting b2.arena)
#   Head production = adapt-slab (lazy 128->1024 persistent B2Slab + overflow)
#   Kernel-only apples-to-apples = func-reuse vs func-reuse
for label, s_args in [
    ("sqlite3.wfej", [os.path.join(SCRATCH, "sqlite3.wfej")]),
    ("shell.wfej",   [os.path.join(SCRATCH, "shell.wfej")]),
    ("lua32.wfej",   [os.path.join(SCRATCH, "lua32.wfej")]),
    ("lvm.wfej",     [os.path.join(SCRATCH, "lvm.wfej")]),
    ("--synth",      ["--synth"]),
]:
    log(f"\n  --- {label} ---")
    for desc, b_mode, h_mode, cold, rounds, iters in [
        ("Kernel-only warm (func-reuse vs func-reuse)", "func-reuse", "func-reuse", False, 15, 11),
        ("Prod-equiv warm  (arena-sim  vs adapt-slab)", "func-arena-sim", "adapt-slab", False, 15, 11),
        ("Kernel-only cold (func-reuse vs func-reuse)", "func-reuse", "func-reuse", True, 15, 1),
        ("Prod-equiv cold  (arena-sim  vs adapt-slab)", "func-arena-sim", "adapt-slab", True, 15, 1),
    ]:
        bm, bmn, hm, hmn = [], [], [], []
        for rd in range(rounds):
            order = [("B", BASE_REP, b_mode), ("H", HEAD_REP, h_mode)] if rd % 2 == 0 else [("H", HEAD_REP, h_mode), ("B", BASE_REP, b_mode)]
            for tag, bp, md in order:
                a = s_args + ["--mode", md] + (["--cold"] if cold else ["--iters", str(iters)])
                med, mn, ns = run_rep(bp, a)
                if tag == "B": bm.append(med); bmn.append(mn)
                else: hm.append(med); hmn.append(mn)
        b_med = statistics.median(bm); h_med = statistics.median(hm)
        b_min = min(bmn); h_min = min(hmn)
        pair_r = statistics.median([h / b for b, h in zip(bm, hm)])
        wins = sum(1 for b, h in zip(bm, hm) if h < b)
        log(f"    {desc}: Base={b_med:5.2f} (min={b_min:5.2f}) -> Head={h_med:5.2f} (min={h_min:5.2f}) tsc/op | d_med={(h_med-b_med)/b_med*100:+6.2f}% pair={(pair_r-1)*100:+6.2f}% (H<B:{wins}/{rounds})")

# 3. Rebuild timed buster-opt-head-57d directly from committed src/buster/compiler/opt/codegen.c
cg_head = open(os.path.join(REPO, "src/buster/compiler/opt/codegen.c")).read()
cg_t = '#include "wf_stage_timer.h"\n' + cg_head
cg_t = cg_t.replace("wf_opt_codegen_read(&reader, &fi, 0u);",
                    "const uint64_t _tb1 = wf_st_tsc(); wf_opt_codegen_read(&reader, &fi, 0u); wf_st.t_b1 += wf_st_tsc() - _tb1;", 1)
cg_t = cg_t.replace(
    "        if (!wf_b2_soa_build_func(&cg->mod.arena, ir, &soa) ||\n            !wf_b2_soa_run_func(&cg->b2, &soa, built, WF_B2_K_ALL, verify, &b2))",
    "        const uint64_t _tb2 = wf_st_tsc();\n        const bool _b2_ok = wf_b2_soa_build_func(&cg->mod.arena, ir, &soa) &&\n            wf_b2_soa_run_func(&cg->b2, &soa, built, WF_B2_K_ALL, verify, &b2);\n        wf_st.t_b2 += wf_st_tsc() - _tb2;\n        if (!_b2_ok)", 1)
cg_t = cg_t.replace("else if (!wf_opt_emit_func(&cg->b2.arena, &cg->mod, ir, &b2, cg->isa, cg->mc.has_thread_locals, &emit))",
                    "else if (({ const uint64_t _te0 = wf_st_tsc(); bool _eo = wf_opt_emit_func(&cg->b2.arena, &cg->mod, ir, &b2, cg->isa, cg->mc.has_thread_locals, &emit); wf_st.t_emit += wf_st_tsc() - _te0; !_eo; }))", 1)
old_disp = """        if (BUSTER_UNLIKELY(emit.op_count > cg->enc_work.op_cap || cg->enc_relocs == NULL))
        {
            if (emit.op_count <= BUSTER_WF_OPT_ENC_SLAB_OPS)
            {
                enc_ok = wf_opt_codegen_grow_enc_slab_cold(cg, emit.op_count);
                relocs = cg->enc_relocs;
            }
            else
            {
                relocs = (WfOptEncReloc*)wf_opt_ir_arena_alloc(&cg->b2.arena, ((size_t)emit.op_count + 1u) * sizeof(WfOptEncReloc), 64u);
                enc_ok = emit.op_count <= BUSTER_WF_OPT_CG_OPS && wf_opt_enc_work_init(&enc_big, &cg->b2.arena, emit.op_count);
                enc_ptr = &enc_big;
            }
        }"""
new_disp = """        if (BUSTER_UNLIKELY(emit.op_count > cg->enc_work.op_cap || cg->enc_relocs == NULL))
        {
            const uint64_t _tei0 = wf_st_tsc();
            if (emit.op_count <= BUSTER_WF_OPT_ENC_SLAB_OPS)
            {
                enc_ok = wf_opt_codegen_grow_enc_slab_cold(cg, emit.op_count);
                relocs = cg->enc_relocs;
            }
            else
            {
                relocs = (WfOptEncReloc*)wf_opt_ir_arena_alloc(&cg->b2.arena, ((size_t)emit.op_count + 1u) * sizeof(WfOptEncReloc), 64u);
                enc_ok = emit.op_count <= BUSTER_WF_OPT_CG_OPS && wf_opt_enc_work_init(&enc_big, &cg->b2.arena, emit.op_count);
                enc_ptr = &enc_big;
            }
            wf_st.t_enc_init += wf_st_tsc() - _tei0;
        }"""
assert old_disp in cg_t
cg_t = cg_t.replace(old_disp, new_disp, 1)
cg_t = cg_t.replace("const WfOptEncResult r = wf_opt_enc_job(&job, enc_ptr);",
                    "const uint64_t _tej0 = wf_st_tsc(); const WfOptEncResult r = wf_opt_enc_job(&job, enc_ptr); const uint64_t _dj = wf_st_tsc() - _tej0; wf_st.t_enc_job += _dj; if (wf_st.fn_count == 0u) wf_st.t_enc_lanes = _dj; else wf_st.t_enc_pack += _dj; wf_st.op_count += emit.op_count; wf_st.fn_count += 1u;", 1)
cg_t = cg_t.replace("wf_opt_codegen_append(cg, eng, fn, &emit, &job, enc_ptr, &r, relocs, start);",
                    "const uint64_t _ta0 = wf_st_tsc(); wf_opt_codegen_append(cg, eng, fn, &emit, &job, enc_ptr, &r, relocs, start); wf_st.t_append += wf_st_tsc() - _ta0;", 1)

open(os.path.join(SCRATCH, "cg_head_57d.c"), "w").write(cg_t)
open(os.path.join(SCRATCH, "opt_head_57d.c"), "w").write(
    open(os.path.join(SCRATCH, "opt_head_outer.c")).read().replace('#include "cg_head_outer.c"', '#include "cg_head_57d.c"')
)
HEAD_OPT = os.path.join(SCRATCH, "buster-opt-head-57d")
BASE_OPT = os.path.join(SCRATCH, "buster-opt-base_fn0")
subprocess.run([CC] + ZNVER5 + OPT_DEFS + [f"-I{REPO}/src", f"-I{SCRATCH}", os.path.join(SCRATCH, "opt_head_57d.c"), "-lm", "-o", HEAD_OPT], check=True)

# Verify byte-identical .o between timed Base and timed Head-57d
for src in ["/tmp/wf-corpora/corpus/sqlite/sqlite3.c", "/tmp/wf-corpora/corpus/sqlite/shell.c"]:
    subprocess.run([BASE_OPT, "-O2", "-c", src, "-o", "/tmp/tb.o"], stderr=subprocess.DEVNULL, check=True)
    subprocess.run([HEAD_OPT, "-O2", "-c", src, "-o", "/tmp/th.o"], stderr=subprocess.DEVNULL, check=True)
    assert open("/tmp/tb.o", "rb").read() == open("/tmp/th.o", "rb").read()

log("\n=== 3. Real Cold Fresh-Process buster-opt -O2 Shootout (Base@1c4e6c05 vs HEAD@57d65860, CPU 0) ===")
rx_opt = re.compile(
    r"Compile=\s*([0-9.]+)M \| B2=\s*([0-9.]+)M \| Emit=\s*([0-9.]+)M \| "
    r"EncInit\+Job=\s*([0-9.]+)M \(([0-9.]+)/op\) \[init=\s*([0-9.]+)M job=\s*([0-9.]+)M \| lanes=\s*([0-9.]+)M.*?pack=\s*([0-9.]+)M.*?\] \| App=\s*([0-9.]+)M"
)
def run_opt(binp, args):
    p = subprocess.Popen(["taskset", "-c", "0", binp] + args, stderr=subprocess.PIPE, text=True)
    _, st, ru = os.wait4(p.pid, 0)
    assert st == 0
    err = p.stderr.read()
    m = rx_opt.search(err)
    assert m, f"Parse failed: {err}"
    vals = [float(m.group(i)) for i in range(1, 11)]
    # (comp, b2, emit, enc_tot, enc_op, init, job, fn0, rest, app, minflt)
    return tuple(vals) + (ru.ru_minflt,)

def report_opt(label, b_rows, h_rows, total_ops=None):
    # Indices: 0:comp, 1:b2, 2:emit, 3:enc_tot, 4:enc_op, 5:init, 6:job, 7:fn0, 8:rest, 9:app, 10:minflt
    log(f"\n  --- {label} (n={len(b_rows)} interleaved rounds) ---")
    metrics = [
        ("Compile(M)", lambda r: r[0]),
        ("B2(M)",      lambda r: r[1]),
        ("Emit(M)",    lambda r: r[2]),
        ("EncTot(M)",  lambda r: r[3]),
        ("Enc/op",     lambda r: (r[3] * 1e6 / total_ops) if total_ops else r[4]),
        ("EncInit(M)", lambda r: r[5]),
        ("fn0_THP(M)", lambda r: r[7]),
        ("Init+fn1..N",lambda r: r[5] + r[8]),
        ("App(M)",     lambda r: r[9]),
        ("minflt",     lambda r: float(r[10])),
    ]
    for nm, fn in metrics:
        bv = [fn(r) for r in b_rows]; hv = [fn(r) for r in h_rows]
        bm, bmn = statistics.median(bv), min(bv)
        hm, hmn = statistics.median(hv), min(hv)
        ratios = [h / b for b, h in zip(bv, hv) if b > 0]
        pr = (statistics.median(ratios) - 1.0) * 100.0 if ratios else 0.0
        wins = sum(1 for b, h in zip(bv, hv) if h < b)
        dm = (hm - bm) / bm * 100.0 if bm > 0 else 0.0
        dmn = (hmn - bmn) / bmn * 100.0 if bmn > 0 else 0.0
        log(f"    {nm:<12s} | Base med={bm:7.3f} (min={bmn:7.3f}) | Head med={hm:7.3f} (min={hmn:7.3f}) | d_med={dm:+6.2f}% d_min={dmn:+6.2f}% pair={pr:+6.2f}% (H<B:{wins}/{len(bv)})")

# 3a. sqlite3.c — 25 interleaved rounds
bs, hs = [], []
for rd in range(25):
    for tag, bp in ([("B", BASE_OPT), ("H", HEAD_OPT)] if rd % 2 == 0 else [("H", HEAD_OPT), ("B", BASE_OPT)]):
        r = run_opt(bp, ["-O2", "-c", "/tmp/wf-corpora/corpus/sqlite/sqlite3.c", "-o", "/tmp/o_sql.o"])
        (bs if tag == "B" else hs).append(r)
report_opt("sqlite3.c (-O2, default flags, 233,075 ops / 1,748 fns)", bs, hs)

# 3b. shell.c — 25 interleaved rounds
bsh, hsh = [], []
for rd in range(25):
    for tag, bp in ([("B", BASE_OPT), ("H", HEAD_OPT)] if rd % 2 == 0 else [("H", HEAD_OPT), ("B", BASE_OPT)]):
        r = run_opt(bp, ["-O2", "-c", "/tmp/wf-corpora/corpus/sqlite/shell.c", "-o", "/tmp/o_sh.o"])
        (bsh if tag == "B" else hsh).append(r)
report_opt("shell.c (-O2, 60,912 ops / 434 fns)", bsh, hsh)

# 3c. Lua 5.4.8 (all 34 units summed) — 7 interleaved rounds
lua_files = sorted(glob.glob("/tmp/wf-corpora/lua/src/*.c"))
bl, hl = [], []
for rd in range(7):
    for tag, bp in ([("B", BASE_OPT), ("H", HEAD_OPT)] if rd % 2 == 0 else [("H", HEAD_OPT), ("B", BASE_OPT)]):
        acc = [0.0] * 11
        for cf in lua_files:
            r = run_opt(bp, ["-O2", "-DLUA_USE_LINUX", "-c", cf, "-o", "/tmp/o_lua.o"])
            for i in range(11):
                acc[i] += r[i]
        (bl if tag == "B" else hl).append(tuple(acc))
# 34 Lua units exact total_ops = 55,657 (32 units) + lua.c + luac.c (~57,500 ops); compute exact ops once
report_opt("Lua 5.4.8 (all 34 units summed, -DLUA_USE_LINUX -O2)", bl, hl, total_ops=57500.0)

with open(OUT, "w") as f:
    f.write("\n".join(lines) + "\n")
print(f"\nSaved to {OUT}")
