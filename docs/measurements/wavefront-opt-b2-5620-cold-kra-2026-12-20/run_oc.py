#!/usr/bin/env python3
import csv, os, statistics, subprocess

EVENTS = ["r02aa:u", "r01aa:u"]

def run_one(bin_path, wfir, kernel, iters, only_fn, load_only=False):
    cmd = ["taskset", "-c", "2", "perf", "stat", "-x,", "-e", ",".join(EVENTS), bin_path, "--dump", wfir]
    if load_only:
        cmd.append("--load-only")
    else:
        cmd += ["--kernel", kernel, "--iters", str(iters)]
        if only_fn:
            cmd += ["--only-fn", only_fn]
    p = subprocess.run(cmd, capture_output=True, text=True, check=True)
    vals = {}
    for line in p.stderr.splitlines():
        parts = line.split(",")
        if len(parts) >= 5 and parts[0].strip().isdigit():
            if parts[4].strip() and float(parts[4].strip()) < 99.9:
                raise RuntimeError(f"mux: {line}")
            vals[parts[2].strip()] = int(parts[0].strip())
    return vals

bdir = os.path.expanduser("~/buster-fast-bench/5620-neon/bin")
wdir = os.path.expanduser("~/buster-fast-bench/5620-neon/wfir")
out_csv = os.path.expanduser("~/buster-fast-bench/5620-neon/out/oc_uops.csv")

print("--- START HOST STATE ---")
subprocess.run("ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6; cat /proc/loadavg", shell=True)

wls = [
    ("sqlite3_steady", f"{wdir}/sqlite3.wfir", 10, None),
    ("sqlite3_vdbe",   f"{wdir}/sqlite3.wfir", 150, "sqlite3VdbeExec"),
    ("raddbg_steady",  f"{wdir}/raddbg.wfir",  5, None),
    ("lvm_steady",     f"{wdir}/lvm.wfir",     100, None),
]
arms = ["base", "cold", "outline"]
pads = [0, 512, 1024]
rows = []
for name, wfir, iters, only_fn in wls:
    for mode, is_load in [("load", True), ("match", False), ("all", False)]:
        for pad in pads:
            for arm in arms:
                v = run_one(f"{bdir}/b2_{arm}_p{pad}", wfir, mode, iters, only_fn, is_load)
                rows.append({"wl": name, "mode": mode, "pad": pad, "arm": arm, "iters": iters, **v})
    print(f"\n=== 0%-mux Op-Cache: {name} ===")
    for arm in arms:
        oc_all, dec_all, oc_kr, dec_kr = [], [], [], []
        for pad in pads:
            g = lambda m, ev: next(r[ev] for r in rows if r["wl"]==name and r["mode"]==m and r["pad"]==pad and r["arm"]==arm)
            oa = (g("all","r02aa:u") - g("load","r02aa:u")) / iters
            da = (g("all","r01aa:u") - g("load","r01aa:u")) / iters
            ok = (g("all","r02aa:u") - g("match","r02aa:u")) / iters
            dk = (g("all","r01aa:u") - g("match","r01aa:u")) / iters
            oc_all.append(100.0 * oa / (oa + da))
            oc_kr.append(100.0 * ok / (ok + dk))
        print(f"  {arm:7s}: All-B2 OC={statistics.median(oc_all):5.2f}%  K-RA OC={statistics.median(oc_kr):5.2f}%")

print("--- END HOST STATE ---")
subprocess.run("ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6; cat /proc/loadavg", shell=True)
with open(out_csv, "w", newline="") as f:
    w = csv.DictWriter(f, fieldnames=["wl", "mode", "pad", "arm", "iters", "r02aa:u", "r01aa:u"])
    w.writeheader()
    w.writerows(rows)
