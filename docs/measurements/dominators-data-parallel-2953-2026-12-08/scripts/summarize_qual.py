#!/usr/bin/env python3
import os
import re
import statistics
import sys

SQL_RE = re.compile(
    r"^set=(\S+)\s+cfgs=(\d+)\s+blocks=(\d+)\s+edges=(\d+)\s+\S+:\s+([0-9.]+)\s+ns/block\s+\[([0-9.]+),\s*([0-9.]+)\],\s+([0-9.]+)\s+cycles/block"
)
SYN_RE = re.compile(
    r"^(\S+)\s+blocks=(\d+)\s+edges=(\d+)\s+analysis\s+(tree|loops|all):\s+([0-9.]+)\s+ns/block\s+\[([0-9.]+),\s*([0-9.]+)\],\s+[0-9.]+\s+Mblocks/s,\s+([0-9.]+)\s+cycles/block,\s+output=(\d+)\s+scratch-peak=(\d+)\s+matrix-peak=(\d+)"
)

def parse_log(path, is_synth=False):
    rows = []
    busy = []
    meta = {}
    with open(path) as f:
        lines = f.readlines()
    for line in lines:
        if "other processes busy" in line:
            busy.append(line.strip())
        if is_synth:
            m = SYN_RE.match(line)
            if m:
                name = f"{m.group(1)} {m.group(4)}"
                rows.append((name, float(m.group(5)), float(m.group(8))))
                meta[name] = (int(m.group(2)), int(m.group(3)), int(m.group(9)), int(m.group(10)), int(m.group(11)))
        else:
            m = SQL_RE.match(line)
            if m:
                name = m.group(1)
                rows.append((name, float(m.group(5)), float(m.group(8))))
                meta[name] = (int(m.group(2)), int(m.group(3)), int(m.group(4)))
    return rows, busy, meta

def summarize(logdir, suffix, title, is_synth=False):
    base_ns, cand_ns, base_cyc, cand_cyc = {}, {}, {}, {}
    base_meta, cand_meta = {}, {}
    order = []
    busy_notes = []
    for r in (1, 2, 3):
        for who in ("base", "cand"):
            p = os.path.join(logdir, f"r{r}-{who}-{suffix}.log")
            rows, busy, meta = parse_log(p, is_synth=is_synth)
            if busy:
                busy_notes.append((f"r{r}-{who}-{suffix}", busy))
            for name, ns, cyc in rows:
                if name not in order:
                    order.append(name)
                if who == "base":
                    base_ns.setdefault(name, []).append(ns)
                    base_cyc.setdefault(name, []).append(cyc)
                    base_meta[name] = meta[name]
                else:
                    cand_ns.setdefault(name, []).append(ns)
                    cand_cyc.setdefault(name, []).append(cyc)
                    cand_meta[name] = meta[name]
    print(f"\n### {title} (median of 3 alternating processes, znver5 Release, CPU 2)\n")
    print("| Row | Base ns/blk (min..max) | Cand ns/blk (min..max) | Ratio (ns) | Base cyc/blk | Cand cyc/blk | Ratio (cyc) | Delta |")
    print("| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |")
    faster = 0
    worst_ratio = 0.0
    worst_row = ""
    best_ratio = 999.0
    best_row = ""
    for name in order:
        bn, cn = base_ns[name], cand_ns[name]
        bc, cc = base_cyc[name], cand_cyc[name]
        b_ns_med, c_ns_med = statistics.median(bn), statistics.median(cn)
        b_cyc_med, c_cyc_med = statistics.median(bc), statistics.median(cc)
        r_ns = c_ns_med / b_ns_med
        r_cyc = c_cyc_med / b_cyc_med
        delta = (r_cyc - 1.0) * 100.0
        if r_cyc <= 1.0 and r_ns <= 1.0:
            faster += 1
        if r_cyc > worst_ratio:
            worst_ratio = r_cyc
            worst_row = name
        if r_cyc < best_ratio:
            best_ratio = r_cyc
            best_row = name
        print(
            f"| `{name}` | {b_ns_med:.3f} ({min(bn):.2f}..{max(bn):.2f}) | "
            f"{c_ns_med:.3f} ({min(cn):.2f}..{max(cn):.2f}) | {r_ns:.3f}x | "
            f"{b_cyc_med:.2f} | {c_cyc_med:.2f} | {r_cyc:.3f}x | {delta:+.2f}% |"
        )
    print(f"\nSummary: **{faster}/{len(order)} faster**; best=`{best_row}` ({best_ratio:.3f}x, {(best_ratio-1)*100:+.2f}%); worst=`{worst_row}` ({worst_ratio:.3f}x, {(worst_ratio-1)*100:+.2f}%); busy_warnings={len(busy_notes)}")
    if is_synth:
        print("\nMemory comparison (output / scratch-peak / matrix-peak bytes):")
        for name in order:
            bm = base_meta[name]
            cm = cand_meta[name]
            if bm[2:] != cm[2:]:
                print(f"- `{name}`: output {bm[2]} -> {cm[2]}, scratch {bm[3]} -> {cm[3]} ({(cm[3]/bm[3]-1)*100:+.1f}%), matrix {bm[4]} -> {cm[4]}")

if __name__ == "__main__":
    logdir = sys.argv[1]
    summarize(logdir, "sqlite-tree", "SQLite 5,204 CFGs — tree only", is_synth=False)
    summarize(logdir, "sqlite-loops", "SQLite 5,204 CFGs — tree + loops", is_synth=False)
    summarize(logdir, "sqlite-all", "SQLite 5,204 CFGs — all outputs (tree + frontiers + loops)", is_synth=False)
    summarize(logdir, "synth", "Synthetic CSR shapes (--phase analysis)", is_synth=True)
