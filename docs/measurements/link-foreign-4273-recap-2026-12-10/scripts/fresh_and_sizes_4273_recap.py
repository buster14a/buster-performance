#!/usr/bin/env python3
import os
import shutil
import statistics
import subprocess
import sys
import time

D = os.path.expanduser("~/buster-fast-bench/4273-recap-antigravity")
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
PEERS = ("bald", "wild", "mold", "lld", "buster")


def out_path(args):
    for i, a in enumerate(args):
        if a == "-o" and i + 1 < len(args):
            return args[i + 1]
        if a.startswith("-o") and len(a) > 2:
            return a[2:]
    return None


def load_list(path):
    entries = {}
    with open(path) as f:
        for line in f:
            line = line.rstrip("\n")
            if not line:
                continue
            parts = line.split("\t")
            entries[parts[0].replace("_1t", "")] = (parts[1], parts[2], parts[3:])
    return entries


def run_fresh(wl, warmups=2, rounds=15):
    list_path = os.path.join(D, "lists", f"{wl}.mt.list")
    results_dir = os.path.join(D, "results", "fresh")
    os.makedirs(results_dir, exist_ok=True)
    shm_wl = f"/dev/shm/4273-recap/{wl}"
    os.makedirs(shm_wl, exist_ok=True)
    entries = load_list(list_path)
    order = [w for w in PEERS if w in entries]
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
                if res.returncode != 0:
                    raise SystemExit(f"FRESH FAIL {wl}.mt {who} round={r} exit={res.returncode}")
                samples[who].append(dt_us)
                rows.append(f"{who}\t{r}\t{dt_us:.1f}\t{res.returncode}\n")
                time.sleep(0.05)
        with open(os.path.join(results_dir, f"{wl}.mt.tsv"), "w") as f:
            f.write("name\tround\twall_us\tstatus\n")
            f.writelines(rows)
        with open(os.path.join(results_dir, f"{wl}.mt.summary.txt"), "w") as f:
            for who in order:
                med_ms = statistics.median(samples[who]) / 1000.0
                line = f"{who:10s} median {med_ms:.3f} ms (n={len(samples[who])})\n"
                f.write(line)
                sys.stdout.write(f"{wl}.mt: {line}")
    finally:
        shutil.rmtree(shm_wl, ignore_errors=True)


def run_sizes():
    os.makedirs(os.path.join(D, "results"), exist_ok=True)
    out_tsv = os.path.join(D, "results", "sizes.tsv")
    rows = ["workload\tlinker\tbytes\n"]
    for wl in WORKLOADS:
        list_path = os.path.join(D, "lists", f"{wl}.mt.list")
        shm_wl = f"/dev/shm/4273-recap/{wl}"
        shutil.rmtree(shm_wl, ignore_errors=True)
        os.makedirs(shm_wl, exist_ok=True)
        entries = load_list(list_path)
        try:
            for who in ("buster", "lld", "bald", "wild", "mold"):
                pin, cwd, args = entries[who]
                out = out_path(args)
                if out and os.path.exists(out):
                    os.unlink(out)
                cmd = (["taskset", "-c", pin] if pin != "all" else []) + args
                subprocess.run(cmd, cwd=cwd, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, check=True)
                sz = os.path.getsize(out)
                rows.append(f"{wl}\t{who}\t{sz}\n")
                os.unlink(out)
        finally:
            shutil.rmtree(shm_wl, ignore_errors=True)
    with open(out_tsv, "w") as f:
        f.writelines(rows)
    sys.stdout.write("".join(rows))


def main():
    mode = sys.argv[1]
    if mode == "fresh":
        wl = sys.argv[2]
        warmups = int(sys.argv[3]) if len(sys.argv) > 3 else 2
        rounds = int(sys.argv[4]) if len(sys.argv) > 4 else 15
        run_fresh(wl, warmups, rounds)
    elif mode == "sizes":
        run_sizes()
    else:
        raise SystemExit(f"unknown mode {mode}")


if __name__ == "__main__":
    main()
