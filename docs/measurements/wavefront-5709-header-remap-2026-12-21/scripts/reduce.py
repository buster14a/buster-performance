#!/usr/bin/env python3
# reduce.py RAW_DIR OUT_DIR: reduces this record's rounds (raw/hdr-basic/r*) to tables/*.tsv. Every figure is per
# compile; a process is 1 + REPS compiles (one warm-up and REPS timed ones), half shell.c and half wrap.c.
#   ms a compile: the process's own report (its REPS timed compiles), median over processes, pooled over rounds.
#   counters (allcore's perf counts per process): divided by 1 + REPS, median over processes, pooled over rounds.
#   huge pages: the kernel's thp_* counters (global, read before and after each cohort) over the cohort's compiles.
#   memory controllers: (count - the round's idle rate * the cohort's window) * 64 bytes, over the cohort's compiles.
#   ab: each process's last line: header-range remaps and the source arena's pages (/proc/self/smaps) at its end.
import glob, os, re, statistics, sys

LABEL_ORDER = ["n.w1", "a.w1", "b.w1", "g.w1", "n.w8", "a.w8", "b.w8", "g.w8"]


def median(xs):
    return statistics.median(xs) if xs else float("nan")


def read_rows(path):
    with open(path) as f:
        lines = [l.rstrip("\n") for l in f if not l.startswith("#")]
    header = lines[0].split("\t")
    return header, [dict(zip(header, l.split("\t"))) for l in lines[1:] if len(l.split("\t")) == len(header)]


def read_umc(path):
    values, window = {}, 0.0
    for l in open(path):
        if l.startswith("#") or not l.strip():
            continue
        p = l.strip().split(",")
        try:
            value = float(p[0])
        except ValueError:
            continue
        values[p[2]] = value
        if p[2] == "power/energy-pkg/":
            window = float(p[3]) / 1e9
    return values, window


def read_vmstat(path):
    blocks, current = {}, None
    for l in open(path):
        l = l.strip()
        if l.startswith("## "):
            current = blocks.setdefault(l[3:], {})
        elif l and current is not None:
            k, v = l.split()
            current[k] = int(v)
    before, after = blocks.get("before", {}), blocks.get("after", {})
    return {k: after[k] - before.get(k, 0) for k in after}


def read_reports(directory, label):
    ms, ab = [], []
    for path in sorted(glob.glob(os.path.join(directory, "reports", label + ".w*.txt"))):
        text = open(path).read()
        m = re.search(r"([0-9.]+) ms/iter", text)
        if m:
            ms.append(float(m.group(1)))
        a = re.search(r"^ab: (.*)$", text, re.M)
        if a:
            words = a.group(1).split()
            ab.append({words[i]: int(words[i + 1]) for i in range(0, len(words) - 1, 2)})
    return ms, ab


def main():
    raw, out_dir = sys.argv[1], sys.argv[2]
    os.makedirs(out_dir, exist_ok=True)
    pooled, per_round = {}, []
    for round_dir in sorted(glob.glob(os.path.join(raw, "hdr-basic", "r*"))):
        rname = os.path.basename(round_dir)
        if not os.path.exists(os.path.join(round_dir, ".done")):
            print("no .done, left out:", round_dir, file=sys.stderr)
            continue
        reps = int(open(os.path.join(round_dir, "reps.txt")).read())
        per = reps + 1
        idle, idle_window = read_umc(os.path.join(round_dir, "idle.umc.csv"))
        for label in LABEL_ORDER:
            header, rows = read_rows(os.path.join(round_dir, label + ".rows.tsv"))
            failed = sum(1 for r in rows if r["status"] != "0")
            if failed:
                print("left out (failed runs):", round_dir, label, file=sys.stderr)
                continue
            compiles = len(rows) * per
            ms, ab = read_reports(round_dir, label)
            if len(ms) != len(rows) or len(ab) != len(rows):
                print("a report or ab line is missing:", round_dir, label, file=sys.stderr)
                continue
            umc, window = read_umc(os.path.join(round_dir, label + ".umc.csv"))
            vm = read_vmstat(os.path.join(round_dir, label + ".vmstat.txt"))
            def dram(name):
                rate = idle.get(name, 0.0) / idle_window if idle_window else 0.0
                return (umc.get(name, 0.0) - rate * window) * 64 / 1e6 / compiles
            p = pooled.setdefault(label, {"ms": [], "ucyc": [], "kcyc": [], "uins": [], "faults": [], "l2dram": [],
                                          "remaps": [], "arena_thp_kb": [], "nohuge_vmas": [], "arena_vmas": [],
                                          "thp_alloc": 0, "thp_fallback": 0, "thp_zero": 0, "compiles": 0, "processes": 0,
                                          "rd_mb": [], "wr_mb": [], "joules": []})
            p["ms"] += ms
            p["ucyc"] += [float(r["cycles:u"]) / per / 1e6 for r in rows]
            p["kcyc"] += [float(r["cycles:k"]) / per / 1e6 for r in rows]
            p["uins"] += [float(r["instructions:u"]) / per / 1e6 for r in rows]
            p["faults"] += [float(r["minor_faults"]) / per for r in rows]
            p["l2dram"] += [float(r["l2_dram:a"]) / per for r in rows]
            p["remaps"] += [a["header-remaps"] for a in ab]
            p["arena_thp_kb"] += [a["arena-thp-kb"] for a in ab]
            p["nohuge_vmas"] += [a["nohuge-vmas"] for a in ab]
            p["arena_vmas"] += [a["arena-vmas"] for a in ab]
            p["thp_alloc"] += vm.get("thp_fault_alloc", 0)
            p["thp_fallback"] += vm.get("thp_fault_fallback", 0)
            p["thp_zero"] += vm.get("thp_zero_page_alloc", 0)
            p["compiles"] += compiles
            p["processes"] += len(rows)
            p["rd_mb"].append(dram("amd_umc/umc_cas_cmd.rd/"))
            p["wr_mb"].append(dram("amd_umc/umc_cas_cmd.wr/"))
            p["joules"].append((umc.get("power/energy-pkg/", 0.0) - (idle.get("power/energy-pkg/", 0.0) / idle_window if idle_window else 0.0) * window) / compiles * 1e3)
            per_round.append((label, rname, median(ms), median([float(r["cycles:k"]) / per / 1e6 for r in rows]),
                              vm.get("thp_fault_alloc", 0), compiles, median([a["arena-thp-kb"] for a in ab])))
    with open(os.path.join(out_dir, "hdr.tsv"), "w") as f:
        f.write("label\tprocesses\tcompiles\tms_a_compile\tuser_mcycles\tkernel_mcycles\tuser_minstructions\tminor_faults"
                "\tthp_fault_alloc_per_1000\tthp_fault_alloc\tthp_fault_fallback\tthp_zero_page_alloc\theader_remaps_per_process"
                "\tarena_thp_kb_min\tarena_thp_kb_max\tarena_vmas\tnohuge_vmas\tdram_read_mb\tdram_write_mb\tpackage_mj\n")
        for label in LABEL_ORDER:
            p = pooled.get(label)
            if p is None:
                continue
            f.write(f"{label}\t{p['processes']}\t{p['compiles']}\t{median(p['ms']):.3f}\t{median(p['ucyc']):.2f}\t{median(p['kcyc']):.3f}"
                    f"\t{median(p['uins']):.3f}\t{median(p['faults']):.1f}\t{1000 * p['thp_alloc'] / p['compiles']:.2f}\t{p['thp_alloc']}"
                    f"\t{p['thp_fallback']}\t{p['thp_zero']}\t{median(p['remaps']):.0f}\t{min(p['arena_thp_kb'])}\t{max(p['arena_thp_kb'])}"
                    f"\t{median(p['arena_vmas']):.0f}\t{median(p['nohuge_vmas']):.0f}\t{median(p['rd_mb']):.2f}\t{median(p['wr_mb']):.2f}"
                    f"\t{median(p['joules']):.2f}\n")
    with open(os.path.join(out_dir, "hdr-rounds.tsv"), "w") as f:
        f.write("label\tround\tms_a_compile\tkernel_mcycles\tthp_fault_alloc\tcompiles\tarena_thp_kb\n")
        for row in sorted(per_round, key=lambda r: (LABEL_ORDER.index(r[0]), r[1])):
            f.write(f"{row[0]}\t{row[1]}\t{row[2]:.3f}\t{row[3]:.3f}\t{row[4]}\t{row[5]}\t{row[6]:.0f}\n")


main()
