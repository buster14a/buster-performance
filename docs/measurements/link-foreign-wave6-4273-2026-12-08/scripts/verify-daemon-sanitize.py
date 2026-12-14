#!/usr/bin/env python3
import argparse
import hashlib
import os
import re
import shutil
import subprocess
import sys
import time

D = os.path.expanduser("~/buster-fast-bench/4273-antigravity")
COMPILER_BASE = os.path.join(D, "bin", "compiler-base")
MUTATE_PY = os.path.join(D, "scripts", "mutate_obj.py")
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
    path = os.path.join(D, "lists", "wave6", "hello_pie.mt.list")
    with open(path) as f:
        for line in f:
            p = line.rstrip("\n").split("\t")
            if p and p[0] == "buster_ld":
                raw = p[4:]
                break
    out_flags, pre, suf = [], [], []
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
    pre = out_flags[:hello_idx]
    suf = out_flags[hello_idx:]
    return pre, suf


def build_args(pre, objs, suf, out_path, extra=()):
    args = list(extra)
    for tok in pre:
        args.append(out_path if tok == "__OUT__" else tok)
    args.extend(objs)
    args.extend(suf)
    return args


def load_list_entry(workload, key="buster_ld"):
    path = os.path.join(D, "lists", "wave6", f"{workload}.mt.list")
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
    ap.add_argument("--log-dir", required=True)
    args = ap.parse_args()

    os.makedirs(args.log_dir, exist_ok=True)
    dw = f"/dev/shm/4273-antigravity/san-{args.sanitizer}"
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

            # 1. Multi-file C PIE -O2 -g: seed, warm0, touch1, edit1-exact, deleted_rec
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
            check_cmd([COMPILER_BASE, "link-foreign"] + bargs, cwd=d1)
            h1 = sha256_file(out_base)
            assert sha256_file(out_ldc) == h1
            assert check_cmd([out_ldc]).stdout.strip() == "15 26 21 35"

            run_ldc(largs, d1)  # warm0
            assert sha256_file(out_ldc) == h1

            bump_mtime(ao)
            run_ldc(largs, d1)  # touch1
            assert sha256_file(out_ldc) == h1

            with open(ac, "w") as f:
                f.write("int f1(int x){return x+29;}\nint f2(int x){return x*3+5;}\nint (*tbl[2])(int)={f1,f2};\n")
            check_cmd([CLANG, "-c", "-O2", "-g", "-fPIE", ac, "-o", ao])
            bump_mtime(ao)
            run_ldc(largs, d1)  # edit1-exact
            check_cmd([COMPILER_BASE, "link-foreign"] + bargs, cwd=d1)
            h2 = sha256_file(out_base)
            assert sha256_file(out_ldc) == h2
            assert check_cmd([out_ldc]).stdout.strip() == "33 26 39 35"

            os.unlink(out_ldc)
            run_ldc(largs, d1)  # deleted recovery
            assert sha256_file(out_ldc) == h2
            print(f"[{args.sanitizer}] C PIE seed/warm0/touch1/edit1-exact/deleted PASS")

            # 2. edit1-grow --incremental (same-line & multi-line -g)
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
            assert check_cmd([out_inc]).stdout.strip() == "15 26 21 35"

            with open(ac2, "w") as f:
                f.write("int f1(int x){volatile int a=x+3;volatile int b=a+7;volatile int c=b+9;volatile int d=c+11;volatile int e=d+13;return e+7;}\nint f2(int x){return x*3+5;}\nint (*tbl[2])(int)={f1,f2};\n")
            check_cmd([CLANG, "-c", "-O2", "-g", "-fPIE", ac2, "-o", ao2])
            bump_mtime(ao2)
            run_ldc(iargs, d2)
            assert check_cmd([out_inc]).stdout.strip() == "54 26 60 35"
            check_cmd([READELF, "-WS", out_inc])
            check_cmd([DWARFDUMP, "--verify", out_inc])

            with open(ac2, "w") as f:
                f.write("int f1(int x){\nvolatile int a=x+1;\nvolatile int b=a+2;\nvolatile int c=b+3;\nvolatile int d=c+4;\nvolatile int e=d+5;\nvolatile int g=e+6;\nvolatile int h=g+7;\nvolatile int i=h+8;\nvolatile int j=i+9;\nreturn j+54;\n}\nint f2(int x){return x*3+5;}\nint (*tbl[2])(int)={f1,f2};\n")
            check_cmd([CLANG, "-c", "-O2", "-g", "-fPIE", ac2, "-o", ao2])
            bump_mtime(ao2)
            run_ldc(iargs, d2)
            assert check_cmd([out_inc]).stdout.strip() == "103 26 109 35"
            check_cmd([READELF, "-WS", out_inc])
            check_cmd([DWARFDUMP, "--verify", out_inc])
            print(f"[{args.sanitizer}] edit1-grow same-line + multi-line + DWARF PASS")

            # 3. Structural fallback + @response
            with open(ac, "w") as f:
                f.write("int f1(int x){return x+11;}\nint f3(int x){return x+77;}\n")
            with open(bc, "w") as f:
                f.write('#include <stdio.h>\nint f1(int);int f3(int);int main(void){printf("%d %d\\n",f1(4),f3(3));return 0;}\n')
            check_cmd([CLANG, "-c", "-O2", "-g", "-fPIE", ac, "-o", ao])
            check_cmd([CLANG, "-c", "-O2", "-g", "-fPIE", bc, "-o", bo])
            bump_mtime(ao)
            bump_mtime(bo)
            run_ldc(largs, d1)
            check_cmd([COMPILER_BASE, "link-foreign"] + bargs, cwd=d1)
            assert sha256_file(out_ldc) == sha256_file(out_base)
            assert check_cmd([out_ldc]).stdout.strip() == "15 80"

            rsp = os.path.join(d1, "args.rsp")
            with open(rsp, "w") as f:
                f.write("\n".join(largs) + "\n")
            run_ldc([f"@{rsp}"], d1)
            assert sha256_file(out_ldc) == sha256_file(out_base)
            print(f"[{args.sanitizer}] fallback + @rsp PASS")

            # 4. Multi-object corpus check under 8-lane daemon (sqlite_g)
            cwd_w, raw_w = load_list_entry("sqlite_g", "buster_ld")
            dsq = os.path.join(dw, "sqlite_g")
            os.makedirs(dsq, exist_ok=True)
            wo, eo = os.path.join(dsq, "work.o"), os.path.join(dsq, "edit.o")
            sq_out, sq_base = os.path.join(dsq, "sq.ldc"), os.path.join(dsq, "sq.base")
            sq_largs, sq_bargs = [], []
            orig_obj = None
            i = 1
            while i < len(raw_w):
                a = raw_w[i]
                if a == "-o" and i + 1 < len(raw_w):
                    sq_largs.extend(["-o", sq_out])
                    sq_bargs.extend(["-o", sq_base])
                    i += 2
                    continue
                if orig_obj is None and a.endswith(".o") and not os.path.basename(a).startswith(("crt", "Scrt")):
                    orig_obj = a
                    shutil.copy2(orig_obj, wo)
                    sq_largs.append(wo)
                    sq_bargs.append(eo)
                    i += 1
                    continue
                sq_largs.append(a)
                sq_bargs.append(a)
                i += 1
            run_ldc(sq_largs, cwd_w)
            check_cmd(["python3", MUTATE_PY, wo, eo])
            shutil.copy2(eo, wo)
            bump_mtime(wo)
            run_ldc(sq_largs, cwd_w)
            check_cmd([COMPILER_BASE, "link-foreign"] + sq_bargs, cwd=cwd_w)
            assert sha256_file(sq_out) == sha256_file(sq_base)
            print(f"[{args.sanitizer}] sqlite_g 8-lane daemon edit1-exact PASS")

            # 5. Clean --stop
            check_cmd([args.bld, "--stop", "--socket", sock], client_log=clog)
            daemon_proc.wait(timeout=15)
            assert daemon_proc.returncode == 0, f"sanitized daemon exited {daemon_proc.returncode}"
            assert not os.path.exists(sock)

        # Inspect both daemon and client logs for any sanitizer diagnostic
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
