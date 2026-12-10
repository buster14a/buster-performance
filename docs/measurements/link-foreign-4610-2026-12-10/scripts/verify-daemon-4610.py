#!/usr/bin/env python3
import argparse
import hashlib
import os
import re
import shutil
import subprocess
import sys
import time

D_4610 = os.path.expanduser("~/buster-fast-bench/4610-antigravity")
LISTS_DIR = os.path.expanduser("~/buster-fast-bench/4273-antigravity/lists/wave6")
CLANG = "/usr/bin/clang"
CLANGXX = "/usr/bin/clang++"
READELF = "/usr/bin/readelf"
DWARFDUMP = "/usr/bin/llvm-dwarfdump"

WORKLOADS = [
    "hello_pie",
    "hello_static",
    "sqlite_o",
    "sqlite_g",
    "raddbg",
    "synth_o",
    "synth_g",
    "buster_self",
    "synthcpp_o",
    "synthcpp_g",
]


def sha256_file(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        while True:
            chunk = f.read(1 << 20)
            if not chunk:
                break
            h.update(chunk)
    return h.hexdigest()


def run_timed(cmd, cwd=None, env=None, check=True, capture=True):
    t0 = time.monotonic_ns()
    if capture:
        res = subprocess.run(cmd, cwd=cwd, env=env, capture_output=True, text=True)
    else:
        res = subprocess.run(cmd, cwd=cwd, env=env, stdout=subprocess.DEVNULL, stderr=subprocess.PIPE, text=True)
    dt_ms = (time.monotonic_ns() - t0) / 1e6
    if check and res.returncode != 0:
        raise RuntimeError(
            f"command failed rc={res.returncode}: {' '.join(cmd)}\n"
            f"stdout:\n{res.stdout or ''}\nstderr:\n{res.stderr or ''}"
        )
    return dt_ms, res


def load_list_entry(workload, key="buster_ld"):
    path = os.path.join(LISTS_DIR, f"{workload}.mt.list")
    with open(path) as f:
        for line in f:
            parts = line.rstrip("\n").split("\t")
            if parts and parts[0] == key:
                return parts[2], parts[3:]
    raise RuntimeError(f"missing {key} in {path}")


def extract_pie_templates():
    cwd, args = load_list_entry("hello_pie", "buster_ld")
    raw = args[1:]
    filtered = []
    i = 0
    out_idx = -1
    hello_idx = -1
    while i < len(raw):
        a = raw[i]
        if a == "--lanes":
            i += 2
            continue
        if a == "-o":
            out_idx = len(filtered)
            filtered.extend(["-o", "__OUT__"])
            i += 2
            continue
        if a.endswith("/hello.o"):
            hello_idx = len(filtered)
            filtered.append("__OBJS__")
            i += 1
            continue
        filtered.append(a)
        i += 1
    assert out_idx >= 0 and hello_idx > out_idx
    c_prefix = filtered[:hello_idx]
    c_suffix = filtered[hello_idx + 1:]

    ins_at = 0
    for j, tok in enumerate(c_suffix):
        if tok in ("--as-needed", "-lgcc", "-lgcc_s", "-lc"):
            ins_at = j
            break
    cpp_suffix = c_suffix[:ins_at] + ["-lstdc++", "-lm"] + c_suffix[ins_at:]
    return cwd, c_prefix, c_suffix, cpp_suffix


def build_link_args(prefix, objs, suffix, out_path, extra_flags=()):
    args = list(extra_flags)
    for tok in prefix:
        args.append(out_path if tok == "__OUT__" else tok)
    args.extend(objs)
    args.extend(suffix)
    return args


def bump_mtime(path, min_delta_ns=20_000_000):
    st = os.stat(path)
    now_ns = time.time_ns()
    target_ns = max(now_ns, st.st_mtime_ns + min_delta_ns)
    os.utime(path, ns=(target_ns, target_ns))


def main():
    p = argparse.ArgumentParser()
    p.add_argument("--bld", default=os.path.join(D_4610, "bin", "buster-ld-cur"))
    p.add_argument("--ldc", default=os.path.join(D_4610, "bin", "buster-ldc-cur"))
    p.add_argument("--compiler-base", default=os.path.join(D_4610, "bin", "compiler-base"))
    p.add_argument("--mutate-py", default=os.path.join(D_4610, "scripts", "mutate_obj.py"))
    p.add_argument("--lanes", default="8")
    p.add_argument("--skip-corpus", action="store_true")
    cli = p.parse_args()

    dw = "/dev/shm/4610-antigravity/daemon-verify"
    shutil.rmtree(dw, ignore_errors=True)
    os.makedirs(dw, exist_ok=True)
    sock = os.path.join(dw, "ld.sock")
    daemon_log = os.path.join(dw, "daemon.log")
    daemon_proc = None

    def cleanup():
        nonlocal daemon_proc
        try:
            subprocess.run([cli.bld, "--stop", "--socket", sock], capture_output=True, timeout=5)
        except Exception:
            pass
        if daemon_proc is not None and daemon_proc.poll() is None:
            try:
                daemon_proc.wait(timeout=3)
            except Exception:
                daemon_proc.kill()
                daemon_proc.wait()
        shutil.rmtree(dw, ignore_errors=True)

    try:
        # 1. Start daemon & ping
        with open(daemon_log, "w") as lf:
            daemon_proc = subprocess.Popen(
                [cli.bld, "--daemon", "--socket", sock, "--lanes", str(cli.lanes)],
                stdout=lf,
                stderr=subprocess.STDOUT,
            )
        ping_ok = False
        for _ in range(100):
            if os.path.exists(SOCK := sock):
                r = subprocess.run([cli.bld, "--ping", "--socket", SOCK], capture_output=True)
                if r.returncode == 0:
                    ping_ok = True
                    break
            time.sleep(0.05)
        assert ping_ok, "daemon --ping failed to come up"
        print(f"[PASS] 1. daemon started pid={daemon_proc.pid} --ping ok (lanes={cli.lanes})")

        def run_ldc(args, cwd, check=True):
            return run_timed([cli.ldc, "--socket", SOCK] + args, cwd=cwd, capture=False, check=check)

        _, c_pre, c_suf, cpp_suf = extract_pie_templates()

        # 2. Multi-file C PIE (-O2 and -O2 -g) exact patch + execution
        for tag, cflags in [("O2", ["-O2", "-fPIE"]), ("O2g", ["-O2", "-g", "-fPIE"])]:
            d = os.path.join(dw, f"c_pie_{tag}")
            os.makedirs(d, exist_ok=True)
            a_c, b_c = os.path.join(d, "a.c"), os.path.join(d, "b.c")
            a_o, b_o = os.path.join(d, "a.o"), os.path.join(d, "b.o")
            out_ldc, out_base = os.path.join(d, "out.ldc"), os.path.join(d, "out.base")

            a_v1 = "int f1(int x) { return x + 11; }\nint f2(int x) { return x * 3 + 5; }\nint (*tbl[2])(int) = {f1, f2};\n"
            a_v2 = "int f1(int x) { return x + 29; }\nint f2(int x) { return x * 3 + 5; }\nint (*tbl[2])(int) = {f1, f2};\n"
            b_src = (
                "#include <stdio.h>\nint f1(int x);\nint f2(int x);\nextern int (*tbl[2])(int);\n"
                "int main(void) {\n    printf(\"%d %d %d %d\\n\", f1(4), f2(7), tbl[0](10), tbl[1](10));\n    return 0;\n}\n"
            )
            with open(a_c, "w") as f:
                f.write(a_v1)
            with open(b_c, "w") as f:
                f.write(b_src)
            run_timed([CLANG, "-c"] + cflags + [a_c, "-o", a_o])
            run_timed([CLANG, "-c"] + cflags + [b_c, "-o", b_o])

            args_ldc = build_link_args(c_pre, [a_o, b_o], c_suf, out_ldc)
            args_base = build_link_args(c_pre, [a_o, b_o], c_suf, out_base)
            seed_ms, _ = run_ldc(args_ldc, cwd=d)
            run_timed([cli.compiler_base, "link-foreign"] + args_base, cwd=d, capture=False)
            h_base = sha256_file(out_base)
            assert sha256_file(out_ldc) == h_base
            assert run_timed([out_ldc])[1].stdout.strip() == "15 26 21 35"

            warm_ms, _ = run_ldc(args_ldc, cwd=d)
            assert sha256_file(out_ldc) == h_base

            bump_mtime(a_o)
            touch_ms, _ = run_ldc(args_ldc, cwd=d)
            assert sha256_file(out_ldc) == h_base

            with open(a_c, "w") as f:
                f.write(a_v2)
            run_timed([CLANG, "-c"] + cflags + [a_c, "-o", a_o])
            bump_mtime(a_o)
            edit_ms, _ = run_ldc(args_ldc, cwd=d)
            run_timed([cli.compiler_base, "link-foreign"] + args_base, cwd=d, capture=False)
            h_edit = sha256_file(out_ldc)
            assert h_edit == sha256_file(out_base)
            assert run_timed([out_ldc])[1].stdout.strip() == "33 26 39 35"
            if tag == "O2g":
                run_timed([DWARFDUMP, "--verify", out_ldc])
            print(f"[PASS] 2. C PIE {tag}: seed={seed_ms:.3f}ms warm0={warm_ms:.3f}ms touch1={touch_ms:.3f}ms edit1-exact={edit_ms:.3f}ms")

        # 3. C++ PIE (-O2 -g) virtual methods / vtables
        dc = os.path.join(dw, "cpp_pie_g")
        os.makedirs(dc, exist_ok=True)
        v1_cpp, v2_cpp = os.path.join(dc, "v1.cpp"), os.path.join(dc, "v2.cpp")
        v1_o, v2_o = os.path.join(dc, "v1.o"), os.path.join(dc, "v2.o")
        v_ldc, v_base = os.path.join(dc, "v.ldc"), os.path.join(dc, "v.base")
        v1_s1 = "struct Base { virtual ~Base() = default; virtual int val(int x) const; };\nstruct Derived : Base { int val(int x) const override; };\nint Base::val(int x) const { return x + 1; }\nint Derived::val(int x) const { return x + 41; }\nBase* make_obj() { static Derived d; return &d; }\n"
        v1_s2 = "struct Base { virtual ~Base() = default; virtual int val(int x) const; };\nstruct Derived : Base { int val(int x) const override; };\nint Base::val(int x) const { return x + 1; }\nint Derived::val(int x) const { return x + 73; }\nBase* make_obj() { static Derived d; return &d; }\n"
        v2_src = "#include <cstdio>\nstruct Base { virtual ~Base() = default; virtual int val(int x) const; };\nBase* make_obj();\nint main() { Base* p = make_obj(); std::printf(\"%d\\n\", p->val(5)); return 0; }\n"
        with open(v1_cpp, "w") as f:
            f.write(v1_s1)
        with open(v2_cpp, "w") as f:
            f.write(v2_src)
        run_timed([CLANGXX, "-c", "-O2", "-g", "-fPIE", v1_cpp, "-o", v1_o])
        run_timed([CLANGXX, "-c", "-O2", "-g", "-fPIE", v2_cpp, "-o", v2_o])
        args_v_ldc = build_link_args(c_pre, [v1_o, v2_o], cpp_suf, v_ldc)
        args_v_base = build_link_args(c_pre, [v1_o, v2_o], cpp_suf, v_base)
        seed_ms, _ = run_ldc(args_v_ldc, cwd=dc)
        run_timed([cli.compiler_base, "link-foreign"] + args_v_base, cwd=dc, capture=False)
        assert sha256_file(v_ldc) == sha256_file(v_base)
        assert run_timed([v_ldc])[1].stdout.strip() == "46"
        with open(v1_cpp, "w") as f:
            f.write(v1_s2)
        run_timed([CLANGXX, "-c", "-O2", "-g", "-fPIE", v1_cpp, "-o", v1_o])
        bump_mtime(v1_o)
        edit_ms, _ = run_ldc(args_v_ldc, cwd=dc)
        run_timed([cli.compiler_base, "link-foreign"] + args_v_base, cwd=dc, capture=False)
        assert sha256_file(v_ldc) == sha256_file(v_base)
        assert run_timed([v_ldc])[1].stdout.strip() == "78"
        run_timed([DWARFDUMP, "--verify", v_ldc])
        print(f"[PASS] 3. C++ PIE vtable -O2 -g: seed={seed_ms:.3f}ms edit1-exact={edit_ms:.3f}ms")

        # 4. 5-step multi-edit chain --incremental (exact -> grow -> grow2 -> shrink -> exact) + shifted symbols
        di = os.path.join(dw, "c_inc_chain")
        os.makedirs(di, exist_ok=True)
        ai_c, bi_c = os.path.join(di, "a.c"), os.path.join(di, "b.c")
        ai_o, bi_o = os.path.join(di, "a.o"), os.path.join(di, "b.o")
        out_inc = os.path.join(di, "out.inc")

        a_step0 = "int f1(int x) { return x + 11; }\nint f2(int x) { return x * 3 + 5; }\nint (*tbl[2])(int) = {f1, f2};\n"
        a_step1 = "int f1(int x) { return x + 19; }\nint f2(int x) { return x * 3 + 5; }\nint (*tbl[2])(int) = {f1, f2};\n"
        a_step2 = "int f1(int x) { volatile int a = x + 3; volatile int b = a + 7; volatile int c = b + 9; volatile int d = c + 11; volatile int e = d + 13; return e + 7; }\nint f2(int x) { return x * 3 + 5; }\nint (*tbl[2])(int) = {f1, f2};\n"
        a_step3 = "int f1(int x) {\n    volatile int a = x + 1;\n    volatile int b = a + 2;\n    volatile int c = b + 3;\n    volatile int d = c + 4;\n    volatile int e = d + 5;\n    volatile int g = e + 6;\n    volatile int h = g + 7;\n    volatile int i = h + 8;\n    volatile int j = i + 9;\n    return j + 54;\n}\nint f2(int x) { return x * 3 + 5; }\nint (*tbl[2])(int) = {f1, f2};\n"
        a_step4 = "int f1(int x) { return x + 21; }\nint f2(int x) { return x * 4 + 1; }\nint (*tbl[2])(int) = {f1, f2};\n"
        a_step5 = "int f1(int x) { return x + 31; }\nint f2(int x) { return x * 4 + 1; }\nint (*tbl[2])(int) = {f1, f2};\n"
        b_src_inc = "#include <stdio.h>\nint f1(int x);\nint f2(int x);\nextern int (*tbl[2])(int);\nint main(void) {\n    printf(\"%d %d %d %d\\n\", f1(4), f2(7), tbl[0](10), tbl[1](10));\n    return 0;\n}\n"

        with open(ai_c, "w") as f:
            f.write(a_step0)
        with open(bi_c, "w") as f:
            f.write(b_src_inc)
        run_timed([CLANG, "-c", "-O2", "-g", "-fPIE", ai_c, "-o", ai_o])
        run_timed([CLANG, "-c", "-O2", "-g", "-fPIE", bi_c, "-o", bi_o])
        args_inc = build_link_args(c_pre, [ai_o, bi_o], c_suf, out_inc, extra_flags=["--incremental"])

        seed_ms, _ = run_ldc(args_inc, cwd=di)
        assert run_timed([out_inc])[1].stdout.strip() == "15 26 21 35"
        run_timed([READELF, "-WS", out_inc])
        run_timed([DWARFDUMP, "--verify", out_inc])

        steps = [
            ("s1_exact", a_step1, "23 26 29 35"),
            ("s2_grow1", a_step2, "54 26 60 35"),
            ("s3_grow2", a_step3, "103 26 109 35"),
            ("s4_shrink", a_step4, "25 29 31 41"),
            ("s5_exact2", a_step5, "35 29 41 41"),
        ]
        chain_times = []
        for sname, asrc, exp_out in steps:
            with open(ai_c, "w") as f:
                f.write(asrc)
            run_timed([CLANG, "-c", "-O2", "-g", "-fPIE", ai_c, "-o", ai_o])
            bump_mtime(ai_o)
            dt_ms, _ = run_ldc(args_inc, cwd=di)
            got = run_timed([out_inc])[1].stdout.strip()
            assert got == exp_out, f"{sname}: got {got!r} != {exp_out!r}"
            run_timed([READELF, "-WS", out_inc])
            run_timed([DWARFDUMP, "--verify", out_inc])
            chain_times.append(f"{sname}={dt_ms:.3f}ms")
        print(f"[PASS] 4. 5-step multi-edit chain --incremental: seed={seed_ms:.3f}ms {' '.join(chain_times)}")

        # 5. Multi-object simultaneous edit (3 .o files changed at once + exact SHA-256 bit identity)
        dm = os.path.join(dw, "multi_obj")
        os.makedirs(dm, exist_ok=True)
        m_cs = [os.path.join(dm, f"m{i}.c") for i in range(3)]
        m_os = [os.path.join(dm, f"m{i}.o") for i in range(3)]
        m_main_c = os.path.join(dm, "main.c")
        m_main_o = os.path.join(dm, "main.o")
        out_m = os.path.join(dm, "out.m")
        out_m_base = os.path.join(dm, "out.m.base")
        for idx, cp in enumerate(m_cs):
            with open(cp, "w") as f:
                f.write(f"int fn_{idx}(int x) {{ return x + {10 + idx}; }}\n")
            run_timed([CLANG, "-c", "-O2", "-g", "-fPIE", cp, "-o", m_os[idx]])
        with open(m_main_c, "w") as f:
            f.write('#include <stdio.h>\nint fn_0(int); int fn_1(int); int fn_2(int);\nint main(void){printf("%d %d %d\\n", fn_0(1), fn_1(1), fn_2(1)); return 0;}\n')
        run_timed([CLANG, "-c", "-O2", "-g", "-fPIE", m_main_c, "-o", m_main_o])
        args_m = build_link_args(c_pre, m_os + [m_main_o], c_suf, out_m)
        args_m_b = build_link_args(c_pre, m_os + [m_main_o], c_suf, out_m_base)
        run_ldc(args_m, cwd=dm)
        run_timed([cli.compiler_base, "link-foreign"] + args_m_b, cwd=dm, capture=False)
        assert sha256_file(out_m) == sha256_file(out_m_base)
        for idx, cp in enumerate(m_cs):
            with open(cp, "w") as f:
                f.write(f"int fn_{idx}(int x) {{ return x + {40 + idx}; }}\n")
            run_timed([CLANG, "-c", "-O2", "-g", "-fPIE", cp, "-o", m_os[idx]])
            bump_mtime(m_os[idx])
        me_ms, _ = run_ldc(args_m, cwd=dm)
        run_timed([cli.compiler_base, "link-foreign"] + args_m_b, cwd=dm, capture=False)
        assert sha256_file(out_m) == sha256_file(out_m_base)
        assert run_timed([out_m])[1].stdout.strip() == "41 42 43"
        run_timed([DWARFDUMP, "--verify", out_m])
        print(f"[PASS] 5. 3-object simultaneous edit1-exact: {me_ms:.3f}ms sha256+dwarfdump OK")

        # 6. Large single-atom parallel fixup split (>2500 fixups in one function)
        dl = os.path.join(dw, "large_atom")
        os.makedirs(dl, exist_ok=True)
        h_c, hm_c = os.path.join(dl, "big.c"), os.path.join(dl, "main.c")
        h_o, hm_o = os.path.join(dl, "big.o"), os.path.join(dl, "main.o")
        out_l, out_lb = os.path.join(dl, "out.l"), os.path.join(dl, "out.l.base")
        helper_src = "int leaf(int x) { return (x * 7) ^ 3; }\n"
        with open(hm_c, "w") as f:
            f.write('#include <stdio.h>\nint big_fn(int x);\nint main(void){printf("%d\\n", big_fn(5)); return 0;}\n')
        run_timed([CLANG, "-c", "-O2", "-g", "-fPIE", hm_c, "-o", hm_o])
        calls = "\n".join(["    acc += leaf(acc & 255);" for _ in range(2500)])
        with open(h_c, "w") as f:
            f.write(helper_src + f"int big_fn(int x) {{\n    int acc = x + 1;\n{calls}\n    return acc;\n}}\n")
        run_timed([CLANG, "-c", "-O1", "-g", "-fPIE", h_c, "-o", h_o])
        args_l = build_link_args(c_pre, [h_o, hm_o], c_suf, out_l)
        args_lb = build_link_args(c_pre, [h_o, hm_o], c_suf, out_lb)
        l_seed, _ = run_ldc(args_l, cwd=dl)
        run_timed([cli.compiler_base, "link-foreign"] + args_lb, cwd=dl, capture=False)
        assert sha256_file(out_l) == sha256_file(out_lb)
        expected_val = run_timed([out_lb])[1].stdout.strip()

        # Mutate one byte cleanly with mutate_obj and edit_exact
        h_edit_o = os.path.join(dl, "big_edit.o")
        run_timed(["python3", cli.mutate_py, h_o, h_edit_o])
        shutil.copy2(h_edit_o, h_o)
        bump_mtime(h_o)
        l_exact, _ = run_ldc(args_l, cwd=dl)
        run_timed([cli.compiler_base, "link-foreign"] + args_lb, cwd=dl, capture=False)
        assert sha256_file(out_l) == sha256_file(out_lb), "large_atom mutate_exact sha mismatch"

        # Now recompile big_fn cleanly with modified constant so source-level huge atom relocations run!
        with open(h_c, "w") as f:
            f.write(helper_src + f"int big_fn(int x) {{\n    int acc = x + 2;\n{calls}\n    return acc;\n}}\n")
        run_timed([CLANG, "-c", "-O1", "-g", "-fPIE", h_c, "-o", h_o])
        bump_mtime(h_o)
        l_recomp, _ = run_ldc(args_l, cwd=dl)
        run_timed([cli.compiler_base, "link-foreign"] + args_lb, cwd=dl, capture=False)
        assert sha256_file(out_l) == sha256_file(out_lb), "large_atom recompile sha mismatch"
        run_timed([DWARFDUMP, "--verify", out_l])
        print(f"[PASS] 6. Large atom (>2500 fixups) parallel split: seed={l_seed:.3f}ms exact={l_exact:.3f}ms recomp={l_recomp:.3f}ms")

        # 7. Edge cases: deleted output, structural fallback, error recovery, @response file
        de = os.path.join(dw, "edge_cases")
        os.makedirs(de, exist_ok=True)
        ae_c, be_c = os.path.join(de, "a.c"), os.path.join(de, "b.c")
        ae_o, be_o = os.path.join(de, "a.o"), os.path.join(de, "b.o")
        out_e, out_e_base = os.path.join(de, "out.e"), os.path.join(de, "out.e.base")
        with open(ae_c, "w") as f:
            f.write("int f1(int x) { return x + 11; }\n")
        with open(be_c, "w") as f:
            f.write('#include <stdio.h>\nint f1(int x);\nint main(void){printf("%d\\n", f1(4)); return 0;}\n')
        run_timed([CLANG, "-c", "-O2", "-fPIE", ae_c, "-o", ae_o])
        run_timed([CLANG, "-c", "-O2", "-fPIE", be_c, "-o", be_o])
        args_e = build_link_args(c_pre, [ae_o, be_o], c_suf, out_e)
        args_e_base = build_link_args(c_pre, [ae_o, be_o], c_suf, out_e_base)
        run_ldc(args_e, cwd=de)
        run_timed([cli.compiler_base, "link-foreign"] + args_e_base, cwd=de, capture=False)
        h_e = sha256_file(out_e)
        assert h_e == sha256_file(out_e_base)

        os.unlink(out_e)
        del_ms, _ = run_ldc(args_e, cwd=de)
        assert os.path.exists(out_e) and sha256_file(out_e) == h_e

        # Structural fallback
        with open(ae_c, "w") as f:
            f.write("int f1(int x) { return x + 11; }\nint f3(int x) { return x + 77; }\n")
        with open(be_c, "w") as f:
            f.write('#include <stdio.h>\nint f1(int x);\nint f3(int x);\nint main(void){printf("%d %d\\n", f1(4), f3(3)); return 0;}\n')
        run_timed([CLANG, "-c", "-O2", "-fPIE", ae_c, "-o", ae_o])
        run_timed([CLANG, "-c", "-O2", "-fPIE", be_c, "-o", be_o])
        bump_mtime(ae_o)
        bump_mtime(be_o)
        fb_ms, _ = run_ldc(args_e, cwd=de)
        run_timed([cli.compiler_base, "link-foreign"] + args_e_base, cwd=de, capture=False)
        assert sha256_file(out_e) == sha256_file(out_e_base)
        assert run_timed([out_e])[1].stdout.strip() == "15 80"
        fb_warm_ms, _ = run_ldc(args_e, cwd=de)

        # Link error & clean recovery
        with open(be_c, "w") as f:
            f.write('#include <stdio.h>\nint missing_ext_sym(int);\nint main(void){return missing_ext_sym(1);}\n')
        run_timed([CLANG, "-c", "-O2", "-fPIE", be_c, "-o", be_o])
        bump_mtime(be_o)
        _, err_res = run_ldc(args_e, cwd=de, check=False)
        assert err_res.returncode != 0
        with open(be_c, "w") as f:
            f.write('#include <stdio.h>\nint f1(int x);\nint f3(int x);\nint main(void){printf("%d %d\\n", f1(4), f3(3)); return 0;}\n')
        run_timed([CLANG, "-c", "-O2", "-fPIE", be_c, "-o", be_o])
        bump_mtime(be_o)
        rec_ms, _ = run_ldc(args_e, cwd=de)
        assert sha256_file(out_e) == sha256_file(out_e_base)
        # Verify post-recovery edit1-exact works cleanly
        with open(ae_c, "w") as f:
            f.write("int f1(int x) { return x + 55; }\nint f3(int x) { return x + 77; }\n")
        run_timed([CLANG, "-c", "-O2", "-fPIE", ae_c, "-o", ae_o])
        bump_mtime(ae_o)
        run_ldc(args_e, cwd=de)
        run_timed([cli.compiler_base, "link-foreign"] + args_e_base, cwd=de, capture=False)
        assert sha256_file(out_e) == sha256_file(out_e_base)

        # @response file test
        rsp = os.path.join(de, "args.rsp")
        out_r1, out_r2 = os.path.join(de, "rsp1.out"), os.path.join(de, "rsp2.out")
        args_r1 = build_link_args(c_pre, [ae_o, be_o], c_suf, out_r1)
        args_r1_base = build_link_args(c_pre, [ae_o, be_o], c_suf, out_e_base)
        with open(rsp, "w") as f:
            f.write("\n".join(args_r1) + "\n")
        run_ldc([f"@{rsp}"], cwd=de)
        run_timed([cli.compiler_base, "link-foreign"] + args_r1_base, cwd=de, capture=False)
        assert sha256_file(out_r1) == sha256_file(out_e_base)
        with open(ae_c, "w") as f:
            f.write("int f1(int x) { return x + 29; }\nint f3(int x) { return x + 77; }\n")
        run_timed([CLANG, "-c", "-O2", "-fPIE", ae_c, "-o", ae_o])
        bump_mtime(ae_o)
        rsp_edit_ms, _ = run_ldc([f"@{rsp}"], cwd=de)
        run_timed([cli.compiler_base, "link-foreign"] + args_r1_base, cwd=de, capture=False)
        assert sha256_file(out_r1) == sha256_file(out_e_base)
        args_r2 = build_link_args(c_pre, [ae_o, be_o], c_suf, out_r2)
        with open(rsp, "w") as f:
            f.write("\n".join(args_r2) + "\n")
        bump_mtime(rsp)
        run_ldc([f"@{rsp}"], cwd=de)
        assert sha256_file(out_r2) == sha256_file(out_e_base)
        print(f"[PASS] 7. Edge cases: deleted_rec={del_ms:.3f}ms fallback={fb_ms:.3f}ms err_recovery={rec_ms:.3f}ms @rsp={rsp_edit_ms:.3f}ms OK")

        # 8. 10-workload corpus edit1-exact byte-identity + incremental grow check
        if not cli.skip_corpus:
            print("=== 8. 10-workload corpus edit1-exact byte identity ===")
            for inp in WORKLOADS:
                cwd_w, raw_w = load_list_entry(inp, "buster_ld")
                wdir = os.path.join(dw, "corpus", inp)
                os.makedirs(wdir, exist_ok=True)
                work_o = os.path.join(wdir, "work.o")
                edit_o = os.path.join(wdir, "edit.o")
                grow_o = os.path.join(wdir, "grow.o")
                daemon_out = os.path.join(wdir, "daemon.out")
                inc_out = os.path.join(wdir, "inc.out")
                base_out = os.path.join(wdir, "base_edit.out")

                ld_args, base_edit_args = [], []
                orig_obj = None
                i = 1
                while i < len(raw_w):
                    a = raw_w[i]
                    if a == "-o" and i + 1 < len(raw_w):
                        ld_args.extend(["-o", daemon_out])
                        base_edit_args.extend(["-o", base_out])
                        i += 2
                        continue
                    if orig_obj is None and a.endswith(".o") and not os.path.basename(a).startswith(("crt", "Scrt")):
                        orig_obj = a
                        shutil.copy2(orig_obj, work_o)
                        ld_args.append(work_o)
                        base_edit_args.append(edit_o)
                        i += 1
                        continue
                    ld_args.append(a)
                    base_edit_args.append(a)
                    i += 1
                assert orig_obj is not None
                _, base_row = load_list_entry(inp, "base")
                if "--build-id" not in base_row:
                    base_edit_args = [a for a in base_edit_args if a != "--build-id"]
                    ld_args = [a for a in ld_args if a != "--build-id"]

                seed_ms, _ = run_ldc(ld_args, cwd=cwd_w)
                _, mut_res = run_timed(["python3", cli.mutate_py, orig_obj, edit_o])
                shutil.copy2(edit_o, work_o)
                bump_mtime(work_o)
                edit_ms, _ = run_ldc(ld_args, cwd=cwd_w)
                cold_ms, _ = run_timed([cli.compiler_base, "link-foreign"] + base_edit_args, cwd=cwd_w)
                hd, hb = sha256_file(daemon_out), sha256_file(base_out)
                assert hd == hb, f"CORPUS MISMATCH {inp}: daemon={hd} base={hb}"

                # Also check edit1-grow --incremental on corpus object
                shutil.copy2(orig_obj, work_o)
                bump_mtime(work_o)
                inc_args = ["--incremental"] + [inc_out if x == daemon_out else x for x in ld_args]
                run_ldc(inc_args, cwd=cwd_w)
                run_timed(["python3", cli.mutate_py, "--grow", "16", orig_obj, grow_o])
                shutil.copy2(grow_o, work_o)
                bump_mtime(work_o)
                grow_ms, _ = run_ldc(inc_args, cwd=cwd_w)
                run_timed([READELF, "-WS", inc_out])
                if inp in ("sqlite_g", "raddbg", "synth_g", "buster_self"):
                    run_timed([DWARFDUMP, "--verify", inc_out])
                print(
                    f"  MATCH corpus.{inp:11s} seed={seed_ms:7.3f}ms cold={cold_ms:7.3f}ms "
                    f"exact={edit_ms:6.3f}ms grow={grow_ms:6.3f}ms sha={hd[:16]}"
                )

        # 9. Clean shutdown (--stop)
        run_timed([cli.bld, "--stop", "--socket", SOCK])
        daemon_proc.wait(timeout=5)
        assert daemon_proc.returncode == 0
        assert not os.path.exists(SOCK)
        print("[PASS] 9. Clean --stop verified")
        print("DAEMON_VERIFY_ALL_PASS")
    finally:
        cleanup()


if __name__ == "__main__":
    main()
