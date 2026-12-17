#!/usr/bin/env python3
"""Parse Sub-Gate 2B (#5259) results.txt and pss_simultaneous.txt and compute SMT-2 speedups & efficiency."""
import re, sys

def parse_vm(s):
    out = {}
    for kv in s.strip().split():
        if "=" in kv:
            k, v = kv.split("=", 1)
            out[k] = int(v)
    return out

def main():
    res_dir = sys.argv[1]
    rows = {}
    wall_only = {}
    with open(f"{res_dir}/results.txt") as f:
        for line in f:
            line = line.strip()
            if line.startswith("CASE "):
                m = re.match(
                    r"^CASE (\S+) \| thp=(\S+) \| cpus=(\S+) \| children (\d+) \| wall median ([0-9.]+) ms "
                    r"(?:\(q1 ([0-9.]+) q3 ([0-9.]+) min ([0-9.]+) max ([0-9.]+)\)|\(min ([0-9.]+) max ([0-9.]+)\)) "
                    r"\| cpu time a rep ([0-9.]+) ms(?: \(u ([0-9.]+) s ([0-9.]+)\))? "
                    r"\| peak RSS sum ([0-9.]+) MB, largest ([0-9.]+) MB"
                    r"(?: \| minflt a rep ([0-9.]+))? "
                    r"\| cycles_per_rep: user=([0-9.]+)M\(([0-9.]+)%\) kernel=([0-9.]+)M\(([0-9.]+)%\) total=([0-9.]+)M "
                    r"\| perf_minflt_per_rep=([0-9.]+)\(([0-9.]+)%\) "
                    r"\| vm0=\[(.*?)\] vm1=\[(.*?)\]$",
                    line
                )
                if not m:
                    print("UNMATCHED CASE:", line)
                    continue
                lbl, thp, cpus = m.group(1), m.group(2), m.group(3)
                n = int(m.group(4))
                wall = float(m.group(5))
                q1 = float(m.group(6)) if m.group(6) else float(m.group(10))
                q3 = float(m.group(7)) if m.group(7) else float(m.group(11))
                cput = float(m.group(12))
                rss_sum = float(m.group(15))
                rss_max = float(m.group(16))
                ucyc = float(m.group(18))
                upct = float(m.group(19))
                kcyc = float(m.group(20))
                kpct = float(m.group(21))
                tcyc = float(m.group(22))
                minflt = float(m.group(23))
                fpct = float(m.group(24))
                vm0 = parse_vm(m.group(25))
                vm1 = parse_vm(m.group(26))
                # reps=9 (+1 warmup = 10 total runs) except raddbg reps=5 (+1 = 6)
                tot_runs = 6.0 if lbl.startswith("raddbg_") else 10.0
                thp_alloc = (vm1.get("thp_fault_alloc", 0) - vm0.get("thp_fault_alloc", 0)) / tot_runs
                thp_fb = (vm1.get("thp_fault_fallback", 0) - vm0.get("thp_fault_fallback", 0)) / tot_runs
                avg_ghz = tcyc / cput if cput > 0 else 0.0
                rows[(lbl, thp)] = {
                    "n": n, "cpus": cpus, "wall": wall, "q1": q1, "q3": q3,
                    "cput": cput, "rss_sum": rss_sum, "rss_max": rss_max,
                    "ucyc": ucyc, "kcyc": kcyc, "tcyc": tcyc, "minflt": minflt,
                    "thp_alloc": thp_alloc, "thp_fb": thp_fb, "ghz": avg_ghz,
                    "min_pct": min(upct, kpct, fpct),
                }
            elif line.startswith("WALL_ONLY "):
                m = re.match(r"^WALL_ONLY (\S+) \| thp=(\S+) \| cpus=(\S+) \| children (\d+) \| wall median ([0-9.]+) ms", line)
                if m:
                    wall_only[(m.group(1), m.group(2))] = float(m.group(5))

    # Print formatted tables per workload
    for wl, pairs, mode in [
        ("musl", [
            ("musl_1t_cpu0", "musl_2smt_cpu0_8", "1T(cpu0) -> 2T-SMT(0,8)"),
            ("musl_7t_phys", "musl_14smt_7cores", "7T(0,1,3-7) -> 14T-SMT(7 cores)"),
            ("musl_8t_parrun_stock", "musl_15smt_allonline", "8T(0-7 stock) -> 15T-SMT(online)"),
        ], "split"),
        ("lua", [
            ("lua_1t_cpu0", "lua_2smt_cpu0_8", "1T(cpu0) -> 2T-SMT(0,8)"),
            ("lua_7t_phys", "lua_14smt_7cores", "7T(0,1,3-7) -> 14T-SMT(7 cores)"),
            ("lua_8t_parrun_stock", "lua_15smt_allonline", "8T(0-7 stock) -> 15T-SMT(online)"),
        ], "split"),
        ("sqlite", [
            ("sqlite_1c_cpu0", "sqlite_2c_smt0_8", "1c(cpu0) -> 2c-SMT(0,8)"),
            ("sqlite_1c_cpu0", "sqlite_2c_phys0_1", "1c(cpu0) -> 2c-2phys(0,1) [ctrl]"),
            ("sqlite_7c_phys", "sqlite_14c_smt7", "7c(7 phys) -> 14c-SMT(7 cores)"),
            ("sqlite_8c_phys0_7", "sqlite_15c_allonline", "8c(0-7) -> 15c-SMT(online)"),
        ], "copies"),
        ("raddbg", [
            ("raddbg_1c_cpu0", "raddbg_2c_smt0_8", "1c(cpu0) -> 2c-SMT(0,8)"),
            ("raddbg_1c_cpu0", "raddbg_2c_phys0_1", "1c(cpu0) -> 2c-2phys(0,1) [ctrl]"),
            ("raddbg_7c_phys", "raddbg_14c_smt7", "7c(7 phys) -> 14c-SMT(7 cores)"),
        ], "copies"),
    ]:
        print(f"\n==================== {wl.upper()} ({mode}) ====================")
        print(f"{'case':22s} | {'THP':3s} | {'N':2s} | {'wall ms':>8s} | {'uCyc M':>8s} | {'kCyc M':>8s} | {'totCyc':>8s} | {'GHz':>5s} | {'minflt':>8s} | {'THPflt':>6s} | {'RSS MB':>7s} | {'wonly':>7s}")
        print("-" * 124)
        for thp in ("on", "off"):
            seen = set()
            for a, b, _ in pairs:
                for k in (a, b):
                    if (k, thp) in rows and k not in seen:
                        seen.add(k)
                        r = rows[(k, thp)]
                        wo = f"{wall_only[(k, thp)]:.3f}" if (k, thp) in wall_only else "-"
                        print(f"{k:22s} | {thp:3s} | {r['n']:2d} | {r['wall']:8.3f} | {r['ucyc']:8.2f} | {r['kcyc']:8.2f} | {r['tcyc']:8.2f} | {r['ghz']:5.2f} | {r['minflt']:8.0f} | {r['thp_alloc']:6.1f} | {r['rss_sum']:7.1f} | {wo:>7s}")
        print("  --- SMT-2 Speedups ---")
        for thp in ("on", "off"):
            for a, b, desc in pairs:
                if (a, thp) in rows and (b, thp) in rows:
                    ra, rb = rows[(a, thp)], rows[(b, thp)]
                    if mode == "split":
                        # Same total work split over more threads -> speedup = wall_a / wall_b
                        sp = ra["wall"] / rb["wall"]
                        pct = (sp - 1.0) * 100.0
                        print(f"  THP={thp:3s} | {desc:34s}: {ra['wall']:7.3f} -> {rb['wall']:7.3f} ms | wall speedup = {sp:.3f}x ({pct:+.1f}%) | totCyc {ra['tcyc']:.1f} -> {rb['tcyc']:.1f} M ({rb['tcyc']/ra['tcyc']:.2f}x)")
                    else:
                        # Throughput = N / wall -> throughput gain = (nb/wall_b) / (na/wall_a)
                        tpa = ra["n"] / ra["wall"]
                        tpb = rb["n"] / rb["wall"]
                        sp = tpb / tpa
                        pct = (sp - 1.0) * 100.0
                        print(f"  THP={thp:3s} | {desc:34s}: {ra['n']:2d}c in {ra['wall']:7.3f} ms ({tpa*1000:.1f}/s) -> {rb['n']:2d}c in {rb['wall']:7.3f} ms ({tpb*1000:.1f}/s) | throughput = {sp:.3f}x ({pct:+.1f}%) | cyc/copy {ra['tcyc']/ra['n']:.1f} -> {rb['tcyc']/rb['n']:.1f} M")

    print("\n==================== SIMULTANEOUS PSS / RSS SNAPSHOTS ====================")
    with open(f"{res_dir}/pss_simultaneous.txt") as f:
        for line in f:
            if line.startswith("PSS "):
                print(" ", line.strip())

if __name__ == "__main__":
    main()
