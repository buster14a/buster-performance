#!/usr/bin/env python3
# reduce.py RESULTS_DIR OUT_DIR: reduces this record's cohorts (allcore cohort's rows, perf stat's memory-controller
# counts and buster-wf --bench-warm's reports) to tables/*.tsv. Every figure is per compile.
#   cold cohorts (c.*, pc.*, e.*): a run is one compile; medians over the interior runs (each worker's runs but its
#     first and last), pooled over rounds; throughput is workers * bytes / the median wall.
#   warm cohorts (m.*, n.*, pm.*, pn.*): a run is one process of 1 + REPS compiles; counters are divided by 1 + REPS;
#     ms a compile is the process's own report (its REPS timed compiles); throughput is the workers' bytes / ms summed.
#   memory controllers: (count - the round's idle rate * the cohort's window) * 64 bytes, over the cohort's compiles;
#     GB/s over the cohort's span; bus utilization is data_slot_clks / 2 / mem_clk (perf's umc_data_bus_utilization).
import csv, glob, os, re, statistics, sys

BYTES = 9507037
TSC_GHZ = 3.79463  # bogomips 7589.26 / 2

def read_rows(path):
    rows = []
    with open(path) as f:
        lines = [l.rstrip("\n") for l in f if not l.startswith("#")]
    header = lines[0].split("\t")
    for l in lines[1:]:
        parts = l.split("\t")
        if len(parts) != len(header):
            continue
        rows.append(dict(zip(header, parts)))
    return header, rows

def read_umc(path):
    values = {}
    window = 0.0
    with open(path) as f:
        for l in f:
            if l.startswith("#") or not l.strip():
                continue
            p = l.strip().split(",")
            try:
                value = float(p[0])
            except ValueError:
                continue
            name = p[2]
            values[name] = value
            if name == "power/energy-pkg/":
                window = float(p[3]) / 1e9
    return values, window

def median(xs):
    return statistics.median(xs) if xs else float("nan")

def cohort(path, warm, reps):
    header, rows = read_rows(path)
    events = [h for h in header if ":" in h]
    by_worker = {}
    for r in rows:
        by_worker.setdefault(int(r["worker"]), []).append(r)
    kept = []
    failed = 0
    for w, rs in by_worker.items():
        rs.sort(key=lambda r: int(r["run"]))
        failed += sum(1 for r in rs if r["status"] != "0")
        kept += rs if warm else rs[1:-1]
    per = (reps + 1) if warm else 1
    out = {"workers": len(by_worker), "runs": len(kept), "failed": failed, "compiles": len(rows) * per}
    out["wall_ms"] = [(int(r["exit_ns"]) - int(r["start_ns"])) / 1e6 / per for r in kept]
    out["minor_faults"] = [float(r["minor_faults"]) / per for r in kept]
    out["peak_kb"] = [float(r["peak_kb"]) for r in kept]
    for e in events:
        out[e] = [float(r[e]) / per for r in kept]
    if "aperf:a" in events:
        out["ghz"] = [TSC_GHZ * float(r["aperf:a"]) / float(r["mperf:a"]) for r in kept if float(r["mperf:a"]) > 0]
        out["busy_ms"] = [float(r["mperf:a"]) / TSC_GHZ / 1e6 / per for r in kept]
    out["span_s"] = (max(int(r["reap_ns"]) for r in rows) - min(int(r["start_ns"]) for r in rows)) / 1e9
    return out, events

def warm_reports(directory, label):
    ms = []
    stages = {}
    for path in sorted(glob.glob(os.path.join(directory, "reports", label + ".w*.txt"))):
        text = open(path).read()
        m = re.search(r"([0-9.]+) ms/iter", text)
        if m:
            ms.append(float(m.group(1)))
        b = re.search(r"breakdown \(ms\): (.*)", text)
        if b:
            for item in b.group(1).split():
                k, v = item.split("=")
                stages.setdefault(k, []).append(float(v))
    return ms, stages

def ceiling(results, out_dir):
    # all-core-design-672's reduction: the stream is the command's last 2 s; take the 100 ms intervals from 1.8 s to
    # 0.2 s before the last one.
    paths = sorted(glob.glob(os.path.join(results, "ceiling", "*.intervals.csv")))
    if not paths:
        return
    with open(os.path.join(out_dir, "ceiling.tsv"), "w") as f:
        f.write("mode\tworkers\tread_gb_per_s\twrite_gb_per_s\tbus_utilization\tintervals\n")
        for path in paths:
            mode, workers = os.path.basename(path).split(".")[:2]
            by_time = {}
            for l in open(path):
                if l.startswith("#") or not l.strip():
                    continue
                p = l.strip().split(",")
                try:
                    t, v = float(p[0]), float(p[1])
                except ValueError:
                    continue
                by_time.setdefault(t, {})[p[3]] = v
            times = sorted(by_time)
            last = times[-1]
            used = [t for t in times if last - 1.8 <= t <= last - 0.2]
            seconds = len(used) * 0.1
            rd = sum(by_time[t].get("amd_umc/umc_cas_cmd.rd/", 0) for t in used)
            wr = sum(by_time[t].get("amd_umc/umc_cas_cmd.wr/", 0) for t in used)
            slots = sum(by_time[t].get("amd_umc/umc_data_slot_clks.all/", 0) for t in used)
            clk = sum(by_time[t].get("amd_umc/umc_mem_clk/", 0) for t in used)
            f.write(f"{mode}\t{workers}\t{rd * 64 / 1e9 / seconds:.2f}\t{wr * 64 / 1e9 / seconds:.2f}\t{slots / 2 / clk if clk else 0:.4f}\t{len(used)}\n")

def main():
    results, out_dir = sys.argv[1], sys.argv[2]
    os.makedirs(out_dir, exist_ok=True)
    pooled = {}   # (group, set, label) -> column -> list of values (pooled runs)
    scalars = {}  # (group, set, label) -> column -> list of per-round values
    stage_rows = {}
    for group_dir in sorted(glob.glob(os.path.join(results, "*-*"))) + [os.path.join(results, "empty")]:
        name = os.path.basename(group_dir)
        if name.startswith("pilot"):
            continue
        group, _, set_name = name.partition("-")
        if name == "empty":
            group, set_name = "empty", "basic"
        for round_dir in sorted(glob.glob(os.path.join(group_dir, "r*"))):
            if not os.path.exists(os.path.join(round_dir, ".done")):
                print("no .done (cohorts with a failed run are left out):", round_dir, file=sys.stderr)
            reps_path = os.path.join(round_dir, "reps.txt")
            reps = int(open(reps_path).read()) if os.path.exists(reps_path) else 0
            idle_path = os.path.join(round_dir, "idle.umc.csv")
            idle, idle_window = read_umc(idle_path) if os.path.exists(idle_path) else ({}, 0.0)
            for rows_path in sorted(glob.glob(os.path.join(round_dir, "*.rows.tsv"))):
                label = os.path.basename(rows_path)[: -len(".rows.tsv")]
                warm = label.split(".")[0] in ("m", "n", "pm", "pn", "a", "b", "g") or label.startswith("t")
                c, events = cohort(rows_path, warm, reps)
                if c["failed"] > 0:
                    print("left out (failed runs):", rows_path, file=sys.stderr)
                    continue
                key = (group, set_name, label)
                p = pooled.setdefault(key, {})
                s = scalars.setdefault(key, {})
                for column in ["wall_ms", "minor_faults", "peak_kb", "ghz", "busy_ms"] + events:
                    if column in c:
                        p.setdefault(column, []).extend(c[column])
                s.setdefault("workers", []).append(c["workers"])
                s.setdefault("runs", []).append(c["runs"])
                s.setdefault("failed", []).append(c["failed"])
                strays_path = os.path.join(round_dir, label + ".strays.txt")
                s.setdefault("strays", []).append(len(open(strays_path).read().strip().splitlines()) if os.path.exists(strays_path) else 0)
                if warm:
                    ms, stages = warm_reports(round_dir, label)
                    s.setdefault("report_ms", []).append(median(ms))
                    s.setdefault("mb_per_s", []).append(sum(BYTES / 1e6 / (x / 1e3) for x in ms))
                    for k, v in stages.items():
                        stage_rows.setdefault(key, {}).setdefault(k, []).extend(v)
                else:
                    s.setdefault("mb_per_s", []).append(c["workers"] * BYTES / 1e6 / (median(c["wall_ms"]) / 1e3))
                umc_path = os.path.join(round_dir, label + ".umc.csv")
                if os.path.exists(umc_path) and idle_window > 0:
                    u, window = read_umc(umc_path)
                    rd = u.get("amd_umc/umc_cas_cmd.rd/", 0) - idle.get("amd_umc/umc_cas_cmd.rd/", 0) / idle_window * window
                    wr = u.get("amd_umc/umc_cas_cmd.wr/", 0) - idle.get("amd_umc/umc_cas_cmd.wr/", 0) / idle_window * window
                    clk = u.get("amd_umc/umc_mem_clk/", 0)
                    slots = u.get("amd_umc/umc_data_slot_clks.all/", 0)
                    s.setdefault("dram_read_mb", []).append(rd * 64 / 1e6 / c["compiles"])
                    s.setdefault("dram_write_mb", []).append(wr * 64 / 1e6 / c["compiles"])
                    s.setdefault("dram_gb_per_s", []).append((rd + wr) * 64 / 1e9 / c["span_s"])
                    s.setdefault("bus_window", []).append(slots / 2 / clk if clk > 0 else float("nan"))
                    s.setdefault("bus_span", []).append((rd + wr) * 8 / 2 / (clk / window * c["span_s"]) if clk > 0 else float("nan"))
                    s.setdefault("joules", []).append((u.get("power/energy-pkg/", 0) - idle.get("power/energy-pkg/", 0) / idle_window * 0) / c["compiles"])
                    s.setdefault("watts_window", []).append(u.get("power/energy-pkg/", 0) / window)
                    s.setdefault("idle_watts", []).append(idle.get("power/energy-pkg/", 0) / idle_window)
    order = ["wall_ms", "busy_ms", "ghz", "cycles:u", "cycles:k", "instructions:u", "instructions:k", "l2_dram:a", "minor_faults", "peak_kb",
             "clk:u", "dispatched:u", "retired_ops:u", "frontend_slots:u", "backend_slots:u", "load_not_complete:u", "l1_fills:u", "l1_fills_dram:u", "l1_fills_l3:u",
             "l2_dram:u", "l2_dram:k", "l2_l3:u", "pf_fills_dram:u", "mispredicts:u"]
    scalar_order = ["mb_per_s", "report_ms", "dram_read_mb", "dram_write_mb", "dram_gb_per_s", "bus_window", "bus_span", "joules", "watts_window", "idle_watts"]
    groups = sorted(set((g, st) for (g, st, _) in pooled))
    for g, st in groups:
        path = os.path.join(out_dir, f"{g}-{st}.tsv")
        labels = sorted(l for (gg, ss, l) in pooled if gg == g and ss == st)
        columns = [c for c in order if any(c in pooled[(g, st, l)] for l in labels)]
        scalar_columns = [c for c in scalar_order if any(c in scalars[(g, st, l)] for l in labels)]
        with open(path, "w") as f:
            f.write("\t".join(["label", "workers", "rounds", "runs", "failed", "strays"] + scalar_columns + [c + "_rounds" for c in ["mb_per_s"] if c in scalar_columns] + columns) + "\n")
            for l in labels:
                p, s = pooled[(g, st, l)], scalars[(g, st, l)]
                row = [l, str(s["workers"][0]), str(len(s["runs"])), str(sum(s["runs"])), str(sum(s["failed"])), str(sum(s["strays"]))]
                for c in scalar_columns:
                    row.append(f"{statistics.mean(s[c]):.4f}" if c in s else "")
                if "mb_per_s" in scalar_columns:
                    row.append("/".join(f"{x:.1f}" for x in s.get("mb_per_s", [])))
                for c in columns:
                    row.append(f"{median(p[c]):.4f}" if c in p else "")
                f.write("\t".join(row) + "\n")
    ceiling(results, out_dir)
    with open(os.path.join(out_dir, "warm-stages.tsv"), "w") as f:
        keys = ["read", "lex", "intern", "pp", "struct", "lower+enc", "elf+write"]
        f.write("\t".join(["group", "set", "label"] + keys) + "\n")
        for (g, st, l), stages in sorted(stage_rows.items()):
            f.write("\t".join([g, st, l] + [f"{median(stages.get(k, [])):.4f}" for k in keys]) + "\n")

main()
