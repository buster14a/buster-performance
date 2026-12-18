#!/usr/bin/env python3
import csv, json, math, pathlib, re
from collections import defaultdict

W = pathlib.Path.home() / "buster-fast-bench/census-5276-5245-5278-funcbody"
OUT_SUM = W / "out/final_summary"
OUT_SUM.mkdir(parents=True, exist_ok=True)

CORPORA_6 = ["sqlite3", "raddbg", "radbin", "lnk", "lua", "musl"]
CORPORA_7 = ["sqlite3", "shell", "raddbg", "radbin", "lnk", "lua", "musl"]

# Exact address range of wf_lower_function_body_fast in buster-wf-stock-g
fb_start = 0x4ab840
fb_end   = 0x4ab840 + 0xa09

def classify_fb_pc_exact(pc):
    """Exact PC classification verified via objdump -d -l on buster-wf-stock-g."""
    # Outer 9-branch statement-dispatch chain (cmp/test/lea feeding each branch + 1-2 insn skid)
    if 0x4ab88e <= pc <= 0x4ab89f: return "D1_IDENT"
    if 0x4abaf0 <= pc <= 0x4abb11: return "D2_RBRACE"
    if 0x4abd35 <= pc <= 0x4abd43: return "D3_IF_WHILE"
    if 0x4abe7b <= pc <= 0x4abe80: return "D4_RETURN"
    if 0x4abe81 <= pc <= 0x4abe8a: return "D5_LPAREN"
    if 0x4abf18 <= pc <= 0x4abf28: return "D6_DECL_KW"
    if 0x4abf29 <= pc <= 0x4abf2d: return "D7_LBRACE"
    if 0x4abf2e <= pc <= 0x4abf37: return "D8_SEMI"
    if 0x4abfbf <= pc <= 0x4abfc8: return "D9_UNARY_CTRL"
    # Internal arm branches (NOT eliminated by outer dispatch table)
    if 0x4ab840 <= pc <= 0x4ab88d: return "INT_LOOP_TOP_FLUSH"
    if 0x4ab8a0 <= pc <= 0x4ab8ac: return "INT_IDENT_LABEL"
    if 0x4ab8ad <= pc <= 0x4ab8cc: return "INT_IDENT_TYPEDEF"
    if 0x4ab8cd <= pc <= 0x4abae5: return "INT_IDENT_FAST_ASSIGN"
    if 0x4abae6 <= pc <= 0x4abaef: return "INT_LOOP_TOP_FLUSH"
    if 0x4abb12 <= pc <= 0x4abd34: return "INT_RBRACE_CTRL_CLOSE"
    if 0x4abd44 <= pc <= 0x4abe7a: return "INT_IF_WHILE_BODY"
    if 0x4abe8b <= pc <= 0x4abea7: return "INT_LPAREN_VV0"
    if 0x4abea8 <= pc <= 0x4abebf: return "INT_IF_WHILE_BODY"
    if 0x4abec0 <= pc <= 0x4abf17: return "INT_RETURN_BODY"
    if 0x4abf38 <= pc <= 0x4abf4b: return "INT_DECL_OR_SEMI_BODY"
    if 0x4abf4c <= pc <= 0x4abfbe: return "INT_LBRACE_BODY"
    if 0x4abfc9 <= pc <= 0x4abfd7: return "INT_CTRL_WARM_CALL"
    if 0x4abfd8 <= pc <= 0x4abffb: return "INT_EXPR_STMT_CALL"
    if 0x4abffc <= pc <= 0x4ac0b4: return "INT_STMT_AFTER_255"
    if 0x4ac0b5 <= pc <= 0x4ac221: return "INT_RETURN_BODY"
    if 0x4ac222 <= pc <= 0x4ac248: return "INT_EPILOGUE_FAIL"
    return "OTHER"

def load_perf_stock_stat(c):
    meta = (W / f"out/perf_stock/{c}/meta.txt").read_text()
    m = re.search(r"STAT_REPS=(\d+)", meta)
    reps = int(m.group(1))
    vals = {}
    for line in (W / f"out/perf_stock/{c}/perf_stat.json").read_text().splitlines():
        line = line.strip()
        if not line.startswith("{"): continue
        obj = json.loads(line)
        vals[obj["event"]] = float(obj["counter-value"]) / reps
    return vals

def parse_perf_report_pct(path, sym):
    if not path.exists(): return 0.0
    for line in path.read_text().splitlines():
        m = re.match(r"^\s*([0-9.]+)%\s+\S+\s+\S+\s+\[\.\]\s+(\S+)", line)
        if m and m.group(2) == sym:
            return float(m.group(1))
    return 0.0

def parse_perf_children_pct(path, sym):
    if not path.exists(): return (0.0, 0.0)
    for line in path.read_text().splitlines():
        m = re.match(r"^\s*([0-9.]+)%\s+([0-9.]+)%\s+\S+\s+\S+\s+\[\.\]\s+(\S+)", line)
        if m and m.group(3) == sym:
            return (float(m.group(1)), float(m.group(2)))
    return (0.0, 0.0)

def parse_annotate_pcs(path):
    res = defaultdict(float)
    if not path.exists(): return res
    for line in path.read_text().splitlines():
        m = re.match(r"^\s*([0-9.]+)\s*:\s*([0-9a-f]+):", line)
        if m:
            res[int(m.group(2), 16)] += float(m.group(1))
    return res

def load_lbr(path):
    rows = {}
    tot_top = 0
    if not path.exists(): return rows, 0
    with open(path) as f:
        next(f, None)
        for line in f:
            parts = line.strip().split("\t")
            if len(parts) < 4: continue
            pc = int(parts[0], 16)
            tm, am, at = int(parts[1]), int(parts[2]), int(parts[3])
            rows[pc] = (tm, am, at)
            tot_top += tm
    return rows, tot_top

def load_ibs(path):
    rows = {}
    tot_misp = 0
    tot_samples = 0
    if not path.exists(): return rows, 0, 0
    with open(path) as f:
        next(f, None)
        for line in f:
            parts = line.strip().split("\t")
            if len(parts) < 5: continue
            pc = int(parts[0], 16)
            samp, br_ret, br_misp, br_taken = int(parts[1]), int(parts[2]), int(parts[3]), int(parts[4])
            rows[pc] = (samp, br_ret, br_misp, br_taken)
            tot_misp += br_misp
            tot_samples += samp
    return rows, tot_misp, tot_samples

def load_census(c):
    d = {}
    for line in (W / f"out/census/{c}.tsv").read_text().splitlines():
        parts = line.strip().split("\t")
        if len(parts) >= 2 and not line.startswith("==="):
            try:
                d[parts[0]] = int(parts[1])
            except ValueError:
                d[parts[0]] = "\t".join(parts[1:])
    return d

def load_entropy(c):
    txt = (W / f"out/census/{c}.entropy").read_text()
    d = {}
    m = re.search(r"N_STMTS\t(\d+)\tNON_IDENT\t(\d+)", txt)
    d["N_STMTS"] = int(m.group(1))
    d["NON_IDENT"] = int(m.group(2))
    for k in ["k0", "k1", "k2", "k3", "k4", "tage"]:
        mm = re.search(rf"ONLINE_FULL[^\n]*\b{k}=(\d+)\(([0-9.]+)\)", txt)
        if mm:
            d[f"full_{k}"] = int(mm.group(1))
            d[f"full_{k}_rate"] = float(mm.group(2))
    mh = re.search(r"HYBRID_NON_IDENT[^\n]*tage=(\d+)\tident_br=(\d+)\thybrid_total=(\d+)", txt)
    if mh:
        d["hybrid_non_ident_tage"] = int(mh.group(1))
        d["hybrid_ident_br"] = int(mh.group(2))
        d["hybrid_total"] = int(mh.group(3))
    mg = re.search(r"STOCK_CASCADE_GSHARE\ttotal=(\d+)\tper_br=(\S+)", txt)
    if mg:
        d["gshare_chain_total"] = int(mg.group(1))
        d["gshare_per_br"] = mg.group(2)
    return d

def load_text_bytes(c):
    txt = (W / f"out/census/{c}.text_bytes").read_text().strip()
    m = re.search(r"text_bytes=(\d+)", txt)
    return int(m.group(1)) if m else 0

# ==============================================================================
# PART A (#5276): Exact PC-level dispatch breakdown across all 6 corpora
# ==============================================================================
BUCKET_ORDER = [
    "D1_IDENT", "D2_RBRACE", "D3_IF_WHILE", "D4_RETURN", "D5_LPAREN",
    "D6_DECL_KW", "D7_LBRACE", "D8_SEMI", "D9_UNARY_CTRL",
    "INT_IDENT_TYPEDEF", "INT_IDENT_FAST_ASSIGN", "INT_IDENT_LABEL",
    "INT_RBRACE_CTRL_CLOSE", "INT_IF_WHILE_BODY", "INT_LPAREN_VV0",
    "INT_RETURN_BODY", "INT_DECL_OR_SEMI_BODY", "INT_LBRACE_BODY",
    "INT_EXPR_STMT_CALL", "INT_STMT_AFTER_255", "INT_LOOP_TOP_FLUSH",
    "INT_CTRL_WARM_CALL", "INT_EPILOGUE_FAIL"
]
OUTER_SET = set(BUCKET_ORDER[:9])

partA_rows = []
partA_summary = []

for c in CORPORA_6:
    st = load_perf_stock_stat(c)
    tot_bmiss = st["branch-misses:u"]
    tot_cyc = st["cycles:u"]
    fb_bmiss_pct = parse_perf_report_pct(W / f"out/perf_stock/{c}/report_bmiss.txt", "wf_lower_function_body_fast")
    fb_cyc_pct   = parse_perf_report_pct(W / f"out/perf_stock/{c}/report_cycles_self.txt", "wf_lower_function_body_fast")
    fb_bmiss_est = tot_bmiss * fb_bmiss_pct / 100.0
    fb_cyc_est   = tot_cyc * fb_cyc_pct / 100.0

    ann_bm = parse_annotate_pcs(W / f"out/perf_stock/{c}/annotate_bmiss_fb.txt")
    ann_cy = parse_annotate_pcs(W / f"out/perf_stock/{c}/annotate_cycles_fb.txt")
    lbr_pcs, lbr_tot = load_lbr(W / f"out/perf_stock/{c}/lbr_misp_pcs.tsv")
    ibs_pcs, ibs_tot_misp, _ = load_ibs(W / f"out/perf_stock/{c}/ibs_op_pcs.tsv")

    b_ann_bm = defaultdict(float)
    b_ann_cy = defaultdict(float)
    b_lbr_top = defaultdict(int)
    b_ibs_misp = defaultdict(int)

    for pc, pct in ann_bm.items():
        if fb_start <= pc < fb_end:
            b_ann_bm[classify_fb_pc_exact(pc)] += pct
    for pc, pct in ann_cy.items():
        if fb_start <= pc < fb_end:
            b_ann_cy[classify_fb_pc_exact(pc)] += pct
    for pc, (tm, am, at) in lbr_pcs.items():
        if fb_start <= pc < fb_end:
            b_lbr_top[classify_fb_pc_exact(pc)] += tm
    for pc, (samp, br_ret, br_misp, br_taken) in ibs_pcs.items():
        if fb_start <= pc < fb_end:
            b_ibs_misp[classify_fb_pc_exact(pc)] += br_misp

    fb_lbr_sum = sum(b_lbr_top.values())
    fb_ibs_sum = sum(b_ibs_misp.values())

    outer_ann_bm_pct = sum(b_ann_bm[k] for k in OUTER_SET)
    outer_ann_bm_est = fb_bmiss_est * outer_ann_bm_pct / 100.0
    outer_lbr_top = sum(b_lbr_top[k] for k in OUTER_SET)
    outer_lbr_est = (outer_lbr_top / lbr_tot) * tot_bmiss if lbr_tot > 0 else 0.0
    outer_ibs_misp = sum(b_ibs_misp[k] for k in OUTER_SET)
    outer_ibs_est = (outer_ibs_misp / ibs_tot_misp) * tot_bmiss if ibs_tot_misp > 0 else 0.0
    outer_cyc_pct = sum(b_ann_cy[k] for k in OUTER_SET)
    outer_cyc_est = fb_cyc_est * outer_cyc_pct / 100.0

    ent = load_entropy(c)
    stmts = ent["N_STMTS"]
    tage_m = ent["full_tage"]
    o4_m   = ent["full_k4"]
    o3_m   = ent["full_k3"]
    hyb_m  = ent["hybrid_total"]
    gsh_m  = ent["gshare_chain_total"]
    # Best-case single-table indirect predictor floor (TAGE 1-table class predictor on the exact stmt stream)
    # Note: Zen 5 indirect-branch TAGE predictor predicts 10 classes in 1 indirect jmp, so full_tage is the
    # tightest empirical lower bound for a dense 1-table switch; full_k4 is order-4 online Markov floor.
    floor_m = min(tage_m, o4_m)

    cen = load_census(c)
    tdef_lp = cen.get("stmt_ident_typedef_lparen", 0)

    # Removable ceiling: HW outer chain mispredicts minus irreducible 1-table TAGE class entropy floor!
    rem_ann  = max(0.0, outer_ann_bm_est - floor_m)
    rem_lbr  = max(0.0, outer_lbr_est - floor_m)
    rem_ibs  = max(0.0, outer_ibs_est - floor_m)
    # Also report total outer HW mispredicts vs total FB HW mispredicts (even if entropy were 0!)
    partA_summary.append({
        "corpus": c, "stmts": stmts,
        "tot_cyc_M": round(tot_cyc/1e6, 3), "tot_bmiss_K": round(tot_bmiss/1e3, 1),
        "fb_cyc_M": round(fb_cyc_est/1e6, 3), "fb_cyc_pct": round(fb_cyc_pct, 2),
        "fb_bmiss_K": round(fb_bmiss_est/1e3, 2), "fb_bmiss_pct": round(fb_bmiss_pct, 2),
        "outer_ann_pct_of_fb": round(outer_ann_bm_pct, 2), "outer_ann_K": round(outer_ann_bm_est/1e3, 2),
        "outer_cyc_M": round(outer_cyc_est/1e6, 3),
        "outer_lbr_top": outer_lbr_top, "fb_lbr_top": fb_lbr_sum, "outer_lbr_K": round(outer_lbr_est/1e3, 2),
        "outer_ibs_misp": outer_ibs_misp, "fb_ibs_misp": fb_ibs_sum, "outer_ibs_K": round(outer_ibs_est/1e3, 2),
        "ent_tage_K": round(tage_m/1e3, 2), "ent_tage_pct": round(100.0*tage_m/stmts, 2),
        "ent_k4_K": round(o4_m/1e3, 2), "hybrid_K": round(hyb_m/1e3, 2), "gshare_chain_K": round(gsh_m/1e3, 2),
        "rem_ann_K": round(rem_ann/1e3, 2), "rem_lbr_K": round(rem_lbr/1e3, 2), "rem_ibs_K": round(rem_ibs/1e3, 2),
        "rem_cyc18_25_ann_M": f"{rem_ann*18/1e6:.2f}-{rem_ann*25/1e6:.2f}",
        "rem_cyc18_25_lbr_M": f"{rem_lbr*18/1e6:.2f}-{rem_lbr*25/1e6:.2f}",
        "rem_cyc18_25_ibs_M": f"{rem_ibs*18/1e6:.2f}-{rem_ibs*25/1e6:.2f}",
        "typedef_lparen": tdef_lp,
    })

    for b in BUCKET_ORDER:
        if b_ann_bm[b] == 0 and b_lbr_top[b] == 0 and b_ibs_misp[b] == 0 and b_ann_cy[b] == 0:
            continue
        partA_rows.append({
            "corpus": c, "group": "OUTER" if b in OUTER_SET else "INTERNAL", "bucket": b,
            "ann_bmiss_pct_fb": round(b_ann_bm[b], 2),
            "ann_bmiss_K": round(fb_bmiss_est * b_ann_bm[b] / 1e5, 2),
            "lbr_top_misp": b_lbr_top[b],
            "lbr_bmiss_K": round((b_lbr_top[b] / lbr_tot) * tot_bmiss / 1e3, 2) if lbr_tot else 0.0,
            "ibs_misp": b_ibs_misp[b],
            "ibs_bmiss_K": round((b_ibs_misp[b] / ibs_tot_misp) * tot_bmiss / 1e3, 2) if ibs_tot_misp else 0.0,
            "ann_cyc_pct_fb": round(b_ann_cy[b], 2),
            "ann_cyc_M": round(fb_cyc_est * b_ann_cy[b] / 1e8, 3),
        })

with open(OUT_SUM / "partA_5276_summary.tsv", "w", newline="") as f:
    w = csv.DictWriter(f, fieldnames=list(partA_summary[0].keys()), delimiter="\t")
    w.writeheader(); w.writerows(partA_summary)

with open(OUT_SUM / "partA_5276_exact_buckets.tsv", "w", newline="") as f:
    w = csv.DictWriter(f, fieldnames=list(partA_rows[0].keys()), delimiter="\t")
    w.writeheader(); w.writerows(partA_rows)

print("=== PART A (#5276) SUMMARY ===")
for r in partA_summary:
    print(f"{r['corpus']:8s} stmts={r['stmts']:6d} fb_cyc={r['fb_cyc_M']:.3f}M({r['fb_cyc_pct']:4.2f}%) fb_bm={r['fb_bmiss_K']:5.2f}K | "
          f"OUTER: ann={r['outer_ann_K']:5.2f}K({r['outer_ann_pct_of_fb']:4.1f}%) lbr={r['outer_lbr_K']:5.2f}K ibs={r['outer_ibs_K']:5.2f}K cyc={r['outer_cyc_M']:.3f}M | "
          f"TAGE1={r['ent_tage_K']:5.2f}K({r['ent_tage_pct']:4.1f}%) hyb={r['hybrid_K']:5.2f}K gsh={r['gshare_chain_K']:5.2f}K | "
          f"REM_K(ann/lbr/ibs)={r['rem_ann_K']:.2f}/{r['rem_lbr_K']:.2f}/{r['rem_ibs_K']:.2f} | "
          f"REM_cyc(lbr/ibs)={r['rem_cyc18_25_lbr_M']}M / {r['rem_cyc18_25_ibs_M']}M | tdef(={r['typedef_lparen']}")

print("\n=== PART A (#5276) EXACT BUCKET BREAKDOWN (sqlite3 & raddbg) ===")
for c in ["sqlite3", "raddbg"]:
    print(f"--- {c} ---")
    for r in partA_rows:
        if r["corpus"] == c:
            print(f"  {r['group']:8s} {r['bucket']:22s} ann_bm={r['ann_bmiss_K']:5.2f}K({r['ann_bmiss_pct_fb']:5.2f}%) "
                  f"lbr={r['lbr_bmiss_K']:5.2f}K(n={r['lbr_top_misp']:3d}) ibs={r['ibs_bmiss_K']:5.2f}K(n={r['ibs_misp']:2d}) cyc={r['ann_cyc_M']:.3f}M")

# Check typedef_lparen across ALL 7 corpora
print("\n=== PART A (#5276) typedef_name ( ACROSS ALL 7 CORPORA ===")
tdef_rows = []
for c in CORPORA_7:
    cen = load_census(c)
    row = {
        "corpus": c, "stmt_total": cen["stmt_total"], "stmt_ident_total": cen["stmt_ident_total"],
        "stmt_ident_typedef": cen["stmt_ident_typedef"],
        "typedef_lparen": cen["stmt_ident_typedef_lparen"],
        "typedef_lparen_star": cen["stmt_ident_typedef_lparen_star"],
        "typedef_lparen_ident": cen["stmt_ident_typedef_lparen_ident"],
        "typedef_lparen_lparen": cen["stmt_ident_typedef_lparen_lparen"],
        "typedef_lparen_other": cen["stmt_ident_typedef_lparen_other"],
        "sample_0": cen.get("tdef_lp_sample_0", ""),
    }
    tdef_rows.append(row)
    print(f"  {c:8s} stmts={row['stmt_total']:6d} ident={row['stmt_ident_total']:6d} typedef={row['stmt_ident_typedef']:5d} typedef_lparen={row['typedef_lparen']} sample={row['sample_0']}")
with open(OUT_SUM / "partA_5276_typedef_lparen_7corpora.tsv", "w", newline="") as f:
    w = csv.DictWriter(f, fieldnames=list(tdef_rows[0].keys()), delimiter="\t")
    w.writeheader(); w.writerows(tdef_rows)

# ==============================================================================
# PART B1 (#5245 Part 1): LBR + 4-PMC + 3-placement paired cold wall summary
# ==============================================================================
print("\n=== PART B1 (#5245 Part 1) LBR + BMISS BY SYMBOL (sqlite3 & raddbg) ===")
def get_sym_range(nm_path, sym):
    for line in nm_path.read_text().splitlines():
        parts = line.split()
        if len(parts) >= 4 and parts[3] == sym:
            return int(parts[0], 16), int(parts[0], 16) + int(parts[1], 16)
    return 0, 0

b1_lbr_rows = []
for c in ["sqlite3", "raddbg"]:
    for var in ["stock", "cmov", "cmov-v2", "cmov-s2"]:
        nm_map = {
            "stock": W / "out/nm_wf_stock_g.txt",
            "cmov": W / "out/nm_wf_cmov_g.txt",
            "cmov-v2": W / "out/nm_wf_cmov_v2_g.txt",
            "cmov-s2": W / "out/nm_wf_cmov_s2_g.txt",
        }[var]
        pdir = (W / f"out/perf_stock/{c}") if var == "stock" else (W / f"out/perf_cmov/{c}_{var}")
        lbr_pcs, lbr_tot = load_lbr(pdir / "lbr_misp_pcs.tsv")
        ev_s, ev_e = get_sym_range(nm_map, "wf_eval_expr")
        dc_s, dc_e = get_sym_range(nm_map, "wf_eval_direct_call_hot")
        ev_top = sum(v[0] for pc, v in lbr_pcs.items() if ev_s <= pc < ev_e)
        dc_top = sum(v[0] for pc, v in lbr_pcs.items() if dc_s <= pc < dc_e)
        ev_pct = parse_perf_report_pct(pdir / "report_bmiss.txt", "wf_eval_expr")
        dc_pct = parse_perf_report_pct(pdir / "report_bmiss.txt", "wf_eval_direct_call_hot")
        # Top 3 LBR PCs inside wf_eval_expr and wf_eval_direct_call_hot
        ev_pcs = sorted([(v[0], pc) for pc, v in lbr_pcs.items() if ev_s <= pc < ev_e], reverse=True)[:5]
        dc_pcs = sorted([(v[0], pc) for pc, v in lbr_pcs.items() if dc_s <= pc < dc_e], reverse=True)[:5]
        b1_lbr_rows.append({
            "corpus": c, "variant": var,
            "wf_eval_expr_size": ev_e - ev_s, "wf_direct_call_size": dc_e - dc_s,
            "bmiss_pct_eval_expr": ev_pct, "bmiss_pct_direct_call": dc_pct,
            "lbr_total_top": lbr_tot,
            "lbr_eval_expr_top": ev_top, "lbr_eval_expr_pct": round(100.0*ev_top/lbr_tot, 2) if lbr_tot else 0,
            "lbr_direct_call_top": dc_top, "lbr_direct_call_pct": round(100.0*dc_top/lbr_tot, 2) if lbr_tot else 0,
            "top_ev_pcs": ",".join(f"0x{pc:x}:{cnt}" for cnt, pc in ev_pcs),
            "top_dc_pcs": ",".join(f"0x{pc:x}:{cnt}" for cnt, pc in dc_pcs),
        })
        print(f"  {c:8s} {var:8s} ev_sz={ev_e-ev_s:4d} bmiss%(ev/dc)={ev_pct:5.2f}%/{dc_pct:4.2f}% | "
              f"LBR tot={lbr_tot:5d} ev={ev_top:4d}({100.0*ev_top/lbr_tot:5.2f}%) dc={dc_top:4d}({100.0*dc_top/lbr_tot:5.2f}%)")
        print(f"           ev_top5={b1_lbr_rows[-1]['top_ev_pcs']}  dc_top5={b1_lbr_rows[-1]['top_dc_pcs']}")

with open(OUT_SUM / "partB1_5245_lbr_summary.tsv", "w", newline="") as f:
    w = csv.DictWriter(f, fieldnames=list(b1_lbr_rows[0].keys()), delimiter="\t")
    w.writeheader(); w.writerows(b1_lbr_rows)

# Summarize 3-placement paired cold wall for BOTH cmov (v1) and cmov-v2
def parse_pair_dir(pdir, prefix):
    res = defaultdict(dict)
    for pad in [0, 1040, 2096]:
        txt = (pdir / f"{prefix}_p{pad}.txt").read_text()
        cur = None
        for line in txt.splitlines():
            m = re.match(r"^=== (\w+) ", line)
            if m:
                cur = m.group(1)
                continue
            if cur and "after itself med=" in line:
                m_med = re.search(r"after itself med=\s*([0-9.]+) ms", line)
                m_rat = re.search(r"to stock_\w+: after itself ([0-9.]+), after other ([0-9.]+)", line)
                if m_rat:
                    res[cur][f"b_ms_p{pad}"] = float(m_med.group(1))
                    res[cur][f"ratio_self_p{pad}"] = float(m_rat.group(1))
                    res[cur][f"ratio_other_p{pad}"] = float(m_rat.group(2))
                elif "stock_" in line:
                    res[cur][f"a_ms_p{pad}"] = float(m_med.group(1))
    return res

pair_v1 = parse_pair_dir(W / "out/b1_pair", "pair")
pair_v2 = parse_pair_dir(W / "out/b1_pair_v2", "pair_v2")
pair_rows = []
print("\n=== PART B1 (#5245 Part 1) 3-PLACEMENT PAIRED COLD WALL SUMMARY ===")
for label, pdata in [("cmov-v1", pair_v1), ("cmov-v2", pair_v2)]:
    print(f"--- {label} vs stock ---")
    for c in CORPORA_7:
        d = pdata[c]
        r0, r1, r2 = d["ratio_self_p0"], d["ratio_self_p1040"], d["ratio_self_p2096"]
        gm = (r0 * r1 * r2) ** (1.0 / 3.0)
        ro0, ro1, ro2 = d["ratio_other_p0"], d["ratio_other_p1040"], d["ratio_other_p2096"]
        gmo = (ro0 * ro1 * ro2) ** (1.0 / 3.0)
        row = {
            "variant": label, "corpus": c,
            "stock_ms_p0": d["a_ms_p0"], "var_ms_p0": d["b_ms_p0"], "ratio_self_p0": r0,
            "stock_ms_p1040": d["a_ms_p1040"], "var_ms_p1040": d["b_ms_p1040"], "ratio_self_p1040": r1,
            "stock_ms_p2096": d["a_ms_p2096"], "var_ms_p2096": d["b_ms_p2096"], "ratio_self_p2096": r2,
            "geomean_self": round(gm, 4), "geomean_other": round(gmo, 4),
            "delta_pct_self": round((gm - 1.0) * 100.0, 2),
        }
        pair_rows.append(row)
        print(f"  {c:8s} p0={r0:.4f} ({d['a_ms_p0']:6.3f}->{d['b_ms_p0']:6.3f}ms) "
              f"p1040={r1:.4f} p2096={r2:.4f} | geomean={gm:.4f} ({(gm-1)*100:+.2f}%)")

with open(OUT_SUM / "partB1_5245_3pad_wall.tsv", "w", newline="") as f:
    w = csv.DictWriter(f, fieldnames=list(pair_rows[0].keys()), delimiter="\t")
    w.writeheader(); w.writerows(pair_rows)

# Combine cold 4-PMC perf stat deltas (v1, v2, s2 vs paired stock)
def load_cold_stat(path):
    res = {}
    with open(path) as f:
        for r in csv.DictReader(f, delimiter="\t"):
            res[(r["corpus"], r["variant"])] = {
                "cycles_u": int(r["cycles_u"]), "insns_u": int(r["insns_u"]),
                "branches_u": int(r["branches_u"]), "bmiss_u": int(r["bmiss_u"]),
                "min_run_pct": float(r["min_run_pct"]),
            }
    return res

cs1 = load_cold_stat(W / "out/b1_hw/cold_perf_stat.tsv")
cs2 = load_cold_stat(W / "out/b1_hw/cold_perf_stat_v2_s2.tsv")
b1_stat_rows = []
print("\n=== PART B1 (#5245 Part 1) 4-PMC COLD PERF STAT DELTAS (100.00% RUNNING SHARE) ===")
for var, src in [("cmov", cs1), ("cmov-v2", cs2), ("cmov-s2", cs2)]:
    print(f"--- {var} vs paired stock (p0) ---")
    for c in CORPORA_7:
        a, b = src[(c, "stock")], src[(c, var)]
        dc = b["cycles_u"] - a["cycles_u"]
        di = b["insns_u"] - a["insns_u"]
        db = b["branches_u"] - a["branches_u"]
        dm = b["bmiss_u"] - a["bmiss_u"]
        row = {
            "variant": var, "corpus": c,
            "stock_cyc_M": round(a["cycles_u"]/1e6, 3), "var_cyc_M": round(b["cycles_u"]/1e6, 3),
            "d_cyc_M": round(dc/1e6, 3), "d_cyc_pct": round(100.0*dc/a["cycles_u"], 2),
            "d_insns_M": round(di/1e6, 3), "d_insns_pct": round(100.0*di/a["insns_u"], 2),
            "d_branches_K": round(db/1e3, 1),
            "stock_bmiss_K": round(a["bmiss_u"]/1e3, 2), "var_bmiss_K": round(b["bmiss_u"]/1e3, 2),
            "d_bmiss_K": round(dm/1e3, 2), "d_bmiss_pct": round(100.0*dm/a["bmiss_u"], 2),
            "min_run_pct": min(a["min_run_pct"], b["min_run_pct"]),
        }
        b1_stat_rows.append(row)
        print(f"  {c:8s} d_bmiss={dm/1e3:+7.2f}K ({100*dm/a['bmiss_u']:+5.2f}%) d_cyc={dc/1e6:+6.3f}M ({100*dc/a['cycles_u']:+5.2f}%) "
              f"d_insns={di/1e6:+6.3f}M ({100*di/a['insns_u']:+5.2f}%) d_br={db/1e3:+7.1f}K run={row['min_run_pct']:.2f}%")

with open(OUT_SUM / "partB1_5245_cold_4pmc.tsv", "w", newline="") as f:
    w = csv.DictWriter(f, fieldnames=list(b1_stat_rows[0].keys()), delimiter="\t")
    w.writeheader(); w.writerows(b1_stat_rows)

# ==============================================================================
# PART B2 (#5245 Part 2): IMM op IMM + unary IMM + #5309 64-bit census
# ==============================================================================
print("\n=== PART B2 (#5245 Part 2) IMM op IMM & #5309 64-bit CENSUS ===")
partB2_rows = []
for c in CORPORA_7:
    cen = load_census(c)
    tbytes = load_text_bytes(c)
    mops_tot = cen["total_mops_emitted"]
    b_tot = cen["binop_total"]
    b_cold = cen["binop_cold_total"]
    ii_tot = cen["binop_imm_imm_total"]
    ii_32 = cen["binop_imm_imm_i32_cold"]
    ii_64 = cen["binop_imm_imm_i64_unfolded"]
    ii_sub = cen["binop_imm_imm_sub32_u32_slow"]
    ii_i64_mops = cen["binop_imm_imm_i64_mops"]
    ii_mops_pct = 100.0 * ii_i64_mops / mops_tot if mops_tot else 0.0
    b_per_mop = tbytes / mops_tot if mops_tot else 0.0
    est_text_save_B = ii_i64_mops * b_per_mop
    un_tot = cen["unary_cold_imm_total"]
    un_cast = cen["unary_cold_imm_cast_folded"]
    un_neg32 = cen["unary_cold_imm_neg_not_32_folded"]
    un_neg64 = cen["unary_cold_imm_neg_not_64_unfolded"]
    un_neg64_mops = cen["unary_cold_imm_neg_not_64_mops"]
    zid = cen["binop_zero_id_add_sub_or_xor_sh"]
    oid = cen["binop_one_id_mul"]
    bc_self_M = bc_incl_M = ii_self_M = ii_incl_M = 0.0
    if c in CORPORA_6:
        st = load_perf_stock_stat(c)
        tot_cyc = st["cycles:u"]
        sp = parse_perf_report_pct(W / f"out/perf_stock/{c}/report_cycles_self.txt", "wf_expr_binop_io_cold")
        ch, _ = parse_perf_children_pct(W / f"out/perf_stock/{c}/report_cycles_children.txt", "wf_expr_binop_io_cold")
        bc_self_M = tot_cyc * sp / 1e8
        bc_incl_M = tot_cyc * ch / 1e8
        frac_ii = ii_tot / b_cold if b_cold else 0.0
        ii_self_M = bc_self_M * frac_ii
        ii_incl_M = bc_incl_M * frac_ii
    row = {
        "corpus": c, "text_bytes": tbytes, "total_mops": mops_tot, "bytes_per_mop": round(b_per_mop, 2),
        "binop_total": b_tot, "binop_cold_total": b_cold, "imm_imm_total": ii_tot,
        "imm_imm_pct_of_cold": round(100.0*ii_tot/b_cold, 1) if b_cold else 0.0,
        "imm_imm_i32_cold": ii_32, "imm_imm_i64_unfolded": ii_64, "imm_imm_sub32_u32": ii_sub,
        "i64_unfolded_mops": ii_i64_mops, "i64_mops_pct_total": round(ii_mops_pct, 2),
        "est_text_save_bytes": round(est_text_save_B),
        "unary_cold_imm_total": un_tot, "unary_cast_folded": un_cast, "unary_neg_not_32_folded": un_neg32,
        "unary_neg_not_64_unfolded": un_neg64, "unary_neg_not_64_mops": un_neg64_mops,
        "zero_identity_alu": zid, "one_identity_mul": oid,
        "binop_cold_self_M": round(bc_self_M, 3), "binop_cold_incl_M": round(bc_incl_M, 3),
        "imm_imm_est_self_M": round(ii_self_M, 3), "imm_imm_est_incl_M": round(ii_incl_M, 3),
    }
    partB2_rows.append(row)
    print(f"  {c:8s} ii={ii_tot:5d}/{b_cold:5d}({row['imm_imm_pct_of_cold']:4.1f}% cold) [i32={ii_32:5d} i64={ii_64:4d} sub={ii_sub:3d}] "
          f"i64_mops={ii_i64_mops:5d}({ii_mops_pct:4.2f}% of {mops_tot:6d}, ~{est_text_save_B/1024:5.1f}KB/{tbytes/1024:6.1f}KB) "
          f"un={un_tot:4d} zid={zid:3d} | cold_cyc(self/incl)={bc_self_M:.3f}/{bc_incl_M:.3f}M -> ii_est={ii_self_M:.3f}/{ii_incl_M:.3f}M")

with open(OUT_SUM / "partB2_5245_imm_fold.tsv", "w", newline="") as f:
    w = csv.DictWriter(f, fieldnames=list(partB2_rows[0].keys()), delimiter="\t")
    w.writeheader(); w.writerows(partB2_rows)

# ==============================================================================
# PART C1 & C2 (#5278): wf_infer_expr_type_cold & wf_scan_addr_taken_cold
# ==============================================================================
print("\n=== PART C1 (#5278) wf_infer_expr_type_cold ===")
partC1_rows = []
for c in CORPORA_7:
    cen = load_census(c)
    calls = cen["infer_total"]
    s1, s23, s47, s8 = cen["infer_span_eq1"], cen["infer_span_2_3"], cen["infer_span_4_7"], cen["infer_span_ge8"]
    le7 = s1 + s23 + s47
    self_M = incl_M = sz_self_M = sz_incl_M = 0.0
    if c in CORPORA_6:
        st = load_perf_stock_stat(c)
        tot_cyc = st["cycles:u"]
        sp = parse_perf_report_pct(W / f"out/perf_stock/{c}/report_cycles_self.txt", "wf_infer_expr_type_cold")
        ch, _ = parse_perf_children_pct(W / f"out/perf_stock/{c}/report_cycles_children.txt", "wf_infer_expr_type_cold")
        self_M = tot_cyc * sp / 1e8
        incl_M = tot_cyc * ch / 1e8
        sp2 = parse_perf_report_pct(W / f"out/perf_stock/{c}/report_cycles_self.txt", "wf_eval_sizeof_size_cold")
        ch2, _ = parse_perf_children_pct(W / f"out/perf_stock/{c}/report_cycles_children.txt", "wf_eval_sizeof_size_cold")
        sz_self_M = tot_cyc * sp2 / 1e8
        sz_incl_M = tot_cyc * ch2 / 1e8
    sz_calls = cen["infer_caller_4683_paren"] + cen["infer_caller_4800_unary"] + cen["infer_caller_4621_comp"]
    init_calls = cen["infer_caller_11590_init"]
    row = {
        "corpus": c, "infer_self_M": round(self_M, 3), "infer_incl_M": round(incl_M, 3),
        "sizeof_cold_self_M": round(sz_self_M, 3), "sizeof_cold_incl_M": round(sz_incl_M, 3),
        "infer_total": calls,
        "span_1": s1, "span_2_3": s23, "span_4_7": s47, "span_ge8": s8,
        "span_le7_pct": round(100.0*le7/calls, 1) if calls else 0.0,
        "caller_4621_comp": cen["infer_caller_4621_comp"],
        "caller_4683_paren": cen["infer_caller_4683_paren"],
        "caller_4800_unary": cen["infer_caller_4800_unary"],
        "caller_11590_init": init_calls,
        "caller_init_pct": round(100.0*init_calls/calls, 1) if calls else 0.0,
        "form_ident": cen["infer_form_ident"], "form_deref_ident": cen["infer_form_deref_ident"],
        "form_member": cen["infer_form_member"], "form_subscript": cen["infer_form_subscript"],
        "form_slow_le7": cen["infer_form_slow_short_le7"], "form_slow_ge8": cen["infer_form_slow_long_ge8"],
        "outer_rparen_calls": cen["infer_outer_rparen_calls"],
        "deref_rparen_calls": cen["infer_deref_rparen_calls"],
        "fast_done": cen["infer_fast_done"], "slow_path": cen["infer_slow_path"],
        "sizeof_total": cen["sizeof_total"], "sizeof_str_fast": cen["sizeof_str_fast"],
        "sizeof_type_name": cen["sizeof_type_name"], "sizeof_expr_calls": sz_calls,
    }
    partC1_rows.append(row)
    print(f"  {c:8s} cyc(self/incl)={self_M:.3f}/{incl_M:.3f}M (sz_cold={sz_self_M:.3f}/{sz_incl_M:.3f}M) | "
          f"calls={calls:5d} [1:{s1:3d} 2..3:{s23:4d} 4..7:{s47:4d} >=8:{s8:4d} | <=7:{row['span_le7_pct']:4.1f}%] "
          f"sz={sz_calls:4d} init11590={init_calls:4d}({row['caller_init_pct']:4.1f}%) "
          f"rparen_out={cen['infer_outer_rparen_calls']:3d} deref_rp={cen['infer_deref_rparen_calls']:4d} fast={cen['infer_fast_done']:4d} slow={cen['infer_slow_path']:4d}")

with open(OUT_SUM / "partC1_5278_infer_sizeof.tsv", "w", newline="") as f:
    w = csv.DictWriter(f, fieldnames=list(partC1_rows[0].keys()), delimiter="\t")
    w.writeheader(); w.writerows(partC1_rows)

print("\n=== PART C2 (#5278) wf_scan_addr_taken_cold ===")
partC2_rows = []
for c in CORPORA_7:
    cen = load_census(c)
    fn_tot = cen["fn_total"]
    fn_skip = cen["fn_no_tile_amp"] + cen["fn_mask_zero_skipped"]
    fn_call = cen["fn_scan_called"]
    z_un = cen["fn_scan_zero_real_unary_amp"]
    z_nat = cen["fn_scan_nat_zero"]
    no_ld = cen["fn_scan_no_params_no_decls"]
    self_M = incl_M = 0.0
    if c in CORPORA_6:
        st = load_perf_stock_stat(c)
        tot_cyc = st["cycles:u"]
        sp = parse_perf_report_pct(W / f"out/perf_stock/{c}/report_cycles_self.txt", "wf_scan_addr_taken_cold")
        ch, _ = parse_perf_children_pct(W / f"out/perf_stock/{c}/report_cycles_children.txt", "wf_scan_addr_taken_cold")
        self_M = tot_cyc * sp / 1e8
        incl_M = tot_cyc * ch / 1e8
    row = {
        "corpus": c, "scan_self_M": round(self_M, 3), "scan_incl_M": round(incl_M, 3),
        "fn_total": fn_tot, "fn_no_tile_amp": cen["fn_no_tile_amp"],
        "fn_mask_zero_skipped": cen["fn_mask_zero_skipped"],
        "stock_amp_skipped": fn_skip,
        "stock_skip_pct": round(100.0*fn_skip/fn_tot, 1) if fn_tot else 0.0,
        "scan_called": fn_call,
        "zero_real_unary_amp": z_un, "zero_unary_pct": round(100.0*z_un/fn_call, 2) if fn_call else 0.0,
        "nat_zero": z_nat, "nat_zero_pct": round(100.0*z_nat/fn_call, 2) if fn_call else 0.0,
        "no_params_no_decls": no_ld, "no_pd_pct": round(100.0*no_ld/fn_call, 2) if fn_call else 0.0,
        "scan_total_words": cen["scan_total_words"],
        "scan_leading_zero_words": cen["scan_leading_zero_words"],
        "scan_all_zero_words": cen["scan_all_zero_words"],
        "scan_nonzero_words": cen["scan_nonzero_words"],
        "scan_total_bits": cen["scan_total_bits"],
        "scan_bit_unary_pointee": cen["scan_bit_unary_pointee"],
        "scan_bit_unary_real_ident": cen["scan_bit_unary_real_ident"],
        "scan_bit_rparen_bin_and": cen["scan_bit_rparen_bin_and"],
        "scan_bit_rparen_cast": cen["scan_bit_rparen_cast"],
    }
    partC2_rows.append(row)
    print(f"  {c:8s} cyc(self/incl)={self_M:.3f}/{incl_M:.3f}M | fns={fn_tot:5d} stock_skip={fn_skip:5d}({row['stock_skip_pct']:4.1f}%) "
          f"called={fn_call:4d} | rem_zero_unary={z_un:3d}({row['zero_unary_pct']:4.2f}%) nat0={z_nat:3d}({row['nat_zero_pct']:4.2f}%) "
          f"no_pd={no_ld:2d}({row['no_pd_pct']:4.2f}%) | bits={cen['scan_total_bits']:5d} pointee={cen['scan_bit_unary_pointee']:5d} real_id={cen['scan_bit_unary_real_ident']:4d}")

with open(OUT_SUM / "partC2_5278_scan_addr.tsv", "w", newline="") as f:
    w = csv.DictWriter(f, fieldnames=list(partC2_rows[0].keys()), delimiter="\t")
    w.writeheader(); w.writerows(partC2_rows)
