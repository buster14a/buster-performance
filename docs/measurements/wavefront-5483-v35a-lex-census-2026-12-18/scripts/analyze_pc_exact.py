#!/usr/bin/env python3
import os, re, json

ROOT = os.path.expanduser("~/buster-fast-bench/census-5483-v35a-lex/results/part1")
CORPORA = ["sqlite3", "shell", "lua", "musl", "radbin", "lnk", "raddbg"]

def load_stat1(c):
    s = {}
    for line in open(os.path.join(ROOT, c, "stat1.json")):
        line = line.strip()
        if line.startswith("{"):
            d = json.loads(line); s[d["event"]] = float(d["counter-value"])
    return s

def sym_share(report_path, sym):
    ut = 0; sc = 0
    for line in open(report_path):
        m = re.match(r"^\s*([0-9.]+)%\s+(\d+)\s+(\S+)\s+\[([.k])\]\s+(\S+)", line)
        if m and m.group(4) == ".":
            n = int(m.group(2)); ut += n
            if m.group(5) == sym: sc += n
    return sc / ut if ut else 0.0

def bucket_core_pc(pc):
    if pc < 0x4b1580: return "prologue"
    if pc < 0x4b1620: return "load_lut_hi"
    if pc < 0x4b16a4: return "op_merge_5242"
    if pc < 0x4b1760: return "comp_store_5221"
    if pc < 0x4b199a: return "inblk_cmt_slow"
    if pc < 0x4b1d00: return "spec_disp_str_rw"
    if pc < 0x4b1f00: return "bc_warp_128B"
    return "cold_tail"

def bucket_inact_pc(pc):
    if pc < 0x483600: return "entry"
    if pc < 0x48369f: return "in_bc_128B"
    if pc < 0x483737: return "fast64_events"
    if pc < 0x4838b0: return "evt_bc_loop"
    if pc < 0x483946: return "evt_line_stop"
    if pc < 0x483f40: return "evt_hash_dir"
    return "jump_tail"

def parse_pc(path, bfn):
    b = {}
    if not os.path.exists(path): return b
    for line in open(path):
        m = re.match(r"^\s*([0-9.]+)\s*:\s+([0-9a-f]+):", line)
        if m:
            k = bfn(int(m.group(2), 16))
            b[k] = b.get(k, 0.0) + float(m.group(1))
    return b

CCOLS = ["prologue", "load_lut_hi", "op_merge_5242", "comp_store_5221", "inblk_cmt_slow", "spec_disp_str_rw", "bc_warp_128B", "cold_tail"]
for ev, rn in [("cycles", "report_cycles.txt"), ("ibs0", "report_ibs0.txt"), ("bmiss", "report_bmiss.txt")]:
    u = "M cyc" if ev != "bmiss" else "K bmiss"
    print(f"\n=== PC-EXACT wf_lex_tile_core ({ev}, {u}) ===")
    print(f"{'corpus':8s} {'self':6s} | " + " ".join(f"{k[:10]:>10s}" for k in CCOLS))
    for c in CORPORA:
        st = load_stat1(c)
        tot = (st["cycles:u"]/1e6) if ev != "bmiss" else (st["branch-misses:u"]/1e3)
        sv = tot * sym_share(os.path.join(ROOT, c, rn), "wf_lex_tile_core")
        b = parse_pc(os.path.join(ROOT, c, f"ann_{ev}", "wf_lex_tile_core.txt"), bucket_core_pc)
        s = sum(b.values()) or 100.0
        print(f"{c:8s} {sv:6.3f} | " + " ".join(f"{sv*b.get(k,0)/s:10.3f}" for k in CCOLS))

ICOLS = ["entry", "in_bc_128B", "fast64_events", "evt_bc_loop", "evt_line_stop", "evt_hash_dir", "jump_tail"]
for ev, rn in [("cycles", "report_cycles.txt"), ("ibs0", "report_ibs0.txt"), ("bmiss", "report_bmiss.txt")]:
    u = "M cyc" if ev != "bmiss" else "K bmiss"
    print(f"\n=== PC-EXACT wf_warp_inactive_if ({ev}, {u}) ===")
    print(f"{'corpus':8s} {'self':6s} | " + " ".join(f"{k[:11]:>11s}" for k in ICOLS))
    for c in CORPORA:
        st = load_stat1(c)
        tot = (st["cycles:u"]/1e6) if ev != "bmiss" else (st["branch-misses:u"]/1e3)
        sv = tot * sym_share(os.path.join(ROOT, c, rn), "wf_warp_inactive_if")
        b = parse_pc(os.path.join(ROOT, c, f"ann_{ev}", "wf_warp_inactive_if.txt"), bucket_inact_pc)
        s = sum(b.values()) or 100.0
        print(f"{c:8s} {sv:6.3f} | " + " ".join(f"{sv*b.get(k,0)/s:11.3f}" for k in ICOLS))
