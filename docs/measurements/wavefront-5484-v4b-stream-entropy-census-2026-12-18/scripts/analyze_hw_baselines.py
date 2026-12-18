#!/usr/bin/env python3
import bisect, json, os, re, subprocess
from collections import defaultdict

DIR = os.path.expanduser("~/buster-fast-bench/census-5484-v4b-stream-entropy")
BIN = f"{DIR}/bin/buster-wf-stock-g"
OUT = f"{DIR}/out/hw_stock"

# Load symbols from nm -nS
syms = []
with open(f"{DIR}/out/nm_wf_stock_g.txt") as f:
    for line in f:
        ps = line.split()
        if len(ps) >= 4 and ps[2] in ('t', 'T', 'w', 'W'):
            a = int(ps[0], 16)
            sz = int(ps[1], 16)
            syms.append((a, a + sz, ps[3], sz))
syms.sort()
starts = [s[0] for s in syms]

def addr_to_sym(a):
    i = bisect.bisect_right(starts, a) - 1
    if i >= 0 and syms[i][0] <= a < syms[i][1]:
        return syms[i][2], a - syms[i][0]
    return None, 0

# Map function start -> source file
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
    if sym in NON_FB_EXACT:
        return "FILE_SCOPE_OR_STRUCT"
    src = sym_src.get(sym, "")
    if "c_wavefront_lex.c" in src: return "LEX"
    if "c_wavefront_intern.c" in src: return "INTERN"
    if "c_wavefront_pp.c" in src: return "PP"
    if "c_wavefront_encode.c" in src: return "ENCODE"
    if "c_wavefront_lower.c" in src or "c_wavefront_c17_cold.c" in src:
        if any(k in sym for k in ("global", "file_scope", "typedef", "enum_", "struct_def", "struct_body", "fn_params", "func_header", "queued_fn", "referenced_inline", "structure_t", "parse_attr", "asm_rename", "add_sym", "add_reloc", "defer_static", "member_insert", "stream_init")):
            return "FILE_SCOPE_OR_STRUCT"
        return "FUNC_BODY"
    return "DRIVER_OR_OTHER"

def symbolize_pcs(pcs):
    if not pcs: return {}
    p = subprocess.run(["llvm-symbolizer", f"--obj={BIN}", "--output-style=JSON", "--inlines"],
                       input="\n".join(hex(a) for a in pcs) + "\n", text=True, capture_output=True, check=True)
    res = {}
    for pc, line in zip(pcs, p.stdout.splitlines()):
        obj = json.loads(line)
        frames = []
        for fr in obj.get("Symbol", []):
            fn = fr.get("FunctionName", "?")
            fp = re.sub(r'^.*/src/buster/compiler/', '', fr.get("FileName", ""))
            fp = re.sub(r'^.*/tools/wavefront/', '', fp)
            frames.append(f"{fn}@{fp}:{fr.get('Line', 0)}")
        res[pc] = frames[0] if frames else "?"
    return res

# 1. Print warm stat + perf-stages summary
print("=== 7-CORPUS WARM 4-PMC PERF STAT & FUNC_BODY SHARE (origin/main @ 7f176179) ===")
REPS = {"sqlite3": 10, "shell": 15, "raddbg": 5, "radbin": 10, "lnk": 10, "lua": 10, "musl": 5}
summary_rows = []
for c in ["sqlite3", "raddbg", "radbin", "lnk", "shell", "lua", "musl"]:
    jf = f"{OUT}/{c}/warm_stat.json"
    vals = {}
    min_pct = 100.0
    with open(jf) as f:
        for line in f:
            line = line.strip()
            if not line.startswith("{"): continue
            o = json.loads(line)
            vals[o.get("event", "")] = float(o.get("counter-value", "0"))
            min_pct = min(min_pct, float(o.get("pcnt-running", 100.0)))
    r = REPS[c]
    cyc = vals["cycles:u"] / r
    ins = vals["instructions:u"] / r
    br = vals["branches:u"] / r
    bm = vals["branch-misses:u"] / r

    # Parse IBS Op per stage & per function in FUNC_BODY
    stg_uops = defaultdict(int)
    stg_cyc = defaultdict(int)
    stg_misp = defaultdict(int)
    fb_fn_uops = defaultdict(int)
    fb_fn_cyc = defaultdict(int)
    fb_fn_misp = defaultdict(int)
    fb_pc_ibs = {}
    with open(f"{OUT}/{c}/ibs_op_pcs.tsv") as f:
        next(f)
        for line in f:
            pc_s, uops, ccyc, tcyc, bret, bm_i, bmt, bm_nt = line.split("\t")
            a = int(pc_s, 16)
            uops, ccyc, tcyc, bm_i, bmt, bm_nt = int(uops), int(ccyc), int(tcyc), int(bm_i), int(bmt), int(bm_nt)
            sym, off = addr_to_sym(a)
            stg = classify_stage(sym)
            stg_uops[stg] += uops
            stg_cyc[stg] += tcyc
            stg_misp[stg] += bm_i
            if stg == "FUNC_BODY":
                fb_fn_uops[sym] += uops
                fb_fn_cyc[sym] += tcyc
                fb_fn_misp[sym] += bm_i
                fb_pc_ibs[a] = (sym, off, uops, tcyc, bm_i, bmt, bm_nt)

    # Parse LBR per stage & per function in FUNC_BODY
    lbr_stg_m = defaultdict(int)
    fb_fn_lbr = defaultdict(int)
    fb_pc_lbr = {}
    with open(f"{OUT}/{c}/lbr_misp_pcs.tsv") as f:
        next(f)
        for line in f:
            pc_s, topm, allm, allt = line.split("\t")
            a = int(pc_s, 16)
            topm, allm, allt = int(topm), int(allm), int(allt)
            sym, off = addr_to_sym(a)
            stg = classify_stage(sym)
            lbr_stg_m[stg] += topm
            if stg == "FUNC_BODY":
                fb_fn_lbr[sym] += topm
                fb_pc_lbr[a] = (sym, off, topm, allm, allt)

    # Parse --perf-stages if present
    fb_stg_cyc = fb_stg_bmiss = 0
    ps_path = f"{OUT}/{c}/perf_stages.txt"
    if os.path.exists(ps_path):
        with open(ps_path) as f:
            for line in f:
                if line.strip().startswith("FUNC_BODY"):
                    ps = line.split()
                    # FUNC_BODY  cycM  %  insM  IPC  brM  bmissK ...
                    fb_stg_cyc = ps[1]
                    fb_stg_bmiss = ps[6] if len(ps) > 6 else "?"
                    break

    tot_ibs_uops = sum(stg_uops.values())
    tot_ibs_misp = sum(stg_misp.values())
    tot_lbr_misp = sum(lbr_stg_m.values())
    fb_uops_pct = 100.0 * stg_uops["FUNC_BODY"] / max(1, tot_ibs_uops)
    fb_ibs_m_pct = 100.0 * stg_misp["FUNC_BODY"] / max(1, tot_ibs_misp)
    fb_lbr_m_pct = 100.0 * lbr_stg_m["FUNC_BODY"] / max(1, tot_lbr_misp)

    print(f"{c:8s} | cyc={cyc/1e6:6.2f}M ins={ins/1e6:6.2f}M bmiss={bm/1e3:6.1f}K (run={min_pct:.2f}%) | "
          f"FB_IBS_uop={fb_uops_pct:5.1f}% FB_IBS_misp={fb_ibs_m_pct:5.1f}%({stg_misp['FUNC_BODY']}/{tot_ibs_misp}) "
          f"FB_LBR_misp={fb_lbr_m_pct:5.1f}%({lbr_stg_m['FUNC_BODY']}/{tot_lbr_misp}) | stg_FB_cyc={fb_stg_cyc} stg_FB_bm={fb_stg_bmiss}")

    # Save per-corpus function-level IBS+LBR table
    all_fb_fns = sorted(set(fb_fn_uops.keys()) | set(fb_fn_lbr.keys()), key=lambda s: (-fb_fn_uops[s], -fb_fn_lbr[s]))
    with open(f"{OUT}/{c}/fb_funcs_ibs_lbr.tsv", "w") as f:
        f.write("sym\tibs_uops\tibs_uops_pct\tibs_tag_cyc\tibs_tag_pct\tibs_misp\tibs_misp_pct\tlbr_topm\tlbr_topm_pct\tsrc\n")
        fu_tot = max(1, stg_uops["FUNC_BODY"])
        fc_tot = max(1, stg_cyc["FUNC_BODY"])
        fm_tot = max(1, stg_misp["FUNC_BODY"])
        fl_tot = max(1, lbr_stg_m["FUNC_BODY"])
        for s in all_fb_fns:
            f.write(f"{s}\t{fb_fn_uops[s]}\t{100.0*fb_fn_uops[s]/fu_tot:.2f}\t{fb_fn_cyc[s]}\t{100.0*fb_fn_cyc[s]/fc_tot:.2f}\t"
                    f"{fb_fn_misp[s]}\t{100.0*fb_fn_misp[s]/fm_tot:.2f}\t{fb_fn_lbr[s]}\t{100.0*fb_fn_lbr[s]/fl_tot:.2f}\t{sym_src.get(s,'?')}\n")

    # Save Top-40 FB PCs by combined LBR + IBS
    all_pcs = sorted(set(fb_pc_ibs.keys()) | set(fb_pc_lbr.keys()),
                     key=lambda a: (-(fb_pc_lbr.get(a, (0,0,0,0,0))[2]), -(fb_pc_ibs.get(a, (0,0,0,0,0,0,0))[4])))
    top_pcs = all_pcs[:60]
    locs = symbolize_pcs(top_pcs)
    with open(f"{OUT}/{c}/fb_top60_pcs.tsv", "w") as f:
        f.write("rank\tpc\tsym\toff\tibs_misp\tibs_misp_pct\tibs_t\tibs_nt\tlbr_topm\tlbr_topm_pct\tlbr_allm\tsrc_loc\n")
        fm_tot = max(1, stg_misp["FUNC_BODY"])
        fl_tot = max(1, lbr_stg_m["FUNC_BODY"])
        for rk, a in enumerate(top_pcs, 1):
            sym, off = addr_to_sym(a)
            ib = fb_pc_ibs.get(a, (sym, off, 0, 0, 0, 0, 0))
            lb = fb_pc_lbr.get(a, (sym, off, 0, 0, 0))
            f.write(f"{rk}\t0x{a:x}\t{sym}\t+0x{off:x}\t{ib[4]}\t{100.0*ib[4]/fm_tot:.2f}\t{ib[5]}\t{ib[6]}\t"
                    f"{lb[2]}\t{100.0*lb[2]/fl_tot:.2f}\t{lb[3]}\t{locs.get(a,'?')}\n")

print("\n=== SQLITE3 TOP-12 FUNC_BODY FUNCTIONS (IBS+LBR) ===")
with open(f"{OUT}/sqlite3/fb_funcs_ibs_lbr.tsv") as f:
    for i, line in enumerate(f):
        if i <= 12: print(line.rstrip())

print("\n=== RADDBG TOP-12 FUNC_BODY FUNCTIONS (IBS+LBR) ===")
with open(f"{OUT}/raddbg/fb_funcs_ibs_lbr.tsv") as f:
    for i, line in enumerate(f):
        if i <= 12: print(line.rstrip())

print("\n=== SQLITE3 TOP-20 FUNC_BODY MISPREDICT PCs (7f176179) ===")
with open(f"{OUT}/sqlite3/fb_top60_pcs.tsv") as f:
    for i, line in enumerate(f):
        if i <= 20: print(line.rstrip())

print("\n=== RADDBG TOP-20 FUNC_BODY MISPREDICT PCs (7f176179) ===")
with open(f"{OUT}/raddbg/fb_top60_pcs.tsv") as f:
    for i, line in enumerate(f):
        if i <= 20: print(line.rstrip())
