#!/usr/bin/env python3
"""Summarize 9700X verification and benchmark receipts for buster14a/buster#5274."""
import json
import os
import re
import statistics
import sys

REC = sys.argv[1]
OUT = os.path.join(REC, "raw")
SUM = os.path.join(REC, "summary")
os.makedirs(SUM, exist_ok=True)


def parse_pair_txt(path):
    txt = open(path).read()
    res = {}
    ratios = {}
    for line in txt.splitlines():
        m = re.match(
            r"^\s*(base|head)\s+after itself med=\s*([0-9.]+)\s*ms\s*\(q1\s+([0-9.]+)\s+q3\s+([0-9.]+),\s*n=(\d+)\)\s*\|\s*after other med=\s*([0-9.]+)\s*ms\s*\(q1\s+([0-9.]+)\s+q3\s+([0-9.]+),\s*n=(\d+)\)(.*)$",
            line,
        )
        if m:
            arm = m.group(1)
            res[(arm, "itself")] = {
                "med": float(m.group(2)),
                "q1": float(m.group(3)),
                "q3": float(m.group(4)),
                "n": int(m.group(5)),
            }
            res[(arm, "other")] = {
                "med": float(m.group(6)),
                "q1": float(m.group(7)),
                "q3": float(m.group(8)),
                "n": int(m.group(9)),
            }
            tail = m.group(10)
            mr = re.search(r"to base:\s+after itself\s+([0-9.]+),\s*after other\s+([0-9.]+)", tail)
            if mr:
                ratios["itself"] = float(mr.group(1))
                ratios["other"] = float(mr.group(2))
    if ("base", "itself") not in res or ("head", "itself") not in res:
        raise RuntimeError(f"Could not parse pair file {path}:\n{txt}")
    if "itself" not in ratios:
        ratios["itself"] = res[("head", "itself")]["med"] / res[("base", "itself")]["med"]
        ratios["other"] = res[("head", "other")]["med"] / res[("base", "other")]["med"]
    return res, ratios


def parse_perf_json(path):
    events = {}
    for line in open(path):
        line = line.strip()
        if not line or not line.startswith("{"):
            continue
        d = json.loads(line)
        ev = d.get("event")
        if not ev:
            continue
        events[ev] = {
            "val": float(d["counter-value"]),
            "variance": float(d.get("variance", 0.0)),
            "pct": float(d.get("pcnt-running", 0.0)),
        }
    return events


def parse_stages(path):
    txt = open(path).read()
    meta = {}
    m_un = re.search(
        r"uninstrumented_ref:\s*([0-9.]+)\s+ms/iter\s*\|\s*cycles=([0-9.]+)M\s+insns=([0-9.]+)M\s+ipc=([0-9.]+)\s+branches=([0-9.]+)M\s+bmiss=([0-9.]+)K\s*\(running=([0-9.]+)%\)",
        txt,
    )
    if m_un:
        meta["uninstr_ms"] = float(m_un.group(1))
        meta["uninstr_cyc_m"] = float(m_un.group(2))
        meta["uninstr_ins_m"] = float(m_un.group(3))
        meta["uninstr_ipc"] = float(m_un.group(4))
        meta["uninstr_br_m"] = float(m_un.group(5))
        meta["uninstr_bm_k"] = float(m_un.group(6))
        meta["uninstr_run_pct"] = float(m_un.group(7))
    m_min = re.search(r"min_running=([0-9.]+)%", txt)
    meta["min_running"] = float(m_min.group(1)) if m_min else 0.0
    pass_idx = 0
    stages = {}
    for line in txt.splitlines():
        if line.startswith("Pass 1 "):
            pass_idx = 1
        elif line.startswith("Pass 2 "):
            pass_idx = 2
        elif line.startswith("Pass 3 "):
            pass_idx = 3
        m = re.match(r"^([A-Z_]+)\s+([0-9.]+)\s+([0-9.]+)\s+([0-9.]+)\s+([0-9.]+)(?:\s+([0-9.]+))?$", line.strip())
        if m:
            st = m.group(1)
            s = stages.setdefault(st, {})
            if pass_idx == 1 and m.group(6) is not None:
                s["cyc_m"] = float(m.group(2))
                s["ins_m"] = float(m.group(3))
                s["ipc"] = float(m.group(4))
                s["br_m"] = float(m.group(5))
                s["bm_k"] = float(m.group(6))
            elif pass_idx == 2:
                s["l1d_ld_m"] = float(m.group(2))
                s["l1d_ms_k"] = float(m.group(3))
                s["l1i_ms_k"] = float(m.group(4))
                s["dtlb_ms_k"] = float(m.group(5))
            elif pass_idx == 3:
                s["oc_ms_k"] = float(m.group(2))
                s["fe_stl_m"] = float(m.group(3))
                s["be_stl_m"] = float(m.group(4))
                s["uops_m"] = float(m.group(5))
    return meta, stages


# 1. 3-placement paired cold compile A/B
corpora = ["raddbg", "lnk", "radbin", "sqlite3", "shell", "lua33", "musl1336"]
pads = [0, 1040, 2096]
rows = []
print("=== 3-PLACEMENT PAIRED COLD COMPILE A/B (WF_PAD_BYTES={0,1040,2096}) ===")
print(f"{'corpus':10s} {'p0_ms(b/h)':19s} {'p1040_ms(b/h)':19s} {'p2096_ms(b/h)':19s} {'mean_b':8s} {'mean_h':8s} {'delta%':8s} {'other%':8s}")
for c in corpora:
    b_it, h_it, b_ot, h_ot = [], [], [], []
    p_strs = []
    for p in pads:
        res, rat = parse_pair_txt(os.path.join(OUT, "ab", "pair_compile", f"{c}_p{p}.txt"))
        b_it.append(res[("base", "itself")]["med"])
        h_it.append(res[("head", "itself")]["med"])
        b_ot.append(res[("base", "other")]["med"])
        h_ot.append(res[("head", "other")]["med"])
        p_strs.append(f"{b_it[-1]:.2f}/{h_it[-1]:.2f}")
    mb = statistics.mean(b_it)
    mh = statistics.mean(h_it)
    mbo = statistics.mean(b_ot)
    mho = statistics.mean(h_ot)
    di = (mh - mb) / mb * 100.0
    do = (mho - mbo) / mbo * 100.0
    print(f"{c:10s} {p_strs[0]:19s} {p_strs[1]:19s} {p_strs[2]:19s} {mb:8.3f} {mh:8.3f} {di:+7.2f}% {do:+7.2f}%")
    rows.append((c, b_it, h_it, mb, mh, di, do))

with open(os.path.join(SUM, "pair_compile_3pad.tsv"), "w") as f:
    f.write("corpus\tp0_base_ms\tp0_head_ms\tp1040_base_ms\tp1040_head_ms\tp2096_base_ms\tp2096_head_ms\tmean_base_ms\tmean_head_ms\tdelta_itself_pct\tdelta_other_pct\n")
    for c, b_it, h_it, mb, mh, di, do in rows:
        f.write(f"{c}\t{b_it[0]:.3f}\t{h_it[0]:.3f}\t{b_it[1]:.3f}\t{h_it[1]:.3f}\t{b_it[2]:.3f}\t{h_it[2]:.3f}\t{mb:.3f}\t{mh:.3f}\t{di:+.2f}\t{do:+.2f}\n")

# 2. --perf-stages 5 FUNC_BODY + total
print("\n=== --perf-stages 5 (FUNC_BODY & UNINSTRUMENTED REF) ===")
print(f"{'corpus':10s} {'run%':7s} {'ref_cyc_b':10s} {'ref_cyc_h':10s} {'ref_d%':8s} {'fb_cyc_b':10s} {'fb_cyc_h':10s} {'fb_d%':8s} {'fb_ins_b':10s} {'fb_ins_h':10s} {'fb_bmiss_dK':11s}")
with open(os.path.join(SUM, "perf_stages_func_body.tsv"), "w") as f:
    f.write("corpus\tmin_run_base\tmin_run_head\tref_cyc_b_M\tref_cyc_h_M\tref_cyc_delta_pct\tfb_cyc_b_M\tfb_cyc_h_M\tfb_cyc_delta_pct\tfb_ins_b_M\tfb_ins_h_M\tfb_ins_delta_pct\tfb_bmiss_b_K\tfb_bmiss_h_K\tfb_l1i_b_K\tfb_l1i_h_K\tfb_oc_b_K\tfb_oc_h_K\n")
    for c in ["raddbg", "lnk", "radbin", "sqlite3", "shell"]:
        mb, sb = parse_stages(os.path.join(OUT, "ab", "stages", f"{c}_base.txt"))
        mh, sh = parse_stages(os.path.join(OUT, "ab", "stages", f"{c}_head.txt"))
        fbb, fbh = sb["FUNC_BODY"], sh["FUNC_BODY"]
        rcd = (mh["uninstr_cyc_m"] - mb["uninstr_cyc_m"]) / mb["uninstr_cyc_m"] * 100.0
        fcd = (fbh["cyc_m"] - fbb["cyc_m"]) / fbb["cyc_m"] * 100.0
        fid = (fbh["ins_m"] - fbb["ins_m"]) / fbb["ins_m"] * 100.0
        bmd = fbh["bm_k"] - fbb["bm_k"]
        print(f"{c:10s} {min(mb['min_running'], mh['min_running']):6.2f}% {mb['uninstr_cyc_m']:9.2f}M {mh['uninstr_cyc_m']:9.2f}M {rcd:+7.2f}% {fbb['cyc_m']:9.2f}M {fbh['cyc_m']:9.2f}M {fcd:+7.2f}% {fbb['ins_m']:9.2f}M {fbh['ins_m']:9.2f}M {bmd:+10.1f}K")
        f.write(
            f"{c}\t{mb['min_running']:.2f}\t{mh['min_running']:.2f}\t{mb['uninstr_cyc_m']:.3f}\t{mh['uninstr_cyc_m']:.3f}\t{rcd:+.2f}\t"
            f"{fbb['cyc_m']:.3f}\t{fbh['cyc_m']:.3f}\t{fcd:+.2f}\t{fbb['ins_m']:.3f}\t{fbh['ins_m']:.3f}\t{fid:+.2f}\t"
            f"{fbb['bm_k']:.2f}\t{fbh['bm_k']:.2f}\t{fbb.get('l1i_ms_k',0):.2f}\t{fbh.get('l1i_ms_k',0):.2f}\t"
            f"{fbb.get('oc_ms_k',0):.2f}\t{fbh.get('oc_ms_k',0):.2f}\n"
        )

# 3. perf stat on raddbg, lnk, radbin
print("\n=== perf stat -r 5 (raddbg, lnk, radbin cold buster-wf-cc) ===")
with open(os.path.join(SUM, "perf_stat_rad.tsv"), "w") as f:
    f.write("corpus\tcyc_b_M\tcyc_h_M\tcyc_d%\tins_b_M\tins_h_M\tins_d%\tbr_b_M\tbr_h_M\tbmiss_b_K\tbmiss_h_K\tbmiss_d%\n")
    for c in ["raddbg", "lnk", "radbin"]:
        eb = parse_perf_json(os.path.join(OUT, "ab", "perf_stat", f"{c}_base.json"))
        eh = parse_perf_json(os.path.join(OUT, "ab", "perf_stat", f"{c}_head.json"))
        cb, ch = eb["cycles:u"]["val"] / 1e6, eh["cycles:u"]["val"] / 1e6
        ib, ih = eb["instructions:u"]["val"] / 1e6, eh["instructions:u"]["val"] / 1e6
        brb, brh = eb["branches:u"]["val"] / 1e6, eh["branches:u"]["val"] / 1e6
        bmb, bmh = eb["branch-misses:u"]["val"] / 1e3, eh["branch-misses:u"]["val"] / 1e3
        cd = (ch - cb) / cb * 100.0
        id_ = (ih - ib) / ib * 100.0
        bmd = (bmh - bmb) / bmb * 100.0
        print(f"{c:8s} cyc={cb:7.2f}M->{ch:7.2f}M ({cd:+6.2f}%) ins={ib:7.2f}M->{ih:7.2f}M ({id_:+6.2f}%) bmiss={bmb:7.1f}K->{bmh:7.1f}K ({bmd:+6.2f}%)")
        f.write(f"{c}\t{cb:.3f}\t{ch:.3f}\t{cd:+.2f}\t{ib:.3f}\t{ih:.3f}\t{id_:+.2f}\t{brb:.3f}\t{brh:.3f}\t{bmb:.2f}\t{bmh:.2f}\t{bmd:+.2f}\n")

# 4. Runtime gate (speedtest1 + radbin --rdi)
print("\n=== RUNTIME GATE (speedtest1 --size 15 --memdb & radbin --rdi) ===")
with open(os.path.join(SUM, "runtime_gate.tsv"), "w") as f:
    f.write("workload\tbase_ms\thead_ms\tdelta_itself_pct\tdelta_other_pct\tcyc_b_M\tcyc_h_M\tcyc_d%\tins_b_M\tins_h_M\tins_d%\n")
    for w, pf in [("speedtest1_s15", "speedtest1"), ("radbin_rdi", "radbin_rdi")]:
        res, rat = parse_pair_txt(os.path.join(OUT, "ab", "pair_runtime", f"{w}.txt"))
        eb = parse_perf_json(os.path.join(OUT, "ab", "pmc_runtime", f"{pf}_base.json"))
        eh = parse_perf_json(os.path.join(OUT, "ab", "pmc_runtime", f"{pf}_head.json"))
        mb, mh = res[("base", "itself")]["med"], res[("head", "itself")]["med"]
        di = (rat["itself"] - 1.0) * 100.0
        do = (rat["other"] - 1.0) * 100.0
        cb, ch = eb["cycles:u"]["val"] / 1e6, eh["cycles:u"]["val"] / 1e6
        ib, ih = eb["instructions:u"]["val"] / 1e6, eh["instructions:u"]["val"] / 1e6
        cd = (ch - cb) / cb * 100.0
        id_ = (ih - ib) / ib * 100.0
        print(f"{w:15s} {mb:7.2f}ms->{mh:7.2f}ms ({di:+6.2f}% / {do:+6.2f}%) cyc={cb:7.2f}M->{ch:7.2f}M ({cd:+6.2f}%) ins={ib:7.2f}M->{ih:7.2f}M ({id_:+6.2f}%)")
        f.write(f"{w}\t{mb:.3f}\t{mh:.3f}\t{di:+.2f}\t{do:+.2f}\t{cb:.3f}\t{ch:.3f}\t{cd:+.2f}\t{ib:.3f}\t{ih:.3f}\t{id_:+.2f}\n")
