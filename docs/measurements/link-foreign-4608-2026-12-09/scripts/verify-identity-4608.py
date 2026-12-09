#!/usr/bin/env python3
import hashlib
import os
import shutil
import subprocess
import sys

HOME = os.path.expanduser("~")
BASE_D = os.path.join(HOME, "buster-fast-bench", "4273-antigravity")
CUR_D = os.path.join(HOME, "buster-fast-bench", "4608-antigravity")
SHM = "/dev/shm/4608-antigravity/identity"

COMPILER_BASE = os.path.join(BASE_D, "bin", "compiler-base")
COMPILER_CUR = os.path.join(CUR_D, "repo", "build", "compiler")
LD_MAIN = os.path.join(CUR_D, "bin", "buster-ld-main")
LD_CUR = os.path.join(CUR_D, "bin", "buster-ld-cur")
LDC_CUR = os.path.join(CUR_D, "bin", "buster-ldc-cur")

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
            b = f.read(1 << 20)
            if not b:
                break
            h.update(b)
    return h.hexdigest()


def load_rows(list_path):
    rows = {}
    with open(list_path) as f:
        for line in f:
            line = line.rstrip("\n")
            if not line:
                continue
            cols = line.split("\t")
            rows[cols[0]] = (cols[1], cols[2], cols[3:])
    return rows


def rewrite_out(args, out_path):
    out = list(args)
    for i in range(len(out) - 1):
        if out[i] == "-o":
            out[i + 1] = out_path
        elif out[i].startswith("-o") and len(out[i]) > 2:
            out[i] = "-o" + out_path
    return out


def run_entry(pin, cwd, cmd):
    full = (["taskset", "-c", pin] if pin != "all" else []) + cmd
    res = subprocess.run(full, cwd=cwd, stdout=subprocess.DEVNULL, stderr=subprocess.PIPE, text=True)
    if res.returncode != 0:
        raise RuntimeError(f"failed rc={res.returncode}: {' '.join(full)}\n{res.stderr}")


def main():
    shutil.rmtree(SHM, ignore_errors=True)
    os.makedirs(SHM, exist_ok=True)
    count = 0
    try:
        for inp in WORKLOADS:
            wdir = os.path.join(SHM, inp)
            os.makedirs(wdir, exist_ok=True)
            for mode in ("1t", "mt"):
                list_path = os.path.join(BASE_D, "lists", "wave6", f"{inp}.{mode}.list")
                rows = load_rows(list_path)
                suf = "_1t" if mode == "1t" else ""

                pin_b, cwd_b, args_b = rows[f"base{suf}"]
                out_base = os.path.join(wdir, f"base{suf}.out")
                cmd_base = rewrite_out([COMPILER_BASE] + args_b[1:], out_base)
                run_entry(pin_b, cwd_b, cmd_base)
                h_base = sha256_file(out_base)

                pin_l, cwd_l, args_l = rows[f"buster_ld{suf}"]
                out_main = os.path.join(wdir, f"main_ld{suf}.out")
                cmd_main = rewrite_out([LD_MAIN] + args_l[1:], out_main)
                run_entry(pin_l, cwd_l, cmd_main)
                h_main = sha256_file(out_main)
                if h_main != h_base:
                    raise RuntimeError(f"MISMATCH {inp}.{mode}.main_ld {h_main} vs base {h_base}")

                out_comp = os.path.join(wdir, f"cur_compiler{suf}.out")
                cmd_comp = rewrite_out([COMPILER_CUR] + args_b[1:], out_comp)
                run_entry(pin_b, cwd_b, cmd_comp)
                h_comp = sha256_file(out_comp)
                if h_comp != h_base:
                    raise RuntimeError(f"MISMATCH {inp}.{mode}.compiler {h_comp} vs base {h_base}")
                count += 1
                print(f"MATCH {count:2d}/40 {inp}.{mode}.compiler {h_comp}", flush=True)

                out_cur = os.path.join(wdir, f"cur_ld{suf}.out")
                cmd_cur = rewrite_out([LD_CUR] + args_l[1:], out_cur)
                run_entry(pin_l, cwd_l, cmd_cur)
                h_cur = sha256_file(out_cur)
                if h_cur != h_base:
                    raise RuntimeError(f"MISMATCH {inp}.{mode}.buster_ld {h_cur} vs base {h_base}")
                count += 1
                print(f"MATCH {count:2d}/40 {inp}.{mode}.buster_ld {h_cur}", flush=True)

                for p in (out_base, out_main, out_comp, out_cur):
                    if os.path.exists(p):
                        os.unlink(p)
            shutil.rmtree(wdir, ignore_errors=True)

        print(f"ALL_IDENTICAL ({count}/40)")

        print("=== buster-ldc sibling fallback test ===")
        fb = os.path.join(SHM, "ldc-fallback")
        os.makedirs(fb, exist_ok=True)
        os.symlink(LD_CUR, os.path.join(fb, "buster-ld"))
        shutil.copy2(LDC_CUR, os.path.join(fb, "buster-ldc"))
        rows_hp = load_rows(os.path.join(BASE_D, "lists", "wave6", "hello_pie.mt.list"))
        pin_b, cwd_b, args_b = rows_hp["base"]
        out_hp_base = os.path.join(fb, "base.out")
        run_entry(pin_b, cwd_b, rewrite_out([COMPILER_BASE] + args_b[1:], out_hp_base))
        pin_l, cwd_l, args_l = rows_hp["buster_ld"]
        out_hp_fb = os.path.join(fb, "fb.out")
        env = os.environ.copy()
        env["BUSTER_LD_SOCKET"] = os.path.join(fb, "nonexistent.sock")
        cmd_fb = rewrite_out([os.path.join(fb, "buster-ldc")] + args_l[1:], out_hp_fb)
        res = subprocess.run(cmd_fb, cwd=cwd_l, env=env, stdout=subprocess.DEVNULL, stderr=subprocess.PIPE, text=True)
        if res.returncode != 0:
            raise RuntimeError(f"ldc fallback failed rc={res.returncode}: {res.stderr}")
        h_fb = sha256_file(out_hp_fb)
        h_hp_base = sha256_file(out_hp_base)
        if h_fb != h_hp_base:
            raise RuntimeError(f"MISMATCH ldc sibling fallback {h_fb} vs {h_hp_base}")
        print(f"FALLBACK_IDENTICAL {h_fb}")
    finally:
        shutil.rmtree(SHM, ignore_errors=True)


if __name__ == "__main__":
    main()
