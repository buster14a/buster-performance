#!/usr/bin/env python3
import hashlib
import os
import re
import shutil
import signal
import subprocess
import sys
import time

D = os.path.expanduser("~/buster-fast-bench/4273-antigravity")
DW = "/dev/shm/4608-antigravity/daemon-verify"
SOCK = os.path.join(DW, "ld.sock")

COMPILER_BASE = os.path.join(D, "bin", "compiler-base")
BUSTER_LD = os.path.join("/home/david/buster-fast-bench/4608-antigravity", "bin", "buster-ld-cur")
BUSTER_LDC = os.path.join("/home/david/buster-fast-bench/4608-antigravity", "bin", "buster-ldc-cur")
MUTATE_PY = os.path.join(D, "scripts", "mutate_obj.py")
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
    path = os.path.join(D, "lists", "wave6", f"{workload}.mt.list")
    with open(path) as f:
        for line in f:
            parts = line.rstrip("\n").split("\t")
            if parts and parts[0] == key:
                return parts[2], parts[3:]
    raise RuntimeError(f"missing {key} in {path}")


def extract_pie_templates():
    # Use hello_pie's exact system CRT + library search flags on benchpress.
    cwd, args = load_list_entry("hello_pie", "buster_ld")
    raw = args[1:]  # drop binary path
    # Strip --lanes if present, find hello.o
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

    # For C++, insert -lstdc++ -lm right before the first -lgcc / -lgcc_s / -lc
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
    os.makedirs(DW, exist_ok=True)
    daemon_log = os.path.join(DW, "daemon.log")
    daemon_proc = None

    def cleanup():
        nonlocal daemon_proc
        try:
            subprocess.run([BUSTER_LD, "--stop", "--socket", SOCK], capture_output=True, timeout=5)
        except Exception:
            pass
        if daemon_proc is not None and daemon_proc.poll() is None:
            try:
                daemon_proc.wait(timeout=3)
            except Exception:
                daemon_proc.kill()
                daemon_proc.wait()
        shutil.rmtree(DW, ignore_errors=True)

    try:
        # 1. Start daemon & ping
        with open(daemon_log, "w") as lf:
            daemon_proc = subprocess.Popen(
                [BUSTER_LD, "--daemon", "--socket", SOCK, "--lanes", "8"],
                stdout=lf,
                stderr=subprocess.STDOUT,
            )
        ping_ok = False
        for _ in range(100):
            if os.path.exists(SOCK):
                r = subprocess.run([BUSTER_LD, "--ping", "--socket", SOCK], capture_output=True)
                if r.returncode == 0:
                    ping_ok = True
                    break
            time.sleep(0.05)
        assert ping_ok, "daemon --ping failed to come up"
        print(f"[PASS] 1. daemon started pid={daemon_proc.pid} --ping ok")

        def run_ldc(args, cwd):
            return run_timed([BUSTER_LDC, "--socket", SOCK] + args, cwd=cwd, capture=False)

        cwd_tpl, c_pre, c_suf, cpp_suf = extract_pie_templates()
        _, hello_base_args = load_list_entry("hello_pie", "base")
        print(f"template sample base has --build-id: {'--build-id' in hello_base_args}")

        # 2. Multi-file C PIE (-O2 and -O2 -g) exact patch + execution
        for tag, cflags in [("O2", ["-O2", "-fPIE"]), ("O2g", ["-O2", "-g", "-fPIE"])]:
            d = os.path.join(DW, f"c_pie_{tag}")
            os.makedirs(d, exist_ok=True)
            a_c = os.path.join(d, "a.c")
            b_c = os.path.join(d, "b.c")
            a_o = os.path.join(d, "a.o")
            b_o = os.path.join(d, "b.o")
            out_ldc = os.path.join(d, "out.ldc")
            out_base = os.path.join(d, "out.base")

            a_v1 = (
                "int f1(int x) { return x + 11; }\n"
                "int f2(int x) { return x * 3 + 5; }\n"
                "int (*tbl[2])(int) = {f1, f2};\n"
            )
            a_v2 = (
                "int f1(int x) { return x + 29; }\n"
                "int f2(int x) { return x * 3 + 5; }\n"
                "int (*tbl[2])(int) = {f1, f2};\n"
            )
            b_src = (
                "#include <stdio.h>\n"
                "int f1(int x);\n"
                "int f2(int x);\n"
                "extern int (*tbl[2])(int);\n"
                "int main(void) {\n"
                "    printf(\"%d %d %d %d\\n\", f1(4), f2(7), tbl[0](10), tbl[1](10));\n"
                "    return 0;\n"
                "}\n"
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
            run_timed([COMPILER_BASE, "link-foreign"] + args_base, cwd=d, capture=False)
            h_seed = sha256_file(out_ldc)
            h_base = sha256_file(out_base)
            assert h_seed == h_base, f"c_pie_{tag} seed sha mismatch: {h_seed} vs {h_base}"
            _, exec_res = run_timed([out_ldc])
            assert exec_res.stdout.strip() == "15 26 21 35", f"bad stdout {exec_res.stdout!r}"

            warm_ms, _ = run_ldc(args_ldc, cwd=d)
            assert sha256_file(out_ldc) == h_base
            assert warm_ms < 2.0, f"c_pie_{tag} warm0 slow: {warm_ms:.3f} ms"

            bump_mtime(a_o)
            touch_ms, _ = run_ldc(args_ldc, cwd=d)
            assert sha256_file(out_ldc) == h_base
            assert touch_ms < 3.0, f"c_pie_{tag} touch1 slow: {touch_ms:.3f} ms"

            with open(a_c, "w") as f:
                f.write(a_v2)
            run_timed([CLANG, "-c"] + cflags + [a_c, "-o", a_o])
            bump_mtime(a_o)
            edit_ms, _ = run_ldc(args_ldc, cwd=d)
            run_timed([COMPILER_BASE, "link-foreign"] + args_base, cwd=d, capture=False)
            h_edit = sha256_file(out_ldc)
            h_base2 = sha256_file(out_base)
            assert h_edit == h_base2, f"c_pie_{tag} edit1-exact sha mismatch: {h_edit} vs {h_base2}"
            _, exec_res2 = run_timed([out_ldc])
            assert exec_res2.stdout.strip() == "33 26 39 35", f"bad edited stdout {exec_res2.stdout!r}"
            if tag == "O2g":
                run_timed([DWARFDUMP, "--verify", out_ldc])
            assert edit_ms < 3.0, f"c_pie_{tag} edit1-exact slow: {edit_ms:.3f} ms"
            print(
                f"[PASS] 2. C PIE {tag}: seed={seed_ms:.3f}ms warm0={warm_ms:.3f}ms "
                f"touch1={touch_ms:.3f}ms edit1-exact={edit_ms:.3f}ms sha256={h_edit[:16]}"
            )

        # 3. Multi-file C++ PIE (-O2 -g) with virtual methods / vtables
        dc = os.path.join(DW, "cpp_pie_g")
        os.makedirs(dc, exist_ok=True)
        v1_cpp = os.path.join(dc, "v1.cpp")
        v2_cpp = os.path.join(dc, "v2.cpp")
        v1_o = os.path.join(dc, "v1.o")
        v2_o = os.path.join(dc, "v2.o")
        v_ldc = os.path.join(dc, "v.ldc")
        v_base = os.path.join(dc, "v.base")

        v1_s1 = (
            "struct Base { virtual ~Base() = default; virtual int val(int x) const; };\n"
            "struct Derived : Base { int val(int x) const override; };\n"
            "int Base::val(int x) const { return x + 1; }\n"
            "int Derived::val(int x) const { return x + 41; }\n"
            "Base* make_obj() { static Derived d; return &d; }\n"
        )
        v1_s2 = (
            "struct Base { virtual ~Base() = default; virtual int val(int x) const; };\n"
            "struct Derived : Base { int val(int x) const override; };\n"
            "int Base::val(int x) const { return x + 1; }\n"
            "int Derived::val(int x) const { return x + 73; }\n"
            "Base* make_obj() { static Derived d; return &d; }\n"
        )
        v2_src = (
            "#include <cstdio>\n"
            "struct Base { virtual ~Base() = default; virtual int val(int x) const; };\n"
            "Base* make_obj();\n"
            "int main() { Base* p = make_obj(); std::printf(\"%d\\n\", p->val(5)); return 0; }\n"
        )
        with open(v1_cpp, "w") as f:
            f.write(v1_s1)
        with open(v2_cpp, "w") as f:
            f.write(v2_src)
        run_timed([CLANGXX, "-c", "-O2", "-g", "-fPIE", v1_cpp, "-o", v1_o])
        run_timed([CLANGXX, "-c", "-O2", "-g", "-fPIE", v2_cpp, "-o", v2_o])

        args_v_ldc = build_link_args(c_pre, [v1_o, v2_o], cpp_suf, v_ldc)
        args_v_base = build_link_args(c_pre, [v1_o, v2_o], cpp_suf, v_base)
        seed_ms, _ = run_ldc(args_v_ldc, cwd=dc)
        run_timed([COMPILER_BASE, "link-foreign"] + args_v_base, cwd=dc, capture=False)
        assert sha256_file(v_ldc) == sha256_file(v_base)
        _, vres1 = run_timed([v_ldc])
        assert vres1.stdout.strip() == "46", vres1.stdout

        with open(v1_cpp, "w") as f:
            f.write(v1_s2)
        run_timed([CLANGXX, "-c", "-O2", "-g", "-fPIE", v1_cpp, "-o", v1_o])
        bump_mtime(v1_o)
        edit_ms, _ = run_ldc(args_v_ldc, cwd=dc)
        run_timed([COMPILER_BASE, "link-foreign"] + args_v_base, cwd=dc, capture=False)
        hv = sha256_file(v_ldc)
        assert hv == sha256_file(v_base), f"cpp vtable edit1-exact mismatch"
        _, vres2 = run_timed([v_ldc])
        assert vres2.stdout.strip() == "78", vres2.stdout
        run_timed([DWARFDUMP, "--verify", v_ldc])
        assert edit_ms < 3.0, f"cpp vtable edit1-exact slow: {edit_ms:.3f} ms"
        print(f"[PASS] 3. C++ PIE vtable -O2 -g: seed={seed_ms:.3f}ms edit1-exact={edit_ms:.3f}ms sha256={hv[:16]}")

        # 4. edit1-grow --incremental (same-line and multi-line -g, shifting second function)
        di = os.path.join(DW, "c_inc_grow")
        os.makedirs(di, exist_ok=True)
        ai_c = os.path.join(di, "a.c")
        bi_c = os.path.join(di, "b.c")
        ai_o = os.path.join(di, "a.o")
        bi_o = os.path.join(di, "b.o")
        out_inc = os.path.join(di, "out.inc")

        with open(ai_c, "w") as f:
            f.write(
                "int f1(int x) { return x + 11; }\n"
                "int f2(int x) { return x * 3 + 5; }\n"
                "int (*tbl[2])(int) = {f1, f2};\n"
            )
        with open(bi_c, "w") as f:
            f.write(
                "#include <stdio.h>\n"
                "int f1(int x);\n"
                "int f2(int x);\n"
                "extern int (*tbl[2])(int);\n"
                "int main(void) {\n"
                "    printf(\"%d %d %d %d\\n\", f1(4), f2(7), tbl[0](10), tbl[1](10));\n"
                "    return 0;\n"
                "}\n"
            )
        run_timed([CLANG, "-c", "-O2", "-g", "-fPIE", ai_c, "-o", ai_o])
        run_timed([CLANG, "-c", "-O2", "-g", "-fPIE", bi_c, "-o", bi_o])
        args_inc = build_link_args(c_pre, [ai_o, bi_o], c_suf, out_inc, extra_flags=["--incremental"])

        seed_ms, _ = run_ldc(args_inc, cwd=di)
        _, ir0 = run_timed([out_inc])
        assert ir0.stdout.strip() == "15 26 21 35"
        run_timed([READELF, "-WS", out_inc])
        run_timed([DWARFDUMP, "--verify", out_inc])

        # Same-line growth (keep line count identical, shift f2 by +64..96 bytes)
        with open(ai_c, "w") as f:
            f.write(
                "int f1(int x) { volatile int a = x + 3; volatile int b = a + 7; volatile int c = b + 9; volatile int d = c + 11; volatile int e = d + 13; return e + 7; }\n"
                "int f2(int x) { return x * 3 + 5; }\n"
                "int (*tbl[2])(int) = {f1, f2};\n"
            )
        run_timed([CLANG, "-c", "-O2", "-g", "-fPIE", ai_c, "-o", ai_o])
        bump_mtime(ai_o)
        same_ms, _ = run_ldc(args_inc, cwd=di)
        _, ir1 = run_timed([out_inc])
        assert ir1.stdout.strip() == "54 26 60 35", f"same-line grow wrong stdout: {ir1.stdout!r}"
        run_timed([READELF, "-WS", out_inc])
        run_timed([DWARFDUMP, "--verify", out_inc])
        assert same_ms < 4.0, f"same-line grow slow (Tier 4?): {same_ms:.3f} ms"

        # Multi-line growth (grows code AND .debug_line)
        with open(ai_c, "w") as f:
            f.write(
                "int f1(int x) {\n"
                "    volatile int a = x + 1;\n"
                "    volatile int b = a + 2;\n"
                "    volatile int c = b + 3;\n"
                "    volatile int d = c + 4;\n"
                "    volatile int e = d + 5;\n"
                "    volatile int g = e + 6;\n"
                "    volatile int h = g + 7;\n"
                "    volatile int i = h + 8;\n"
                "    volatile int j = i + 9;\n"
                "    return j + 54;\n"
                "}\n"
                "int f2(int x) { return x * 3 + 5; }\n"
                "int (*tbl[2])(int) = {f1, f2};\n"
            )
        run_timed([CLANG, "-c", "-O2", "-g", "-fPIE", ai_c, "-o", ai_o])
        bump_mtime(ai_o)
        multi_ms, _ = run_ldc(args_inc, cwd=di)
        _, ir2 = run_timed([out_inc])
        assert ir2.stdout.strip() == "103 26 109 35", f"multi-line grow wrong stdout: {ir2.stdout!r}"
        run_timed([READELF, "-WS", out_inc])
        run_timed([DWARFDUMP, "--verify", out_inc])
        assert multi_ms < 4.0, f"multi-line grow slow (Tier 4?): {multi_ms:.3f} ms"
        print(
            f"[PASS] 4. edit1-grow --incremental: seed={seed_ms:.3f}ms "
            f"same-line={same_ms:.3f}ms multi-line={multi_ms:.3f}ms readelf+dwarfdump OK"
        )

        # 5. Edge cases: deleted output, structural fallback, @response file
        de = os.path.join(DW, "edge_cases")
        os.makedirs(de, exist_ok=True)
        ae_c = os.path.join(de, "a.c")
        be_c = os.path.join(de, "b.c")
        ae_o = os.path.join(de, "a.o")
        be_o = os.path.join(de, "b.o")
        out_e = os.path.join(de, "out.e")
        out_e_base = os.path.join(de, "out.e.base")
        with open(ae_c, "w") as f:
            f.write("int f1(int x) { return x + 11; }\n")
        with open(be_c, "w") as f:
            f.write("#include <stdio.h>\nint f1(int x);\nint main(void){printf(\"%d\\n\", f1(4)); return 0;}\n")
        run_timed([CLANG, "-c", "-O2", "-fPIE", ae_c, "-o", ae_o])
        run_timed([CLANG, "-c", "-O2", "-fPIE", be_c, "-o", be_o])
        args_e = build_link_args(c_pre, [ae_o, be_o], c_suf, out_e)
        args_e_base = build_link_args(c_pre, [ae_o, be_o], c_suf, out_e_base)
        run_ldc(args_e, cwd=de)
        run_timed([COMPILER_BASE, "link-foreign"] + args_e_base, cwd=de, capture=False)
        h_e = sha256_file(out_e)
        assert h_e == sha256_file(out_e_base)

        # Deleted output recovery
        os.unlink(out_e)
        del_ms, _ = run_ldc(args_e, cwd=de)
        assert os.path.exists(out_e) and sha256_file(out_e) == h_e

        # Structural fallback (add new exported symbol f3 called from b.o)
        with open(ae_c, "w") as f:
            f.write("int f1(int x) { return x + 11; }\nint f3(int x) { return x + 77; }\n")
        with open(be_c, "w") as f:
            f.write("#include <stdio.h>\nint f1(int x);\nint f3(int x);\nint main(void){printf(\"%d %d\\n\", f1(4), f3(3)); return 0;}\n")
        run_timed([CLANG, "-c", "-O2", "-fPIE", ae_c, "-o", ae_o])
        run_timed([CLANG, "-c", "-O2", "-fPIE", be_c, "-o", be_o])
        bump_mtime(ae_o)
        bump_mtime(be_o)
        fb_ms, _ = run_ldc(args_e, cwd=de)
        run_timed([COMPILER_BASE, "link-foreign"] + args_e_base, cwd=de, capture=False)
        assert sha256_file(out_e) == sha256_file(out_e_base)
        _, fbr = run_timed([out_e])
        assert fbr.stdout.strip() == "15 80"
        fb_warm_ms, _ = run_ldc(args_e, cwd=de)
        assert fb_warm_ms < 2.0, f"post-fallback warm0 slow: {fb_warm_ms:.3f} ms"

        # @response file test
        rsp = os.path.join(de, "args.rsp")
        out_r1 = os.path.join(de, "rsp1.out")
        out_r2 = os.path.join(de, "rsp2.out")
        args_r1 = build_link_args(c_pre, [ae_o, be_o], c_suf, out_r1)
        args_r1_base = build_link_args(c_pre, [ae_o, be_o], c_suf, out_e_base)
        with open(rsp, "w") as f:
            f.write("\n".join(args_r1) + "\n")
        run_ldc([f"@{rsp}"], cwd=de)
        run_timed([COMPILER_BASE, "link-foreign"] + args_r1_base, cwd=de, capture=False)
        assert sha256_file(out_r1) == sha256_file(out_e_base)

        with open(ae_c, "w") as f:
            f.write("int f1(int x) { return x + 29; }\nint f3(int x) { return x + 77; }\n")
        run_timed([CLANG, "-c", "-O2", "-fPIE", ae_c, "-o", ae_o])
        bump_mtime(ae_o)
        rsp_edit_ms, _ = run_ldc([f"@{rsp}"], cwd=de)
        run_timed([COMPILER_BASE, "link-foreign"] + args_r1_base, cwd=de, capture=False)
        assert sha256_file(out_r1) == sha256_file(out_e_base)
        assert rsp_edit_ms < 3.0, f"@rsp edit1-exact slow: {rsp_edit_ms:.3f} ms"

        args_r2 = build_link_args(c_pre, [ae_o, be_o], c_suf, out_r2)
        with open(rsp, "w") as f:
            f.write("\n".join(args_r2) + "\n")
        bump_mtime(rsp)
        run_ldc([f"@{rsp}"], cwd=de)
        assert sha256_file(out_r2) == sha256_file(out_e_base)
        print(
            f"[PASS] 5. Edge cases: deleted_rec={del_ms:.3f}ms fallback={fb_ms:.3f}ms->"
            f"warm={fb_warm_ms:.3f}ms @rsp_edit={rsp_edit_ms:.3f}ms @rsp_retarg OK"
        )

        # 6. 10-workload corpus edit1-exact byte-identity verification
        print("=== 6. 10-workload corpus edit1-exact byte identity ===")
        for inp in WORKLOADS:
            cwd_w, raw_w = load_list_entry(inp, "buster_ld")
            wdir = os.path.join(DW, "corpus", inp)
            os.makedirs(wdir, exist_ok=True)
            work_o = os.path.join(wdir, "work.o")
            edit_o = os.path.join(wdir, "edit.o")
            daemon_out = os.path.join(wdir, "daemon.out")
            base_out = os.path.join(wdir, "base_edit.out")

            # Parse args (skip binary path and --lanes N, replace first non-crt .o and -o target)
            ld_args = []
            base_edit_args = []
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
                if not a.startswith("--build-id"):
                    # Wait: keep compiler-base identical by checking whether base row has --build-id!
                    base_edit_args.append(a)
                else:
                    base_edit_args.append(a)
                i += 1
            assert orig_obj is not None, f"no user .o found for {inp}"

            # Check exact flags in base row so base comparison uses identical flags
            _, base_row = load_list_entry(inp, "base")
            if "--build-id" not in base_row:
                base_edit_args = [a for a in base_edit_args if a != "--build-id"]
                ld_args = [a for a in ld_args if a != "--build-id"]

            seed_ms, _ = run_ldc(ld_args, cwd=cwd_w)
            _, mut_res = run_timed(["python3", MUTATE_PY, work_o, edit_o])
            shutil.copy2(edit_o, work_o)
            bump_mtime(work_o)
            edit_ms, _ = run_ldc(ld_args, cwd=cwd_w)
            cold_ms, _ = run_timed([COMPILER_BASE, "link-foreign"] + base_edit_args, cwd=cwd_w)

            hd = sha256_file(daemon_out)
            hb = sha256_file(base_out)
            assert hd == hb, f"CORPUS MISMATCH {inp}: daemon={hd} base={hb}"
            print(
                f"  MATCH corpus.{inp:11s} seed={seed_ms:7.3f}ms cold_base={cold_ms:7.3f}ms "
                f"edit1_exact={edit_ms:6.3f}ms speedup={cold_ms/edit_ms:6.1f}x sha={hd[:16]} ({mut_res.stdout.strip()})"
            )

        # 7. Clean shutdown (--stop)
        _, stop_res = run_timed([BUSTER_LD, "--stop", "--socket", SOCK])
        daemon_proc.wait(timeout=5)
        assert daemon_proc.returncode == 0, f"daemon exited {daemon_proc.returncode}"
        assert not os.path.exists(SOCK), "socket file still exists after --stop"
        print("[PASS] 7. Clean --stop verified (socket removed, daemon exited 0)")
        print("DAEMON_VERIFY_ALL_PASS")
    finally:
        cleanup()


if __name__ == "__main__":
    main()
