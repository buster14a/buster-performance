#!/usr/bin/env python3
"""
Exact PC-level symbolization & hardware mispredict/cycle attribution across all 6 corpora
for #5276 (wf_lower_function_body_impl), #5245 P1 (wf_eval_expr:9214 + wf_eval_direct_call_hot:6897),
#5245 P2 (wf_expr_binop_io_cold / wf_expr_unary_io_cold), and #5278 C1/C2
(wf_infer_expr_type_cold / wf_eval_sizeof_size_cold / wf_scan_addr_taken_cold).
"""
import bisect, json, os, re, subprocess, sys
from collections import defaultdict

DIR = os.path.expanduser("~/buster-fast-bench/census-5276-5245-5278-funcbody")
OUT_SUMMARY = os.path.join(DIR, "out/analysis")
os.makedirs(OUT_SUMMARY, exist_ok=True)

CORPORA = ["sqlite3", "raddbg", "radbin", "lnk", "lua", "musl"]

def load_syms(nm_path):
    syms = []
    with open(nm_path) as f:
        for line in f:
            ps = line.split()
            if len(ps) >= 4 and ps[2] in ('t', 'T', 'w', 'W'):
                a = int(ps[0], 16)
                sz = int(ps[1], 16)
                syms.append((a, a + sz, ps[3], sz))
    syms.sort()
    starts = [s[0] for s in syms]
    by_name = {s[2]: s for s in syms}
    return syms, starts, by_name

def addr_to_sym(syms, starts, a):
    i = bisect.bisect_right(starts, a) - 1
    if i >= 0 and syms[i][0] <= a < syms[i][1]:
        return syms[i][2], a - syms[i][0]
    return None, 0

def load_disasm(bin_path):
    out = subprocess.check_output(["objdump", "-d", "--no-show-raw-insn", bin_path], text=True)
    by_pc = {}
    for line in out.splitlines():
        m = re.match(r'\s+([0-9a-f]+):\s+(.*)', line)
        if m:
            by_pc[int(m.group(1), 16)] = m.group(2).strip()
    return by_pc

def symbolize_pcs(bin_path, pcs):
    if not pcs:
        return {}
    inp = "\n".join(hex(a) for a in pcs) + "\n"
    p = subprocess.run(["llvm-symbolizer", f"--obj={bin_path}", "--output-style=JSON", "--inlines"],
                       input=inp, text=True, capture_output=True, check=True)
    res = {}
    for pc, line in zip(pcs, p.stdout.splitlines()):
        obj = json.loads(line)
        frames = []
        inner_line = 0
        inner_file = ""
        for fr in obj.get("Symbol", []):
            fn = fr.get("FunctionName", "?")
            fp = re.sub(r'^.*/(src/buster/compiler|tools/wavefront)/', '', fr.get("FileName", ""))
            ln = fr.get("Line", 0)
            if inner_line == 0:
                inner_line = ln
                inner_file = fp
            frames.append(f"{fn}@{fp}:{ln}")
        res[pc] = (inner_file, inner_line, " <- ".join(frames))
    return res

def read_perf_stat(path, meta_path):
    reps = 1
    with open(meta_path) as f:
        for line in f:
            if line.startswith("STAT_REPS="):
                reps = int(line.strip().split("=")[1])
    vals = {}
    min_pct = 100.0
    with open(path) as f:
        for line in f:
            line = line.strip()
            if not line or not line.startswith("{"): continue
            obj = json.loads(line)
            ev = obj.get("event", "")
            vals[ev] = float(obj.get("counter-value", "0")) / reps
            pc = float(obj.get("pcnt-running", 100.0))
            if pc < min_pct: min_pct = pc
    return vals, min_pct

def parse_perf_report_self(path):
    # Parse perf report --stdio --no-children
    res = {}
    pat = re.compile(r'^\s*([0-9.]+)%\s+\S+\s+\S+\s+\[.\]\s+(\S+)')
    if not os.path.exists(path):
        return res
    with open(path) as f:
        for line in f:
            m = pat.match(line)
            if m:
                res[m.group(2)] = float(m.group(1))
    return res

def parse_perf_report_children(path):
    # Parse perf report --stdio --children: Children  Self  Command  Shared Object  Symbol
    res = {}
    pat = re.compile(r'^\s*([0-9.]+)%\s+([0-9.]+)%\s+\S+\s+\S+\s+\[.\]\s+(\S+)')
    if not os.path.exists(path):
        return res
    with open(path) as f:
        for line in f:
            m = pat.match(line)
            if m:
                res[m.group(3)] = (float(m.group(1)), float(m.group(2)))
    return res

def parse_annotate_lines(path):
    # Extract percentage per PC from perf annotate --stdio
    by_pc = {}
    if not os.path.exists(path):
        return by_pc
    pat = re.compile(r'^\s*([0-9.]+)\s*:\s*([0-9a-f]+):\s*(.*)')
    for line in open(path):
        m = pat.match(line)
        if m:
            pct = float(m.group(1))
            pc = int(m.group(2), 16)
            by_pc[pc] = (pct, m.group(3).strip())
    return by_pc

def classify_5276_line(ln):
    if 16393 <= ln <= 16399: return "00_loop_flush_guard"
    if 16400 <= ln <= 16405: return "01_k_eq_IDENT"
    if 16406 <= ln <= 16412: return "01a_IDENT_colon_label"
    if 16413 <= ln <= 16417: return "01b_IDENT_typedef_check"
    if 16418 <= ln <= 16459: return "01c_IDENT_fast_assign"
    if 16460 <= ln <= 16471: return "01d_IDENT_expr_semi"
    if 16472 <= ln <= 16477: return "02_k_eq_RBRACE"
    if 16478 <= ln <= 16523: return "02a_RBRACE_close_ctrl"
    if 16524 <= ln <= 16528: return "03_k_eq_IF_WHILE"
    if 16529 <= ln <= 16565: return "03a_IF_WHILE_body"
    if 16566 <= ln <= 16583: return "04_k_eq_LPAREN"
    if 16584 <= ln <= 16588: return "05_k_eq_RETURN"
    if 16589 <= ln <= 16633: return "05a_RETURN_body"
    if 16634 <= ln <= 16639: return "06_k_is_DECL_KW"
    if 16640 <= ln <= 16643: return "07_k_eq_SEMI"
    if 16644 <= ln <= 16659: return "08_k_eq_LBRACE"
    if 16660 <= ln <= 16663: return "09_k_is_UNARY"
    if 16664 <= ln <= 16670: return "10_else_CTRL_WARM"
    if 16672 <= ln <= 16700: return "11_wf_stmt_after_255"
    return f"other_{ln}"

def analyze_variant(variant):
    bin_path = os.path.join(DIR, f"bin/buster-wf-{variant}-g")
    nm_path = os.path.join(DIR, f"out/nm_wf_{variant}_g.txt")
    if not os.path.exists(bin_path) or not os.path.exists(nm_path):
        return
    syms, starts, by_name = load_syms(nm_path)
    dis = load_disasm(bin_path)
    target_fns = [
        "wf_lower_function_body_fast",
        "wf_eval_expr",
        "wf_eval_direct_call_hot",
        "wf_expr_binop_io_cold",
        "wf_expr_unary_io_cold",
        "wf_emit_binop_slow",
        "wf_infer_expr_type_cold",
        "wf_eval_sizeof_size_cold",
        "wf_scan_addr_taken_cold",
        "wf_lower_function",
    ]

    # Collect all PCs seen across corpora for target functions
    fn_rows = []
    fb_detail_rows = []
    atom_rows = []

    for corpus in CORPORA:
        cdir = os.path.join(DIR, f"out/perf_{variant}/{corpus}")
        if not os.path.exists(os.path.join(cdir, "perf_stat.json")):
            continue
        stat, min_pct = read_perf_stat(os.path.join(cdir, "perf_stat.json"), os.path.join(cdir, "meta.txt"))
        cyc_u = stat.get("cycles:u", 0.0)
        ins_u = stat.get("instructions:u", 0.0)
        br_u  = stat.get("branches:u", 0.0)
        bm_u  = stat.get("branch-misses:u", 0.0)

        rep_cyc_self = parse_perf_report_self(os.path.join(cdir, "report_cycles_self.txt"))
        rep_cyc_cg   = parse_perf_report_children(os.path.join(cdir, "report_cycles_children.txt"))
        rep_bm_self  = parse_perf_report_self(os.path.join(cdir, "report_bmiss.txt"))

        # Load IBS Op & LBR
        ibs_misp = {}
        ibs_tot_misp = 0
        ibs_path = os.path.join(cdir, "ibs_op_pcs.tsv")
        if os.path.exists(ibs_path):
            with open(ibs_path) as f:
                next(f)
                for line in f:
                    ps = line.strip().split("\t")
                    pc = int(ps[0], 16)
                    m = int(ps[3])
                    ibs_tot_misp += m
                    if m > 0:
                        ibs_misp[pc] = (m, int(ps[4]), int(ps[5]), int(ps[2]))

        lbr_misp = {}
        lbr_tot_top = 0
        lbr_path = os.path.join(cdir, "lbr_misp_pcs.tsv")
        if os.path.exists(lbr_path):
            with open(lbr_path) as f:
                next(f)
                for line in f:
                    ps = line.strip().split("\t")
                    pc = int(ps[0], 16)
                    tm = int(ps[1])
                    lbr_tot_top += tm
                    if tm > 0 or int(ps[2]) > 0:
                        lbr_misp[pc] = (tm, int(ps[2]), int(ps[3]))

        # Summarize target functions
        for fn in target_fns:
            s_pct = rep_cyc_self.get(fn, 0.0)
            cg_ch, cg_sf = rep_cyc_cg.get(fn, (0.0, s_pct))
            bm_pct = rep_bm_self.get(fn, 0.0)
            # Also exact IBS & LBR sums for this function
            f_ibs = 0
            f_lbr = 0
            if fn in by_name:
                a0, a1, _, _ = by_name[fn]
                f_ibs = sum(v[0] for pc, v in ibs_misp.items() if a0 <= pc < a1)
                f_lbr = sum(v[0] for pc, v in lbr_misp.items() if a0 <= pc < a1)
            ibs_pct = 100.0 * f_ibs / ibs_tot_misp if ibs_tot_misp else 0.0
            lbr_pct = 100.0 * f_lbr / lbr_tot_top if lbr_tot_top else 0.0
            fn_rows.append((corpus, variant, fn, cyc_u, bm_u, min_pct,
                            s_pct, cyc_u * s_pct / 100.0,
                            cg_ch, cyc_u * cg_ch / 100.0,
                            bm_pct, bm_u * bm_pct / 100.0,
                            f_ibs, ibs_pct, bm_u * ibs_pct / 100.0,
                            f_lbr, lbr_pct))

        # Detailed per-branch breakdown of wf_lower_function_body_fast (#5276)
        if variant == "stock" and "wf_lower_function_body_fast" in by_name:
            a0, a1, _, _ = by_name["wf_lower_function_body_fast"]
            ann_bm = parse_annotate_lines(os.path.join(cdir, "annotate_bmiss_fb.txt"))
            pcs = sorted({pc for pc in set(ibs_misp) | set(lbr_misp) | set(ann_bm) if a0 <= pc < a1})
            smap = symbolize_pcs(bin_path, pcs)
            bucket_ibs = defaultdict(int)
            bucket_ibs_t = defaultdict(int)
            bucket_ibs_nt = defaultdict(int)
            bucket_lbr = defaultdict(int)
            bucket_ann = defaultdict(float)
            fb_bm_pct = rep_bm_self.get("wf_lower_function_body_fast", 0.0)
            for pc in pcs:
                _, ln, full = smap[pc]
                bkt = classify_5276_line(ln)
                im = ibs_misp.get(pc, (0, 0, 0, 0))
                lm = lbr_misp.get(pc, (0, 0, 0))
                am = ann_bm.get(pc, (0.0, ""))[0]
                bucket_ibs[bkt] += im[0]
                bucket_ibs_t[bkt] += im[1]
                bucket_ibs_nt[bkt] += im[2]
                bucket_lbr[bkt] += lm[0]
                bucket_ann[bkt] += am
                if im[0] > 0 or lm[0] > 0 or am >= 0.5:
                    fb_detail_rows.append((corpus, hex(pc), ln, bkt, dis.get(pc, ""),
                                           im[0], im[1], im[2],
                                           100.0 * im[0] / ibs_tot_misp if ibs_tot_misp else 0.0,
                                           bm_u * im[0] / ibs_tot_misp if ibs_tot_misp else 0.0,
                                           lm[0], am, bm_u * (fb_bm_pct / 100.0) * (am / 100.0)))
            # Save per-bucket summary for this corpus
            bkt_path = os.path.join(OUT_SUMMARY, f"partA_5276_buckets_{corpus}.tsv")
            with open(bkt_path, "w") as bf:
                bf.write("corpus\tbucket\tibs_misp\tibs_taken\tibs_nt\tibs_pct_total\test_hw_misp_ibs\tlbr_topm\tann_pct_of_fn\test_hw_misp_ann\n")
                for bkt in sorted(set(bucket_ibs) | set(bucket_lbr) | set(bucket_ann)):
                    im = bucket_ibs[bkt]
                    est_ibs = bm_u * im / ibs_tot_misp if ibs_tot_misp else 0.0
                    est_ann = bm_u * (fb_bm_pct / 100.0) * (bucket_ann[bkt] / 100.0)
                    bf.write(f"{corpus}\t{bkt}\t{im}\t{bucket_ibs_t[bkt]}\t{bucket_ibs_nt[bkt]}\t"
                             f"{100.0*im/ibs_tot_misp if ibs_tot_misp else 0.0:.3f}\t{est_ibs:.0f}\t"
                             f"{bucket_lbr[bkt]}\t{bucket_ann[bkt]:.2f}\t{est_ann:.0f}\n")

        # Detailed per-PC breakdown for #5245 P1 sites: wf_eval_expr atom (lines 9210..9260) and wf_eval_direct_call_hot leaf (6890..6925)
        for fn, l_lo, l_hi in [("wf_eval_expr", 9210, 9265), ("wf_eval_direct_call_hot", 6887, 6930)]:
            if fn not in by_name: continue
            a0, a1, _, _ = by_name[fn]
            pcs = sorted({pc for pc in set(ibs_misp) | set(lbr_misp) if a0 <= pc < a1})
            smap = symbolize_pcs(bin_path, pcs)
            site_ibs = 0
            site_lbr = 0
            for pc in pcs:
                _, ln, _ = smap[pc]
                if l_lo <= ln <= l_hi:
                    im = ibs_misp.get(pc, (0, 0, 0, 0))
                    lm = lbr_misp.get(pc, (0, 0, 0))
                    site_ibs += im[0]
                    site_lbr += lm[0]
                    if im[0] > 0 or lm[0] > 0:
                        atom_rows.append((corpus, variant, fn, hex(pc), ln, dis.get(pc, ""),
                                          im[0], im[1], im[2],
                                          bm_u * im[0] / ibs_tot_misp if ibs_tot_misp else 0.0,
                                          lm[0],
                                          bm_u * lm[0] / lbr_tot_top if lbr_tot_top else 0.0))
            atom_rows.append((corpus, variant, f"{fn}_SITE_SUM", f"L{l_lo}-{l_hi}", 0, "TOTAL",
                              site_ibs, 0, 0,
                              bm_u * site_ibs / ibs_tot_misp if ibs_tot_misp else 0.0,
                              site_lbr,
                              bm_u * site_lbr / lbr_tot_top if lbr_tot_top else 0.0))

    with open(os.path.join(OUT_SUMMARY, f"fn_profile_{variant}.tsv"), "w") as f:
        f.write("corpus\tvariant\tfunc\ttot_cyc_u\ttot_bmiss_u\tmin_run_pct\tself_cyc_pct\tself_cyc\tincl_cyc_pct\tincl_cyc\tbmiss_ann_pct\test_bmiss_ann\tibs_misp\tibs_pct\test_bmiss_ibs\tlbr_topm\tlbr_pct\n")
        for r in fn_rows:
            f.write("\t".join(f"{x:.3f}" if isinstance(x, float) else str(x) for x in r) + "\n")

    if fb_detail_rows:
        with open(os.path.join(OUT_SUMMARY, f"partA_5276_pcs_{variant}.tsv"), "w") as f:
            f.write("corpus\tpc\tline\tbucket\tinsn\tibs_misp\tibs_t\tibs_nt\tibs_pct\test_hw_misp_ibs\tlbr_topm\tann_pct_fn\test_hw_misp_ann\n")
            for r in fb_detail_rows:
                f.write("\t".join(f"{x:.3f}" if isinstance(x, float) else str(x) for x in r) + "\n")

    with open(os.path.join(OUT_SUMMARY, f"partB1_5245_sites_{variant}.tsv"), "w") as f:
        f.write("corpus\tvariant\tfunc\tpc\tline\tinsn\tibs_misp\tibs_t\tibs_nt\test_hw_misp_ibs\tlbr_topm\test_hw_misp_lbr_scaled\n")
        for r in atom_rows:
            f.write("\t".join(f"{x:.3f}" if isinstance(x, float) else str(x) for x in r) + "\n")

for v in sys.argv[1:]:
    analyze_variant(v)
print("Analysis complete!")
