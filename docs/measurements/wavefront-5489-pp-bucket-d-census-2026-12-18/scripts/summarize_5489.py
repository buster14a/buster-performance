#!/usr/bin/env python3
"""Deterministic analyzer for #5489 Part 1 (hardware profiles) and Part 2 (passive probe)."""
import json, os, re, subprocess
from pathlib import Path
from collections import defaultdict

ROOT = Path("/home/david/buster-fast-bench/census-5489-pp-bucket-d")
RES = ROOT / "results"
TSV = RES / "tsvs"
TSV.mkdir(parents=True, exist_ok=True)
BIN_G = str(ROOT / "bin/buster-wf-cc-stock-g")

CORPORA = ["sqlite3", "shell", "lua", "musl", "radbin", "lnk", "raddbg"]
STAGE_CORPORA = ["sqlite3", "shell", "radbin", "lnk", "raddbg"]

# ---------------------------------------------------------------------------
# 1. Parse perf stat JSONs and --perf-stages 5
# ---------------------------------------------------------------------------
def load_perf_stat(c):
    out = {}
    min_run = 100.0
    for i in (1, 2, 3):
        p = RES / f"part1_stats/stat_{c}/stat{i}.json"
        for line in p.read_text().splitlines():
            line = line.strip()
            if not line: continue
            d = json.loads(line)
            ev = d["event"]
            val = float(d["counter-value"])
            pct = float(d.get("pcnt-running", 100.0))
            if pct < min_run: min_run = pct
            out[ev] = val
    out["min_running_pct"] = min_run
    return out

def load_stages(c):
    p = RES / f"part1_stats/stages_{c}/stages.txt"
    if not p.exists(): return {}
    res = {}
    for line in p.read_text().splitlines():
        m = re.match(r"\s*(LEX|INTERN|PP|STRUCT|LOWER|ENCODE|ELF_WRITE|TOTAL)\s+([\d.]+)\s+([\d.]+)\s+([\d.]+)\s+([\d.]+)\s+([\d.]+)\s+([\d.]+)\s+([\d.]+)\s+([\d.]+)", line)
        if m:
            res[m.group(1)] = {
                "cyc_M": float(m.group(2)),
                "ins_M": float(m.group(3)),
                "bmiss_K": float(m.group(4)),
                "l1d_K": float(m.group(5)),
            }
    return res

stats = {c: load_perf_stat(c) for c in CORPORA}
stages = {c: load_stages(c) for c in STAGE_CORPORA}

# Inspect stages format if empty
if not stages["sqlite3"]:
    txt = (RES / "part1_stats/stages_sqlite3/stages.txt").read_text()
    for c in STAGE_CORPORA:
        t = (RES / f"part1_stats/stages_{c}/stages.txt").read_text()
        d = {}
        for line in t.splitlines():
            parts = line.split()
            if parts and parts[0] in ("LEX", "INTERN", "PP", "STRUCT", "LOWER", "ENCODE", "ELF", "ELF_WRITE", "TOTAL"):
                d[parts[0]] = line
        stages[c] = d

with open(TSV / "summary_part1_stages_and_stats.tsv", "w") as f:
    f.write("corpus\tcyc_M\tins_M\tipc\tbmiss_K\tl1d_K\tl2dc_K\tl2m_K\toc_miss_K\tfe_noop_M\tbe_stal_M\tret_ops_M\tmin_running_pct\n")
    for c in CORPORA:
        s = stats[c]
        cyc = s["cycles:u"] / 1e6
        ins = s["instructions:u"] / 1e6
        bm = s["branch-misses:u"] / 1e3
        l1d = s["L1-dcache-load-misses:u"] / 1e3
        l2dc = s["cpu/event=0x64,umask=0x08/u"] / 1e3
        l2m = s["l2_cache_req_stat.ic_dc_miss_in_l2:u"] / 1e3
        oc = s["op_cache_hit_miss.op_cache_miss:u"] / 1e3
        fe = s["de_no_dispatch_per_slot.no_ops_from_frontend:u"] / 1e6
        be = s["de_no_dispatch_per_slot.backend_stalls:u"] / 1e6
        ops = s["ex_ret_ops:u"] / 1e6
        f.write(f"{c}\t{cyc:.3f}\t{ins:.3f}\t{ins/cyc:.2f}\t{bm:.2f}\t{l1d:.2f}\t{l2dc:.2f}\t{l2m:.2f}\t{oc:.2f}\t{fe:.2f}\t{be:.2f}\t{ops:.2f}\t{s['min_running_pct']:.2f}\n")

# ---------------------------------------------------------------------------
# 2. Parse flat reports, DWARF CG stage splits, and IBS0/IBS1 reports
# ---------------------------------------------------------------------------
def parse_perf_report(path, dso_filter="buster-wf-cc-stock-g"):
    """Return dict sym -> (pct_of_dso_filtered, samples) and total_dso_samples."""
    syms = {}
    tot_all = 0
    tot_dso = 0
    if not path.exists(): return syms, 0, 0
    for line in path.read_text().splitlines():
        m = re.match(r"\s*([\d.]+)%\s+(\d+)\s+(\S+)\s+\[.\]\s+(\S+)", line)
        if not m: continue
        pct = float(m.group(1))
        samp = int(m.group(2))
        dso = m.group(3)
        sym = m.group(4)
        tot_all += samp
        if dso_filter is None or dso == dso_filter:
            tot_dso += samp
            syms[sym] = syms.get(sym, 0) + samp
    out = {}
    for sym, samp in syms.items():
        out[sym] = (100.0 * samp / tot_dso if tot_dso else 0.0, samp)
    return out, tot_dso, tot_all

def parse_cg_split(path):
    """Return (stage_pcts, sym_pp_share, sym_pp_pct_of_total, sym_top_caller, direct_callees)."""
    stage_pct = {}
    sym_pp_share = {}
    sym_pp_tot = {}
    sym_caller = {}
    direct_callees = {}
    if not path.exists(): return stage_pct, sym_pp_share, sym_pp_tot, sym_caller, direct_callees
    mode = 0
    for line in path.read_text().splitlines():
        if line.startswith("# stage\t"):
            p = line.split("\t")
            stage_pct[p[1]] = float(p[3])
        elif line.startswith("symbol\t"):
            mode = 1
        elif line.startswith("entry_sym\t"):
            mode = 2
        elif line.startswith("#") or not line.strip():
            continue
        elif mode == 1:
            p = line.split("\t")
            sym = p[0]
            sym_pp_share[sym] = float(p[4]) / 100.0
            sym_pp_tot[sym] = float(p[5])
            sym_caller[sym] = p[9] if len(p) > 9 else ""
        elif mode == 2:
            p = line.split("\t")
            direct_callees[p[0]] = (float(p[2]), float(p[3]))
    return stage_pct, sym_pp_share, sym_pp_tot, sym_caller, direct_callees

# Categorize every symbol with nonzero WF_STG_PP samples into named Bucket (d) sub-pools
def bucket_d_group(sym):
    if sym in ("wf_pp_expand_raw_to_tile", "wf_pp_expand_tile", "wf_pp_detach_tail_cold"):
        return "BUCKET_ABC_OUTER_LOOP"
    if sym in ("wf_pp_parse_macro_body_cold", "wf_pp_materialize_macro_cold", "wf_pp_batch_pmac_lookup_cold", "wf_pp_batch_pmac_store_cold", "wf_pp_copy_spliced_cold", "wf_pp_parse_num_tok_cold"):
        return "D1_LAZY_PARSE_BODY"
    if sym in ("wf_pp_compile_tmpl_complex_cold", "wf_pp_compile_tmpl_cold", "wf_pp_batch_tmpl_lookup_cold", "wf_pp_batch_tmpl_store_cold", "wf_pp_fold_paste_flat", "wf_pp_save_plan_deps_cold", "wf_pp_plan_revalidate_cold", "wf_pp_save_flat_deps_cold", "wf_pp_flat_names", "wf_pp_pdep_add"):
        return "D2_TEMPLATE_COMPILE"
    if sym in ("wf_pp_exec_mac_soa", "wf_pp_phase2_slow_stop_cold", "wf_pp_exec_mac_soa_to", "wf_pp_replay_flat_deps_cold", "wf_pp_resolve_single_chain_cold", "wf_pp_get_macro_slow_cold"):
        return "D3_SOA_EXEC_AND_DISPATCH"
    if sym in ("wf_pp_collect_args_soa", "wf_pp_skip_balanced_parens"):
        return "D4_COLLECT_ARGS_SOA"
    if sym in ("wf_pp_exec_tmpl_slow_cold", "wf_pp_expand_range_soa"):
        return "D5_EXEC_TMPL_SLOW_AND_PRESCAN"
    if sym in ("wf_pp_tag7_burst_cold",):
        return "D6_TAG7_BURST"
    if sym in ("wf_pp_tag8_patch_fast",):
        return "D7_TAG8_PATCH"
    if sym in ("wf_pp_expand_xlist_soa_cold", "wf_pp_exec_xlist1_cold"):
        return "D8_XLIST_STREAMING"
    if sym in ("wf_pp_expand_stream_local", "wf_pp_expand_stream_cold", "wf_pp_expand_stream_deep_cold", "wf_pp_phase2_case_e_cold"):
        return "D9_PROSSER_STREAM_FALLBACK"
    if sym in ("wf_pp_exec_paste_bc_cold", "wf_pp_paste_pair_fast", "wf_pp_paste_pair_cold", "wf_pp_lex_buffer_cold", "wf_pp_spell_tok_cold"):
        return "D10_PASTE_AND_RELEX"
    if sym in ("wf_pp_stringify_soa_cold", "wf_pp_stringify_cold", "wf_pp_str_space_flag_cold", "wf_pp_spell_char_src_cold", "wf_pp_str_prefix_cold"):
        return "D11_STRINGIZE"
    if sym in ("wf_pp_hs_union_two", "wf_pp_hs_union_add", "wf_pp_hs_intersect_add", "wf_pp_hs_ids_have", "wf_pp_hs_scan", "wf_pp_hs_room"):
        return "D12_HIDESET"
    if sym in ("wf_pp_count_newlines_avx512", "wf_pp_line_at_off_cold", "wf_pp_eval_dynamic_cold", "wf_pp_build_quoted_file_cold"):
        return "D12B_DYN_LINE_COUNT"
    if sym in ("wf_pp_spill_run_cold", "wf_pp_emit_or_spill_soa_cold", "wf_pp_finish_defer_cold", "wf_pp_expand_raw_rec_cold", "wf_pp_materialize_for_tile_cold"):
        return "D13_SPILL_DEFER_REC"
    if sym.startswith("wf_pp_intern_") or sym.startswith("wf_intern_") or sym.startswith("wf_define_intern"):
        return "D14_PP_INTERN_CALLEES"
    if sym in ("memmove", "memcpy", "memset", "memcmp", "strlen"):
        return "D15_PP_MEMMOVE_LIB"
    return "D16_OTHER_PP_CALLEES"

# Compute exact 7-corpus Bucket (d) symbol & group tables using flat * CG_PP_share
all_rows = []
group_rows = []

for c in CORPORA:
    s = stats[c]
    cyc_M = s["cycles:u"] / 1e6
    ins_M = s["instructions:u"] / 1e6
    bm_K = s["branch-misses:u"] / 1e3
    l1d_K = s["L1-dcache-load-misses:u"] / 1e3
    l2dc_K = s["cpu/event=0x64,umask=0x08/u"] / 1e3
    oc_K = s["op_cache_hit_miss.op_cache_miss:u"] / 1e3

    f_cyc, _, _ = parse_perf_report(RES / f"part1_records/{c}/report_cycles.txt")
    f_ins, _, _ = parse_perf_report(RES / f"part1_records/{c}/report_insns.txt")
    f_bm, _, _  = parse_perf_report(RES / f"part1_records/{c}/report_bmiss.txt")
    f_l1d, _, _ = parse_perf_report(RES / f"part1_records/{c}/report_l1d.txt")
    f_l2, _, _  = parse_perf_report(RES / f"part1_records/{c}/report_l2dc.txt")
    f_oc, _, _  = parse_perf_report(RES / f"part1_records/{c}/report_ocmiss.txt")
    f_ibs0, _, _ = parse_perf_report(RES / f"part1_ibs_lbr/{c}/report_ibs0.txt")
    f_ibs1, _, _ = parse_perf_report(RES / f"part1_ibs_lbr/{c}/report_ibs1.txt")

    cg24_p = RES / f"part1_records/cg_{c}/cg24_cycles_stage_split.tsv"
    stg_cyc, sh_cyc, pp_tot_cyc, top_c, _ = parse_cg_split(cg24_p if cg24_p.exists() else RES / f"part1_records/cg_{c}/cg_cycles_stage_split.tsv")
    if "wf_pp_expand_stream_run" in sh_cyc:
        sh_cyc["wf_pp_expand_stream_local"] = sh_cyc["wf_pp_expand_stream_run"]
        top_c["wf_pp_expand_stream_local"] = top_c.get("wf_pp_expand_stream_run", "")
    if not cg24_p.exists():
        pr = dict((l.split("\t")[0], int(l.split("\t")[1])) for l in (RES / f"part2_probe/probe_{c}.tsv").read_text().splitlines())
        ps = pr.get("pp_stream_calls", 0); ls = pr.get("lex_stream_calls", 0)
        ratio = ps / (ps + ls) if (ps + ls) > 0 else 0.0
        sh_cyc["wf_pp_expand_stream_local"] = ratio
        top_c["wf_pp_expand_stream_local"] = f"probe_pp_ratio:{ratio*100:.1f}%"
        for hs in ("wf_pp_hs_union_two", "wf_pp_hs_union_add", "wf_pp_hs_intersect_add"):
            sh_cyc[hs] = ratio
    _, sh_bm, _, _, _  = parse_cg_split(RES / f"part1_records/cg_{c}/cg_bmiss_stage_split.tsv")
    _, sh_l2, _, _, _  = parse_cg_split(RES / f"part1_records/cg_{c}/cg_l2dc_stage_split.tsv")
    _, sh_oc, _, _, _  = parse_cg_split(RES / f"part1_records/cg_{c}/cg_ocmiss_stage_split.tsv")

    # Collect union of all symbols that have >0 WF_STG_PP samples in CG cycles/bmiss/l2dc/ocmiss
    pp_syms = set()
    for d in (sh_cyc, sh_bm, sh_l2, sh_oc):
        for sym, sh in d.items():
            if sh > 0.0:
                pp_syms.add(sym)

    grp_acc = defaultdict(lambda: [0.0]*8) # cyc, ins, bm, l1d, l2dc, oc, ibs0_cyc, ibs1_pct
    for sym in sorted(pp_syms):
        sc = sh_cyc.get(sym, 0.0)
        # For corpora without separate bmiss/l2dc/ocmiss CG, fall back to cycles PP share for that symbol
        if sym in ("wf_pp_expand_stream_local", "wf_pp_hs_union_two", "wf_pp_hs_union_add", "wf_pp_hs_intersect_add", "memmove"):
            sb = sl = so = sc
        else:
            sb = sh_bm.get(sym, sc) if sh_bm else sc
            sl = sh_l2.get(sym, sc) if sh_l2 else sc
            so = sh_oc.get(sym, sc) if sh_oc else sc

        v_cyc = cyc_M * (f_cyc.get(sym, (0.0, 0))[0] / 100.0) * sc
        v_ins = ins_M * (f_ins.get(sym, (0.0, 0))[0] / 100.0) * sc
        v_bm  = bm_K  * (f_bm.get(sym, (0.0, 0))[0] / 100.0) * sb
        v_l1d = l1d_K * (f_l1d.get(sym, (0.0, 0))[0] / 100.0) * sl
        v_l2  = l2dc_K * (f_l2.get(sym, (0.0, 0))[0] / 100.0) * sl
        v_oc  = oc_K  * (f_oc.get(sym, (0.0, 0))[0] / 100.0) * so
        v_ibs0 = cyc_M * (f_ibs0.get(sym, (0.0, 0))[0] / 100.0) * sc
        v_ibs1 = f_ibs1.get(sym, (0.0, 0))[0] * sc

        grp = bucket_d_group(sym)
        if v_cyc >= 0.0005 or v_bm >= 0.05 or v_l2 >= 0.05 or v_ibs0 >= 0.0005:
            all_rows.append((c, grp, sym, sc*100.0, v_cyc, v_ins, v_bm, v_bm*25.6/1000.0, v_l1d, v_l2, v_oc, v_ibs0, v_ibs1, top_c.get(sym, "")))
        g = grp_acc[grp]
        g[0] += v_cyc; g[1] += v_ins; g[2] += v_bm; g[3] += v_l1d; g[4] += v_l2; g[5] += v_oc; g[6] += v_ibs0; g[7] += v_ibs1

    for grp, g in sorted(grp_acc.items()):
        group_rows.append((c, grp, g[0], g[1], g[2], g[2]*25.6/1000.0, g[3], g[4], g[5], g[6], g[7]))

with open(TSV / "summary_part1_bucket_d_symbols.tsv", "w") as f:
    f.write("corpus\tgroup\tsymbol\tpp_share_pct\tcyc_M\tins_M\tbmiss_K\tbmiss_25p6_Mcyc\tl1d_K\tl2dc_K\toc_miss_K\tibs0_cyc_M\tibs1_uop_pct\ttop_pp_caller\n")
    for r in sorted(all_rows, key=lambda x: (CORPORA.index(x[0]), -x[4])):
        f.write(f"{r[0]}\t{r[1]}\t{r[2]}\t{r[3]:.1f}\t{r[4]:.4f}\t{r[5]:.4f}\t{r[6]:.3f}\t{r[7]:.4f}\t{r[8]:.3f}\t{r[9]:.3f}\t{r[10]:.2f}\t{r[11]:.4f}\t{r[12]:.4f}\t{r[13]}\n")

with open(TSV / "summary_part1_bucket_d_groups.tsv", "w") as f:
    f.write("corpus\tgroup\tcyc_M\tins_M\tbmiss_K\tbmiss_25p6_Mcyc\tl1d_K\tl2dc_K\toc_miss_K\tibs0_cyc_M\tibs1_uop_pct\n")
    for r in group_rows:
        f.write(f"{r[0]}\t{r[1]}\t{r[2]:.4f}\t{r[3]:.4f}\t{r[4]:.3f}\t{r[5]:.4f}\t{r[6]:.3f}\t{r[7]:.3f}\t{r[8]:.2f}\t{r[9]:.4f}\t{r[10]:.4f}\n")

# ---------------------------------------------------------------------------
# 3. Resolve zero-skid LBR branch-miss PCs inside Bucket (d) via addr2line
# ---------------------------------------------------------------------------
# Build symbol address ranges from nm_stock_g.txt
sym_ranges = []
for line in (RES / "nm_stock_g.txt").read_text().splitlines():
    p = line.split()
    if len(p) >= 4:
        addr = int(p[0], 16)
        size = int(p[1], 16)
        sym = p[3]
        if sym.startswith("wf_pp_") and sym not in ("wf_pp_expand_raw_to_tile", "wf_pp_expand_tile", "wf_pp_handle_include_impl_cold", "wf_pp_eval_if_cold", "wf_pp_define_full_cold"):
            sym_ranges.append((addr, addr + size, sym))

def find_bd_sym(pc):
    for lo, hi, sym in sym_ranges:
        if lo <= pc < hi:
            return sym
    return None

def addr2line_batch(pcs):
    if not pcs: return {}
    inp = "\n".join(hex(x) for x in pcs) + "\n"
    out = subprocess.check_output(["addr2line", "-f", "-e", BIN_G], input=inp.encode()).decode().splitlines()
    res = {}
    for i, pc in enumerate(pcs):
        fn = out[2*i] if 2*i < len(out) else "?"
        loc = out[2*i+1] if 2*i+1 < len(out) else "?"
        # shorten path to basename:line
        if "/" in loc: loc = loc.rsplit("/", 1)[1]
        res[pc] = (fn, loc)
    return res

def disasm_pc(pc):
    try:
        out = subprocess.check_output(["objdump", "-d", f"--start-address={hex(pc)}", f"--stop-address={hex(pc+16)}", BIN_G]).decode()
        for line in out.splitlines():
            if f"{pc:x}:" in line:
                parts = line.split("\t")
                if len(parts) >= 3:
                    return parts[2].strip()
    except Exception:
        pass
    return "?"

with open(TSV / "summary_part1_top_bmiss_pcs.tsv", "w") as f:
    f.write("corpus\tpc\tsymbol\tsrcline\tinsn\tbm_top0_hits\tbm_stack_misp\tbm_stack_tot\tbm_misp_rate_pct\tcyc_lbr_misp\tcyc_lbr_tot\tcyc_misp_rate_pct\n")
    for c in ("raddbg", "sqlite3", "lua", "musl"):
        bm_map = {}
        for line in (RES / f"part1_ibs_lbr/{c}/lbr_bm_bmiss_by_pc.tsv").read_text().splitlines():
            p = line.split("\t")
            if len(p) < 5: continue
            pc = int(p[4], 16)
            sym = find_bd_sym(pc)
            if sym:
                bm_map[pc] = (sym, int(p[0]), int(p[1]), int(p[2]), float(p[3]))
        cyc_map = {}
        for line in (RES / f"part1_ibs_lbr/{c}/lbr_cyc_bmiss_by_pc.tsv").read_text().splitlines():
            p = line.split("\t")
            if len(p) < 4: continue
            pc = int(p[3], 16)
            sym = find_bd_sym(pc)
            if sym:
                cyc_map[pc] = (int(p[0]), int(p[1]), float(p[2]))
        top_pcs = sorted(bm_map.keys(), key=lambda x: (-bm_map[x][1], -bm_map[x][2]))[:30]
        a2l = addr2line_batch(top_pcs)
        for pc in top_pcs:
            sym, t0, sm, st, mr = bm_map[pc]
            cm, ct, cmr = cyc_map.get(pc, (0, 0, 0.0))
            _, loc = a2l.get(pc, ("?", "?"))
            ins = disasm_pc(pc)
            f.write(f"{c}\t{hex(pc)}\t{sym}\t{loc}\t{ins}\t{t0}\t{sm}\t{st}\t{mr:.1f}\t{cm}\t{ct}\t{cmr:.1f}\n")

# ---------------------------------------------------------------------------
# 4. Extract top L2DC (0x0864) and IBS0 PCs inside Bucket (d) from annotations
# ---------------------------------------------------------------------------
def parse_ann_hot_lines(ann_path, sym, sym_total_val):
    rows = []
    if not ann_path.exists(): return rows
    cur_src = ""
    for line in ann_path.read_text().splitlines():
        if line.strip().startswith("/") or ".c:" in line and not re.match(r"\s*[\d.]+", line):
            cur_src = line.strip()
        m = re.match(r"\s*([\d.]+)\s*:\s*([0-9a-f]+):\s*(.*)", line)
        if m:
            pct = float(m.group(1))
            pc = int(m.group(2), 16)
            ins = re.sub(r"\s+", " ", m.group(3).strip())
            if pct >= 1.0:
                rows.append((sym, hex(pc), pct, sym_total_val * pct / 100.0, ins))
    return rows

with open(TSV / "summary_part1_top_l2dc_pcs.tsv", "w") as f:
    f.write("corpus\tmetric\tsymbol\tpc\tsrcline\tpct_of_sym\tabs_val\tinsn\n")
    for c in ("raddbg", "sqlite3", "lua", "musl"):
        s = stats[c]
        l2dc_K = s["cpu/event=0x64,umask=0x08/u"] / 1e3
        cyc_M = s["cycles:u"] / 1e6
        f_l2, _, _ = parse_perf_report(RES / f"part1_records/{c}/report_l2dc.txt")
        f_ibs0, _, _ = parse_perf_report(RES / f"part1_ibs_lbr/{c}/report_ibs0.txt")
        _, sh_cyc, _, _, _ = parse_cg_split(RES / f"part1_records/cg_{c}/cg_cycles_stage_split.tsv")
        _, sh_l2, _, _, _ = parse_cg_split(RES / f"part1_records/cg_{c}/cg_l2dc_stage_split.tsv")
        l2_hits = []
        ibs0_hits = []
        for p in sorted((RES / f"part1_records/{c}").glob("ann_l2dc_wf_pp_*.txt")):
            sym = p.stem[len("ann_l2dc_"):]
            if sym in ("wf_pp_expand_raw_to_tile", "wf_pp_expand_tile"): continue
            sl = sh_l2.get(sym, sh_cyc.get(sym, 0.0))
            sym_l2 = l2dc_K * (f_l2.get(sym, (0.0, 0))[0] / 100.0) * sl
            if sym_l2 >= 0.2:
                l2_hits.extend(parse_ann_hot_lines(p, sym, sym_l2))
        for p in sorted((RES / f"part1_ibs_lbr/{c}").glob("ann_ibs0_wf_pp_*.txt")):
            sym = p.stem[len("ann_ibs0_"):]
            if sym in ("wf_pp_expand_raw_to_tile", "wf_pp_expand_tile"): continue
            sc = sh_cyc.get(sym, 0.0)
            sym_c = cyc_M * (f_ibs0.get(sym, (0.0, 0))[0] / 100.0) * sc
            if sym_c >= 0.05:
                ibs0_hits.extend(parse_ann_hot_lines(p, sym, sym_c))
        l2_hits.sort(key=lambda x: -x[3])
        ibs0_hits.sort(key=lambda x: -x[3])
        pcs = [int(x[1], 16) for x in l2_hits[:25]] + [int(x[1], 16) for x in ibs0_hits[:25]]
        a2l = addr2line_batch(pcs)
        for sym, pc_s, pct, val, ins in l2_hits[:25]:
            loc = a2l.get(int(pc_s, 16), ("?", "?"))[1]
            f.write(f"{c}\tl2dc_K\t{sym}\t{pc_s}\t{loc}\t{pct:.2f}\t{val:.3f}\t{ins}\n")
        for sym, pc_s, pct, val, ins in ibs0_hits[:25]:
            loc = a2l.get(int(pc_s, 16), ("?", "?"))[1]
            f.write(f"{c}\tibs0_Mcyc\t{sym}\t{pc_s}\t{loc}\t{pct:.2f}\t{val:.4f}\t{ins}\n")

# ---------------------------------------------------------------------------
# 5. Parse Part 2 passive probe TSVs
# ---------------------------------------------------------------------------
probes = {}
for c in CORPORA:
    d = {}
    for line in (RES / f"part2_probe/probe_{c}.tsv").read_text().splitlines():
        k, v = line.split("\t")
        d[k] = int(v)
    probes[c] = d

with open(TSV / "summary_part2_lazy_parse_and_tmpl.tsv", "w") as f:
    cols = [
        "corpus", "lazy_defined_total", "lazy_parsed_total", "lazy_parsed_in_pp", "lazy_parsed_in_lex",
        "lazy_parsed_batch_hit", "lazy_parsed_has_bs", "lazy_parsed_raw_bytes", "lazy_parsed_ntok",
        "pp_lazy_U0", "pp_lazy_U1", "pp_lazy_U2", "pp_lazy_U3_7", "pp_lazy_U8_31", "pp_lazy_U32P",
        "pp_lazy_U1_2_pct", "pp_lazy_U1_2_bytes_pct", "pp_lazy_U1_2_ntok_pct",
        "lazy_tmpl_U0", "lazy_tmpl_U1", "lazy_tmpl_U2", "lazy_tmpl_U3P", "lazy_tmpl_U1_2_pct",
        "tmpl_compile_total", "tmpl_compile_batch_hit", "tmpl_compile_clean", "tmpl_compile_complex",
        "tmpl_compile_xlist_cm8", "tmpl_recompile_calls", "tmpl_reval_calls", "tmpl_reval_ok",
        "tmpl_reval_fail_pdep_max", "tmpl_reval_fail_ver_mismatch", "tmpl_reval_dep_checks"
    ]
    f.write("\t".join(cols) + "\n")
    for c in CORPORA:
        p = probes[c]
        pp_tot = sum(p[f"hist_pp_lazy_cnt_{u}"] for u in ("U0","U1","U2","U3_7","U8_31","U32P"))
        pp_u12 = p["hist_pp_lazy_cnt_U1"] + p["hist_pp_lazy_cnt_U2"]
        pp_b_tot = sum(p[f"hist_pp_lazy_bytes_{u}"] for u in ("U0","U1","U2","U3_7","U8_31","U32P"))
        pp_b_u12 = p["hist_pp_lazy_bytes_U1"] + p["hist_pp_lazy_bytes_U2"]
        pp_t_tot = sum(p[f"hist_pp_lazy_ntok_{u}"] for u in ("U0","U1","U2","U3_7","U8_31","U32P"))
        pp_t_u12 = p["hist_pp_lazy_ntok_U1"] + p["hist_pp_lazy_ntok_U2"]
        lt_tot = sum(p[f"hist_lazy_plus_tmpl_cnt_{u}"] for u in ("U0","U1","U2","U3_7","U8_31","U32P"))
        lt_u12 = p["hist_lazy_plus_tmpl_cnt_U1"] + p["hist_lazy_plus_tmpl_cnt_U2"]
        lt_u3p = p["hist_lazy_plus_tmpl_cnt_U3_7"] + p["hist_lazy_plus_tmpl_cnt_U8_31"] + p["hist_lazy_plus_tmpl_cnt_U32P"]
        row = [
            c, p["lazy_defined_total"], p["lazy_parsed_total"], p["lazy_parsed_in_pp"], p["lazy_parsed_in_lex"],
            p["lazy_parsed_batch_hit"], p["lazy_parsed_has_bs"], p["lazy_parsed_raw_bytes"], p["lazy_parsed_ntok"],
            p["hist_pp_lazy_cnt_U0"], p["hist_pp_lazy_cnt_U1"], p["hist_pp_lazy_cnt_U2"], p["hist_pp_lazy_cnt_U3_7"],
            p["hist_pp_lazy_cnt_U8_31"], p["hist_pp_lazy_cnt_U32P"],
            f"{100.0*pp_u12/pp_tot:.1f}" if pp_tot else "0.0",
            f"{100.0*pp_b_u12/pp_b_tot:.1f}" if pp_b_tot else "0.0",
            f"{100.0*pp_t_u12/pp_t_tot:.1f}" if pp_t_tot else "0.0",
            p["hist_lazy_plus_tmpl_cnt_U0"], p["hist_lazy_plus_tmpl_cnt_U1"], p["hist_lazy_plus_tmpl_cnt_U2"], lt_u3p,
            f"{100.0*lt_u12/lt_tot:.1f}" if lt_tot else "0.0",
            p["tmpl_compile_total"], p["tmpl_compile_batch_hit"], p["tmpl_compile_clean"], p["tmpl_compile_complex"],
            p["tmpl_compile_xlist_cm8"], p["tmpl_recompile_calls"], p["tmpl_reval_calls"], p["tmpl_reval_ok"],
            p["tmpl_reval_fail_pdep_max"], p["tmpl_reval_fail_ver_mismatch"], p["tmpl_reval_dep_checks"],
        ]
        f.write("\t".join(str(x) for x in row) + "\n")

with open(TSV / "summary_part2_collect_args_avx512.tsv", "w") as f:
    cols = [
        "corpus", "ca_calls", "ca_from_raw", "ca_from_body", "ca_fast_taken", "ca_scalar_taken",
        "sc_gt64", "sc_lp_only", "sc_id_raw", "sc_id_body", "sc_lp_and_id",
        "argc_0", "argc_1", "argc_2", "argc_3", "argc_4P",
        "avg_span", "span_lt64_pct", "arglen_1_pct", "arglen_le4_pct",
        "maxdp_1", "maxdp_2", "maxdp_3P",
        "avx_flat_nomac", "avx_flat_withmac", "avx_nested_lt64", "avx_gt64",
        "scalar_ev_iters", "ev_lp", "ev_rp", "ev_cm", "ev_id_mac", "ev_id_nonmac",
        "ev_in_flat_nomac_pct", "ev_in_flat_withmac_pct", "ev_in_nested_lt64_pct", "ev_in_gt64_pct"
    ]
    f.write("\t".join(cols) + "\n")
    for c in CORPORA:
        p = probes[c]
        tot = p["ca_calls"] or 1
        a4p = sum(p[f"ca_argc_{i}"] for i in range(4, 9))
        s_lt64 = sum(p[f"ca_span_{k}"] for k in ("0","1","2_4","5_8","9_16","17_32","33_63"))
        at = p["ca_arg_total"] or 1
        al1 = p["ca_arglen_1"]
        alle4 = p["ca_arglen_0"] + p["ca_arglen_1"] + p["ca_arglen_2"] + p["ca_arglen_3_4"]
        dp3p = p["ca_maxdp_dp3"] + p["ca_maxdp_dp4"] + p["ca_maxdp_dp5P"]
        ev = p["ca_scalar_ev_iters"] or 1
        row = [
            c, p["ca_calls"], p["ca_from_raw"], p["ca_from_body"], p["ca_fast_path_taken"], p["ca_scalar_path_taken"],
            p["ca_scalar_reason_gt64"], p["ca_scalar_reason_lp_only"], p["ca_scalar_reason_id_only_raw"],
            p["ca_scalar_reason_id_only_body"], p["ca_scalar_reason_lp_and_id"],
            p["ca_argc_0"], p["ca_argc_1"], p["ca_argc_2"], p["ca_argc_3"], a4p,
            f"{p['ca_span_toks_sum']/tot:.2f}", f"{100.0*s_lt64/tot:.2f}",
            f"{100.0*al1/at:.1f}", f"{100.0*alle4/at:.1f}",
            p["ca_maxdp_dp1"], p["ca_maxdp_dp2"], dp3p,
            p["ca_avx_fits64_flat_nomac"], p["ca_avx_fits64_flat_withmac"], p["ca_avx_fits64_nested"], p["ca_avx_gt64"],
            p["ca_scalar_ev_iters"], p["ca_scalar_ev_lp"], p["ca_scalar_ev_rp"], p["ca_scalar_ev_cm"],
            p["ca_scalar_ev_id_mac"], p["ca_scalar_ev_id_nonmac"],
            f"{100.0*p['ca_avx_ev_fits64_flat_nomac']/ev:.1f}",
            f"{100.0*p['ca_avx_ev_fits64_flat_withmac']/ev:.1f}",
            f"{100.0*p['ca_avx_ev_fits64_nested']/ev:.1f}",
            f"{100.0*p['ca_avx_ev_gt64']/ev:.1f}",
        ]
        f.write("\t".join(str(x) for x in row) + "\n")

with open(TSV / "summary_part2_stops_and_memory.tsv", "w") as f:
    cols = [
        "corpus", "tag1_6", "tag7_calls", "tag7_mac_exp", "tag8_calls", "tag8_hits", "tag8_fall",
        "slow_calls", "soa_ok", "defer_raw", "prosser", "prosser_defer",
        "em_top_cm5", "em_top_cm7_fast", "em_top_cm7_slow", "em_top_xobj", "em_top_xfunc1",
        "em_nest_total", "ts_calls", "ts_prescan_only", "ts_has_paste", "ts_has_str", "ts_rollback",
        "pp_paste_fast", "pp_paste_cold", "pp_str_soa", "pp_str_cold",
        "pp_stream", "lex_stream", "pp_hs_uadd", "pp_hs_utwo", "pp_hs_iadd",
        "pp_xlist_calls", "pp_xlist_rows", "pp_xlist_fb_range", "pp_finish_defer", "pp_spill_run",
        "max_macros", "max_idents", "max_pp_tok", "max_pp_tmpl", "max_pp_bc", "max_pp_pdep", "max_dist_mids_pp", "max_mid_span_pp"
    ]
    f.write("\t".join(cols) + "\n")
    for c in CORPORA:
        p = probes[c]
        t7_exp = p["stop_tag7_burst4_plain"] + p["stop_tag7_burst4_tag2"] + p["stop_tag7_scalar_1"]
        t8_hits = p["stop_tag8_hit_1p"] + p["stop_tag8_hit_2p"]
        em_nest = sum(p[f"em_nest_{k}"] for k in ("empty","single","dyn","func_nocall","func_empty","cm5_obj","cm5_func","cm4_empty","cm7_obj","cm7_fast","cm7_slow","cm38_xobj","cm38_xfunc1"))
        row = [
            c, p["stop_tag1_6_total"], p["stop_tag7_calls"], t7_exp, p["stop_tag8_calls"], t8_hits, p["stop_tag8_fallthrough"],
            p["stop_slow_calls"], p["stop_slow_soa_ok"], p["stop_slow_defer_raw"], p["stop_slow_prosser"], p["stop_slow_prosser_defer"],
            p["em_top_cm5_obj"] + p["em_top_cm5_func"], p["em_top_cm7_fast"], p["em_top_cm7_slow"], p["em_top_cm38_xobj"], p["em_top_cm38_xfunc1"],
            em_nest, p["ts_calls"], p["ts_prescan_only"], p["ts_has_paste"], p["ts_has_str"], p["ts_rollback"],
            p["pp_paste_fast_calls"], p["pp_paste_cold_calls"], p["pp_str_soa_calls"], p["pp_str_cold_calls"],
            p["pp_stream_calls"], p["lex_stream_calls"], p["pp_hs_union_add"], p["pp_hs_union_two"], p["pp_hs_intersect_add"],
            p["pp_xlist_calls"], p["pp_xlist_rows"], p["pp_xlist_fallback_range"], p["pp_finish_defer_calls"], p["pp_spill_run_calls"],
            p["mem_max_macro_count"], p["mem_max_ident_count"], p["mem_max_pp_tok_used"], p["mem_max_pp_tmpl_used"],
            p["mem_max_pp_bc_used"], p["mem_max_pp_pdep_used"], p["mem_max_distinct_mids_pp"], p["mem_max_mid_span_pp"]
        ]
        f.write("\t".join(str(x) for x in row) + "\n")

print("SUMMARIZE_5489_OK")
