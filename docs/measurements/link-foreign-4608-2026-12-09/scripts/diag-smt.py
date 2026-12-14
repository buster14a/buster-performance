#!/usr/bin/env python3
import os
import re
import resource
import statistics
import subprocess
import time

ROOT = os.path.expanduser("~/buster-fast-bench/4608-antigravity")
LISTS = os.path.expanduser("~/buster-fast-bench/4273-antigravity/lists/wave5")
BIN = os.path.join(ROOT, "bin", "buster-ld-main")
SHM = "/dev/shm/4608-antigravity"
WORKLOADS = ["synthcpp_o", "synth_o", "buster_self", "synthcpp_g"]


def load_row(wl):
    p = os.path.join(LISTS, f"{wl}.mt.list")
    with open(p) as f:
        for line in f:
            cols = line.rstrip("\n").split("\t")
            if cols and cols[0] == "buster_ld":
                cwd = cols[2]
                args = [BIN] + cols[4:]
                out_path = os.path.join(SHM, f"{wl}.out")
                for i in range(len(args) - 1):
                    if args[i] == "-o":
                        args[i + 1] = out_path
                # Add --time once right before -o or at index 1
                args = [args[0], "--time"] + args[1:]
                return cwd, args, out_path
    raise RuntimeError(f"missing buster_ld row in {p}")


def parse_time_stderr(txt):
    d = {}
    m = re.search(r"link-foreign:\s+([0-9.]+)\s+ms\s+on\s+(\d+)\s+lanes?", txt)
    if m:
        d["int_total"] = float(m.group(1))
        d["lanes"] = float(m.group(2))
    for line in txt.splitlines():
        s = line.strip()
        for stage in ["resolve", "convert", "write", "release"]:
            if s.startswith(stage + " "):
                parts = s.split()
                d[stage] = float(parts[1])
                if "ms" in parts:
                    rest = parts[parts.index("ms") + 1:]
                    i = 0
                    while i + 1 < len(rest):
                        try:
                            d[f"{stage}.{rest[i]}"] = float(rest[i + 1])
                            i += 2
                        except ValueError:
                            i += 1
    return d


def run_once(args, cwd, pin_cpus=None):
    def preexec():
        if pin_cpus is not None:
            os.sched_setaffinity(0, pin_cpus)

    t0 = time.monotonic_ns()
    p = subprocess.Popen(
        args,
        cwd=cwd,
        stdout=subprocess.DEVNULL,
        stderr=subprocess.PIPE,
        text=True,
        preexec_fn=preexec if pin_cpus is not None else None,
    )
    _, status, ru = os.wait4(p.pid, 0)
    wall_ms = (time.monotonic_ns() - t0) / 1e6
    err_txt = p.stderr.read()
    p.stderr.close()
    if status != 0:
        raise RuntimeError(f"command failed status={status}: {err_txt}")
    rec = {
        "wall": wall_ms,
        "user": ru.ru_utime * 1e3,
        "sys": ru.ru_stime * 1e3,
        "minflt": float(ru.ru_minflt),
        "nvcsw": float(ru.ru_nvcsw),
        "nivcsw": float(ru.ru_nivcsw),
    }
    rec.update(parse_time_stderr(err_txt))
    return rec


def fmt_mmm(vals):
    s = sorted(vals)
    return f"{s[0]:6.2f} / {statistics.median(s):6.2f} / {s[-1]:6.2f}"


def main():
    os.makedirs(SHM, exist_ok=True)
    # Physical cores 0..7 on benchpress (lscpu -e showed CPUs 0-7 map 1:1 to cores 0-7)
    phys_8 = {0, 1, 2, 3, 4, 5, 6, 7}
    for wl in WORKLOADS:
        cwd, args, out_path = load_row(wl)
        if os.path.exists(out_path):
            os.unlink(out_path)
        # 1 warmup each (also creates out_path in-place target)
        run_once(args, cwd, None)
        run_once(args, cwd, phys_8)

        unpinned = []
        pinned = []
        rounds = 10
        for r in range(rounds):
            time.sleep(0.015)
            if r % 2 == 0:
                unpinned.append(run_once(args, cwd, None))
                time.sleep(0.015)
                pinned.append(run_once(args, cwd, phys_8))
            else:
                pinned.append(run_once(args, cwd, phys_8))
                time.sleep(0.015)
                unpinned.append(run_once(args, cwd, None))
        if os.path.exists(out_path):
            os.unlink(out_path)

        print(f"\n================ {wl} (10 rounds each, min / med / max ms) ================")
        for label, data in [("unpinned", unpinned), ("phys_0-7", pinned)]:
            print(
                f"  {label:8s}: wall={fmt_mmm([d['wall'] for d in data])}  "
                f"user={statistics.median(d['user'] for d in data):6.1f}  "
                f"sys={statistics.median(d['sys'] for d in data):5.1f}  "
                f"minflt={statistics.median(d['minflt'] for d in data):6.0f}  "
                f"vcsw={statistics.median(d['nvcsw'] for d in data):4.0f}  "
                f"ivcsw={statistics.median(d['nivcsw'] for d in data):3.0f}"
            )
            print(f"    wall rounds: {[round(d['wall'], 2) for d in data]}")
        keys = [k for k in unpinned[0].keys() if k not in ("wall", "user", "sys", "minflt", "nvcsw", "nivcsw", "lanes")]
        print("  --- subphases (min / med / max ms) ---")
        for k in keys:
            u_vals = [d[k] for d in unpinned if k in d]
            p_vals = [d[k] for d in pinned if k in d]
            if not u_vals or not p_vals:
                continue
            if max(u_vals) >= 0.35 or max(p_vals) >= 0.35:
                print(f"    {k:22s} | unpin: {fmt_mmm(u_vals)} | pin0-7: {fmt_mmm(p_vals)}")


if __name__ == "__main__":
    main()
