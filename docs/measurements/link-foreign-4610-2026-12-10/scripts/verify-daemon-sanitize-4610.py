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
READELF = "/usr/bin/readelf"
DWARFDUMP = "/usr/bin/llvm-dwarfdump"


def sha256_file(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        while True:
            b = f.read(1 << 20)
            if not b:
                break
            h.update(b)
    return h.hexdigest()


def bump_mtime(path, min_delta_ns=20_000_000):
    st = os.stat(path)
    target_ns = max(time.time_ns(), st.st_mtime_ns + min_delta_ns)
    os.utime(path, ns=(target_ns, target_ns))


def extract_pie_template():
    path = os.path.join(LISTS_DIR, "hello_pie.mt.list")
    with open(path) as f:
        for line in f:
            p = line.rstrip("\n").split("\t")
            if p and p[0] == "buster_ld":
                raw = p[4:]
                break
    out_flags = []
    hello_idx = -1
    i = 0
    while i < len(raw):
        a = raw[i]
        if a == "--lanes":
            i += 2
            continue
        if a == "-o":
            out_flags.extend(["-o", "__OUT__"])
            i += 2
            continue
        if a.endswith("/hello.o"):
            hello_idx = len(out_flags)
            i += 1
            continue
        out_flags.append(a)
        i += 1
    return out_flags[:hello_idx], out_flags[hello_idx:]


def build_args(pre, objs, suf, out_path, extra=()):
    args = list(extra)
    for tok in pre:
        args.append(out_path if tok == "__OUT__" else tok)
    args.extend(objs)
    args.extend(suf)
    return args


def load_list_entry(workload, key="buster_ld"):
    path = os.path.join(LISTS_DIR, f"{workload}.mt.list")
    with open(path) as f:
        for line in f:
            p = line.rstrip("\n").split("\t")
            if p and p[0] == key:
                return p[2], p[3:]
    raise RuntimeError(f"missing {key} in {path}")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--sanitizer", required=True)
    ap.add_argument("--bld", required=True)
    ap.add_argument("--ldc", required=True)
    ap.add_argument("--compiler-base", default=os.path.join(D_4610, "bin", "compiler-base"))
    ap.add_argument("--mutate-py", default=os.path.join(D_4610, "scripts", "mutate_obj.py"))
    ap.add_argument("--log-dir", required=True)
    args = ap.parse_args()

    os.makedirs(args.log_dir, exist_ok=True)
    dw = f"/dev/shm/4610-antigravity/san-{args.sanitizer}"
    shutil.rmtree(dw, ignore_errors=True)
    os.makedirs(dw, exist_ok=True)
    sock = os.path.join(dw, "ld.sock")
    daemon_log_path = os.path.join(args.log_dir, f"{args.sanitizer}.daemon.log")
    client_log_path = os.path.join(args.log_dir, f"{args.sanitizer}.client.log")
    daemon_proc = None

    def check_cmd(cmd, cwd=None, client_log=None):
        res = subprocess.run(cmd, cwd=cwd, capture_output=True, text=True)
        if client_log is not None:
            client_log.write(f"$ {' '.join(cmd)} (rc={res.returncode})\n")
            if res.stdout:
                client_log.write(res.stdout)
            if res.stderr:
                client_log.write(res.stderr)
        if res.returncode != 0:
            raise RuntimeError(f"cmd failed rc={res.returncode}: {' '.join(cmd)}\n{res.stderr}")
        return res

    try:
        with open(client_log_path, "w") as clog:
            with open(daemon_log_path, "w") as dlog:
                daemon_proc = subprocess.Popen(
                    [args.bld, "--daemon", "--socket", sock, "--lanes", "8"],
                    stdout=dlog,
                    stderr=subprocess.STDOUT,
                )
            ok = False
            for _ in range(120):
                if os.path.exists(sock):
                    r = subprocess.run([args.bld, "--ping", "--socket", sock], capture_output=True, text=True)
                    if r.returncode == 0:
                        ok = True
                        break
                time.sleep(0.05)
            assert ok, "sanitized daemon --ping failed"
            print(f"[{args.sanitizer}] daemon started pid={daemon_proc.pid} --ping ok")

            def run_ldc(largs, cwd):
                return check_cmd([args.ldc, "--socket", sock] + largs, cwd=cwd, client_log=clog)

            pre, suf = extract_pie_template()

            # 1. C PIE -O2 -g: seed, warm0, touch1, edit1-exact, deleted recovery
            d1 = os.path.join(dw, "c_pie")
            os.makedirs(d1, exist_ok=True)
            ac, bc = os.path.join(d1, "a.c"), os.path.join(d1, "b.c")
            ao, bo = os.path.join(d1, "a.o"), os.path.join(d1, "b.o")
            out_ldc, out_base = os.path.join(d1, "out.ldc"), os.path.join(d1, "out.base")
            with open(ac, "w") as f:
                f.write("int f1(int x){return x+11;}\nint f2(int x){return x*3+5;}\nint (*tbl[2])(int)={f1,f2};\n")
            with open(bc, "w") as f:
                f.write('#include <stdio.h>\nint f1(int);int f2(int);extern int (*tbl[2])(int);\nint main(void){printf("%d %d %d %d\\n",f1(4),f2(7),tbl[0](10),tbl[1](10));return 0;}\n')
            check_cmd([CLANG, "-c", "-O2", "-g", "-fPIE", ac, "-o", ao])
            check_cmd([CLANG, "-c", "-O2", "-g", "-fPIE", bc, "-o", bo])
            largs = build_args(pre, [ao, bo], suf, out_ldc)
            bargs = build_args(pre, [ao, bo], suf, out_base)
            run_ldc(largs, d1)
            check_cmd([args.compiler_base, "link-foreign"] + bargs, cwd=d1)
            h1 = sha256_file(out_base)
            assert sha256_file(out_ldc) == h1
            run_ldc(largs, d1)
            bump_mtime(ao)
            run_ldc(largs, d1)
            with open(ac, "w") as f:
                f.write("int f1(int x){return x+29;}\nint f2(int x){return x*3+5;}\nint (*tbl[2])(int)={f1,f2};\n")
            check_cmd([CLANG, "-c", "-O2", "-g", "-fPIE", ac, "-o", ao])
            bump_mtime(ao)
            run_ldc(largs, d1)
            check_cmd([args.compiler_base, "link-foreign"] + bargs, cwd=d1)
            h2 = sha256_file(out_base)
            assert sha256_file(out_ldc) == h2
            assert check_cmd([out_ldc]).stdout.strip() == "33 26 39 35"
            os.unlink(out_ldc)
            run_ldc(largs, d1)
            assert sha256_file(out_ldc) == h2
            print(f"[{args.sanitizer}] C PIE seed/warm0/touch1/edit1-exact/deleted PASS")

            # 2. edit1-grow + multi-edit chain --incremental
            d2 = os.path.join(dw, "c_grow")
            os.makedirs(d2, exist_ok=True)
            ac2, bc2 = os.path.join(d2, "a.c"), os.path.join(d2, "b.c")
            ao2, bo2 = os.path.join(d2, "a.o"), os.path.join(d2, "b.o")
            out_inc = os.path.join(d2, "out.inc")
            with open(ac2, "w") as f:
                f.write("int f1(int x){return x+11;}\nint f2(int x){return x*3+5;}\nint (*tbl[2])(int)={f1,f2};\n")
            with open(bc2, "w") as f:
                f.write('#include <stdio.h>\nint f1(int);int f2(int);extern int (*tbl[2])(int);\nint main(void){printf("%d %d %d %d\\n",f1(4),f2(7),tbl[0](10),tbl[1](10));return 0;}\n')
            check_cmd([CLANG, "-c", "-O2", "-g", "-fPIE", ac2, "-o", ao2])
            check_cmd([CLANG, "-c", "-O2", "-g", "-fPIE", bc2, "-o", bo2])
            iargs = build_args(pre, [ao2, bo2], suf, out_inc, extra=["--incremental"])
            run_ldc(iargs, d2)
            with open(ac2, "w") as f:
                f.write("int f1(int x){volatile int a=x+3;volatile int b=a+7;volatile int c=b+9;volatile int d=c+11;volatile int e=d+13;return e+7;}\nint f2(int x){return x*3+5;}\nint (*tbl[2])(int)={f1,f2};\n")
            check_cmd([CLANG, "-c", "-O2", "-g", "-fPIE", ac2, "-o", ao2])
            bump_mtime(ao2)
            run_ldc(iargs, d2)
            assert check_cmd([out_inc]).stdout.strip() == "54 26 60 35"
            check_cmd([DWARFDUMP, "--verify", out_inc])
            with open(ac2, "w") as f:
                f.write("int f1(int x){\nvolatile int a=x+1;\nvolatile int b=a+2;\nvolatile int c=b+3;\nvolatile int d=c+4;\nvolatile int e=d+5;\nvolatile int g=e+6;\nvolatile int h=g+7;\nvolatile int i=h+8;\nvolatile int j=i+9;\nreturn j+54;\n}\nint f2(int x){return x*3+5;}\nint (*tbl[2])(int)={f1,f2};\n")
            check_cmd([CLANG, "-c", "-O2", "-g", "-fPIE", ac2, "-o", ao2])
            bump_mtime(ao2)
            run_ldc(iargs, d2)
            assert check_cmd([out_inc]).stdout.strip() == "103 26 109 35"
            check_cmd([DWARFDUMP, "--verify", out_inc])
            print(f"[{args.sanitizer}] edit1-grow + DWARF PASS")

            # 3. Large single-atom parallel fixup split (>2500 fixups, hits DAEMON_FLOW_READ_CMP/PATCH_ATOMS/PATCH_DEBUG/HASH_CHUNKS under 8 lanes!)
            d3 = os.path.join(dw, "large_atom")
            os.makedirs(d3, exist_ok=True)
            hc, hmc = os.path.join(d3, "big.c"), os.path.join(d3, "main.c")
            ho, hmo = os.path.join(d3, "big.o"), os.path.join(d3, "main.o")
            out_l, out_lb = os.path.join(d3, "out.l"), os.path.join(d3, "out.l.base")
            with open(hmc, "w") as f:
                f.write('#include <stdio.h>\nint big_fn(int x);\nint main(void){printf("%d\\n", big_fn(5)); return 0;}\n')
            check_cmd([CLANG, "-c", "-O2", "-g", "-fPIE", hmc, "-o", hmo])
            calls = "\n".join(["    acc += leaf(acc & 255);" for _ in range(2500)])
            with open(hc, "w") as f:
                f.write("int leaf(int x) { return (x * 7) ^ 3; }\n" + f"int big_fn(int x) {{\n    int acc = x + 1;\n{calls}\n    return acc;\n}}\n")
            check_cmd([CLANG, "-c", "-O1", "-g", "-fPIE", hc, "-o", ho])
            largs_l = build_args(pre, [ho, hmo], suf, out_l)
            bargs_l = build_args(pre, [ho, hmo], suf, out_lb)
            run_ldc(largs_l, d3)
            bump_mtime(ho)
            run_ldc(largs_l, d3)  # touch1 large
            with open(hc, "w") as f:
                f.write("int leaf(int x) { return (x * 7) ^ 3; }\n" + f"int big_fn(int x) {{\n    int acc = x + 2;\n{calls}\n    return acc;\n}}\n")
            check_cmd([CLANG, "-c", "-O1", "-g", "-fPIE", hc, "-o", ho])
            bump_mtime(ho)
            run_ldc(largs_l, d3)
            check_cmd([args.compiler_base, "link-foreign"] + bargs_l, cwd=d3)
            assert sha256_file(out_l) == sha256_file(out_lb)
            print(f"[{args.sanitizer}] large single-atom 8-lane split PASS")

            # 4. Multi-object corpus checks (sqlite_g + raddbg) under 8-lane daemon
            for corp in ("sqlite_g", "raddbg"):
                cwd_w, raw_w = load_list_entry(corp, "buster_ld")
                dc = os.path.join(dw, corp)
                os.makedirs(dc, exist_ok=True)
                wo, eo, go = os.path.join(dc, "work.o"), os.path.join(dc, "edit.o"), os.path.join(dc, "grow.o")
                cout, cbase, cinc = os.path.join(dc, "c.ldc"), os.path.join(dc, "c.base"), os.path.join(dc, "c.inc")
                c_largs, c_bargs = [], []
                orig_obj = None
                i = 1
                while i < len(raw_w):
                    a = raw_w[i]
                    if a == "-o" and i + 1 < len(raw_w):
                        c_largs.extend(["-o", cout])
                        c_bargs.extend(["-o", cbase])
                        i += 2
                        continue
                    if orig_obj is None and a.endswith(".o") and not os.path.basename(a).startswith(("crt", "Scrt")):
                        orig_obj = a
                        shutil.copy2(orig_obj, wo)
                        c_largs.append(wo)
                        c_bargs.append(eo)
                        i += 1
                        continue
                    c_largs.append(a)
                    c_bargs.append(a)
                    i += 1
                run_ldc(c_largs, cwd_w)
                bump_mtime(wo)
                run_ldc(c_largs, cwd_w)  # touch1 (triggers DAEMON_FLOW_READ_CMP!)
                check_cmd(["python3", args.mutate_py, orig_obj, eo])
                shutil.copy2(eo, wo)
                bump_mtime(wo)
                run_ldc(c_largs, cwd_w)  # edit1-exact
                check_cmd([args.compiler_base, "link-foreign"] + c_bargs, cwd=cwd_w)
                assert sha256_file(cout) == sha256_file(cbase)
                shutil.copy2(orig_obj, wo)
                bump_mtime(wo)
                inc_args = ["--incremental"] + [cinc if x == cout else x for x in c_largs]
                run_ldc(inc_args, cwd_w)
                check_cmd(["python3", args.mutate_py, "--grow", "16", orig_obj, go])
                shutil.copy2(go, wo)
                bump_mtime(wo)
                run_ldc(inc_args, cwd_w)  # edit1-grow
                check_cmd([DWARFDUMP, "--verify", cinc])
                print(f"[{args.sanitizer}] {corp} 8-lane daemon touch1/edit1-exact/edit1-grow PASS")

            # 5. Clean --stop
            check_cmd([args.bld, "--stop", "--socket", sock], client_log=clog)
            daemon_proc.wait(timeout=15)
            assert daemon_proc.returncode == 0
            assert not os.path.exists(sock)

        pat = re.compile(r"ERROR:|WARNING:.*Sanitizer|runtime error:|LeakSanitizer|ThreadSanitizer|AddressSanitizer|UndefinedBehaviorSanitizer", re.IGNORECASE)
        for lp in (daemon_log_path, client_log_path):
            txt = open(lp).read()
            m = pat.search(txt)
            if m:
                raise RuntimeError(f"Sanitizer diagnostic in {lp}:\n{txt}")
        print(f"[{args.sanitizer}] SANITIZER_DAEMON_CLEAN (0 errors, 0 leaks, 0 races)")
    finally:
        if daemon_proc is not None and daemon_proc.poll() is None:
            try:
                subprocess.run([args.bld, "--stop", "--socket", sock], capture_output=True, timeout=5)
                daemon_proc.wait(timeout=5)
            except Exception:
                daemon_proc.kill()
                daemon_proc.wait()
        shutil.rmtree(dw, ignore_errors=True)


if __name__ == "__main__":
    main()
