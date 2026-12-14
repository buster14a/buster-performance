#!/usr/bin/env python3
import os
import shutil
import statistics
import subprocess
import sys
import time


def out_path(args):
    for i, a in enumerate(args):
        if a == "-o" and i + 1 < len(args):
            return args[i + 1]
        if a.startswith("-o") and len(a) > 2:
            return a[2:]
    return None


def main():
    list_path, results_dir, name = sys.argv[1], sys.argv[2], sys.argv[3]
    warmups = int(sys.argv[4]) if len(sys.argv) > 4 else 2
    rounds = int(sys.argv[5]) if len(sys.argv) > 5 else 15
    os.makedirs(results_dir, exist_ok=True)
    inp = name.split(".")[0]
    shm_wl = f"/dev/shm/4609-antigravity/{inp}"
    os.makedirs(shm_wl, exist_ok=True)
    entries = {}
    with open(list_path) as f:
        for line in f:
            line = line.rstrip("\n")
            if not line:
                continue
            parts = line.split("\t")
            who = parts[0]
            if who in ("main", "cur"):
                entries[who] = (parts[1], parts[2], parts[3:])
    order = [w for w in ("main", "cur") if w in entries]
    try:
        for _ in range(warmups):
            for who in order:
                pin, cwd, args = entries[who]
                out = out_path(args)
                if out and os.path.exists(out):
                    os.unlink(out)
                cmd = (["taskset", "-c", pin] if pin != "all" else []) + args
                subprocess.run(cmd, cwd=cwd, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, check=True)
        samples = {who: [] for who in order}
        rows = []
        for r in range(rounds):
            rot = order[r % len(order):] + order[:r % len(order)]
            for who in rot:
                pin, cwd, args = entries[who]
                out = out_path(args)
                if out and os.path.exists(out):
                    os.unlink(out)
                cmd = (["taskset", "-c", pin] if pin != "all" else []) + args
                t0 = time.monotonic_ns()
                res = subprocess.run(cmd, cwd=cwd, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
                dt_us = (time.monotonic_ns() - t0) / 1000.0
                samples[who].append(dt_us)
                rows.append(f"{who}\t{r}\t{dt_us:.1f}\t{res.returncode}\n")
                if res.returncode != 0:
                    raise SystemExit(f"FRESH FAIL {name} {who} round={r} exit={res.returncode}")
                time.sleep(0.05)
        with open(os.path.join(results_dir, f"{name}.tsv"), "w") as f:
            f.write("name\tround\twall_us\tstatus\n")
            f.writelines(rows)
        with open(os.path.join(results_dir, f"{name}.summary.txt"), "w") as f:
            for who in order:
                med_ms = statistics.median(samples[who]) / 1000.0
                line = f"{who:10s} median {med_ms:.3f} ms (n={len(samples[who])})\n"
                f.write(line)
                sys.stdout.write(f"{name}: {line}")
    finally:
        shutil.rmtree(shm_wl, ignore_errors=True)


if __name__ == "__main__":
    main()
