#!/usr/bin/env python3
import os, subprocess, sys

def out_path(args):
    for i, a in enumerate(args):
        if a == "-o" and i + 1 < len(args):
            return a[2:] if len(a) > 2 else args[i + 1]
        if a.startswith("-o") and len(a) > 2:
            return a[2:]
    return None

def main():
    warm = False
    args_in = sys.argv[1:]
    if args_in and args_in[0] == "--warm":
        warm = True
        args_in = args_in[1:]
    mode = args_in[0]
    suf = "_1t" if mode == "1t" else ""
    extra = args_in[1].split(",") if args_in[1] else []
    inps = args_in[2:]
    D = os.path.expanduser("~/buster-fast-bench/4273-speed-antigravity")
    names = [f"base_ld{suf}", f"cur_ld{suf}"]
    for inp in inps:
        os.makedirs(f"/dev/shm/4273-speed/{inp}", exist_ok=True)
        entries = {}
        with open(f"{D}/lists/ab/{inp}.{mode}.list") as f:
            for line in f:
                p = line.rstrip("\n").split("\t")
                if p and p[0] in names:
                    entries[p[0]] = (p[1], p[2], p[3:])
        for who in names:
            if who not in entries:
                continue
            pin, cwd, args = entries[who]
            out = out_path(args)
            cmd = (["taskset", "-c", pin] if pin != "all" else []) + args + extra
            if out and os.path.exists(out):
                os.unlink(out)
            subprocess.run(cmd, cwd=cwd, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
            if not warm and out and os.path.exists(out):
                os.unlink(out)
            tag = "warm" if warm else "fresh"
            print(f"=== {inp} {who} ({tag}) ===")
            r = subprocess.run(cmd, cwd=cwd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
            sys.stdout.write(r.stdout)
            if r.returncode != 0:
                print(f"EXIT {r.returncode}")
        os.system(f"rm -rf /dev/shm/4273-speed/{inp}")

if __name__ == "__main__":
    main()
