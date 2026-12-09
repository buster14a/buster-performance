#!/usr/bin/env python3
import hashlib
import os
import re
import shutil
import statistics
import subprocess
import sys
import time

ROOT = os.path.expanduser("~/buster-fast-bench/4608-antigravity")
LISTS = os.path.expanduser("~/buster-fast-bench/4273-antigravity/lists/wave5")
BIN_MAIN = os.path.join(ROOT, "bin", "buster-ld-main")
BIN_CUR = os.path.join(ROOT, "bin", "buster-ld-cur")
SHM = "/dev/shm/4608-antigravity"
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
    raise RuntimeError(f"missing buster_ld row in {p}")


def sha256_file(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        while True:
            b = f.read(1 << 20)
            if not b:
                break
            h.update(b)
    return h.hexdigest(), os.path.getsize(path)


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


def run_once(args, cwd, capture_time=False):
    run_args = [args[0], "--time"] + args[1:] if capture_time else args
    t0 = time.monotonic_ns()
    p = subprocess.Popen(
        run_args,
        cwd=cwd,
        stdout=subprocess.DEVNULL,
        stderr=subprocess.PIPE,
        text=True,
    )
    _, status, ru = os.wait4(p.pid, 0)
    wall_ms = (time.monotonic_ns() - t0) / 1e6
    err_txt = p.stderr.read()
    p.stderr.close()
    if status != 0:
        raise RuntimeError(f"failed ({status}) {' '.join(run_args)}: {err_txt}")
    rec = {
        "wall": wall_ms,
        "user": ru.ru_utime * 1e3,
        "sys": ru.ru_stime * 1e3,
        "cpu": (ru.ru_utime + ru.ru_stime) * 1e3,
        "minflt": float(ru.ru_minflt),
    }
    if capture_time:
        rec.update(parse_time_stderr(err_txt))
    return rec


def bench_pair(wl, mode, fresh=False, rounds=7):
    cwd_m, args_m, out_m = load_row(wl, mode, BIN_MAIN, f"{wl}.{mode}.main.out")
    cwd_c, args_c, out_c = load_row(wl, mode, BIN_CUR, f"{wl}.{mode}.cur.out")
    if fresh:
        for p in (out_m, out_c):
            if os.path.exists(p):
                os.unlink(p)
    # Warmup & byte-identity check
    run_once(args_m, cwd_m)
    run_once(args_c, cwd_c)
    hm, sm = sha256_file(out_m)
    hc, sc = sha256_file(out_c)
    if hm != hc or sm != sc:
        raise RuntimeError(f"BYTE MISMATCH {wl}.{mode}: main=({sm},{hm}) cur=({sc},{hc})")

    res_m, res_c = [], []
    for r in range(rounds):
        order = [("m", args_m, cwd_m, out_m, res_m), ("c", args_c, cwd_c, out_c, res_c)]
        if r % 2 == 1:
            order.reverse()
        for _, args, cwd, out_p, dst in order:
            if fresh and os.path.exists(out_p):
                os.unlink(out_p)
            time.sleep(0.01)
            dst.append(run_once(args, cwd))
    for p in (out_m, out_c):
        if os.path.exists(p):
            os.unlink(p)
    return res_m, res_c


def med(recs, key):
    vals = [r[key] for r in recs]
    return statistics.median(vals)


def mn(recs, key):
    return min(r[key] for r in recs)


def main():
    rounds = int(sys.argv[1]) if len(sys.argv) > 1 else 7
    os.makedirs(SHM, exist_ok=True)
    try:
        print(f"Gate bench ({rounds} interleaved rounds per config; outputs byte-identical verified)")
        print(
            f"{'workload':11s} {'cfg':8s} | {'main med':>8s} {'cur med':>8s} {'delta':>7s} | "
            f"{'main min':>8s} {'cur min':>8s} | {'cpu m':>6s} {'cpu c':>6s} | {'minflt m':>8s} {'minflt c':>8s}"
        )
        print("-" * 108)
        summary = {}
        for wl in WORKLOADS:
            for mode, fresh in [("1t", False), ("mt", False), ("mt", True)]:
                cfg = f"{mode}-frsh" if fresh else mode
                rm, rc = bench_pair(wl, mode, fresh=fresh, rounds=rounds)
                mm = med(rm, "wall")
                mc = med(rc, "wall")
                pct = (mc - mm) / mm * 100.0
                cm = med(rm, "cpu")
                cc = med(rc, "cpu")
                fm = med(rm, "minflt")
                fc = med(rc, "minflt")
                print(
                    f"{wl:11s} {cfg:8s} | {mm:7.2f}  {mc:7.2f}  {pct:+6.1f}% | "
                    f"{mn(rm,'wall'):7.2f}  {mn(rc,'wall'):7.2f}  | {cm:6.1f} {cc:6.1f} | {fm:8.0f} {fc:8.0f}"
                )
                summary[(wl, cfg)] = (mm, mc, cm, cc)

        print("\n=== Scaling (1t med / mt warm med) & CPU amp (mt cpu / 1t cpu) ===")
        for wl in WORKLOADS:
            m1, c1, u1m, u1c = summary[(wl, "1t")]
            mm, cm, umm, umc = summary[(wl, "mt")]
            print(
                f"  {wl:11s}: main {m1/mm:.2f}x ({m1:.2f}->{mm:.2f} ms, amp {umm/u1m:.2f}x) | "
                f"cur {c1/cm:.2f}x ({c1:.2f}->{cm:.2f} ms, amp {umc/u1c:.2f}x)"
            )

        print("\n=== --time breakdown (mt warm, median of 3 interleaved rounds, ms) ===")
        for wl in WORKLOADS:
            cwd_m, args_m, out_m = load_row(wl, "mt", BIN_MAIN, f"{wl}.time.m.out")
            cwd_c, args_c, out_c = load_row(wl, "mt", BIN_CUR, f"{wl}.time.c.out")
            run_once(args_m, cwd_m, capture_time=True)
            run_once(args_c, cwd_c, capture_time=True)
            tm, tc = [], []
            for _ in range(3):
                tm.append(run_once(args_m, cwd_m, capture_time=True))
                tc.append(run_once(args_c, cwd_c, capture_time=True))
            for p in (out_m, out_c):
                if os.path.exists(p):
                    os.unlink(p)
            print(f"  -- {wl} --")
            keys = [k for k in tc[0].keys() if k not in ("wall", "user", "sys", "cpu", "minflt", "lanes")]
            for k in keys:
                vm = statistics.median(r.get(k, 0.0) for r in tm)
                vc = statistics.median(r.get(k, 0.0) for r in tc)
                if max(vm, vc) >= 0.15 or k in ("int_total", "resolve", "convert", "write", "release"):
                    print(f"    {k:22s}: main {vm:6.2f} -> cur {vc:6.2f} ({vc - vm:+6.2f})")

        print("\n=== --time subphase 1t -> mt scaling (cur, median of 3 rounds, ms) ===")
        for wl in ["synth_o", "synthcpp_o", "buster_self", "synthcpp_g"]:
            cwd_1, args_1, out_1 = load_row(wl, "1t", BIN_CUR, f"{wl}.time.1t.out")
            cwd_m, args_m, out_m = load_row(wl, "mt", BIN_CUR, f"{wl}.time.mt.out")
            run_once(args_1, cwd_1, capture_time=True)
            run_once(args_m, cwd_m, capture_time=True)
            t1, tm = [], []
            for _ in range(3):
                t1.append(run_once(args_1, cwd_1, capture_time=True))
                tm.append(run_once(args_m, cwd_m, capture_time=True))
            for p in (out_1, out_m):
                if os.path.exists(p):
                    os.unlink(p)
            print(f"  -- {wl} (cur 1t -> mt) --")
            keys = [k for k in tm[0].keys() if k not in ("wall", "user", "sys", "cpu", "minflt", "lanes")]
            for k in keys:
                v1 = statistics.median(r.get(k, 0.0) for r in t1)
                vm = statistics.median(r.get(k, 0.0) for r in tm)
                if max(v1, vm) >= 0.25 or k in ("int_total", "resolve", "convert", "write", "release"):
                    sc = (v1 / vm) if vm > 0.005 else 0.0
                    print(f"    {k:22s}: 1t {v1:6.2f} -> mt {vm:6.2f} ({sc:5.2f}x)")
    finally:
        shutil.rmtree(SHM, ignore_errors=True)


if __name__ == "__main__":
    main()
