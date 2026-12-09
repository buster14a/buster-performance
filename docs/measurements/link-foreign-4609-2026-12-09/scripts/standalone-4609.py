#!/usr/bin/env python3
import os
import shutil
import statistics
import subprocess
import sys
import time

ROOT = os.path.expanduser("~/buster-fast-bench/4609-antigravity")
LISTS = os.path.expanduser("~/buster-fast-bench/4273-antigravity/lists/wave5")
BIN_CUR = os.path.join(ROOT, "bin", "buster-ld-cur")
SHM = "/dev/shm/4609-antigravity/standalone"
WORKLOADS = ["synth_o", "synth_g", "buster_self", "synthcpp_o", "synthcpp_g"]


def load_row(wl, mode, bin_path, out_name):
    p = os.path.join(LISTS, f"{wl}.{mode}.list")
    target_tag = "buster_ld_1t" if mode == "1t" else "buster_ld"
    with open(p) as f:
        for line in f:
            cols = line.rstrip("\n").split("\t")
            if cols and cols[0] == target_tag:
                cwd = cols[2]
                args = [bin_path] + cols[4:]
                out_path = os.path.join(SHM, out_name)
                for i in range(len(args) - 1):
                    if args[i] == "-o":
                        args[i + 1] = out_path
                return cwd, args, out_path
    raise RuntimeError(f"missing {target_tag} in {p}")


def run_once(args, cwd):
    t0 = time.monotonic_ns()
    p = subprocess.Popen(args, cwd=cwd, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    _, status, ru = os.wait4(p.pid, 0)
    wall_ms = (time.monotonic_ns() - t0) / 1e6
    if status != 0:
        raise RuntimeError(f"failed ({status}) {' '.join(args)}")
    return wall_ms, (ru.ru_utime + ru.ru_stime) * 1e3, float(ru.ru_minflt)


def main():
    rounds = int(sys.argv[1]) if len(sys.argv) > 1 else 9
    os.makedirs(SHM, exist_ok=True)
    try:
        print(f"Standalone non-interleaved cur benchmark ({rounds} rounds per config)")
        print(f"{'workload':11s} {'cfg':8s} | {'med ms':>8s} {'min ms':>8s} {'cpu med':>8s} {'minflt':>8s}")
        print("-" * 62)
        summary = {}
        for wl in WORKLOADS:
            for mode, fresh in [("1t", False), ("mt", False), ("mt", True)]:
                cfg = f"{mode}-frsh" if fresh else mode
                cwd, args, out_p = load_row(wl, mode, BIN_CUR, f"{wl}.{mode}.cur.out")
                if os.path.exists(out_p):
                    os.unlink(out_p)
                run_once(args, cwd)
                if not fresh:
                    run_once(args, cwd)
                walls, cpus, flts = [], [], []
                for _ in range(rounds):
                    if fresh and os.path.exists(out_p):
                        os.unlink(out_p)
                    time.sleep(0.01)
                    w, c, fl = run_once(args, cwd)
                    walls.append(w)
                    cpus.append(c)
                    flts.append(fl)
                if os.path.exists(out_p):
                    os.unlink(out_p)
                mw = statistics.median(walls)
                mc = statistics.median(cpus)
                mf = statistics.median(flts)
                summary[(wl, cfg)] = (mw, mc)
                print(f"{wl:11s} {cfg:8s} | {mw:8.2f} {min(walls):8.2f} {mc:8.1f} {mf:8.0f}")
        print("\n=== Standalone cur scaling (1t -> mt warm) ===")
        for wl in WORKLOADS:
            w1, c1 = summary[(wl, "1t")]
            wm, cm = summary[(wl, "mt")]
            wf, _ = summary[(wl, "mt-frsh")]
            print(f"  {wl:11s}: {w1/wm:.2f}x ({w1:.2f} -> {wm:.2f} ms, mt-frsh {wf:.2f} ms, amp {cm/c1:.2f}x)")
    finally:
        shutil.rmtree(SHM, ignore_errors=True)


if __name__ == "__main__":
    main()
