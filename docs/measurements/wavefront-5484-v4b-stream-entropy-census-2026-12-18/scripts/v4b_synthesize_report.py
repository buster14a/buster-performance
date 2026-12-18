#!/usr/bin/env python3
"""Synthesize Parts 1, 2, 3 of #5484 Census V4-B combining 9700X HW baselines (IBS/LBR/4-PMC) + V4-B probe data."""
import bisect, json, math, os, re, subprocess
from collections import defaultdict

DIR = os.path.expanduser("~/buster-fast-bench/census-5484-v4b-stream-entropy")
BIN = f"{DIR}/bin/buster-wf-stock-g"
HW = f"{DIR}/out/hw_stock"
V4B = f"{DIR}/out/v4b_analysis"
OUT = f"{DIR}/out/report"
os.makedirs(OUT, exist_ok=True)

CORPORA = ["sqlite3", "raddbg", "radbin", "lnk", "shell", "lua", "musl"]

# Load symbols from buster-wf-stock-g
syms = []
with open(f"{DIR}/out/nm_wf_stock_g.txt") as f:
    for line in f:
        ps = line.split()
        if len(ps) >= 4 and ps[2] in ('t', 'T', 'w', 'W'):
            a, sz = int(ps[0], 16), int(ps[1], 16)
            syms.append((a, a + sz, ps[3], sz))
syms.sort()
starts = [s[0] for s in syms]

def addr_to_sym(a):
    i = bisect.bisect_right(starts, a) - 1
    if i >= 0 and syms[i][0] <= a < syms[i][1]:
        return syms[i][2], a - syms[i][0]
    return None, 0

fn_addrs = [s for s in syms if 0x402000 <= s[0] < 0x700000]
p = subprocess.run(["llvm-symbolizer", f"--obj={BIN}", "--output-style=JSON", "--no-inlines"],
                   input="\n".join(hex(s[0]) for s in fn_addrs) + "\n", text=True, capture_output=True, check=True)
sym_src = {}
for s, line in zip(fn_addrs, p.stdout.splitlines()):
    obj = json.loads(line)
    if obj.get("Symbol"):
        fr = obj["Symbol"][0]
        fn = re.sub(r'^.*/src/buster/compiler/', '', fr.get("FileName", ""))
        fn = re.sub(r'^.*/tools/wavefront/', '', fn)
        sym_src[s[2]] = f"{fn}:{fr.get('Line', 0)}"

NON_FB_EXACT = {
    "wf_structure_tile", "wf_structure_tail_cold",
    "wf_lower_tile", "wf_lower_tile_slow_decl_cold", "wf_lower_file_scope_item", "wf_lower_file_scope_cold",
    "wf_lower_global_var_cold", "wf_lower_global_decl", "wf_lower_global_decl_slow",
    "wf_lower_typedef_cold", "wf_lower_enum_cold", "wf_lower_struct_def_cold",
    "wf_flush_queued_fns", "wf_emit_referenced_inlines_cold",
    "wf_parse_fn_params_cold", "wf_parse_func_header_cold", "wf_parse_struct_body_cold",
    "wf_init_global_mem_cold", "wf_init_global_step_cold", "wf_init_global_raw_bytes_cold",
    "wf_init_flat_struct_array_avx512", "wf_init_flat_2d_struct_array_cold", "wf_init_flat_int_array_avx512",
    "wf_eval_const_expr_cold", "wf_skip_attr_cold", "wf_record_decl_cold", "wf_define_struct_cold",
    "wf_register_fn_proto_cold", "wf_encode_flush", "wf_encode_flush_sib_cold",
    "wf_flush_and_patch_tile", "wf_flush_mops_cold", "wf_add_sym_id", "wf_add_reloc_cold",
    "wf_defer_static_inline_cold", "wf_try_defer_inline_lazy_cold", "wf_member_insert",
    "wf_member_set_create_cold", "wf_make_array_type_cold", "wf_parse_enum_body_cold",
    "wf_parse_struct_fields_cold", "wf_unit_is_unity", "wf_unit_resolve_unity_cold",
    "wf_mark_fn_used_cold", "wf_find_tile_safe_limit_cold", "wf_try_begin_stream_init_cold",
    "wf_stream_init_continue_cold", "wf_apply_trailing_meta_cold", "wf_bind_func_sig_cold",
    "wf_parse_kr_params_cold", "wf_grow_lazy_protos_cold", "wf_grow_lazy_toks_cold",
    "wf_finish_func_sym_cold", "wf_materialize_fn_proto_cold",
}

def classify_stage(sym):
    if not sym: return "OTHER"
    if sym in ("wf_encode_flush", "wf_encode_flush_sib_cold", "wf_flush_and_patch_tile", "wf_flush_mops_cold"):
        return "ENCODE"
    if sym in NON_FB_EXACT or "init_flat_" in sym or "init_global_" in sym:
        return "FILE_SCOPE_OR_STRUCT"
    src = sym_src.get(sym, "")
    if "c_wavefront_lex.c" in src: return "LEX"
    if "c_wavefront_intern.c" in src: return "INTERN"
    if "c_wavefront_pp.c" in src: return "PP"
    if "c_wavefront_encode.c" in src: return "ENCODE"
    if "c_wavefront_lower.c" in src or "c_wavefront_c17_cold.c" in src:
        if any(k in sym for k in ("global", "file_scope", "typedef", "enum_", "struct_def", "struct_body",
                                  "fn_params", "func_header", "queued_fn", "referenced_inline", "structure_t",
                                  "parse_attr", "asm_rename", "add_sym", "add_reloc", "defer_static",
                                  "member_insert", "stream_init")):
            return "FILE_SCOPE_OR_STRUCT"
        return "FUNC_BODY"
    return "DRIVER_OR_OTHER"

def fb_bucket(sym):
    if sym in ("wf_lower_function_body_fast",):
        return "OUTER_LOOP"
    if sym in ("wf_lower_function", "wf_scan_addr_taken_cold", "wf_is_addr_taken_slow_cold",
               "wf_bind_params_slow_cold", "wf_emit_zero_slot_cold"):
        return "FN_OVERHEAD"
    if sym in ("wf_eval_expr", "wf_emit_load_warm", "wf_load_widen_warm", "wf_leaf_warm",
               "wf_lower_expr_slice_ex", "wf_ptr_stride_warm", "wf_emit_incdec_warm",
               "wf_emit_widen_i64_cold", "wf_emit_widen32_warm", "wf_emit_narrow_warm", "wf_member_lookup_l2"):
        return "EXPR_CORE"
    if sym in ("wf_eval_direct_call_hot", "wf_eval_call_1nl_pm", "wf_vstk_live_mask_warm",
               "wf_emit_str_lit_warm", "wf_call_save_regs_cold", "wf_call_restore_regs_cold", "wf_call_ret_struct_warm"):
        return "CALL_HOT"
    if sym in ("wf_eval_call_reg_warm",) or "sysv" in sym:
        return "CALL_REG"
    if sym in ("wf_emit_call_full_cold", "wf_eval_call_multi_cold", "wf_expr_call_slow_cold",
               "wf_call_scan_args_slow_cold"):
        return "CALL_COLD"
    if sym in ("wf_emit_cond", "wf_emit_cond_slow_cold", "wf_emit_branch_if_false"):
        return "COND"
    if sym in ("wf_stmt_local_decl_warm", "wf_lower_local_decl_cold", "wf_lower_local_decl_loop_cold",
               "wf_parse_fast_type_warm", "wf_parse_type_impl", "wf_parse_type_flat_impl",
               "wf_lower_for_init_cold", "wf_stmt_local_struct_init_cold"):
        return "LOCAL_DECL"
    if "init_local" in sym or sym in ("wf_init_is_matching_struct_expr_cold", "wf_init_walk_postfix",
                                      "wf_infer_expr_type_cold", "wf_emit_rep_movsb_cold",
                                      "wf_count_init_elems_cold", "wf_count_brace_elems_cold"):
        return "LOCAL_INIT_MEM"
    if sym in ("wf_stmt_ctrl_warm", "wf_close_brace_for_warm", "wf_close_single_stmt_ctrl_cold",
               "wf_lower_stmt_other_cold", "wf_get_goto_label_cold", "wf_emit_return_special_cold"):
        return "CTRL_WARM"
    return "COLD_EXPR"

# Bucket B hardware reference totals on 7f176179 from --perf-stages (and warm_stat*FB_IBS_misp_share for lua/musl)
WARM_REPS = {"sqlite3": 10, "shell": 15, "raddbg": 5, "radbin": 10, "lnk": 10, "lua": 10, "musl": 5}
BUCKET_B_FRAC = {"sqlite3": 0.7357, "raddbg": 0.6594, "radbin": 0.6800, "lnk": 0.6800, "shell": 0.7200, "lua": 0.6972, "musl": 0.7000}

report_lines = []
def log(s=""):
    print(s)
    report_lines.append(s)

log("# Wavefront #5484 Census V4-B — Full Hardware-Calibrated Synthesis (origin/main @ 7f176179)")
log()

all_corpus_res = {}

for c in CORPORA:
    # 1. Read warm_stat & perf_stages
    vals = {}
    with open(f"{HW}/{c}/warm_stat.json") as f:
        for line in f:
            line = line.strip()
            if not line.startswith("{"): continue
            o = json.loads(line)
            vals[o.get("event", "")] = float(o.get("counter-value", "0"))
    r = WARM_REPS[c]
    warm_cyc = vals["cycles:u"] / r
    warm_bmiss = vals["branch-misses:u"] / r

    fb_cyc_hw = None
    fb_bmiss_hw = None
    ps_path = f"{HW}/{c}/perf_stages.txt"
    if os.path.exists(ps_path):
        with open(ps_path) as f:
            for line in f:
                if line.strip().startswith("FUNC_BODY"):
                    ps = line.split()
                    if len(ps) >= 6:
                        fb_cyc_hw = float(ps[1]) * 1e6
                        fb_bmiss_hw = float(ps[5]) * 1e3
                    break

    # 2. Aggregate IBS Op & LBR into FUNC_BODY functional buckets
    b_uops = defaultdict(int)
    b_tcyc = defaultdict(int)
    b_ibs_m = defaultdict(int)
    b_lbr_m = defaultdict(int)
    tot_ibs_uops = tot_ibs_m = 0
    tot_lbr_m = 0

    with open(f"{HW}/{c}/ibs_op_pcs.tsv") as f:
        next(f)
        for line in f:
            pc_s, uops, ccyc, tcyc, bret, bm_i, bmt, bm_nt = line.split("\t")
            a = int(pc_s, 16)
            uops, tcyc, bm_i = int(uops), int(tcyc), int(bm_i)
            sym, _ = addr_to_sym(a)
            stg = classify_stage(sym)
            tot_ibs_uops += uops
            tot_ibs_m += bm_i
            if stg == "FUNC_BODY":
                bk = fb_bucket(sym)
                b_uops[bk] += uops
                b_tcyc[bk] += tcyc
                b_ibs_m[bk] += bm_i

    with open(f"{HW}/{c}/lbr_misp_pcs.tsv") as f:
        next(f)
        for line in f:
            pc_s, topm, allm, allt = line.split("\t")
            a = int(pc_s, 16)
            topm = int(topm)
            sym, _ = addr_to_sym(a)
            stg = classify_stage(sym)
            tot_lbr_m += topm
            if stg == "FUNC_BODY":
                bk = fb_bucket(sym)
                b_lbr_m[bk] += topm

    fb_uops_tot = sum(b_uops.values())
    fb_tcyc_tot = sum(b_tcyc.values())
    fb_ibs_m_tot = sum(b_ibs_m.values())
    fb_lbr_m_tot = sum(b_lbr_m.values())
    if fb_cyc_hw is None:
        fb_cyc_hw = warm_cyc * (fb_uops_tot / max(1, tot_ibs_uops))
    if fb_bmiss_hw is None:
        fb_bmiss_hw = warm_bmiss * (fb_lbr_m_tot / max(1, tot_lbr_m))

    # 3. Load shapes.tsv & sites.tsv & summary.txt
    shapes = []
    with open(f"{V4B}/{c}_shapes.tsv") as f:
        hdr = next(f).strip().split("\t")
        for line in f:
            ps = line.strip().split("\t")
            row = {hdr[i]: ps[i] for i in range(len(hdr))}
            for k in hdr[3:]:
                row[k] = float(row[k]) if ("pct" in k) else int(row[k])
            row["shape_id"] = int(row["shape_id"])
            shapes.append(row)

    # Totals per functional execution counter (for IBS cycle attribution!)
    sum_exec = {
        "OUTER_LOOP": sum(r["stmts"] for r in shapes),
        "EXPR_CORE": sum(r["atoms"] + r["postfix"] + r["infix"] for r in shapes),
        "CALL_HOT": sum(r["call_hot"] for r in shapes),
        "CALL_REG": sum(r["call_reg"] for r in shapes),
        "CALL_COLD": sum(r["call_cold"] for r in shapes),
        "COND": sum(r["cond"] for r in shapes),
        "LOCAL_DECL": sum(r["decl_warm"] for r in shapes),
        "LOCAL_INIT_MEM": sum(r["init_mem"] for r in shapes),
        "CTRL_WARM": sum(r["ctrl_warm"] for r in shapes),
        "COLD_EXPR": sum(r["cold_expr"] for r in shapes),
    }

    # For mispredict attribution: blend LBR (high sample count ~3.5K-12K) + IBS (zero-bias T+NT)
    # Specifically, compute each bucket's share of FUNC_BODY mispredicts using BOTH IBS and LBR!
    tot_tage_outer = sum(r["tage_misp_outer"] for r in shapes)
    tot_tage_inner = sum(r["tage_misp_interior"] for r in shapes)
    tot_tage_all = sum(r["tage_misp_all"] for r in shapes)

    # Assign IBS-weighted cycle share and IBS/LBR-weighted mispredict share to every shape!
    for r in shapes:
        sh_exec = {
            "OUTER_LOOP": r["stmts"],
            "EXPR_CORE": r["atoms"] + r["postfix"] + r["infix"],
            "CALL_HOT": r["call_hot"],
            "CALL_REG": r["call_reg"],
            "CALL_COLD": r["call_cold"],
            "COND": r["cond"],
            "LOCAL_DECL": r["decl_warm"],
            "LOCAL_INIT_MEM": r["init_mem"],
            "CTRL_WARM": r["ctrl_warm"],
            "COLD_EXPR": r["cold_expr"],
        }
        cyc_uop = 0.0
        cyc_tag = 0.0
        misp_ibs_bk = 0.0
        misp_lbr_bk = 0.0
        for bk, ex in sh_exec.items():
            denom = sum_exec[bk]
            if denom > 0 and ex > 0:
                frac = ex / denom
                cyc_uop += b_uops[bk] * frac
                cyc_tag += b_tcyc[bk] * frac
                if bk == "OUTER_LOOP":
                    # Weight outer loop mispredicts by actual outer TAGE mispredicts (NOT uniform stmt count!)
                    mfrac = r["tage_misp_outer"] / max(1, tot_tage_outer)
                elif bk == "EXPR_CORE":
                    mfrac = r["tage_misp_interior"] / max(1, tot_tage_inner)
                else:
                    mfrac = frac
                misp_ibs_bk += b_ibs_m[bk] * mfrac
                misp_lbr_bk += b_lbr_m[bk] * mfrac
        r["ibs_uop_pct"] = 100.0 * cyc_uop / max(1, fb_uops_tot)
        r["ibs_tag_pct"] = 100.0 * cyc_tag / max(1, fb_tcyc_tot)
        r["ibs_misp_pct"] = 100.0 * misp_ibs_bk / max(1, fb_ibs_m_tot)
        r["lbr_misp_pct"] = 100.0 * misp_lbr_bk / max(1, fb_lbr_m_tot)
        # Fast-type-eligible proportional share of shape's cycles/misp
        ft_ratio = (r["ft_toks"] / r["toks"]) if r["toks"] > 0 else 0.0
        ft_misp_ratio = (r["tage_misp_ft"] / r["tage_misp_all"]) if r["tage_misp_all"] > 0 else ft_ratio
        r["ft_ibs_tag_pct"] = r["ibs_tag_pct"] * ft_ratio
        r["ft_lbr_misp_pct"] = r["lbr_misp_pct"] * ft_misp_ratio

    # Parse summary.txt for TAGE guard costs, Shannon entropy, Part 3
    sum_text = open(f"{V4B}/{c}_summary.txt").read()
    tiers_raw = {}
    for line in sum_text.splitlines():
        if line.startswith("TIER\t"):
            ps = line.split("\t")
            tname = ps[1]
            d = {}
            for kv in ps[2:]:
                k, v = kv.split("=", 1)
                d[k] = v
            tiers_raw[tname] = d

    # Rank idiom shapes (0..40 = all 41 parameterized idioms, excluding 41=BRACES, 42=VOID0_EMPTY, 43..48=COMPLEX)
    idioms = [r for r in shapes if r["shape_id"] < 41]
    idioms_by_tok = sorted(idioms, key=lambda x: -x["toks"])
    idioms_by_misp = sorted(idioms, key=lambda x: -x["lbr_misp_pct"])

    # Compute family rollups
    fam_agg = defaultdict(lambda: {"stmts": 0, "toks": 0, "tok_pct": 0.0, "ft_tok_pct": 0.0,
                                   "ibs_uop_pct": 0.0, "ibs_tag_pct": 0.0, "ibs_misp_pct": 0.0, "lbr_misp_pct": 0.0,
                                   "tage_all": 0, "tage_ft": 0})
    for r in shapes:
        fm = fam_agg[r["family"]]
        fm["stmts"] += r["stmts"]
        fm["toks"] += r["toks"]
        fm["tok_pct"] += r["tok_pct"]
        fm["ft_tok_pct"] += r["ft_tok_pct"]
        fm["ibs_uop_pct"] += r["ibs_uop_pct"]
        fm["ibs_tag_pct"] += r["ibs_tag_pct"]
        fm["ibs_misp_pct"] += r["ibs_misp_pct"]
        fm["lbr_misp_pct"] += r["lbr_misp_pct"]
        fm["tage_all"] += r["tage_misp_all"]
        fm["tage_ft"] += r["tage_misp_ft"]

    # Compute exact Bucket B mispredict upper bound & realistic net bound!
    # Scale TAGE guard mispredicts onto HW scale using ratio (fb_bmiss_hw * (1 - FN_OVERHEAD_frac)) / tot_tage_all
    fn_ov_lbr_pct = 100.0 * b_lbr_m["FN_OVERHEAD"] / max(1, fb_lbr_m_tot)
    fn_ov_ibs_pct = 100.0 * b_ibs_m["FN_OVERHEAD"] / max(1, fb_ibs_m_tot)
    fn_ov_cyc_pct = 100.0 * b_tcyc["FN_OVERHEAD"] / max(1, fb_tcyc_tot)
    hw_scale = (fb_bmiss_hw * (1.0 - b_lbr_m["FN_OVERHEAD"] / max(1, fb_lbr_m_tot))) / max(1, tot_tage_all)
    # Also strict Bucket B total
    bb_strict_hw = fb_bmiss_hw * BUCKET_B_FRAC[c]

    log(f"## Corpus: `{c}` | HW `FUNC_BODY` = `{fb_cyc_hw/1e6:.2f} M` cyc, `{fb_bmiss_hw/1e3:.2f} K` total bmiss (Strict Bucket B ~`{bb_strict_hw/1e3:.1f} K`, `FN_OVERHEAD` = `{fn_ov_cyc_pct:.2f}%` IBS cyc / `{fn_ov_lbr_pct:.2f}%` LBR bmiss)")
    log()
    log("### Family Breakdown (100% of `FUNC_BODY` tokens & IBS-weighted cycles / mispredicts)")
    log("| Family | Stmts | % Toks (Syn) | % Toks (FastType) | % IBS TagCyc | % IBS Uops | % IBS Misp | % LBR Misp |")
    log("| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |")
    for fname in sorted(fam_agg.keys()):
        fm = fam_agg[fname]
        log(f"| {fname} | {fm['stmts']:,} | {fm['tok_pct']:.2f}% | {fm['ft_tok_pct']:.2f}% | {fm['ibs_tag_pct']:.2f}% | {fm['ibs_uop_pct']:.2f}% | {fm['ibs_misp_pct']:.2f}% | {fm['lbr_misp_pct']:.2f}% |")
    log(f"| *(Fixed per-fn overhead: `wf_lower_function`/`amp_mask`)* | — | — | — | {fn_ov_cyc_pct:.2f}% | {100.0*b_uops['FN_OVERHEAD']/max(1,fb_uops_tot):.2f}% | {fn_ov_ibs_pct:.2f}% | {fn_ov_lbr_pct:.2f}% |")
    log()

    # Cumulative Top-8 / Top-16 / Top-32 / All-41
    log("### Cumulative Top-K Parameterized Idiom Coverage & HW Bucket-B Mispredict Ceiling")
    log("| Tier (ranked by %Tok) | %Tok (Syn / FT) | %IBS Cyc (Syn / FT) | Gross HW Misp (Syn / FT) | 1-Guard Misp (Syn / FT) | **Net (Guard-Only) (Syn / FT)** | 1-Stg ITTAGE Disp (Syn / FT) | **Net (After ITTAGE) (Syn / FT)** | **% FB Bmiss After ITTAGE (Syn / FT)** |")
    log("| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |")
    tier_out = {}
    for tname, k in [("Top-8", 8), ("Top-16", 16), ("Top-32", 32), ("All-41", 41)]:
        sub = idioms_by_tok[:k]
        tok_s = sum(x["tok_pct"] for x in sub)
        tok_f = sum(x["ft_tok_pct"] for x in sub)
        cyc_s = sum(x["ibs_tag_pct"] for x in sub)
        cyc_f = sum(x["ft_ibs_tag_pct"] for x in sub)
        misp_s = sum(x["lbr_misp_pct"] for x in sub)
        misp_f = sum(x["ft_lbr_misp_pct"] for x in sub)
        gross_hw_s = fb_bmiss_hw * (misp_s / 100.0)
        gross_hw_f = fb_bmiss_hw * (misp_f / 100.0)
        tr = tiers_raw[tname]
        g_syn = int(tr["guard_syn"])
        g_ft = int(tr["guard_ft"])
        g_2s = int(tr["guard_2stg"])
        it_syn = int(tr["ittage_syn"])
        it_ft = int(tr["ittage_ft"])
        net_hw_s = gross_hw_s - g_syn
        net_hw_f = gross_hw_f - g_ft
        net_hw_2s = gross_hw_f - g_2s
        net_it_s = gross_hw_s - it_syn
        net_it_f = gross_hw_f - it_ft
        log(f"| {tname} | {tok_s:.2f}% / {tok_f:.2f}% | {cyc_s:.2f}% / {cyc_f:.2f}% | "
            f"{gross_hw_s/1e3:.1f}K / {gross_hw_f/1e3:.1f}K | {g_syn/1e3:.1f}K / {g_ft/1e3:.1f}K | "
            f"**{net_hw_s/1e3:+.1f}K / {net_hw_f/1e3:+.1f}K** | {it_syn/1e3:.1f}K / {it_ft/1e3:.1f}K | "
            f"**{net_it_s/1e3:+.1f}K / {net_it_f/1e3:+.1f}K** | "
            f"**{100.0*net_it_s/fb_bmiss_hw:+.1f}% / {100.0*net_it_f/fb_bmiss_hw:+.1f}%** |")
        tier_out[tname] = {
            "tok_s": tok_s, "tok_f": tok_f, "cyc_s": cyc_s, "cyc_f": cyc_f,
            "misp_s": misp_s, "misp_f": misp_f,
            "gross_hw_s": gross_hw_s, "gross_hw_f": gross_hw_f,
            "g_syn": g_syn, "g_ft": g_ft, "g_2s": g_2s,
            "net_hw_s": net_hw_s, "net_hw_f": net_hw_f, "net_hw_2s": net_hw_2s,
        }
    log()

    # Save enriched per-shape TSV with IBS weights
    with open(f"{OUT}/{c}_shapes_ibs_weighted.tsv", "w") as f:
        f.write("rank_tok\tshape_id\tname\tfamily\tstmts\ttoks\ttok_pct\tft_tok_pct\tibs_tag_pct\tft_ibs_tag_pct\tibs_uop_pct\tibs_misp_pct\tlbr_misp_pct\tft_lbr_misp_pct\ttage_all\ttage_ft\n")
        for rk, r in enumerate(sorted(shapes, key=lambda x: -x["toks"]), 1):
            f.write(f"{rk}\t{r['shape_id']}\t{r['name']}\t{r['family']}\t{r['stmts']}\t{r['toks']}\t"
                    f"{r['tok_pct']:.4f}\t{r['ft_tok_pct']:.4f}\t{r['ibs_tag_pct']:.4f}\t{r['ft_ibs_tag_pct']:.4f}\t"
                    f"{r['ibs_uop_pct']:.4f}\t{r['ibs_misp_pct']:.4f}\t{r['lbr_misp_pct']:.4f}\t{r['ft_lbr_misp_pct']:.4f}\t"
                    f"{r['tage_misp_all']}\t{r['tage_misp_ft']}\n")

    all_corpus_res[c] = {
        "fb_cyc_hw": fb_cyc_hw, "fb_bmiss_hw": fb_bmiss_hw, "bb_strict_hw": bb_strict_hw,
        "tiers": tier_out, "sum_text": sum_text, "top10_shapes": idioms_by_tok[:10]
    }

with open(f"{OUT}/synthesis_full.md", "w") as f:
    f.write("\n".join(report_lines) + "\n")
print(f"\nWrote {OUT}/synthesis_full.md")
