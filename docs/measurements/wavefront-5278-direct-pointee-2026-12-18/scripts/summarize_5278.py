#!/usr/bin/env python3
"""Summarize all 9700X verification and benchmark receipts for buster#5278."""
import glob
import json
import os
import re
import statistics
import sys

REC = sys.argv[1] if len(sys.argv) > 1 else os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(REC, "raw", "out")
LOCKS = os.path.join(REC, "raw", "locks")
GATES = os.path.join(REC, "raw", "gates")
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
            "runtime": float(d.get("event-runtime", 0.0)),
            "pct": float(d.get("pcnt-running", 0.0)),
        }
    return events


def parse_stages(path):
    txt = open(path).read()
    meta = {}
    m_hdr = re.search(r"src=(\d+)\s+B,\s*toks=(\d+),\s*funcs=(\d+),\s*mops=(\d+)", txt)
    if m_hdr:
        meta["src_b"] = int(m_hdr.group(1))
        meta["toks"] = int(m_hdr.group(2))
        meta["funcs"] = int(m_hdr.group(3))
        meta["mops"] = int(m_hdr.group(4))
    m_un = re.search(
        r"uninstrumented_ref:\s*([0-9.]+)\s*ms/iter\s*\|\s*cycles=([0-9.]+)M\s+insns=([0-9.]+)M\s+ipc=([0-9.]+)\s+branches=([0-9.]+)M\s+bmiss=([0-9.]+)K\s*\(running=([0-9.]+)%\)",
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
                s["oc_ms_m"] = float(m.group(2))
                s["fe_noop_m"] = float(m.group(3))
                s["be_stal_m"] = float(m.group(4))
                s["retops_m"] = float(m.group(5))
    return meta, stages


# 1. Code size & callee-save census
print("=== 1. CODE SIZE & CALLEE-SAVE CENSUS ===")
census_rows = {}
with open(os.path.join(OUT, "parity", "dead_save_census.tsv")) as f:
    f.readline()
    for line in f:
        parts = line.strip().split("\t")
        if len(parts) < 8:
            continue
        corpus, arm = parts[0].rsplit("_", 1)
        census_rows.setdefault(corpus, {})[arm] = {
            "objs": int(parts[1]),
            "text": int(parts[2]),
            "funcs": int(parts[3]),
            "funcs_unused": int(parts[4]),
            "pushed": int(parts[5]),
            "reloads": int(parts[6]),
            "unused": int(parts[7]),
        }

corpora7 = ["sqlite3", "shell", "lua33", "musl1336", "radbin", "lnk", "raddbg"]
with open(os.path.join(SUM, "text_and_saves.tsv"), "w") as out_f:
    out_f.write("corpus\tobjs\tfuncs\ttext_base\ttext_head\ttext_delta\ttext_pct\tpushed_base\tpushed_head\tpushed_delta\tunused_base\tunused_head\n")
    tot = [0] * 8
    for c in corpora7 + ["ctest220"]:
        b = census_rows[c]["base"]
        h = census_rows[c]["head"]
        td = h["text"] - b["text"]
        tp = 100.0 * td / b["text"]
        pd = h["pushed"] - b["pushed"]
        row = f"{c}\t{b['objs']}\t{b['funcs']}\t{b['text']}\t{h['text']}\t{td:+d}\t{tp:+.2f}%\t{b['pushed']}\t{h['pushed']}\t{pd:+d}\t{b['unused']}\t{h['unused']}"
        print(row)
        out_f.write(row + "\n")
        if c in corpora7:
            tot[0] += b["objs"]
            tot[1] += b["funcs"]
            tot[2] += b["text"]
            tot[3] += h["text"]
            tot[4] += b["pushed"]
            tot[5] += h["pushed"]
            tot[6] += b["unused"]
            tot[7] += h["unused"]
    td = tot[3] - tot[2]
    tp = 100.0 * td / tot[2]
    pd = tot[5] - tot[4]
    trow = f"TOTAL_7\t{tot[0]}\t{tot[1]}\t{tot[2]}\t{tot[3]}\t{td:+d}\t{tp:+.2f}%\t{tot[4]}\t{tot[5]}\t{pd:+d}\t{tot[6]}\t{tot[7]}"
    print(trow)
    out_f.write(trow + "\n")

# 2. Exact placement & RAD 1-function overflow decomposition
print("\n=== 2. PLACEMENT & RAD OVERFLOW DECOMPOSITION ===")
ovf_rows = {}
with open(os.path.join(OUT, "ovf_sep", "placement_and_overflow_decomposition.tsv")) as f:
    hdr = f.readline().strip().split("\t")
    for line in f:
        parts = line.strip().split("\t")
        if len(parts) < len(hdr):
            continue
        d = dict(zip(hdr, parts))
        ovf_rows.setdefault(d["corpus"], {})[d["arm"]] = d

with open(os.path.join(SUM, "placement_and_overflow_decomposition.tsv"), "w") as out_f:
    out_f.write(
        "corpus\tovf_base\tovf_head\t"
        "params_reg_base\tparams_reg_pure\tparams_reg_ovf\tparams_reg_head\t"
        "params_at_base\tparams_at_head\t"
        "locals_reg_base\tlocals_reg_pure\tlocals_reg_ovf\tlocals_reg_head\t"
        "locals_at_base\tlocals_at_pure\tlocals_at_ovf\tlocals_at_head\t"
        "saved_used_base\tsaved_used_pure\tsaved_used_ovf\tsaved_used_head\t"
        "passive_match\n"
    )
    for c in corpora7:
        b = ovf_rows[c]["base_cnt"]
        k = ovf_rows[c]["head_keep_ovf_cnt"]
        h = ovf_rows[c]["head_cnt"]
        row = (
            f"{c}\t{b['ovf_fns']}\t{h['ovf_fns']}\t"
            f"{b['params_reg']}\t{int(k['params_reg'])-int(b['params_reg']):+d}\t{int(h['params_reg'])-int(k['params_reg']):+d}\t{h['params_reg']}\t"
            f"{b['params_stack_at']}\t{h['params_stack_at']}\t"
            f"{b['locals_reg']}\t{int(k['locals_reg'])-int(b['locals_reg']):+d}\t{int(h['locals_reg'])-int(k['locals_reg']):+d}\t{h['locals_reg']}\t"
            f"{b['locals_stack_at']}\t{int(k['locals_stack_at'])-int(b['locals_stack_at']):+d}\t{int(h['locals_stack_at'])-int(k['locals_stack_at']):+d}\t{h['locals_stack_at']}\t"
            f"{b['saved_used']}\t{int(k['saved_used'])-int(b['saved_used']):+d}\t{int(h['saved_used'])-int(k['saved_used']):+d}\t{h['saved_used']}\t"
            f"{b['passive_o_match']}/{h['passive_o_match']}"
        )
        print(row)
        out_f.write(row + "\n")

# 3. 3-placement paired cold compile A/B across all 7 corpora
print("\n=== 3. 3-PLACEMENT PAIRED COMPILE A/B (WF_PAD_BYTES={0,1040,2096}) ===")
pads = [0, 1040, 2096]
with open(os.path.join(SUM, "ab_compile_3place.tsv"), "w") as out_f:
    out_f.write(
        "corpus\tp0_self\tp1040_self\tp2096_self\tmed3_self_ratio\tmed3_self_pct\tbase_med3_ms\thead_med3_ms\tp0_other\tp1040_other\tp2096_other\tmed3_other_ratio\tmed3_other_pct\n"
    )
    med3_self_ratios = []
    med3_other_ratios = []
    for c in corpora7:
        self_r = []
        other_r = []
        b_ms = []
        h_ms = []
        for p in pads:
            res, rat = parse_pair_txt(os.path.join(OUT, "ab", "pair_compile", f"{c}_p{p}.txt"))
            self_r.append(rat["itself"])
            other_r.append(rat["other"])
            b_ms.append(res[("base", "itself")]["med"])
            h_ms.append(res[("head", "itself")]["med"])
        m_self = statistics.median(self_r)
        m_other = statistics.median(other_r)
        mb = statistics.median(b_ms)
        mh = statistics.median(h_ms)
        med3_self_ratios.append(m_self)
        med3_other_ratios.append(m_other)
        row = (
            f"{c}\t{self_r[0]:.4f}\t{self_r[1]:.4f}\t{self_r[2]:.4f}\t"
            f"{m_self:.4f}\t{(m_self - 1.0)*100:+.2f}%\t{mb:.3f}\t{mh:.3f}\t"
            f"{other_r[0]:.4f}\t{other_r[1]:.4f}\t{other_r[2]:.4f}\t"
            f"{m_other:.4f}\t{(m_other - 1.0)*100:+.2f}%"
        )
        print(row)
        out_f.write(row + "\n")
    gm_self = 1.0
    gm_other = 1.0
    for x in med3_self_ratios:
        gm_self *= x
    for x in med3_other_ratios:
        gm_other *= x
    gm_self **= 1.0 / len(med3_self_ratios)
    gm_other **= 1.0 / len(med3_other_ratios)
    print(f"GEOMEAN_7\tself={gm_self:.4f} ({(gm_self-1)*100:+.2f}%)\tother={gm_other:.4f} ({(gm_other-1)*100:+.2f}%)")

# 4. Compile --perf-stages 5 (5 single-TU corpora)
print("\n=== 4. COMPILE --perf-stages 5 ===")
stage_corpora = ["sqlite3", "shell", "radbin", "lnk", "raddbg"]
with open(os.path.join(SUM, "perf_stages.tsv"), "w") as out_f:
    out_f.write(
        "corpus\tstage\tcyc_base_M\tcyc_head_M\tcyc_pct\tins_base_M\tins_head_M\tins_pct\tbmiss_base_K\tbmiss_head_K\tl1i_base_K\tl1i_head_K\tmin_run_base\tmin_run_head\n"
    )
    for c in stage_corpora:
        mb, sb = parse_stages(os.path.join(OUT, "ab", "stages", f"{c}_base.txt"))
        mh, sh = parse_stages(os.path.join(OUT, "ab", "stages", f"{c}_head.txt"))
        assert mb["min_running"] >= 99.5 and mh["min_running"] >= 99.5, f"{c} min_running < 99.5%: {mb['min_running']} / {mh['min_running']}"
        for st in ["FUNC_BODY", "ENCODE", "SUM_STAGES"]:
            b = sb[st]
            h = sh[st]
            cp = 100.0 * (h["cyc_m"] - b["cyc_m"]) / b["cyc_m"]
            ip = 100.0 * (h["ins_m"] - b["ins_m"]) / b["ins_m"]
            row = (
                f"{c}\t{st}\t{b['cyc_m']:.3f}\t{h['cyc_m']:.3f}\t{cp:+.2f}%\t"
                f"{b['ins_m']:.3f}\t{h['ins_m']:.3f}\t{ip:+.2f}%\t"
                f"{b['bm_k']:.2f}\t{h['bm_k']:.2f}\t{b['l1i_ms_k']:.2f}\t{h['l1i_ms_k']:.2f}\t"
                f"{mb['min_running']:.2f}%\t{mh['min_running']:.2f}%"
            )
            print(row)
            out_f.write(row + "\n")

# 5. Paired runtime A/B
print("\n=== 5. PAIRED RUNTIME A/B (SQLite speedtest1 + Lua 5.4.8) ===")
rt_cases = [
    ("speedtest1_s15", "SQLite speedtest1 --size 15 --memdb"),
    ("lua_suite_400", "Lua 5.4.8 5-script suite (400 iters)"),
    ("lua_arithmetic_400", "Lua arithmetic.lua (400 iters)"),
    ("lua_calls_400", "Lua calls.lua (400 iters)"),
    ("lua_closures_400", "Lua closures.lua (400 iters)"),
    ("lua_strings_400", "Lua strings.lua (400 iters)"),
    ("lua_tables_400", "Lua tables.lua (400 iters)"),
]
with open(os.path.join(SUM, "ab_runtime.tsv"), "w") as out_f:
    out_f.write(
        "benchmark\tn\tbase_self_ms\thead_self_ms\tself_ratio\tself_pct\tbase_other_ms\thead_other_ms\tother_ratio\tother_pct\n"
    )
    for fn, label in rt_cases:
        res, rat = parse_pair_txt(os.path.join(OUT, "ab", "pair_runtime", f"{fn}.txt"))
        b_s = res[("base", "itself")]
        h_s = res[("head", "itself")]
        b_o = res[("base", "other")]
        h_o = res[("head", "other")]
        row = (
            f"{fn}\t{b_s['n']}\t{b_s['med']:.3f}\t{h_s['med']:.3f}\t{rat['itself']:.4f}\t{(rat['itself']-1)*100:+.2f}%\t"
            f"{b_o['med']:.3f}\t{h_o['med']:.3f}\t{rat['other']:.4f}\t{(rat['other']-1)*100:+.2f}%"
        )
        print(row)
        out_f.write(row + "\n")

# 6. Runtime PMC
print("\n=== 6. RUNTIME PMC (perf stat -r 5, running=100%) ===")
with open(os.path.join(SUM, "pmc_runtime.tsv"), "w") as out_f:
    out_f.write("benchmark\tevent\tbase\thead\tdelta\tdelta_pct\tbase_var_pct\thead_var_pct\tbase_run_pct\thead_run_pct\n")
    for bench in ["speedtest1", "lua_suite"]:
        eb = parse_perf_json(os.path.join(OUT, "ab", "pmc_runtime", f"{bench}_base.json"))
        eh = parse_perf_json(os.path.join(OUT, "ab", "pmc_runtime", f"{bench}_head.json"))
        for ev in ["cycles:u", "instructions:u", "branches:u", "branch-misses:u"]:
            b = eb[ev]
            h = eh[ev]
            assert b["pct"] == 100.0 and h["pct"] == 100.0 and b["runtime"] > 0 and h["runtime"] > 0
            d = h["val"] - b["val"]
            dp = 100.0 * d / b["val"]
            row = (
                f"{bench}\t{ev}\t{b['val']:.0f}\t{h['val']:.0f}\t{d:+.0f}\t{dp:+.2f}%\t"
                f"{b['variance']:.2f}%\t{h['variance']:.2f}%\t{b['pct']:.2f}%\t{h['pct']:.2f}%"
            )
            print(row)
            out_f.write(row + "\n")
        ipc_b = eb["instructions:u"]["val"] / eb["cycles:u"]["val"]
        ipc_h = eh["instructions:u"]["val"] / eh["cycles:u"]["val"]
        print(f"{bench}\tIPC\t{ipc_b:.3f}\t{ipc_h:.3f}\t{ipc_h-ipc_b:+.3f}\t{(ipc_h/ipc_b-1)*100:+.2f}%")

# 7. Symbol sizes (nm)
print("\n=== 7. SYMBOL SIZES (nm, p0) ===")
for arm in ["base", "head"]:
    print(f"--- {arm}_p0 ---")
    print(open(os.path.join(OUT, "nm", f"{arm}_p0.txt")).read().strip())

# 8. Exclusive lock & host audit
hosts = sorted(glob.glob(os.path.join(LOCKS, "*.host.txt")))
bad_hosts = []
for hp in hosts:
    txt = open(hp).read()
    if "cpu10=0 gov=performance" not in txt or "rc=0" not in txt:
        bad_hosts.append(os.path.basename(hp))
stderrs = sorted(glob.glob(os.path.join(LOCKS, "*.exclusive.stderr")))
nonempty_stderrs = [os.path.basename(p) for p in stderrs if os.path.getsize(p) > 0]
print(f"\n=== 8. EXCLUSIVE LOCK AUDIT: {len(hosts)} lock logs, {len(bad_hosts)} anomalous, {len(nonempty_stderrs)} non-empty exclusive.stderr ===")
if bad_hosts:
    print("  ANOMALOUS:", bad_hosts)
if nonempty_stderrs:
    print("  NONEMPTY STDERR:", nonempty_stderrs)

# 9. Gate logs audit
print("\n=== 9. GATE LOGS ===")
for gp in sorted(glob.glob(os.path.join(GATES, "gate_*.log"))):
    last = [ln for ln in open(gp).read().splitlines() if ln.strip()][-1]
    print(f"  {os.path.basename(gp)}: {last}")
