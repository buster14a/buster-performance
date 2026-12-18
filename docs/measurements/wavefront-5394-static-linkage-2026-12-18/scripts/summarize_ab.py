#!/usr/bin/env python3
"""Summarize 3-placement paired cold A/B wf_bench logs and --perf-stages logs for #5394."""
import os
import re
import statistics
import sys

ab_dir = sys.argv[1]
corpora = ["radbin", "lnk", "raddbg", "sqlite3", "shell", "lua33", "musl1336"]
stage_corpora = ["radbin", "lnk", "raddbg", "sqlite3", "shell"]
pads = [0, 1040, 2096]

def parse_pair_log(path):
    txt = open(path).read()
    res = {}
    for arm in ("base", "head"):
        m = re.search(
            rf"^\s*{arm}\s+after itself med=\s*([0-9.]+)\s*ms\s*\(q1\s*([0-9.]+)\s+q3\s*([0-9.]+),\s*n=(\d+)\)\s*\|\s*after other med=\s*([0-9.]+)\s*ms",
            txt,
            re.M,
        )
        m_rat = re.search(
            rf"^\s*{arm}\b[^\n]*to base:\s*after itself\s*([0-9.]+),\s*after other\s*([0-9.]+)",
            txt,
            re.M,
        )
        res[arm] = {
            "self_ms": float(m.group(1)) if m else None,
            "q1": float(m.group(2)) if m else None,
            "q3": float(m.group(3)) if m else None,
            "n": int(m.group(4)) if m else None,
            "other_ms": float(m.group(5)) if m else None,
            "ratio_self": float(m_rat.group(1)) if m_rat else None,
            "ratio_other": float(m_rat.group(2)) if m_rat else None,
        }
    smt_ok = "no SMT sibling online" in txt
    return res, smt_ok

def parse_raw(path):
    s = {("base", "self"): [], ("head", "self"): [], ("base", "other"): [], ("head", "other"): []}
    faults = {"base": [], "head": []}
    rss = {"base": [], "head": []}
    with open(path) as f:
        for line in f:
            if not line.startswith("sample "):
                continue
            m = re.search(r"label=(\w+)\s+prev=\w+\s+state=(self|other)\s+wall_ns=(\d+)\s+faults=(\d+)\s+rss_kb=(\d+)", line)
            if m:
                arm, st, ns, flt, rkb = m.group(1), m.group(2), int(m.group(3)), int(m.group(4)), int(m.group(5))
                s[(arm, st)].append(ns / 1e6)
                if st == "self":
                    faults[arm].append(flt)
                    rss[arm].append(rkb)
    return s, faults, rss

print("=== 3-PLACEMENT PAIRED COLD A/B (after-itself primary gate; <1.0000 is faster) ===")
hdr = (
    f"{'Corpus':10s} | {'p0 self':>8s} | {'p1040':>8s} | {'p2096':>8s} | {'Med3':>8s} | {'Speedup':>8s} | "
    f"{'OtherMed':>8s} | {'Base ms':>8s} | {'Head ms':>8s} | {'BaseFlt':>7s} | {'HeadFlt':>7s} | {'SMT':>4s}"
)
print(hdr)
print("-" * len(hdr))
tsv_rows = []
for c in corpora:
    p_self, p_other, b_ms_l, h_ms_l, b_flt_l, h_flt_l, smt_all = [], [], [], [], [], [], True
    for pad in pads:
        logp = os.path.join(ab_dir, "raw", f"{c}_p{pad}.log")
        rawp = os.path.join(ab_dir, "raw", f"{c}_p{pad}.raw")
        d, smt_ok = parse_pair_log(logp)
        s, flt, rss = parse_raw(rawp)
        smt_all = smt_all and smt_ok
        bms = statistics.median(s[("base", "self")])
        hms = statistics.median(s[("head", "self")])
        bmo = statistics.median(s[("base", "other")])
        hmo = statistics.median(s[("head", "other")])
        p_self.append(hms / bms)
        p_other.append(hmo / bmo)
        b_ms_l.append(bms)
        h_ms_l.append(hms)
        b_flt_l.append(statistics.median(flt["base"]))
        h_flt_l.append(statistics.median(flt["head"]))
    med_self = statistics.median(p_self)
    med_other = statistics.median(p_other)
    bms_med = statistics.median(b_ms_l)
    hms_med = statistics.median(h_ms_l)
    spd = (1.0 / med_self - 1.0) * 100.0
    bflt = statistics.median(b_flt_l)
    hflt = statistics.median(h_flt_l)
    print(
        f"{c:10s} | {p_self[0]:8.4f} | {p_self[1]:8.4f} | {p_self[2]:8.4f} | {med_self:8.4f} | {spd:+7.2f}% | "
        f"{med_other:8.4f} | {bms_med:8.3f} | {hms_med:8.3f} | {bflt:7.1f} | {hflt:7.1f} | {'OFF' if smt_all else 'ERR':>4s}"
    )
    tsv_rows.append((c, p_self[0], p_self[1], p_self[2], med_self, spd, med_other, bms_med, hms_med, bflt, hflt))

def parse_stages(path):
    txt = open(path).read()
    m_hdr = re.search(r"funcs=(\d+),\s*mops=(\d+)", txt)
    m_ref = re.search(
        r"uninstrumented_ref:\s*([0-9.]+)\s*ms/iter\s*\|\s*cycles=([0-9.]+)M\s+insns=([0-9.]+)M\s+ipc=([0-9.]+)\s+branches=([0-9.]+)M\s+bmiss=([0-9.]+)K\s*\(running=([0-9.]+)%\)",
        txt,
    )
    m_minr = re.search(r"min_running=([0-9.]+)%", txt)
    stages = {}
    in_p1 = False
    for line in txt.splitlines():
        if line.startswith("Pass 1 "):
            in_p1 = True
            continue
        if line.startswith("Pass 2 "):
            in_p1 = False
            continue
        if in_p1:
            ms = re.match(r"^(READ|LEX|INTERN|PP|STRUCT|FILE_SCOPE|FUNC_BODY|ENCODE|ELF_WRITE|SUM_STAGES)\s+([0-9.]+)\s+([0-9.]+)\s+([0-9.]+)\s+([0-9.]+)\s+([0-9.]+)", line)
            if ms:
                stages[ms.group(1)] = {
                    "cyc": float(ms.group(2)),
                    "ins": float(ms.group(3)),
                    "ipc": float(ms.group(4)),
                    "br": float(ms.group(5)),
                    "bm": float(ms.group(6)),
                }
    return {
        "funcs": int(m_hdr.group(1)),
        "mops": int(m_hdr.group(2)),
        "ref_ms": float(m_ref.group(1)),
        "ref_cyc": float(m_ref.group(2)),
        "ref_ins": float(m_ref.group(3)),
        "ref_ipc": float(m_ref.group(4)),
        "ref_bm": float(m_ref.group(6)),
        "ref_run": float(m_ref.group(7)),
        "min_run": float(m_minr.group(1)),
        "stages": stages,
    }

print()
print("=== WARM --perf-stages 5 HARDWARE COUNTERS (base -> head) ===")
shdr = (
    f"{'Corpus':8s} | {'Funcs B->H':>11s} | {'Mops B->H':>15s} | {'Ref ms B->H':>15s} | "
    f"{'Cyc(M) B->H (d%)':>22s} | {'Ins(M) B->H (d%)':>24s} | {'dFUNC_BODY':>11s} | {'dENCODE':>9s} | {'dFILE_SC':>9s} | {'LEX ins B/H':>15s} | {'Run%':>6s}"
)
print(shdr)
print("-" * len(shdr))
for c in stage_corpora:
    b = parse_stages(os.path.join(ab_dir, "stages", f"{c}_base.txt"))
    h = parse_stages(os.path.join(ab_dir, "stages", f"{c}_head.txt"))
    dcyc = 100.0 * (h["ref_cyc"] - b["ref_cyc"]) / b["ref_cyc"]
    dins = 100.0 * (h["ref_ins"] - b["ref_ins"]) / b["ref_ins"]
    dfb = h["stages"]["FUNC_BODY"]["cyc"] - b["stages"]["FUNC_BODY"]["cyc"]
    denc = h["stages"]["ENCODE"]["cyc"] - b["stages"]["ENCODE"]["cyc"]
    dfs = h["stages"]["FILE_SCOPE"]["cyc"] - b["stages"]["FILE_SCOPE"]["cyc"]
    minr = min(b["ref_run"], h["ref_run"], b["min_run"], h["min_run"])
    print(
        f"{c:8s} | {b['funcs']:4d}->{h['funcs']:<5d} | {b['mops']:6d}->{h['mops']:<6d} | "
        f"{b['ref_ms']:6.3f}->{h['ref_ms']:<6.3f} | "
        f"{b['ref_cyc']:6.2f}->{h['ref_cyc']:<6.2f} ({dcyc:+5.2f}%) | "
        f"{b['ref_ins']:7.2f}->{h['ref_ins']:<7.2f} ({dins:+5.2f}%) | "
        f"{dfb:+8.3f}M c | {denc:+6.3f}M c | {dfs:+6.3f}M c | "
        f"{b['stages']['LEX']['ins']:6.2f}/{h['stages']['LEX']['ins']:<6.2f}M | {minr:5.2f}%"
    )
