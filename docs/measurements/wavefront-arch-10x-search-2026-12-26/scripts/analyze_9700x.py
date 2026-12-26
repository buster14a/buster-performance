#!/usr/bin/env python3
"""Parse all 9700X measurement logs (Holds 1-4) into verified TSVs and bottom-up Zen 5 tables."""
import os
import re
import statistics
import sys
from collections import defaultdict

BASE = sys.argv[1] if len(sys.argv) > 1 else "."


def parse_perf_csv_block(lines):
    """Parse `perf stat -x,` blocks separated by `--- REP_END` -> {event: [values]}, min_pct."""
    reps = defaultdict(list)
    min_pct = 100.0
    for ln in lines:
        ln = ln.strip()
        if not ln or ln.startswith("---") or ln.startswith("==="):
            continue
        parts = ln.split(",")
        if len(parts) < 5:
            continue
        val_s, _, ev = parts[0].strip(), parts[1].strip(), parts[2].strip()
        pct_s = parts[4].strip() if len(parts) > 4 else "100.00"
        if val_s in ("<not supported>", "<not counted>", ""):
            continue
        try:
            val = float(val_s)
            pct = float(pct_s) if pct_s else 100.0
        except ValueError:
            continue
        reps[ev].append(val)
        if pct < min_pct:
            min_pct = pct
    med = {ev: statistics.median(vs) for ev, vs in reps.items() if vs}
    return med, min_pct


def parse_hold1():
    p = os.path.join(BASE, "hold1", "cold_perf.txt")
    if not os.path.exists(p):
        return
    print("=== HOLD 1: MAIN (d4857bb) COLD 8-CORPUS 9700X SUMMARY ===")
    with open(p) as f:
        text = f.read()
    blocks = re.split(r"=== CORPUS (\S+) ===", text)
    hdr = f"{'corpus':<18} {'out_B':>9} {'cyc_u_M':>8} {'cyc_k_M':>8} {'tot_M':>8} {'kern%':>6} {'insns_M':>8} {'IPC':>5} {'bmiss_K':>8} {'ic_miss_K':>10} {'l2_fill_K':>10} {'min_run%':>8}"
    print(hdr)
    for i in range(1, len(blocks), 2):
        name, body = blocks[i], blocks[i + 1]
        m_ob = re.search(r"OUT_BYTES=(\d+)", body)
        ob = int(m_ob.group(1)) if m_ob else 0
        med, min_pct = parse_perf_csv_block(body.splitlines())
        cu = med.get("cycles:u", 0.0)
        ck = med.get("cycles:k", 0.0)
        ins = med.get("instructions:u", 0.0)
        bm = med.get("branch-misses:u", 0.0)
        ic = med.get("ic_tag_hit_miss.instruction_cache_miss:u", med.get("ic_cache_fill_l2:u", 0.0))
        l2f = med.get("ic_cache_fill_l2:u", 0.0)
        tot = cu + ck
        kp = (100.0 * ck / tot) if tot > 0 else 0.0
        ipc = (ins / cu) if cu > 0 else 0.0
        print(f"{name:<18} {ob:9d} {cu/1e6:8.3f} {ck/1e6:8.3f} {tot/1e6:8.3f} {kp:5.1f}% {ins/1e6:8.2f} {ipc:5.2f} {bm/1e3:8.1f} {ic/1e3:10.1f} {l2f/1e3:10.1f} {min_pct:7.1f}%")
    print()


def parse_hold2():
    p = os.path.join(BASE, "hold2", "kf_perf.txt")
    if not os.path.exists(p):
        return
    print("=== HOLD 2: EMPIRICAL KERNEL + I/O + AVX-512 SCAN FLOOR (9700X) ===")
    with open(p) as f:
        text = f.read()
    blocks = re.split(r"=== KF (\S+) ===", text)
    print(f"{'corpus':<14} {'cyc_u_M':>8} {'cyc_k_M':>8} {'tot_M':>8} {'pgflt':>7} {'insns_M':>8} {'min_run%':>8}")
    for i in range(1, len(blocks), 2):
        name, body = blocks[i], blocks[i + 1]
        med, min_pct = parse_perf_csv_block(body.splitlines())
        cu = med.get("cycles:u", 0.0)
        ck = med.get("cycles:k", 0.0)
        pf = med.get("page-faults", 0.0)
        ins = med.get("instructions:u", 0.0)
        print(f"{name:<14} {cu/1e6:8.3f} {ck/1e6:8.3f} {(cu+ck)/1e6:8.3f} {pf:7.0f} {ins/1e6:8.3f} {min_pct:7.1f}%")
    print()


def parse_hold3():
    p = os.path.join(BASE, "hold3", "timings_3pads.txt")
    if not os.path.exists(p):
        return
    print("=== HOLD 3: BACKEND SHOOTOUT (MEDIAN ACROSS 3 PADS: 0, 528, 1056) ===")
    data = defaultdict(list)  # (corpus, arm) -> [ns_tok]
    meta = {}
    with open(p) as f:
        for ln in f:
            m = re.match(r"(\S+)\s+arm=(\S+)\s+best=\s*([\d.]+)\s+ms\s+([\d.]+)\s+ns/tok(.*)", ln.strip())
            if m:
                corp = os.path.basename(m.group(1)).replace(".wfr", "")
                arm = m.group(2)
                ns = float(m.group(4))
                data[(corp, arm)].append(ns)
                meta[(corp, arm)] = m.group(5).strip()
    corps = []
    for c, _ in data:
        if c not in corps:
            corps.append(c)
    arms = ["a5", "a1", "a1p", "a3", "a4", "a7"]
    print(f"{'corpus':<12} " + " ".join(f"{a+'_ns':>9}" for a in arms) + "  a5/a1  a5/a7")
    for c in corps:
        vals = {a: statistics.median(data[(c, a)]) if data[(c, a)] else 0.0 for a in arms}
        r1 = vals["a5"] / vals["a1"] if vals["a1"] > 0 else 0.0
        r7 = vals["a5"] / vals["a7"] if vals["a7"] > 0 else 0.0
        print(f"{c:<12} " + " ".join(f"{vals[a]:9.2f}" for a in arms) + f"  {r1:5.2f}x {r7:5.2f}x")
    print()


def parse_hold4():
    p = os.path.join(BASE, "hold4", "front_3pads.txt")
    if os.path.exists(p):
        print("=== HOLD 4A: NON-STRAWMAN FRONTEND (MEDIAN ACROSS 3 PADS: 0, 528, 1056) ===")
        data = defaultdict(list)
        with open(p) as f:
            for ln in f:
                m = re.match(r"(\S+)\s+arm=(\S+)\s+best=\s*([\d.]+)\s+ms\s+([\d.]+)\s+GB/s\s+([\d.]+)\s+ns/tok", ln.strip())
                if m:
                    corp = os.path.basename(m.group(1))
                    data[(corp, m.group(2))].append(float(m.group(5)))
        corps = []
        for c, _ in data:
            if c not in corps:
                corps.append(c)
        arms = ["v3_split", "v3_bit31", "v3_tile", "v3_inline", "v3_ring", "v3_scan"]
        print(f"{'corpus':<16} " + " ".join(f"{a:>9}" for a in arms) + "  sp/b31 sp/til sp/scn")
        for c in corps:
            vals = {a: statistics.median(data[(c, a)]) if data[(c, a)] else 0.0 for a in arms}
            rb = vals["v3_split"] / vals["v3_bit31"] if vals["v3_bit31"] else 0
            rt = vals["v3_split"] / vals["v3_tile"] if vals["v3_tile"] else 0
            rs = vals["v3_split"] / vals["v3_scan"] if vals["v3_scan"] else 0
            print(f"{c:<16} " + " ".join(f"{vals[a]:9.2f}" for a in arms) + f"  {rb:5.2f}x {rt:5.2f}x {rs:5.2f}x")
        print()

    pe = os.path.join(BASE, "hold4", "e2e_3pads.txt")
    if os.path.exists(pe):
        print("=== HOLD 4B: END-TO-END STREAMING (MEDIAN ACROSS 3 PADS: 0, 528, 1056) ===")
        data = defaultdict(list)
        with open(pe) as f:
            for ln in f:
                m = re.match(r"(\S+)\s+arm=(\S+)\s+best=\s*([\d.]+)\s+ms\s+([\d.]+)\s+GB/s\s+([\d.]+)\s+ns/tok", ln.strip())
                if m:
                    corp = os.path.basename(m.group(1))
                    data[(corp, m.group(2))].append(float(m.group(5)))
        corps = []
        for c, _ in data:
            if c not in corps:
                corps.append(c)
        print(f"{'corpus':<16} {'e0_ns':>9} {'e1_ns':>9} {'e2_ns':>9}  e0/e1  e0/e2")
        for c in corps:
            v0 = statistics.median(data[(c, "e0")]) if data[(c, "e0")] else 0
            v1 = statistics.median(data[(c, "e1")]) if data[(c, "e1")] else 0
            v2 = statistics.median(data[(c, "e2")]) if data[(c, "e2")] else 0
            print(f"{c:<16} {v0:9.2f} {v1:9.2f} {v2:9.2f}  {v0/v1 if v1 else 0:5.2f}x {v0/v2 if v2 else 0:5.2f}x")
        print()


def parse_pmc_file(path, title, tag_re):
    if not os.path.exists(path):
        return
    print(f"=== {title} ===")
    with open(path) as f:
        text = f.read()
    blocks = re.split(tag_re, text)
    print(f"{'input':<18} {'arm':<10} {'cyc_u_M':>9} {'insns_M':>9} {'IPC':>6} {'br_M':>8} {'bmiss_K':>9} {'bmiss%':>7} {'min_run%':>8}")
    for i in range(1, len(blocks), 3):
        inp, arm, body = blocks[i], blocks[i + 1], blocks[i + 2]
        med, min_pct = parse_perf_csv_block(body.splitlines())
        cu = med.get("cycles:u", 0.0)
        ins = med.get("instructions:u", 0.0)
        br = med.get("branches:u", 0.0)
        bm = med.get("branch-misses:u", 0.0)
        ipc = ins / cu if cu > 0 else 0.0
        bmp = 100.0 * bm / br if br > 0 else 0.0
        print(f"{inp:<18} {arm:<10} {cu/1e6:9.2f} {ins/1e6:9.2f} {ipc:6.2f} {br/1e6:8.2f} {bm/1e3:9.1f} {bmp:6.2f}% {min_pct:7.1f}%")
    print()


if __name__ == "__main__":
    parse_hold1()
    parse_hold2()
    parse_hold3()
    parse_pmc_file(os.path.join(BASE, "hold3", "pmcs_arms.txt"), "HOLD 3 PMCS (12 REPS, PAD 0)", r"=== PMC inp=(\S+) arm=(\S+) ===")
    parse_hold4()
    parse_pmc_file(os.path.join(BASE, "hold4", "front_pmcs.txt"), "HOLD 4A FRONTEND PMCS (8 REPS, PAD 0)", r"=== FRONT_PMC inp=(\S+) arm=(\S+) ===")
    parse_pmc_file(os.path.join(BASE, "hold4", "e2e_pmcs.txt"), "HOLD 4B E2E PMCS (8 REPS, PAD 0)", r"=== E2E_PMC inp=(\S+) arm=(\S+) ===")
