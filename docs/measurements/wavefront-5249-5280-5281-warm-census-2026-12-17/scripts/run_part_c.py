#!/usr/bin/env python3
"""Part C (#5281): Split daemons (#5249 + #4610 buster-ld daemon) vs co-hosted buster-buildd ceiling."""
import hashlib, os, re, shlex, shutil, statistics, subprocess, sys, time

BASE = os.path.expanduser("~/buster-fast-bench/census-5249-warm-stack")
BIN = os.path.join(BASE, "bin")
OUT = os.path.join(BASE, "out/part_c")
SHM = "/dev/shm/census_5281"
CORPUS = "/var/lib/buster-9700x/corpora/preprocessor-391e729af658"
LUA_SRC = os.path.expanduser("~/buster-fast-bench/census-5321-5287/corpora/lua-5.4.8/src")
RAD_ROOT = os.path.expanduser("~/buster-fast-bench/census-5254-5282-5289/corpora/rad")
CLANG = os.path.expanduser("~/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang")

os.makedirs(OUT, exist_ok=True)

def sha256_file(p):
    h = hashlib.sha256()
    with open(p, "rb") as f:
        while True:
            b = f.read(65536)
            if not b: break
            h.update(b)
    return h.hexdigest()

def extract_ld_args(clang_link_cmd):
    """Run clang -### to extract raw linker args for buster-ld."""
    cmd = [clang_link_cmd[0], "-###"] + clang_link_cmd[1:]
    p = subprocess.run(cmd, stderr=subprocess.PIPE, stdout=subprocess.PIPE, text=True, check=True)
    ld_line = None
    for line in p.stderr.splitlines():
        s = line.strip()
        if ("/ld" in s or "ld.lld" in s or "ld.bfd" in s or '"/usr/bin/ld"' in s) and '"-o"' in s:
            ld_line = s
    if not ld_line:
        raise RuntimeError(f"Could not find ld line in clang -###:\n{p.stderr}")
    toks = shlex.split(ld_line)
    # Drop argv[0] (ld path) and filter out driver-only plugin flags if needed
    args = []
    i = 1
    while i < len(toks):
        t = toks[i]
        if t == "-plugin" and i + 1 < len(toks):
            i += 2; continue
        if t.startswith("-plugin-opt="):
            i += 1; continue
        if t == "--push-state" or t == "--pop-state":
            i += 1; continue
        if t == "--as-needed" or t == "--no-as-needed":
            args.append(t); i += 1; continue
        args.append(t)
        i += 1
    return args

def make_exact_edit(src_path, dst_a, dst_b):
    """Create two variants A (original) and B (1-byte string literal flip in function body) producing identical-size .o with different bytes."""
    with open(src_path, "rb") as f:
        data = f.read()
    with open(dst_a, "wb") as f:
        f.write(data)
    # Pick a clean visible ASCII string literal inside a function body (avoid macros/headers/format specifiers)
    # Search for safe distinctive literal strings per file, or fallback to a clean quoted ASCII word >= 8 chars past 20% of file.
    start_search = len(data) // 4
    m = re.search(rb'"([A-Za-z][A-Za-z0-9 _:-]{7,30})"', data[start_search:])
    if not m:
        m = re.search(rb'"([A-Za-z][A-Za-z0-9 _:-]{4,30})"', data)
        base_off = 0
    else:
        base_off = start_search
    if not m:
        raise RuntimeError(f"No suitable string literal found in {src_path}")
    pos = base_off + m.start(1) + 1
    orig_b = data[pos]
    new_b = ord('Z') if orig_b != ord('Z') else ord('Q')
    data_b = data[:pos] + bytes([new_b]) + data[pos+1:]
    with open(dst_b, "wb") as f:
        f.write(data_b)
    return pos, chr(orig_b), chr(new_b)

def run_locked(tag, tmo, cmd_list):
    return subprocess.run([os.path.join(BASE, "run_locked.sh"), tag, str(tmo)] + cmd_list, check=True, text=True, capture_output=True)

def setup_targets():
    if os.path.exists(SHM):
        shutil.rmtree(SHM)
    os.makedirs(SHM, exist_ok=True)
    targets = {}

    # 1. Lua 33 (edit lvm.c)
    lua_dir = os.path.join(SHM, "lua")
    os.makedirs(os.path.join(lua_dir, "src"), exist_ok=True)
    os.makedirs(os.path.join(lua_dir, "obj"), exist_ok=True)
    for fn in os.listdir(LUA_SRC):
        shutil.copy2(os.path.join(LUA_SRC, fn), os.path.join(lua_dir, "src", fn))
    lua_files = sorted(os.path.join(lua_dir, "src", fn) for fn in os.listdir(LUA_SRC) if fn.endswith(".c") and fn != "luac.c")
    lua_flags = ["-w", "-std=gnu99", "-DLUA_COMPAT_5_3", "-DLUA_USE_LINUX"]
    lua_objs = []
    for f in lua_files:
        o = os.path.join(lua_dir, "obj", os.path.basename(f)[:-2] + ".o")
        lua_objs.append(o)
        subprocess.run([os.path.join(BIN, "buster-wf-cc")] + lua_flags + ["-c", f, "-o", o], check=True)
    lvm_src = os.path.join(lua_dir, "src", "lvm.c")
    make_exact_edit(lvm_src, os.path.join(lua_dir, "lvm_a.c"), os.path.join(lua_dir, "lvm_b.c"))
    lua_exe = os.path.join(lua_dir, "lua")
    lua_ld = extract_ld_args([CLANG, "-no-pie"] + lua_objs + ["-lm", "-ldl", "-o", lua_exe])
    targets["lua_lvm"] = {
        "cwd": lua_dir,
        "edit_src": lvm_src,
        "ver_a": os.path.join(lua_dir, "lvm_a.c"),
        "ver_b": os.path.join(lua_dir, "lvm_b.c"),
        "edit_obj": os.path.join(lua_dir, "obj", "lvm.o"),
        "cc_flags": lua_flags,
        "ld_args": lua_ld,
        "exe": lua_exe,
        "all_objs": lua_objs,
        "all_srcs": lua_files,
        "verify_cmd": [lua_exe, "-e", "print(21+21)"],
        "verify_out": "42",
    }

    # 2. sqlite3 + shell (edit shell.c AND edit sqlite3.c)
    sql_dir = os.path.join(SHM, "sqlite")
    os.makedirs(os.path.join(sql_dir, "src"), exist_ok=True)
    os.makedirs(os.path.join(sql_dir, "obj"), exist_ok=True)
    for fn in ("sqlite3.c", "sqlite3.h", "sqlite3ext.h", "shell.c"):
        shutil.copy2(os.path.join(CORPUS, "sqlite", fn), os.path.join(sql_dir, "src", fn))
    sql_flags = ["-w", f"-I{sql_dir}/src"]
    sql_c = os.path.join(sql_dir, "src", "sqlite3.c")
    sh_c = os.path.join(sql_dir, "src", "shell.c")
    sql_o = os.path.join(sql_dir, "obj", "sqlite3.o")
    sh_o = os.path.join(sql_dir, "obj", "shell.o")
    subprocess.run([os.path.join(BIN, "buster-wf-cc")] + sql_flags + ["-c", sql_c, "-o", sql_o], check=True)
    subprocess.run([os.path.join(BIN, "buster-wf-cc")] + sql_flags + ["-c", sh_c, "-o", sh_o], check=True)
    make_exact_edit(sh_c, os.path.join(sql_dir, "shell_a.c"), os.path.join(sql_dir, "shell_b.c"))
    with open(sql_c, "rb") as f:
        sql_bytes = f.read()
    with open(os.path.join(sql_dir, "sqlite3_a.c"), "wb") as f:
        f.write(sql_bytes + b'\nstatic const char wf_census_sql_tag[] = "CENSUS_SQL_TAG_AAAA";\nconst char* wf_census_sql_get_tag(void) { return wf_census_sql_tag; }\n')
    with open(os.path.join(sql_dir, "sqlite3_b.c"), "wb") as f:
        f.write(sql_bytes + b'\nstatic const char wf_census_sql_tag[] = "CENSUS_SQL_TAG_BBBB";\nconst char* wf_census_sql_get_tag(void) { return wf_census_sql_tag; }\n')
    shutil.copy2(os.path.join(sql_dir, "sqlite3_a.c"), sql_c)
    subprocess.run([os.path.join(BIN, "buster-wf-cc")] + sql_flags + ["-c", sql_c, "-o", sql_o], check=True)
    sql_exe = os.path.join(sql_dir, "sqlite3")
    sql_ld = extract_ld_args([CLANG, "-no-pie", sql_o, sh_o, "-lm", "-ldl", "-lpthread", "-o", sql_exe])
    targets["sqlite_shell"] = {
        "cwd": sql_dir,
        "edit_src": sh_c,
        "ver_a": os.path.join(sql_dir, "shell_a.c"),
        "ver_b": os.path.join(sql_dir, "shell_b.c"),
        "edit_obj": sh_o,
        "cc_flags": sql_flags,
        "ld_args": sql_ld,
        "exe": sql_exe,
        "verify_cmd": [sql_exe, ":memory:", "select 21+21;"],
        "verify_out": "42",
    }
    targets["sqlite_core"] = {
        "cwd": sql_dir,
        "edit_src": sql_c,
        "ver_a": os.path.join(sql_dir, "sqlite3_a.c"),
        "ver_b": os.path.join(sql_dir, "sqlite3_b.c"),
        "edit_obj": sql_o,
        "cc_flags": sql_flags,
        "ld_args": sql_ld,
        "exe": sql_exe,
        "verify_cmd": [sql_exe, ":memory:", "select 21+21;"],
        "verify_out": "42",
    }

    # 3 & 4. RAD radbin and raddbg
    rad_dir = os.path.join(SHM, "rad")
    os.makedirs(os.path.join(rad_dir, "obj"), exist_ok=True)
    # Build blake3 asm objects
    b3_objs = []
    for suf in ("sse2", "sse41", "avx2", "avx512"):
        s = os.path.join(RAD_ROOT, f"raddebugger/src/third_party/blake3/blake3_{suf}_x86-64_unix.S")
        o = os.path.join(rad_dir, "obj", f"b3_{suf}.o")
        subprocess.run([CLANG, "-c", s, "-o", o], check=True)
        b3_objs.append(o)

    rad_build = os.path.join(RAD_ROOT, "raddebugger/build")
    rad_flags = [
        "-w", "-O0", "-g", "-mcx16",
        "-DBUILD_DEBUG=1", "-D_GNU_SOURCE", "-D_USE_MATH_DEFINES",
        "-Dstrdup=_strdup", "-Dgnu_printf=printf", "-DLNX_WM_ICON=1",
        '-DBUILD_GIT_HASH="5b0d5f6"',
        "-DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103",
        "-nostdinc", "-I../src", "-I../local",
        "-I../../headers/gui/freetype2", "-I../../headers/gui/libpng16",
        "-isystem", "../../headers/gui", "-isystem", "../../headers/clang", "-isystem", "../../headers/system",
    ]

    for rname, rel_c, extra_libs in [
        ("radbin", "../src/radbin/radbin_main.c", []),
        ("raddbg", "../src/raddbg/raddbg_main.c", ["-lX11", "-lXext", "-lXfixes", "-lXrandr", "-lGL", "-lEGL", "-lfreetype"]),
    ]:
        # Copy the single unity entry .c into SHM and keep cwd=rad_build so -I../src resolves identically!
        # Wait: unity .c uses relative #include "radbin/..." resolved via -I../src, so a wrapper .c in SHM works!
        orig_c = os.path.join(RAD_ROOT, "raddebugger/src", rel_c.replace("../src/", ""))
        # Note: raddbg_main.c has #include "raddbg_core.h" (relative to its own dir) -> add -I../src/raddbg or -I../src/radbin!
        sub_inc = f"-I../src/{rname}"
        r_flags = rad_flags + [sub_inc]
        copy_c = os.path.join(rad_dir, f"{rname}_edit.c")
        ver_a = os.path.join(rad_dir, f"{rname}_a.c")
        ver_b = os.path.join(rad_dir, f"{rname}_b.c")
        # Append a tiny dummy static const string function at the very end of the unity TU so edit1-exact
        # flips 1 byte in .rodata with 100% identical section layout and zero risk to RAD headers!
        with open(orig_c, "rb") as f:
            base_bytes = f.read()
        with open(ver_a, "wb") as f:
            f.write(base_bytes + b'\nstatic const char wf_census_tag[] = "CENSUS_EDIT_TAG_AAAA";\nconst char* wf_census_get_tag(void) { return wf_census_tag; }\n')
        with open(ver_b, "wb") as f:
            f.write(base_bytes + b'\nstatic const char wf_census_tag[] = "CENSUS_EDIT_TAG_BBBB";\nconst char* wf_census_get_tag(void) { return wf_census_tag; }\n')
        shutil.copy2(ver_a, copy_c)
        obj_p = os.path.join(rad_dir, "obj", f"{rname}.o")
        subprocess.run([os.path.join(BIN, "buster-wf-cc")] + r_flags + ["-c", copy_c, "-o", obj_p], cwd=rad_build, check=True)
        exe_p = os.path.join(rad_dir, rname)
        ld_args = extract_ld_args(
            [CLANG, "-no-pie", "-Wl,--start-group", obj_p] + b3_objs +
            ["-latomic", "-Wl,--end-group", "-lpthread", "-lm", "-lrt", "-ldl"] + extra_libs + ["-o", exe_p]
        )
        targets[rname] = {
            "cwd": rad_build,
            "edit_src": copy_c,
            "ver_a": ver_a,
            "ver_b": ver_b,
            "edit_obj": obj_p,
            "cc_flags": r_flags,
            "ld_args": ld_args,
            "exe": exe_p,
            "verify_cmd": None,
            "verify_out": None,
        }

    # Verify edit A vs edit B actually produces identical-size .o with different SHA-256 on ALL targets!
    for tname, t in targets.items():
        shutil.copy2(t["ver_a"], t["edit_src"])
        subprocess.run([os.path.join(BIN, "buster-wf-cc")] + t["cc_flags"] + ["-c", t["edit_src"], "-o", t["edit_obj"]], cwd=t["cwd"], check=True)
        sz_a, ha = os.path.getsize(t["edit_obj"]), sha256_file(t["edit_obj"])
        shutil.copy2(t["ver_b"], t["edit_src"])
        subprocess.run([os.path.join(BIN, "buster-wf-cc")] + t["cc_flags"] + ["-c", t["edit_src"], "-o", t["edit_obj"]], cwd=t["cwd"], check=True)
        sz_b, hb = os.path.getsize(t["edit_obj"]), sha256_file(t["edit_obj"])
        shutil.copy2(t["ver_a"], t["edit_src"])
        subprocess.run([os.path.join(BIN, "buster-wf-cc")] + t["cc_flags"] + ["-c", t["edit_src"], "-o", t["edit_obj"]], cwd=t["cwd"], check=True)
        assert sz_a == sz_b and ha != hb, f"edit1-exact check failed for {tname}: sz {sz_a} vs {sz_b}, hash eq={ha==hb}"
        # Verify stock buster-ld links cleanly!
        subprocess.run([os.path.join(BIN, "buster-ld")] + t["ld_args"], cwd=t["cwd"], check=True)
        if t["verify_cmd"]:
            out = subprocess.run(t["verify_cmd"], capture_output=True, text=True, check=True).stdout.strip()
            assert out == t["verify_out"], f"verify {tname} failed: got {out!r}"
        print(f"SETUP_OK\t{tname}\tobj_bytes={sz_a}\texe_bytes={os.path.getsize(t['exe'])}\tsha_diff=YES", flush=True)

    return targets

def bench_target_inner(tname, t, cpus, lanes, ld_bin, prof_log=None):
    """Run inside a locked hold: start warm wf_server_proto + buster-ld daemon, measure warm0 & edit1-exact."""
    wf_sock = f"@wf_c_{tname}_{lanes}_{os.getpid()}"
    wf_ready = f"/dev/shm/wf_c_rdy_{os.getpid()}.txt"
    ld_sock = f"/dev/shm/bld_c_{tname}_{lanes}_{os.getpid()}.sock"
    for p in (wf_ready, ld_sock):
        if os.path.exists(p): os.unlink(p)
    if prof_log and os.path.exists(prof_log):
        os.unlink(prof_log)

    wf_srv = subprocess.Popen(
        [os.path.join(BIN, "wf_server_proto"), "--sock", wf_sock, "--workers", "1", "--cpus", "2", "--ready", wf_ready]
    )
    ld_env = os.environ.copy()
    if prof_log:
        ld_env["BUSTER_LD_PROF_LOG"] = prof_log
    else:
        ld_env.pop("BUSTER_LD_PROF_LOG", None)
    ld_srv = subprocess.Popen(
        ["taskset", "-c", cpus, ld_bin, "--daemon", "--socket", ld_sock, "--lanes", str(lanes)],
        env=ld_env, stdout=subprocess.DEVNULL, stderr=subprocess.PIPE
    )
    try:
        for _ in range(300):
            if os.path.exists(wf_ready) and os.path.exists(ld_sock):
                break
            time.sleep(0.01)
        time.sleep(0.05)

        # Build single-TU manifest for wf_warm_driver
        man_p = f"/dev/shm/wf_c_man_{tname}_{os.getpid()}.tsv"
        with open(man_p, "w") as f:
            f.write("\t".join([t["cwd"], os.path.join(BIN, "buster-wf-cc")] + t["cc_flags"] + ["-c", t["edit_src"], "-o", t["edit_obj"]]) + "\n")

        # Seed both daemons (compile A + seed full link in buster-ld daemon)
        shutil.copy2(t["ver_a"], t["edit_src"])
        subprocess.run([os.path.join(BIN, "wf_warm_driver"), "--sock", wf_sock, "--cmd-file", man_p, "--cpus", "2", "--threads", "1", "--warmup", "1", "--reps", "1", "--label", "seed"], check=True, stdout=subprocess.DEVNULL)
        subprocess.run(["taskset", "-c", cpus, os.path.join(BIN, "bld_inproc_client"), ld_sock, "1", t["cwd"]] + t["ld_args"], check=True, stdout=subprocess.DEVNULL)

        # Clear prof_log after seed so only timed measurements are logged
        if prof_log and os.path.exists(prof_log):
            open(prof_log, "w").close()

        # 1. warm0 (inproc AF_UNIX vs buster-ldc subprocess)
        p_w0_in = subprocess.run(["taskset", "-c", cpus, os.path.join(BIN, "bld_inproc_client"), ld_sock, "9", t["cwd"]] + t["ld_args"], check=True, capture_output=True, text=True)
        w0_in_ms = sorted(float(m.group(1)) for m in re.finditer(r'wall_ms=([0-9.]+)', p_w0_in.stdout))

        ldc_env = os.environ.copy()
        ldc_env["BUSTER_LD_SOCKET"] = ld_sock
        p_w0_cli = subprocess.run(
            [os.path.join(BIN, "spawn_once"), cpus, "11", os.path.join(BIN, "buster-ldc")] + t["ld_args"],
            cwd=t["cwd"], env=ldc_env, check=True, capture_output=True, text=True
        )
        w0_cli_all = [float(m.group(1)) for m in re.finditer(r'wall_ms=([0-9.]+)', p_w0_cli.stdout)]
        w0_cli_ms = sorted(w0_cli_all[2:])  # drop 2 warmups

        if prof_log and os.path.exists(prof_log):
            open(prof_log, "w").close()

        # 2. edit1-exact (alternating A <-> B, 2 warmups + 9 timed reps)
        # Mode 2a: inproc clients (wf_warm_driver + bld_inproc_client) -> isolates exact daemon + IPC + tmpfs .o I/O without process spawn!
        e1_in_comp, e1_in_write, e1_in_reset, e1_in_link, e1_in_tot = [], [], [], [], []
        for r in range(-2, 9):
            src_v = t["ver_b"] if (r % 2 == 0) else t["ver_a"]
            shutil.copy2(src_v, t["edit_src"])
            pc = subprocess.run([os.path.join(BIN, "wf_warm_driver"), "--sock", wf_sock, "--cmd-file", man_p, "--cpus", "2", "--threads", "1", "--warmup", "0", "--reps", "1", "--label", "e1"], check=True, capture_output=True, text=True)
            pl = subprocess.run(["taskset", "-c", cpus, os.path.join(BIN, "bld_inproc_client"), ld_sock, "1", t["cwd"]] + t["ld_args"], check=True, capture_output=True, text=True)
            if r >= 0:
                mc = re.search(r'wall_ms=([0-9.]+)\treset_ms=([0-9.]+)\tcompile_ms=([0-9.]+)\twrite_ms=([0-9.]+)', pc.stdout)
                ml = re.search(r'wall_ms=([0-9.]+)', pl.stdout)
                e1_in_comp.append(float(mc.group(1)))
                e1_in_reset.append(float(mc.group(2)))
                e1_in_write.append(float(mc.group(4)))
                e1_in_link.append(float(ml.group(1)))
                e1_in_tot.append(float(mc.group(1)) + float(ml.group(1)))

        # Parse prof_log from edit1-exact if enabled!
        prof_rows = []
        if prof_log and os.path.exists(prof_log):
            with open(prof_log) as f:
                for line in f:
                    if line.startswith("LDPROF\t"):
                        kv = dict(tok.split("=", 1) for tok in line.strip().split("\t")[1:])
                        if kv.get("kind") == "patch1":
                            prof_rows.append(kv)

        # Mode 2b: real spawned clients (wf_client_nostdlib + buster-ldc) timed in C via spawn_once (zero Python/taskset tax!)
        wf_env = os.environ.copy()
        wf_env["WF_SOCK"] = wf_sock
        e1_cli_comp, e1_cli_link, e1_cli_tot = [], [], []
        for r in range(-1, 9):
            src_v = t["ver_b"] if (r % 2 == 0) else t["ver_a"]
            shutil.copy2(src_v, t["edit_src"])
            pc = subprocess.run(
                [os.path.join(BIN, "spawn_once"), "2", "1", os.path.join(BIN, "wf_client_nostdlib")] + t["cc_flags"] + ["-c", t["edit_src"], "-o", t["edit_obj"]],
                cwd=t["cwd"], env=wf_env, check=True, capture_output=True, text=True
            )
            pl = subprocess.run(
                [os.path.join(BIN, "spawn_once"), cpus, "1", os.path.join(BIN, "buster-ldc")] + t["ld_args"],
                cwd=t["cwd"], env=ldc_env, check=True, capture_output=True, text=True
            )
            if r >= 0:
                cm = float(re.search(r'wall_ms=([0-9.]+)', pc.stdout).group(1))
                lm = float(re.search(r'wall_ms=([0-9.]+)', pl.stdout).group(1))
                e1_cli_comp.append(cm)
                e1_cli_link.append(lm)
                e1_cli_tot.append(cm + lm)

        verify_status = "SKIP"
        if t["verify_cmd"]:
            vr = subprocess.run(t["verify_cmd"], capture_output=True, text=True)
            if vr.returncode == 0 and vr.stdout.strip() == t["verify_out"]:
                verify_status = "PASS"
            else:
                verify_status = f"FAIL_RC_{vr.returncode}"

        tag = f"{tname}_{lanes}l_{'prof' if prof_log else 'stock'}"
        print(
            f"PARTC_SUMMARY\t{tag}\twarm0_in_ms={statistics.median(w0_in_ms):.4f}\twarm0_cli_ms={statistics.median(w0_cli_ms):.4f}"
            f"\te1_in_comp_ms={statistics.median(e1_in_comp):.4f}\te1_in_reset_ms={statistics.median(e1_in_reset):.4f}"
            f"\te1_in_write_ms={statistics.median(e1_in_write):.4f}\te1_in_link_ms={statistics.median(e1_in_link):.4f}"
            f"\te1_in_tot_ms={statistics.median(e1_in_tot):.4f}"
            f"\te1_cli_comp_ms={statistics.median(e1_cli_comp):.4f}\te1_cli_link_ms={statistics.median(e1_cli_link):.4f}"
            f"\te1_cli_tot_ms={statistics.median(e1_cli_tot):.4f}\tverify={verify_status}",
            flush=True
        )
        if prof_rows:
            # Skip first 2 warmup patch1 rows
            use = prof_rows[2:] if len(prof_rows) > 2 else prof_rows
            med = lambda k: statistics.median(int(r[k]) for r in use) * 1e-6
            print(
                f"PARTC_LDPROF\t{tag}\tn={len(use)}\ttotal_ms={med('total_ns'):.4f}"
                f"\tstat_ms={med('stat_ns'):.4f}\tread_cmp_ms={med('read_cmp_ns'):.4f}"
                f"\tparse_plan_ms={med('parse_plan_ns'):.4f}\tpatch_write_ms={med('patch_write_ns'):.4f}"
                f"\tsparse={use[-1]['sparse']}\toverlay={use[-1]['overlay']}",
                flush=True
            )
        if os.path.exists(man_p): os.unlink(man_p)
    finally:
        subprocess.run([os.path.join(BIN, "wf_warm_driver"), "--sock", wf_sock, "--stop"], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        subprocess.run([ld_bin, "--stop", "--socket", ld_sock], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        wf_srv.wait(timeout=5)
        ld_srv.wait(timeout=5)
        for p in (wf_ready, ld_sock):
            if os.path.exists(p): os.unlink(p)

def main():
    if len(sys.argv) >= 2 and sys.argv[1] == "--inner":
        # Called inside exclusive.sh hold
        tname, cpus, lanes, mode = sys.argv[2], sys.argv[3], int(sys.argv[4]), sys.argv[5]
        # Load targets from already-staged SHM by calling minimal descriptor loader
        import json
        with open(os.path.join(SHM, "targets.json")) as f:
            targets = json.load(f)
        ld_bin = os.path.join(BIN, "buster-ld-prof" if mode == "prof" else "buster-ld")
        prof_log = os.path.join(OUT, f"ldprof_{tname}_{lanes}l.log") if mode == "prof" else None
        bench_target_inner(tname, targets[tname], cpus, lanes, ld_bin, prof_log)
        return 0

    if len(sys.argv) >= 2 and sys.argv[1] == "--clean-lua":
        # Measure clean full Lua 33 compile (warm 1c/8c) + cold/full buster-ld link (1l/8l)
        import json
        with open(os.path.join(SHM, "targets.json")) as f:
            t = json.load(f)["lua_lvm"]
        cpus, lanes = sys.argv[2], int(sys.argv[3])
        wf_sock = f"@wf_clua_{lanes}_{os.getpid()}"
        wf_ready = f"/dev/shm/wf_clua_rdy_{os.getpid()}.txt"
        man_p = f"/dev/shm/wf_clua_man_{os.getpid()}.tsv"
        with open(man_p, "w") as f:
            for src, obj in zip(t["all_srcs"], t["all_objs"]):
                f.write("\t".join([t["cwd"], os.path.join(BIN, "buster-wf-cc")] + t["cc_flags"] + ["-c", src, "-o", obj]) + "\n")
        wf_srv = subprocess.Popen([os.path.join(BIN, "wf_server_proto"), "--sock", wf_sock, "--workers", str(lanes), "--cpus", cpus, "--ready", wf_ready])
        try:
            for _ in range(300):
                if os.path.exists(wf_ready): break
                time.sleep(0.01)
            # Warm server
            subprocess.run([os.path.join(BIN, "wf_warm_driver"), "--sock", wf_sock, "--cmd-file", man_p, "--cpus", cpus, "--threads", str(lanes), "--warmup", "1", "--reps", "1", "--label", "w"], check=True, stdout=subprocess.DEVNULL)
            c_ms, w_ms, l_ms, tot_ms = [], [], [], []
            for r in range(-1, 7):
                t0 = time.monotonic_ns()
                pc = subprocess.run([os.path.join(BIN, "wf_warm_driver"), "--sock", wf_sock, "--cmd-file", man_p, "--cpus", cpus, "--threads", str(lanes), "--warmup", "0", "--reps", "1", "--label", "cl"], check=True, capture_output=True, text=True)
                t1 = time.monotonic_ns()
                subprocess.run(["taskset", "-c", cpus, os.path.join(BIN, "buster-ld"), "--lanes", str(lanes)] + t["ld_args"], cwd=t["cwd"], check=True)
                t2 = time.monotonic_ns()
                if r >= 0:
                    mc = re.search(r'wall_ms=([0-9.]+)\treset_ms=([0-9.]+)\tcompile_ms=([0-9.]+)\twrite_ms=([0-9.]+)', pc.stdout)
                    cm = float(mc.group(1))
                    wm = float(mc.group(4))
                    lm = (t2 - t1) * 1e-6
                    c_ms.append(cm); w_ms.append(wm); l_ms.append(lm); tot_ms.append(cm + lm)
            print(f"PARTC_CLEAN_LUA\tlanes={lanes}\tcompile_ms={statistics.median(c_ms):.4f}\twrite_o_sum_ms={statistics.median(w_ms):.4f}\tlink_full_ms={statistics.median(l_ms):.4f}\ttot_ms={statistics.median(tot_ms):.4f}", flush=True)
        finally:
            subprocess.run([os.path.join(BIN, "wf_warm_driver"), "--sock", wf_sock, "--stop"], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
            wf_srv.wait(timeout=5)
            for p in (wf_ready, man_p):
                if os.path.exists(p): os.unlink(p)
        return 0

    if len(sys.argv) >= 2 and sys.argv[1] == "--setup":
        import json
        targets = setup_targets()
        with open(os.path.join(SHM, "targets.json"), "w") as f:
            json.dump(targets, f)
        return 0

    import json
    log_p = os.path.join(OUT, "part_c.log")
    with open(log_p, "w") as lf:
        # Stage targets under a brief exclusive.sh lock
        res = run_locked("c_setup", 180, ["python3", __file__, "--setup"])
        print(res.stdout, end="", flush=True)
        lf.write(res.stdout)
        with open(os.path.join(SHM, "targets.json")) as f:
            targets = json.load(f)

        # 1. Measure ELF_WRITE via stock buster-wf --perf-stages 5 on each edited unit (1c CPU 2)
        for tname, t in targets.items():
            shutil.copy2(t["ver_a"], t["edit_src"])
            cmd = [
                "bash", "-c",
                f"cd {shlex.quote(t['cwd'])} && taskset -c 2 {shlex.quote(os.path.join(BIN, 'buster-wf'))} --perf-stages 5 "
                + shlex.quote(t["edit_src"]) + " " + shlex.quote(t["edit_obj"]) + " "
                + " ".join(shlex.quote(x) for x in t["cc_flags"])
            ]
            res = run_locked(f"c_perfstages_{tname}", 120, cmd)
            with open(os.path.join(OUT, f"perfstages_{tname}.txt"), "w") as pf:
                pf.write(res.stdout + res.stderr)
            # Extract ELF_WRITE and TOTAL lines
            for line in res.stdout.splitlines():
                if "ELF_WRITE" in line or "TOTAL" in line or "cycles:u" in line or "REF" in line:
                    s = f"PERFSTAGES\t{tname}\t{line.strip()}"
                    print(s, flush=True); lf.write(s + "\n")

        # 2. Measure stock AND prof on 1-lane (CPU 2) and 8-lane (CPUs 0-7) for each target
        for tname in ("lua_lvm", "sqlite_shell", "sqlite_core", "radbin", "raddbg"):
            for cpus, lanes in (("2", 1), ("0-7", 8)):
                for mode in ("stock", "prof"):
                    res = run_locked(f"c_{tname}_{lanes}l_{mode}", 120, ["python3", __file__, "--inner", tname, cpus, str(lanes), mode])
                    print(res.stdout, end="", flush=True)
                    lf.write(res.stdout)
                    lf.flush()

        # 3. Clean full Lua 33 compile + full link (1c & 8c)
        for cpus, lanes in (("2", 1), ("0-7", 8)):
            res = run_locked(f"c_clean_lua_{lanes}l", 120, ["python3", __file__, "--clean-lua", cpus, str(lanes)])
            print(res.stdout, end="", flush=True)
            lf.write(res.stdout)
            lf.flush()

    shutil.rmtree(SHM, ignore_errors=True)
    print("PART_C_COMPLETE", flush=True)
    return 0

if __name__ == "__main__":
    sys.exit(main())
