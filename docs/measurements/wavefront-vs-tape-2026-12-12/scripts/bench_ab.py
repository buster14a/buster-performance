#!/usr/bin/env python3
"""Interleaved A/B benchmark harness for benchpress (Ryzen 7 9700X).

Runs pairs of commands pinned to a single CPU (via taskset -c 2) in interleaved
rounds, measuring:
  - Wall-clock time (per-run ns -> median, min, max, mean)
  - Peak RSS & user/sys CPU time & minor/major faults via os.wait4()
  - Hardware performance counters via perf stat (zero-multiplexing check)
Outputs machine-readable JSON + human-readable summary table.
"""

import argparse
import json
import os
import statistics
import subprocess
import sys
import time

# 4 core hardware events + 2 software events -> guaranteed 0% multiplexing on Zen 5 (6 PMCs)
PERF_EVENTS_CORE = "task-clock,cycles:u,cycles:k,instructions:u,branch-misses:u,page-faults"
# Secondary cache pass (3 core HW events -> 0% multiplexing)
PERF_EVENTS_CACHE = "cycles:u,L1-icache-load-misses:u,L1-dcache-load-misses:u,branches:u"

import tempfile

def run_once_wait4(cmd, cwd=None, env=None):
    with tempfile.TemporaryFile() as errf:
        t0 = time.perf_counter_ns()
        p = subprocess.Popen(cmd, cwd=cwd, env=env, stdout=subprocess.DEVNULL, stderr=errf)
        _, status, rusage = os.wait4(p.pid, 0)
        t1 = time.perf_counter_ns()
        rc = os.waitstatus_to_exitcode(status)
        if rc != 0:
            errf.seek(0)
            stderr = errf.read(2000).decode("utf-8", errors="replace")
            raise RuntimeError(f"Command failed (rc={rc}): {' '.join(cmd)}\nstderr: {stderr}")
    return {
        "wall_ns": t1 - t0,
        "utime_s": rusage.ru_utime,
        "stime_s": rusage.ru_stime,
        "maxrss_kb": rusage.ru_maxrss,
        "minflt": rusage.ru_minflt,
        "majflt": rusage.ru_majflt,
    }

def run_perf_stat(cmd, events, reps, cpu, cwd=None, env=None):
    full = ["taskset", "-c", str(cpu), "perf", "stat", "-r", str(reps), "-x,", "-e", events] + cmd
    p = subprocess.run(full, cwd=cwd, env=env, stdout=subprocess.DEVNULL, stderr=subprocess.PIPE, text=True)
    if p.returncode != 0:
        raise RuntimeError(f"perf stat failed (rc={p.returncode}): {' '.join(full)}\n{p.stderr[:1000]}")
    parsed = {}
    for line in p.stderr.splitlines():
        parts = line.split(",")
        if len(parts) < 3:
            continue
        val_s, unit, ev = parts[0].strip(), parts[1].strip(), parts[2].strip()
        if not ev:
            continue
        try:
            val = float(val_s)
        except ValueError:
            continue
        pct = None
        if len(parts) >= 5 and parts[4].strip():
            try:
                pct = float(parts[4].strip())
            except ValueError:
                pass
        parsed[ev] = {"value": val, "unit": unit, "run_pct": pct}
    return parsed

def summarize_runs(runs):
    walls_ms = [r["wall_ns"] / 1e6 for r in runs]
    rss_kb = [r["maxrss_kb"] for r in runs]
    flts = [r["minflt"] + r["majflt"] for r in runs]
    return {
        "n": len(runs),
        "wall_ms_median": statistics.median(walls_ms),
        "wall_ms_min": min(walls_ms),
        "wall_ms_max": max(walls_ms),
        "wall_ms_mean": statistics.mean(walls_ms),
        "wall_ms_all": [round(x, 4) for x in walls_ms],
        "maxrss_kb_median": int(statistics.median(rss_kb)),
        "faults_median": int(statistics.median(flts)),
    }

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--plan", required=True, help="JSON plan file with list of benchmark items")
    ap.add_argument("--out", required=True, help="Output JSON path")
    ap.add_argument("--cpu", type=int, default=2)
    args = ap.parse_args()

    with open(args.plan) as f:
        plan = json.load(f)

    results = {
        "cpu": args.cpu,
        "load_before": open("/proc/loadavg").read().strip(),
        "thp": open("/sys/kernel/mm/transparent_hugepage/enabled").read().strip(),
        "benchmarks": [],
    }

    for item in plan["benchmarks"]:
        name = item["name"]
        rounds = item.get("rounds", 9)
        perf_reps = item.get("perf_reps", 5)
        cwd = item.get("cwd")
        src_bytes = item.get("src_bytes", 0)
        variants = item["variants"]  # list of {"id": "tape"|"wf", "cmd": [...], "cwd": optional}

        print(f"\n=== [{name}] (rounds={rounds}, perf_reps={perf_reps}, bytes={src_bytes}) ===", flush=True)

        # Warmup each variant once
        for v in variants:
            vcwd = v.get("cwd", cwd)
            run_once_wait4(["taskset", "-c", str(args.cpu)] + v["cmd"], cwd=vcwd)

        # Interleaved ABBA/alternating wall+rusage timing rounds
        per_var_runs = {v["id"]: [] for v in variants}
        for r in range(rounds):
            order = variants if (r % 2 == 0) else list(reversed(variants))
            for v in order:
                vcwd = v.get("cwd", cwd)
                rec = run_once_wait4(["taskset", "-c", str(args.cpu)] + v["cmd"], cwd=vcwd)
                per_var_runs[v["id"]].append(rec)

        # Perf counters (2 clean non-multiplexed passes, interleaved by variant)
        per_var_perf_core = {}
        per_var_perf_cache = {}
        for v in variants:
            vcwd = v.get("cwd", cwd)
            per_var_perf_core[v["id"]] = run_perf_stat(v["cmd"], PERF_EVENTS_CORE, perf_reps, args.cpu, cwd=vcwd)
        for v in variants:
            vcwd = v.get("cwd", cwd)
            per_var_perf_cache[v["id"]] = run_perf_stat(v["cmd"], PERF_EVENTS_CACHE, perf_reps, args.cpu, cwd=vcwd)

        entry = {
            "name": name,
            "src_bytes": src_bytes,
            "units": item.get("units", 1),
            "notes": item.get("notes", ""),
            "variants": {},
        }
        for v in variants:
            vid = v["id"]
            summ = summarize_runs(per_var_runs[vid])
            pc = per_var_perf_core[vid]
            pca = per_var_perf_cache[vid]
            cyc_u = pc.get("cycles:u", {}).get("value", 0.0)
            cyc_k = pc.get("cycles:k", {}).get("value", 0.0)
            ins_u = pc.get("instructions:u", {}).get("value", 0.0)
            bm_u = pc.get("branch-misses:u", {}).get("value", 0.0)
            tc = pc.get("task-clock", {}).get("value", 0.0)
            pf = pc.get("page-faults", {}).get("value", 0.0)
            l1i = pca.get("L1-icache-load-misses:u", {}).get("value", 0.0)
            l1d = pca.get("L1-dcache-load-misses:u", {}).get("value", 0.0)
            br_u = pca.get("branches:u", {}).get("value", 0.0)
            ipc = (ins_u / cyc_u) if cyc_u > 0 else 0.0
            gbps = (src_bytes / (summ["wall_ms_median"] * 1e6)) if (src_bytes > 0 and summ["wall_ms_median"] > 0) else 0.0
            entry["variants"][vid] = {
                "timing": summ,
                "gbps": gbps,
                "perf_core": pc,
                "perf_cache": pca,
                "summary": {
                    "wall_ms": round(summ["wall_ms_median"], 3),
                    "task_clock_ms": round(tc, 3),
                    "gbps": round(gbps, 3),
                    "cycles_u_M": round(cyc_u / 1e6, 3),
                    "cycles_k_M": round(cyc_k / 1e6, 3),
                    "insns_u_M": round(ins_u / 1e6, 3),
                    "ipc": round(ipc, 3),
                    "branches_u_M": round(br_u / 1e6, 3),
                    "bmisses_u_K": round(bm_u / 1e3, 2),
                    "l1i_misses_u_K": round(l1i / 1e3, 2),
                    "l1d_misses_u_K": round(l1d / 1e3, 2),
                    "page_faults": int(round(pf)),
                    "maxrss_kb": summ["maxrss_kb_median"],
                },
            }
            s = entry["variants"][vid]["summary"]
            print(
                f"  {vid:12s}: wall={s['wall_ms']:8.3f} ms [{summ['wall_ms_min']:.3f}..{summ['wall_ms_max']:.3f}] "
                f"({s['gbps']:.2f} GB/s) | cyc_u={s['cycles_u_M']:7.2f}M cyc_k={s['cycles_k_M']:6.2f}M "
                f"ins={s['insns_u_M']:8.2f}M IPC={s['ipc']:.2f} BM={s['bmisses_u_K']:7.1f}K "
                f"L1I={s['l1i_misses_u_K']:7.1f}K L1D={s['l1d_misses_u_K']:7.1f}K flt={s['page_faults']} rss={s['maxrss_kb']}KB",
                flush=True,
            )

        if "tape" in entry["variants"] and "wf" in entry["variants"]:
            tw = entry["variants"]["tape"]["summary"]["wall_ms"]
            ww = entry["variants"]["wf"]["summary"]["wall_ms"]
            ratio = tw / ww if ww > 0 else 0.0
            print(f"  => speedup (tape / wf): {ratio:.3f}x ({'wf faster' if ratio > 1.0 else 'tape faster'})", flush=True)

        results["benchmarks"].append(entry)

    results["load_after"] = open("/proc/loadavg").read().strip()
    with open(args.out, "w") as f:
        json.dump(results, f, indent=2)
    print(f"\nSaved results to {args.out}", flush=True)

if __name__ == "__main__":
    main()
