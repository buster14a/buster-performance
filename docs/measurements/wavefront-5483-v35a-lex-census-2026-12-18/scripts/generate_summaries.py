#!/usr/bin/env python3
import csv
import glob
import json
import os
import re

ROOT = os.path.expanduser("~/buster-fast-bench/census-5483-v35a-lex")
RES  = f"{ROOT}/results"
OUT  = f"{RES}/summaries"
os.makedirs(OUT, exist_ok=True)

CORPORA = ("sqlite3", "shell", "lua", "musl", "radbin", "lnk", "raddbg")
SINGLE_TU = ("sqlite3", "shell", "radbin", "lnk", "raddbg")

def load_json_stat(path):
    r = {}
    mr = 100.0
    if not os.path.exists(path):
        return r, 0.0
    with open(path) as f:
        for line in f:
            s = line.strip()
            if s.startswith("{"):
                d = json.loads(s)
                ev = d["event"]
                val = float(d["counter-value"])
                r[ev] = val
                mr = min(mr, float(d.get("pcnt-running", 100.0)))
    return r, mr

def parse_perf_report(path):
    res = {}
    if not os.path.exists(path):
        return res
    with open(path) as f:
        for line in f:
            m = re.match(r"^\s*([0-9.]+)%\s+(\d+)\s+\S+\s+\[\.\]\s+(\S+)", line)
            if m:
                res[m.group(3)] = res.get(m.group(3), 0.0) + float(m.group(1))
    return res

def load_kv_tsv(path):
    d = {}
    with open(path) as f:
        for line in f:
            parts = line.rstrip("\n").split("\t")
            if len(parts) == 2:
                d[parts[0]] = int(parts[1])
    return d

def write_tsv(path, header, rows):
    with open(path, "w", newline="") as f:
        w = csv.writer(f, delimiter="\t", lineterminator="\n")
        w.writerow(header)
        w.writerows(rows)

# ------------------------------------------------------------------
# 1. Part 2 byte-class and restarts (loaded first for denominators)
# ------------------------------------------------------------------
p2 = {c: load_kv_tsv(f"{RES}/part2/{c}.tsv") for c in CORPORA}

p2_hdr = [
    "corpus", "files_entered", "expected_lexed_bytes", "classified_sum_bytes", "residual_abs_bytes",
    "active_code_bytes", "active_pct", "block_cmt_bytes", "block_cmt_pct", "line_cmt_bytes", "line_cmt_pct",
    "ws_nl_bytes", "ws_nl_pct", "skip_if_bytes", "skip_if_pct", "str_char_bytes", "str_char_pct",
    "directive_bytes", "directive_pct", "raw_hex_src_bytes", "bcmt_inblock_bytes", "bcmt_warp_bytes",
    "lcmt_inblock_bytes", "lcmt_warp_bytes", "iter_total", "iter_full64_clean", "iter_full64_inblock_cmt_only",
    "emit_hi_mask_nonzero", "hi_nonzero_pct", "inner_restarts_total", "inner_restart_rate_pct",
    "avg_active_ws_bytes_per_restart", "avg_total_bytes_per_restart",
    "restart_bc_warp_pre_empty", "restart_bc_warp_after_emit", "restart_dir_pre_empty", "restart_dir_after_emit",
    "restart_str_inline_post4", "restart_str_rare_post1", "restart_char_inline_post5", "restart_char_rare_post1",
    "restart_line_cmt_rare_post1", "restart_div_slash_rare_post1", "restart_bslash_splice_post1",
    "restart_op_boundary_rewind", "restart_dir_stop_from_bc",
    "core_calls_total", "core_exit_dir_stop", "core_exit_eof", "core_exit_tile_full", "core_exit_step4096", "core_exit_short32",
    "emit_chunks_total", "emit_tokens_total", "emit_ntok_0", "emit_ntok_1_16", "emit_ntok_17_32", "emit_ntok_33_48", "emit_ntok_49_64",
    "emit_le16_pct", "emit_multi_char_ops", "emit_adj_op_slow_path",
    "skip_if_calls", "skip_if_blocks64", "skip_if_fast_blocks64", "skip_if_event_blocks64", "skip_if_bc_warp_blocks128",
    "skip_if_hashes", "skip_if_line_stops", "skip_if_quotes_in_line_stops",
    "rewind_core_exit_bytes", "rewind_op_boundary_bytes"
]
p2_rows = []
for c in CORPORA:
    d = p2[c]
    tot = d["classified_sum_bytes"]
    nr  = max(d["inner_restarts_total"], 1)
    it  = max(d["iter_total"], 1)
    ec  = max(d["emit_chunks_total"], 1)
    act_ws_nonhex = (d["active_code_bytes"] - d["raw_hex_src_bytes"]) + d["ws_nl_bytes"]
    p2_rows.append([
        c, d["files_entered"], d["expected_lexed_bytes"], tot, d["residual_abs_bytes"],
        d["active_code_bytes"], f"{100.0*d['active_code_bytes']/tot:.2f}",
        d["block_cmt_bytes"], f"{100.0*d['block_cmt_bytes']/tot:.2f}",
        d["line_cmt_bytes"], f"{100.0*d['line_cmt_bytes']/tot:.2f}",
        d["ws_nl_bytes"], f"{100.0*d['ws_nl_bytes']/tot:.2f}",
        d["skip_if_bytes"], f"{100.0*d['skip_if_bytes']/tot:.2f}",
        d["str_char_bytes"], f"{100.0*d['str_char_bytes']/tot:.2f}",
        d["directive_bytes"], f"{100.0*d['directive_bytes']/tot:.2f}",
        d["raw_hex_src_bytes"], d["bcmt_inblock_bytes"], d["bcmt_warp_bytes"],
        d["lcmt_inblock_bytes"], d["lcmt_warp_bytes"], d["iter_total"], d["iter_full64_clean"], d["iter_full64_inblock_cmt_only"],
        d["emit_hi_mask_nonzero"], f"{100.0*d['emit_hi_mask_nonzero']/it:.2f}",
        d["inner_restarts_total"], f"{100.0*d['inner_restarts_total']/it:.2f}",
        f"{act_ws_nonhex/nr:.1f}", f"{tot/nr:.1f}",
        d["restart_bc_warp_pre_empty"], d["restart_bc_warp_after_emit"], d["restart_dir_pre_empty"], d["restart_dir_after_emit"],
        d["restart_str_inline_post4"], d["restart_str_rare_post1"], d["restart_char_inline_post5"], d["restart_char_rare_post1"],
        d["restart_line_cmt_rare_post1"], d["restart_div_slash_rare_post1"], d["restart_bslash_splice_post1"],
        d["restart_op_boundary_rewind"], d["restart_dir_stop_from_bc"],
        d["core_calls_total"], d["core_exit_dir_stop"], d["core_exit_eof"], d["core_exit_tile_full"], d["core_exit_step4096"], d["core_exit_short32"],
        d["emit_chunks_total"], d["emit_tokens_total"], d["emit_ntok_0"], d["emit_ntok_1_16"], d["emit_ntok_17_32"], d["emit_ntok_33_48"], d["emit_ntok_49_64"],
        f"{100.0*(d['emit_ntok_0']+d['emit_ntok_1_16'])/ec:.2f}", d["emit_multi_char_ops"], d["emit_adj_op_slow_path"],
        d["skip_if_calls"], d["skip_if_blocks64"], d["skip_if_fast_blocks64"], d["skip_if_event_blocks64"], d["skip_if_bc_warp_blocks128"],
        d["skip_if_hashes"], d["skip_if_line_stops"], d["skip_if_quotes_in_line_stops"],
        d["rewind_core_exit_bytes"], d["rewind_op_boundary_bytes"]
    ])
write_tsv(f"{OUT}/summary_part2_byteclass_restarts.tsv", p2_hdr, p2_rows)

# ------------------------------------------------------------------
# 2. Part 1 uninstrumented cold perf stat + warm --perf-stages
# ------------------------------------------------------------------
def parse_stages(path):
    res = {"uninstr_cyc_M": "", "lex_cyc_M": "", "lex_ins_M": "", "lex_ipc": "", "lex_bmiss_K": "",
           "lex_l1d_m_K": "", "lex_l1i_m_K": "", "lex_oc_m_M": "", "lex_fe_noop_M": "", "lex_be_stal_M": "",
           "sum_stages_cyc_M": ""}
    if not os.path.exists(path):
        return res
    txt = open(path).read()
    m = re.search(r"uninstrumented_ref:.*?cycles=([0-9.]+)M", txt)
    if m: res["uninstr_cyc_M"] = m.group(1)
    # Pass 1 LEX
    m = re.search(r"Pass 1.*?^LEX\s+([0-9.]+)\s+([0-9.]+)\s+([0-9.]+)\s+([0-9.]+)\s+([0-9.]+)", txt, re.M | re.S)
    if m:
        res["lex_cyc_M"], res["lex_ins_M"], res["lex_ipc"], res["lex_bmiss_K"] = m.group(1), m.group(2), m.group(3), m.group(5)
    m = re.search(r"Pass 1.*?^SUM_STAGES\s+([0-9.]+)", txt, re.M | re.S)
    if m: res["sum_stages_cyc_M"] = m.group(1)
    m = re.search(r"Pass 2.*?^LEX\s+([0-9.]+)\s+([0-9.]+)\s+([0-9.]+)\s+([0-9.]+)", txt, re.M | re.S)
    if m: res["lex_l1d_m_K"], res["lex_l1i_m_K"] = m.group(2), m.group(3)
    m = re.search(r"Pass 3.*?^LEX\s+([0-9.]+)\s+([0-9.]+)\s+([0-9.]+)\s+([0-9.]+)", txt, re.M | re.S)
    if m: res["lex_oc_m_M"], res["lex_fe_noop_M"], res["lex_be_stal_M"] = m.group(1), m.group(2), m.group(3)
    return res

st_hdr = [
    "corpus", "min_running_pct", "cold_cycles_M", "cold_insns_M", "cold_ipc", "cold_bmiss_K",
    "cold_l1d_miss_K", "cold_l1i_miss_K", "cold_oc_miss_K", "cold_l2_miss_K", "cold_be_stal_M",
    "cold_nong_cycles_M", "g_line_delta_pct",
    "warm_uninstr_cyc_M", "warm_lex_cyc_M", "warm_lex_ins_M", "warm_lex_ipc", "warm_lex_bmiss_K",
    "warm_lex_l1d_miss_K", "warm_lex_l1i_miss_K", "warm_lex_oc_miss_M", "warm_lex_fe_noop_M", "warm_lex_be_stal_M",
    "lexed_bytes", "warm_lex_cyc_per_lexed_B"
]
st_rows = []
stat_cache = {}
for c in CORPORA:
    s1, r1 = load_json_stat(f"{RES}/part1/{c}/stat1.json")
    s2, r2 = load_json_stat(f"{RES}/part1/{c}/stat2.json")
    s3, r3 = load_json_stat(f"{RES}/part1/{c}/stat3.json")
    ng, rng = load_json_stat(f"{RES}/part1/{c}/stat1_nong.json")
    stat_cache[c] = (s1, s2, s3)
    cyc = s1["cycles:u"]/1e6; ins = s1["instructions:u"]/1e6; bm = s1["branch-misses:u"]/1e3
    l1d = s2["L1-dcache-load-misses:u"]/1e3; l1i = s2["L1-icache-load-misses:u"]/1e3
    ocm = s3["op_cache_hit_miss.op_cache_miss:u"]/1e3
    fen = s3["cpu/event=0x64,umask=0x08/u"]/1e3; bes = s3["de_no_dispatch_per_slot.backend_stalls:u"]/1e6
    ngc = ng["cycles:u"]/1e6
    gd = 100.0*(cyc - ngc)/ngc if ngc else 0.0
    st = parse_stages(f"{RES}/part1/stages/{c}.txt")
    lb = p2[c]["classified_sum_bytes"]
    cpb = f"{float(st['lex_cyc_M'])*1e6/lb:.4f}" if st["lex_cyc_M"] else ""
    st_rows.append([
        c, f"{min(r1,r2,r3,rng):.2f}", f"{cyc:.3f}", f"{ins:.3f}", f"{ins/cyc:.2f}", f"{bm:.2f}",
        f"{l1d:.2f}", f"{l1i:.2f}", f"{ocm:.2f}", f"{fen:.2f}", f"{bes:.3f}",
        f"{ngc:.3f}", f"{gd:+.2f}",
        st["uninstr_cyc_M"], st["lex_cyc_M"], st["lex_ins_M"], st["lex_ipc"], st["lex_bmiss_K"],
        st["lex_l1d_m_K"], st["lex_l1i_m_K"], st["lex_oc_m_M"], st["lex_fe_noop_M"], st["lex_be_stal_M"],
        lb, cpb
    ])
write_tsv(f"{OUT}/summary_part1_stages.tsv", st_hdr, st_rows)

# ------------------------------------------------------------------
# 3. Part 1 Single-Stage-Owned WF_STG_LEX Symbol Decomposition
#    NOTE: Explicitly assigns each symbol a single owning stage & category.
#    wf_pp_parse_macro_body_cold is tagged PP_LAZY_MATERIALIZE (owned mostly by WF_STG_PP, NOT summed into WF_STG_LEX!).
# ------------------------------------------------------------------
LEX_MAP = [
    ("wf_lex_tile_core",               "WF_STG_LEX", "lex_core"),
    ("wf_lex_tile",                    "WF_STG_LEX", "lex_tile_wrap"),
    ("wf_lex_hex_bytes",               "WF_STG_LEX", "lex_hex_raw"),
    ("wf_lex_try_raw_bytes_cold",      "WF_STG_LEX", "lex_hex_raw"),
    ("wf_warp_inactive_if",            "WF_STG_LEX", "skip_if_5264"),
    ("wf_consume_special_rare",        "WF_STG_LEX", "rare_linecmt_5236"),
    ("wf_lex_char_warm",               "WF_STG_LEX", "rare_str_char"),
    ("wf_handle_directive",            "WF_STG_LEX", "dir_dispatch"),
    ("wf_handle_directive_slow_cold",  "WF_STG_LEX", "dir_dispatch"),
    ("wf_warp_directive_line",         "WF_STG_LEX", "dir_dispatch"),
    ("wf_pp_tail_is_ws_or_comment",    "WF_STG_LEX", "dir_dispatch"),
    ("wf_is_macro_defined_src",        "WF_STG_LEX", "dir_ifdef"),
    ("wf_register_define",             "WF_STG_LEX", "dir_define"),
    ("wf_register_define_empty",       "WF_STG_LEX", "dir_define"),
    ("wf_pp_define_full_cold",         "WF_STG_LEX", "dir_define"),
    ("wf_prefetch_define_burst_leaf",  "WF_STG_LEX", "dir_define"),
    ("wf_try_eval_if_flat",            "WF_STG_LEX", "dir_if_eval"),
    ("wf_pp_eval_if_cold",             "WF_STG_LEX", "dir_if_eval"),
    ("wf_pp_if_name_value",            "WF_STG_LEX", "dir_if_eval"),
    ("wf_ifx_expand",                  "WF_STG_LEX", "dir_if_eval"),
    ("wf_pp_handle_include_impl_cold", "WF_STG_LEX", "dir_include"),
    ("wf_pp_handle_include_cold",      "WF_STG_LEX", "dir_include"),
    ("wf_hdr_guard_note_cold",         "WF_STG_LEX", "dir_include"),
    ("wf_pp_detect_guard_cold",        "WF_STG_LEX", "dir_include"),
    ("wf_pp_parse_macro_body_cold",    "WF_STG_PP_LAZY", "pp_lazy_materialize"),
]

sym_hdr = ["corpus", "owner_stage", "category", "symbol", "cycles_pct", "cycles_M", "ibs0_pct", "ibs0_M", "bmiss_pct", "bmiss_K", "l1d_miss_K", "l1i_miss_K"]
sym_rows = []
cat_totals = {c: {} for c in CORPORA}
for c in CORPORA:
    s1, s2, _ = stat_cache[c]
    cyc_t = s1["cycles:u"]/1e6; bm_t = s1["branch-misses:u"]/1e3
    l1d_t = s2["L1-dcache-load-misses:u"]/1e3; l1i_t = s2["L1-icache-load-misses:u"]/1e3
    rc = parse_perf_report(f"{RES}/part1/{c}/report_cycles.txt")
    ri = parse_perf_report(f"{RES}/part1/{c}/report_ibs0.txt")
    rb = parse_perf_report(f"{RES}/part1/{c}/report_bmiss.txt")
    rd = parse_perf_report(f"{RES}/part1/{c}/report_l1d.txt")
    rl = parse_perf_report(f"{RES}/part1/{c}/report_l1i.txt")
    for sym, stage, cat in LEX_MAP:
        pc, pi, pb, pd, pl = rc.get(sym,0), ri.get(sym,0), rb.get(sym,0), rd.get(sym,0), rl.get(sym,0)
        cm, im, bk, dk, lk = cyc_t*pc/100, cyc_t*pi/100, bm_t*pb/100, l1d_t*pd/100, l1i_t*pl/100
        sym_rows.append([c, stage, cat, sym, f"{pc:.2f}", f"{cm:.3f}", f"{pi:.2f}", f"{im:.3f}", f"{pb:.2f}", f"{bk:.2f}", f"{dk:.2f}", f"{lk:.2f}"])
        if stage == "WF_STG_LEX":
            acc = cat_totals[c].setdefault(cat, [0.0, 0.0, 0.0, 0.0, 0.0])
            acc[0] += cm; acc[1] += im; acc[2] += bk; acc[3] += dk; acc[4] += lk
write_tsv(f"{OUT}/summary_part1_lex_decomp.tsv", sym_hdr, sym_rows)

print("=== VERIFIED SINGLE-STAGE WF_STG_LEX CATEGORY SUMS (cycles:u M / ibs0 M / bmiss K) ===")
CATS = ("lex_core", "lex_tile_wrap", "lex_hex_raw", "skip_if_5264", "rare_linecmt_5236", "rare_str_char", "dir_dispatch", "dir_ifdef", "dir_define", "dir_if_eval", "dir_include")
print(f"{'category':20s} " + " ".join(f"{c:>8s}" for c in CORPORA))
for cat in CATS:
    print(f"{cat:20s} " + " ".join(f"{cat_totals[c].get(cat,[0]*5)[0]:8.3f}" for c in CORPORA))
print(f"{'SUM_DIRECT_LEX_CYC':20s} " + " ".join(f"{sum(v[0] for v in cat_totals[c].values()):8.3f}" for c in CORPORA))
print(f"{'SUM_DIRECT_LEX_IBS0':20s} " + " ".join(f"{sum(v[1] for v in cat_totals[c].values()):8.3f}" for c in CORPORA))
print(f"{'SUM_DIRECT_LEX_BMK':20s} " + " ".join(f"{sum(v[2] for v in cat_totals[c].values()):8.2f}" for c in CORPORA))
print(f"{'DIR_SUBTOTAL_CYC':20s} " + " ".join(f"{sum(cat_totals[c].get(k,[0]*5)[0] for k in ('dir_dispatch','dir_ifdef','dir_define','dir_if_eval','dir_include')):8.3f}" for c in CORPORA))
print(f"{'DIR_SUBTOTAL_IBS0':20s} " + " ".join(f"{sum(cat_totals[c].get(k,[0]*5)[1] for k in ('dir_dispatch','dir_ifdef','dir_define','dir_if_eval','dir_include')):8.3f}" for c in CORPORA))
print(f"{'DIR_SUBTOTAL_BMK':20s} " + " ".join(f"{sum(cat_totals[c].get(k,[0]*5)[2] for k in ('dir_dispatch','dir_ifdef','dir_define','dir_if_eval','dir_include')):8.2f}" for c in CORPORA))

# ------------------------------------------------------------------
# 4. Part 3a + 3b Microbenchmark Summary TSV
# ------------------------------------------------------------------
p3_hdr = [
    "suite", "workload", "mode", "kernel", "bytes", "reps", "min_running_pct",
    "cyc_per_B", "ins_per_B", "ipc", "bmiss_per_pass", "bmiss_per_MB", "GB_per_s", "Mcyc_per_pass",
    "L1D_miss_per_MB", "L2_miss_per_MB", "BE_stal_per_B"
]
p3_rows = []
for w in ("sqlite3_full", "sqlite3_active", "raddbg_full", "raddbg_active"):
    d = f"{RES}/part3/{w}"
    b1, br1 = load_json_stat(f"{d}/base_p1.json")
    b2, br2 = load_json_stat(f"{d}/base_p2.json")
    for ker in ("k0_read", "kA1_warp64", "kA2_cand128", "kB0_pure_active", "kB1_stock", "kB2_tokmask", "kB3_compact_vpermt", "kB4_compact_fp03"):
        p1 = f"{d}/{ker}_p1.json"
        if not os.path.exists(p1): continue
        s1, r1 = load_json_stat(p1); s2, r2 = load_json_stat(f"{d}/{ker}_p2.json")
        o = dict(t.split("=",1) for t in open(f"{d}/{ker}.out").read().split() if "=" in t)
        nb = int(o["bytes"]); reps = int(o["reps"]); tb = nb * reps
        cyc = max(s1["cycles:u"] - b1["cycles:u"], 1.0)
        ins = max(s1["instructions:u"] - b1["instructions:u"], 1.0)
        bm  = max(s1["branch-misses:u"] - b1["branch-misses:u"], 0.0)
        l1m = max(s2["L1-dcache-load-misses:u"] - b2["L1-dcache-load-misses:u"], 0.0)
        fen = max(s2["cpu/event=0x64,umask=0x08/u"] - b2["cpu/event=0x64,umask=0x08/u"], 0.0)
        bes = max(s2["de_no_dispatch_per_slot.backend_stalls:u"] - b2["de_no_dispatch_per_slot.backend_stalls:u"], 0.0)
        p3_rows.append([
            "part3a", w, "warm_loop", ker, nb, reps, f"{min(br1,br2,r1,r2):.2f}",
            f"{cyc/tb:.4f}", f"{ins/tb:.4f}", f"{ins/cyc:.2f}", f"{bm/reps:.1f}", f"{bm/(tb/1e6):.1f}",
            f"{float(o['GB_s']):.2f}", f"{(cyc/reps)/1e6:.3f}",
            f"{l1m/(tb/1e6):.1f}", f"{fen/(tb/1e6):.1f}", f"{bes/tb:.3f}"
        ])
P3B = f"{RES}/part3/branchless64"
for tag in ("sqlite3", "raddbg"):
    b1, br1 = load_json_stat(f"{P3B}/{tag}_base_p1.json")
    b2, br2 = load_json_stat(f"{P3B}/{tag}_base_p2.json")
    for ker in ("kA3_brless64", "kB5_brlessTM", "kB6_brlessEM"):
        s1, r1 = load_json_stat(f"{P3B}/{tag}_{ker}_p1.json")
        s2, r2 = load_json_stat(f"{P3B}/{tag}_{ker}_p2.json")
        o = dict(t.split("=",1) for t in open(f"{P3B}/{tag}_{ker}.out").read().split() if "=" in t)
        nb = int(o["bytes"]); reps = int(o["reps"]); tb = nb * reps
        cyc = max(s1["cycles:u"] - b1["cycles:u"], 1.0)
        ins = max(s1["instructions:u"] - b1["instructions:u"], 1.0)
        bm  = max(s1["branch-misses:u"] - b1["branch-misses:u"], 0.0)
        l1m = max(s2["L1-dcache-load-misses:u"] - b2["L1-dcache-load-misses:u"], 0.0)
        fen = max(s2["cpu/event=0x64,umask=0x08/u"] - b2["cpu/event=0x64,umask=0x08/u"], 0.0)
        bes = max(s2["de_no_dispatch_per_slot.backend_stalls:u"] - b2["de_no_dispatch_per_slot.backend_stalls:u"], 0.0)
        p3_rows.append([
            "part3b", f"{tag}_full", "warm_loop", ker, nb, reps, f"{min(br1,br2,r1,r2):.2f}",
            f"{cyc/tb:.4f}", f"{ins/tb:.4f}", f"{ins/cyc:.2f}", f"{bm/reps:.1f}", f"{bm/(tb/1e6):.1f}",
            f"{float(o['GB_s']):.2f}", f"{(cyc/reps)/1e6:.3f}",
            f"{l1m/(tb/1e6):.1f}", f"{fen/(tb/1e6):.1f}", f"{bes/tb:.3f}"
        ])
    kb1_b, kb1_br = load_json_stat(f"{P3B}/{tag}_kB1_base_cold1_p1.json")
    for ker, base, bmin in (("kA3_brless64", b1, br1), ("kB5_brlessTM", b1, br1), ("kB6_brlessEM", b1, br1), ("kB1_stock", kb1_b, kb1_br)):
        s1, r1 = load_json_stat(f"{P3B}/{tag}_{ker}_cold1_p1.json")
        o = dict(t.split("=",1) for t in open(f"{P3B}/{tag}_{ker}_cold1.out").read().split() if "=" in t)
        nb = int(o["bytes"])
        cyc = max(s1["cycles:u"] - base["cycles:u"], 1.0)
        ins = max(s1["instructions:u"] - base["instructions:u"], 1.0)
        bm  = max(s1["branch-misses:u"] - base["branch-misses:u"], 0.0)
        p3_rows.append([
            "part3b", f"{tag}_full", "cold_1pass", ker, nb, 1, f"{min(bmin,r1):.2f}",
            f"{cyc/nb:.4f}", f"{ins/nb:.4f}", f"{ins/cyc:.2f}", f"{bm:.1f}", f"{bm/(nb/1e6):.1f}",
            f"{float(o['GB_s']):.2f}", f"{cyc/1e6:.3f}", "", "", ""
        ])
write_tsv(f"{OUT}/summary_part3_microbench.tsv", p3_hdr, p3_rows)

# ------------------------------------------------------------------
# 5. Hygiene telemetry across all lock holds & err logs
# ------------------------------------------------------------------
hyg_rows = []
for err_f in sorted(glob.glob(f"{RES}/**/*.err", recursive=True)):
    txt = open(err_f).read()
    settle_lines = [l.strip() for l in txt.splitlines() if "settle:" in l]
    hyg_rows.append([os.path.relpath(err_f, RES), " | ".join(settle_lines) if settle_lines else "no_settle_line"])
write_tsv(f"{OUT}/summary_hygiene.tsv", ["log_path", "exclusive_settle"], hyg_rows)
print("\n=== HYGIENE TELEMETRY ===")
for r in hyg_rows:
    print(f"  {r[0]:40s}  {r[1]}")
