#!/usr/bin/env python3
"""
Deterministically build all five summary TSVs for wavefront-0c-censuses-2026-12-17
directly from raw benchpress outputs (zero manual transcription).
"""
import collections, glob, os, re, shutil, statistics, subprocess, sys

STAGE = sys.argv[1]
OUT_DIR = sys.argv[2]

def ensure_dir(p):
    os.makedirs(p, exist_ok=True)

# ---------- 0. Stock 7-corpus cycle cross-check ----------
def build_stock_7corpus():
    syms = [
        "memmove", "wf_build_elf", "wf_inl_store_body",
        "wf_pp_compile_tmpl_complex_cold", "wf_pp_compile_tmpl_cold",
        "wf_emit_call_full_cold", "wf_call_scan_args_slow_cold",
        "wf_expr_call_slow_cold", "wf_eval_direct_call_hot",
        "wf_intern_batch_t1_2w", "wf_intern_batch_t1s_4w",
        "wf_intern_batch_t1l", "wf_intern_resolve_t1_mask_cold",
        "wf_t1_intern_24_entry_cold"
    ]
    rows = []
    stock_totals = {}
    for name in ["raddbg", "radbin", "lnk", "sqlite3", "shell", "lua33", "musl1336"]:
        txt = open(f"{STAGE}/results/4a/prof_{name}.txt").read()
        cu = int(re.search(r"([0-9,]+)\s+cycles:u", txt).group(1).replace(",", ""))
        ck = int(re.search(r"([0-9,]+)\s+cycles:k", txt).group(1).replace(",", ""))
        ins = int(re.search(r"([0-9,]+)\s+instructions:u", txt).group(1).replace(",", ""))
        l1m = int(re.search(r"([0-9,]+)\s+L1-dcache-load-misses:u", txt).group(1).replace(",", ""))
        wall_ms = float(re.search(r"([0-9.]+)\s+\+-\s+[0-9.]+\s+seconds", txt).group(1)) * 1000.0
        sym_pct = {}
        for l in txt.splitlines():
            m = re.match(r"^\s*([0-9.]+)%\s+([0-9]+)\s+\[.\]\s+(\S+)", l)
            if m and m.group(3) in syms and m.group(3) not in sym_pct:
                sym_pct[m.group(3)] = float(m.group(1))
        stock_totals[name] = {
            "cycles_u": cu, "cycles_k": ck, "insns_u": ins,
            "l1d_miss_u": l1m, "wall_ms": wall_ms, "sym_pct": sym_pct
        }
        row = [
            name, str(cu), str(ck), str(ins), str(l1m), f"{wall_ms:.3f}"
        ]
        for s in syms:
            pct = sym_pct.get(s, 0.0)
            row.append(f"{pct:.2f}")
            row.append(f"{cu * pct / 100.0 / 1e6:.3f}")
        rows.append(row)

    hdr = ["corpus", "cycles_u", "cycles_k", "insns_u", "l1d_miss_u", "wall_ms"]
    for s in syms:
        hdr.extend([f"{s}_pct", f"{s}_Mcyc"])
    with open(f"{OUT_DIR}/summary_stock_7corpus_cycles.tsv", "w") as f:
        f.write("\t".join(hdr) + "\n")
        for r in rows:
            f.write("\t".join(r) + "\n")
    return stock_totals

# ---------- 1. Sub-Census 4A (#5313) memmove bytes + calls + direct-caller cycles ----------
def build_4a(stock_totals):
    # Parse memmove_bytes_summary.txt? Better: parse mm_*.raw? Wait we don't have bin/buster-wf-cc-mm locally,
    # so parse results/4a/memmove_bytes_summary.txt PLUS wait - we also want init_flat_* from mm_*.raw!
    # Wait: let's parse memmove_bytes_summary.txt AND callee_*.txt.
    # First parse memmove_bytes_summary.txt by function (top 15) + we'll note exact counts for init_flat from mm_*.raw?
    # Better yet: let's check if nm_mm was saved; if not, parse memmove_bytes_summary.txt and callee_*.txt!
    by_fn_bytes = collections.defaultdict(dict)
    for idx, line in enumerate(open(f"{STAGE}/results/4a/memmove_all_callers.tsv")):
        if idx == 0:
            continue
        cols = line.rstrip("\n").split("\t")
        if len(cols) >= 7:
            c, fn, calls, nbytes, avg_b, pc, pb = cols[:7]
            by_fn_bytes[c][fn] = (int(calls), int(nbytes), float(avg_b), float(pc), float(pb))

    # Parse callee_*.txt direct caller summaries
    callee = {}
    callee_meta = {}
    for c in ["raddbg", "radbin", "lnk"]:
        txt = open(f"{STAGE}/results/4a/callee_{c}.txt").read()
        idx = txt.find("--- direct caller summary via perf script")
        sub = txt[idx:]
        m_tot = re.search(r"total_period=(\d+)\s+memmove_period=(\d+)\s+\(([0-9.]+)%\)\s+memmove_samples=(\d+)", sub)
        callee_meta[c] = (int(m_tot.group(1)), int(m_tot.group(2)), float(m_tot.group(3)), int(m_tot.group(4)))
        d = {}
        for l in sub.splitlines():
            m = re.match(r"^\s*([0-9.]+)% of memmove \(([0-9.]+)% of total\)\s+period=\s*(\d+)\s+(\S+)", l)
            if m:
                d[m.group(4)] = (float(m.group(1)), float(m.group(2)), int(m.group(3)))
        callee[c] = d

    # Category rollup per corpus
    def cat_of(fn):
        if fn in ("wf_init_flat_2d_struct_array_cold", "wf_init_flat_struct_array_avx512", "wf_store_raw_bytes_scalar_array", "wf_lower_global_decl"):
            return "initializers"
        if fn in ("wf_inl_store_body", "wf_try_defer_inline_lazy_cold"):
            return "deferred_inline_5223_5304"
        if fn == "wf_build_elf":
            return "elf_write_5238"
        if fn.startswith("wf_grow_"):
            return "table_grow_realloc"
        if fn.startswith("wf_pp_") or fn == "wf_ifx_paste":
            return "preprocessor_small_copies"
        if fn == "wf_compile_memory":
            return "tile_carry_forward"
        if fn == "wf_lazy_prepare_tile_slice_cold":
            return "lazy_tile_slice"
        return "other"

    with open(f"{OUT_DIR}/summary_4a_memmove.tsv", "w") as f:
        f.write("corpus\tcaller\tcategory\tflat_memmove_Mcyc\tdwarf_memmove_pct_total\tdwarf_memmove_samples\tpct_of_memmove_cycles\tscaled_Mcyc\tcalls\tbytes\tavg_bytes\tpct_calls\tpct_bytes\n")
        for c in ["raddbg", "radbin", "lnk"]:
            cu = stock_totals[c]["cycles_u"]
            flat_mm_pct = stock_totals[c]["sym_pct"].get("memmove", 0.0)
            flat_mm_mcyc = cu * flat_mm_pct / 100.0 / 1e6
            _, _, dw_pct, dw_s = callee_meta[c]
            for fn, (pmm, ptot, per) in sorted(callee[c].items(), key=lambda kv: -kv[1][0]):
                b_calls, b_bytes, avg_b, pc, pb = by_fn_bytes[c].get(fn, (0, 0, 0.0, 0.0, 0.0))
                scaled = flat_mm_mcyc * pmm / 100.0
                f.write(f"{c}\t{fn}\t{cat_of(fn)}\t{flat_mm_mcyc:.3f}\t{dw_pct:.3f}\t{dw_s}\t{pmm:.2f}\t{scaled:.3f}\t{b_calls}\t{b_bytes}\t{avg_b:.1f}\t{pc:.2f}\t{pb:.2f}\n")

    # Also write category rollup
    with open(f"{OUT_DIR}/summary_4a_categories.tsv", "w") as f:
        f.write("corpus\tcategory\tpct_of_memmove_cycles\tscaled_Mcyc\n")
        for c in ["raddbg", "radbin", "lnk"]:
            cu = stock_totals[c]["cycles_u"]
            flat_mm_mcyc = cu * stock_totals[c]["sym_pct"].get("memmove", 0.0) / 100.0 / 1e6
            cats = collections.defaultdict(float)
            for fn, (pmm, _, _) in callee[c].items():
                cats[cat_of(fn)] += pmm
            for cat, p in sorted(cats.items(), key=lambda kv: -kv[1]):
                f.write(f"{c}\t{cat}\t{p:.2f}\t{flat_mm_mcyc * p / 100.0:.3f}\n")

# ---------- 2. Sub-Census 4B (#5215 + #5220) 2x2 T1M runtime control ----------
def build_4b():
    # Parse stats, ps, pstat, pair across all 4 corpora
    stats = {}
    for c in ["raddbg", "radbin", "lnk", "sqlite3"]:
        cur_arm = None
        for l in open(f"{STAGE}/results/4b/stats_{c}.txt"):
            if l.startswith("ARM="):
                m = re.match(r"^ARM=(\S+)\s+T1M_4B_STATS\s+(.*)", l)
                cur_arm = m.group(1)
                kv = dict(tok.split("=") for tok in m.group(2).split())
                stats[cur_arm] = kv
            elif l.startswith("T1M_4B_VM ") and cur_arm:
                kv = dict(tok.split("=") for tok in l.strip().split()[1:])
                stats[cur_arm].update(kv)

    # Parse --perf-stages
    ps = {}
    for c, arms in [("raddbg", ["sh16_dd0", "sh15_dd0", "sh16_dd1", "sh15_dd1"]),
                    ("radbin", ["sh16_dd0", "sh15_dd0", "sh16_dd1", "sh15_dd1"]),
                    ("lnk",    ["sh16_dd0", "sh15_dd0", "sh16_dd1", "sh15_dd1"]),
                    ("sqlite3", ["sh16_dd0", "sh16_dd1"])]:
        for arm in arms:
            p = f"{STAGE}/results/4b/ps_{c}_{arm}.txt"
            txt = open(p).read()
            d = {}
            m = re.search(r"uninstrumented_ref:\s*([0-9.]+)\s*ms/iter\s*\|\s*cycles=([0-9.]+)M\s*insns=([0-9.]+)M\s*ipc=([0-9.]+)\s*branches=([0-9.]+)M\s*bmiss=([0-9.]+)K", txt)
            d["uninstr_ms"] = float(m.group(1))
            d["uninstr_Mcyc"] = float(m.group(2))
            d["uninstr_Mins"] = float(m.group(3))
            d["uninstr_bmissK"] = float(m.group(6))
            intern_lines = [l.split() for l in txt.splitlines() if l.startswith("INTERN ")]
            # Pass 1: stage cycles(M) insns(M) ipc br(M) bmiss(K)
            d["intern_Mcyc"] = float(intern_lines[0][1])
            d["intern_Mins"] = float(intern_lines[0][2])
            d["intern_ipc"] = float(intern_lines[0][3])
            d["intern_brM"] = float(intern_lines[0][4])
            d["intern_bmissK"] = float(intern_lines[0][5])
            # Pass 2: stage l1d_loads(M) l1d_miss(K) l1i_miss(K) dtlb(K)
            d["intern_l1d_missK"] = float(intern_lines[1][2])
            d["intern_dtlbK"] = float(intern_lines[1][4])
            # Pass 3: stage oc_M fe_M be_M retops_M
            d["intern_feM"] = float(intern_lines[2][2])
            d["intern_beM"] = float(intern_lines[2][3])
            # Pass 4: stage l2d_accK l2d_missK swpf_hitK swpf_mabK
            d["intern_l2d_accK"] = float(intern_lines[3][1])
            d["intern_l2d_missK"] = float(intern_lines[3][2])
            d["intern_swpf_hitK"] = float(intern_lines[3][3])
            d["intern_swpf_mabK"] = float(intern_lines[3][4])
            ps[f"{c}_{arm}"] = d

    # Parse cold pstat
    pstat = {}
    for c in ["raddbg", "radbin", "lnk", "sqlite3"]:
        txt = open(f"{STAGE}/results/4b/pstat_{c}.txt").read()
        for blk in txt.split("--- ARM ")[1:]:
            hdr = blk.splitlines()[0]
            m_h = re.match(r"(\w+)\s+sh=(\d+)\s+dd=(\d+)\s+\(pass ([AB]):", hdr)
            key = f"{m_h.group(1)}_sh{m_h.group(2)}_dd{m_h.group(3)}"
            pstat.setdefault(key, {})
            for l in blk.splitlines():
                m = re.match(r"^\s*([0-9,]+)\s+([^\s#]+)", l)
                if m: pstat[key][m.group(2)] = int(m.group(1).replace(",", ""))
                m2 = re.match(r"^\s*([0-9.]+)\s+\+-\s+([0-9.]+)\s+seconds", l)
                if m2: pstat[key][f"wall_ms_{m_h.group(4)}"] = float(m2.group(1)) * 1000.0

    # Parse wf_bench --pair across 3 placements
    pair_map = {
        "m4_off": "sh16_dd0", "m2_off": "sh15_dd0", "m4_on": "sh16_dd1", "m2_on": "sh15_dd1",
        "sq_off": "sh16_dd0", "sq_on": "sh16_dd1"
    }
    pair = collections.defaultdict(dict)
    for c in ["raddbg", "radbin", "lnk", "sqlite3"]:
        for pad in ["0", "1040", "2096"]:
            txt = open(f"{STAGE}/results/4b/pair_{c}_p{pad}.txt").read()
            for l in txt.splitlines():
                m = re.match(r"^\s*(\S+)\s+after itself med=\s*([0-9.]+) ms.*?after other med=\s*([0-9.]+) ms(?:.*?after itself ([0-9.]+), after other ([0-9.]+))?", l)
                if m and m.group(1) in pair_map:
                    arm = pair_map[m.group(1)]
                    pair[f"{c}_{arm}"][pad] = (
                        float(m.group(2)), float(m.group(3)),
                        float(m.group(4)) if m.group(4) else 1.0,
                        float(m.group(5)) if m.group(5) else 1.0,
                    )

    hdr = [
        "corpus", "arm", "shift", "dedup", "hot_slab_MiB", "anon_huge_KiB",
        "lookups", "leaders", "rep_hits", "rep_misses", "false_col",
        "init_misses", "grows", "home_evictions", "overflow_inserts", "probe_steps", "final_used", "grow_limit",
        "cold_cycles_u", "cold_cycles_k", "cold_insns_u", "cold_minor_faults", "cold_dtlb_miss",
        "cold_l2d_acc", "cold_l2d_miss", "cold_swpf_hit", "cold_swpf_mab",
        "warm_uninstr_Mcyc", "warm_intern_Mcyc", "warm_intern_Mins", "warm_intern_bmissK",
        "warm_intern_l1d_missK", "warm_intern_beM", "warm_intern_l2d_missK", "warm_intern_swpf_hitK", "warm_intern_swpf_mabK",
        "pair_p0_self_ms", "pair_p0_self_ratio", "pair_p0_other_ratio",
        "pair_p1040_self_ms", "pair_p1040_self_ratio", "pair_p1040_other_ratio",
        "pair_p2096_self_ms", "pair_p2096_self_ratio", "pair_p2096_other_ratio",
        "pair_med3_self_ratio"
    ]
    with open(f"{OUT_DIR}/summary_4b_t1m_2x2.tsv", "w") as f:
        f.write("\t".join(hdr) + "\n")
        for c, arms in [("raddbg", ["sh16_dd0", "sh15_dd0", "sh16_dd1", "sh15_dd1"]),
                        ("radbin", ["sh16_dd0", "sh15_dd0", "sh16_dd1", "sh15_dd1"]),
                        ("lnk",    ["sh16_dd0", "sh15_dd0", "sh16_dd1", "sh15_dd1"]),
                        ("sqlite3", ["sh16_dd0", "sh16_dd1"])]:
            for arm in arms:
                k = f"{c}_{arm}"
                st = stats[k]
                p = ps[k]
                pf = pstat[k]
                pr = pair[k]
                med_r = statistics.median([pr["0"][2], pr["1040"][2], pr["2096"][2]])
                row = [
                    c, arm, st["init_shift"], st["dedup"],
                    f"{int(st['hot_slab_bytes'])/1048576:.1f}", st["anon_huge_kb"],
                    st["lookups"], st["leaders"], st["rep_hits"], st["rep_misses"], st["false_col"],
                    st["init_misses"], st["grows"], st["home_evictions"], st["overflow_inserts"],
                    st["probe_steps"], st["final_used"], st["grow_limit"],
                    str(pf["cycles:u"]), str(pf["cycles:k"]), str(pf["instructions:u"]),
                    str(pf["minor-faults"]), str(pf["dTLB-load-misses:u"]),
                    str(pf["r00f864:u"]), str(pf["r000864:u"]), str(pf["r000152:u"]), str(pf["r000252:u"]),
                    f"{p['uninstr_Mcyc']:.3f}", f"{p['intern_Mcyc']:.3f}", f"{p['intern_Mins']:.3f}",
                    f"{p['intern_bmissK']:.2f}", f"{p['intern_l1d_missK']:.2f}", f"{p['intern_beM']:.3f}",
                    f"{p['intern_l2d_missK']:.2f}", f"{p['intern_swpf_hitK']:.2f}", f"{p['intern_swpf_mabK']:.2f}",
                    f"{pr['0'][0]:.3f}", f"{pr['0'][2]:.4f}", f"{pr['0'][3]:.4f}",
                    f"{pr['1040'][0]:.3f}", f"{pr['1040'][2]:.4f}", f"{pr['1040'][3]:.4f}",
                    f"{pr['2096'][0]:.3f}", f"{pr['2096'][2]:.4f}", f"{pr['2096'][3]:.4f}",
                    f"{med_r:.4f}",
                ]
                f.write("\t".join(row) + "\n")

# ---------- 3. Sub-Census 4C (#5270) 3-way complex template census ----------
def build_4c(stock_totals):
    sys.path.insert(0, f"{STAGE}/scripts")
    import summarize_0c
    hdr = [
        "corpus", "stock_complex_Mcyc", "stock_complex_pct", "total_compile_tmpl_calls",
        "batch_hits", "clean_compiles", "complex_compiles", "distinct_complex_keys",
        "batch_saved_unit1_keys",
        "U1_comp", "U2_comp", "U3_7_comp", "Uge8_comp",
        "U1_tsc_pct", "U2_tsc_pct", "U3_7_tsc_pct", "Uge8_tsc_pct",
        "rej_NESTED_FUNC_comp", "rej_NESTED_FUNC_tsc_pct",
        "rej_HAS_PASTE_comp", "rej_HAS_PASTE_tsc_pct",
        "rej_OUTER_SINGLE_comp", "rej_OUTER_SINGLE_tsc_pct",
        "rej_NESTED_OBJ_UNCACHED_comp", "rej_NESTED_OBJ_UNCACHED_tsc_pct",
        "nested_scans", "nested_zmm_iters", "nested_param_hits", "nested_scan_tsc_pct",
        "total_compile_tsc",
        "oneshot_matched_n", "oneshot_C_med", "oneshot_C_mean", "oneshot_E1_mean",
        "oneshot_s_med", "oneshot_s_mean", "oneshot_s_over_C_mean", "oneshot_s_over_C_med"
    ]
    with open(f"{OUT_DIR}/summary_4c_complex_tmpl.tsv", "w") as f:
        f.write("\t".join(hdr) + "\n")
        for c in ["lua33", "musl1336", "sqlite3", "raddbg"]:
            p1 = f"{STAGE}/results/4c/pass1_{c}.tsv"
            p2 = f"{STAGE}/results/4c/pass2_{c}.tsv"
            r = summarize_0c.summarize_4c_tsv(p1, p2)
            # Re-read entries for tsc by U and reject
            entries, ehdr, sec = [], None, None
            for l in open(p1):
                l = l.rstrip("\n")
                if l.startswith("# "): sec = l[2:].strip(); ehdr = None; continue
                if sec == "COMPLEX_ENTRIES":
                    if ehdr is None: ehdr = l.split("\t")
                    else:
                        cols = l.split("\t")
                        if len(cols) == len(ehdr): entries.append(dict(zip(ehdr, cols)))
            u_tsc = collections.defaultdict(int)
            rej_tsc = collections.defaultdict(int)
            rej_comp = collections.defaultdict(int)
            tot_tsc = max(1, r["compile_tsc"])
            for e in entries:
                cc = int(e["complex_compiles"])
                if cc == 0: continue
                u = int(e["uses_total"])
                b = "1" if u <= 1 else ("2" if u == 2 else ("3..7" if u <= 7 else ">=8"))
                ct = int(e["compile_tsc"])
                u_tsc[b] += ct
                rej_tsc[e["reject_reason"]] += ct
                rej_comp[e["reject_reason"]] += cc
            Cs = [x[1] for x in r["oneshot_pairs"]]
            E1s = [x[2] for x in r["oneshot_pairs"]]
            ss = [x[3] for x in r["oneshot_pairs"]]
            cu = stock_totals[c]["cycles_u"]
            cpct = stock_totals[c]["sym_pct"].get("wf_pp_compile_tmpl_complex_cold", 0.0)
            cmcyc = cu * cpct / 100.0 / 1e6
            sm = r["summary"]
            row = [
                c, f"{cmcyc:.3f}", f"{cpct:.2f}", str(sm["total_compile_tmpl_calls"]),
                str(sm["total_batch_hits"]), str(sm["total_clean_compiles"]),
                str(r["n_comp"]), str(r["n_keys"]), str(r["batch_saved_unit1_keys"]),
                str(r["buckets_comp"]["1"]), str(r["buckets_comp"]["2"]),
                str(r["buckets_comp"]["3..7"]), str(r["buckets_comp"][">=8"]),
                f"{100.0*u_tsc['1']/tot_tsc:.1f}", f"{100.0*u_tsc['2']/tot_tsc:.1f}",
                f"{100.0*u_tsc['3..7']/tot_tsc:.1f}", f"{100.0*u_tsc['>=8']/tot_tsc:.1f}",
                str(rej_comp["NESTED_FUNC"]), f"{100.0*rej_tsc['NESTED_FUNC']/tot_tsc:.1f}",
                str(rej_comp["HAS_PASTE"]), f"{100.0*rej_tsc['HAS_PASTE']/tot_tsc:.1f}",
                str(rej_comp["OUTER_MAC_SINGLE"]), f"{100.0*rej_tsc['OUTER_MAC_SINGLE']/tot_tsc:.1f}",
                str(rej_comp["NESTED_OBJ_UNCACHED"]), f"{100.0*rej_tsc['NESTED_OBJ_UNCACHED']/tot_tsc:.1f}",
                str(r["nested_scans"]), str(r["nested_iters"]), str(r["nested_phits"]),
                f"{100.0*r['nested_tsc']/tot_tsc:.2f}", str(r["compile_tsc"]),
                str(len(r["oneshot_pairs"])),
                f"{statistics.median(Cs):.0f}", f"{statistics.mean(Cs):.0f}", f"{statistics.mean(E1s):.0f}",
                f"{statistics.median(ss):.0f}", f"{statistics.mean(ss):.0f}",
                f"{sum(ss)/max(1,sum(Cs)):.3f}", f"{statistics.median(ss)/max(1,statistics.median(Cs)):.3f}",
            ]
            f.write("\t".join(row) + "\n")

# ---------- 4. Sub-Census 4D (#5274) 7-corpus cold-call escape reason census ----------
def build_4d(stock_totals):
    sys.path.insert(0, f"{STAGE}/scripts")
    import summarize_0c
    hdr = [
        "corpus", "stock_full_cold_Mcyc", "stock_scan_slow_Mcyc", "stock_slow_cold_Mcyc", "stock_cold_call_sum_Mcyc",
        "direct_hot_total", "direct_hot_fast", "slow_cold_entered", "slow_lane1_var_leaf", "slow_lane2_st_fp_leaf",
        "full_cold_total", "full_slow_direct", "full_slow_indirect", "full_postfix_indirect",
        "scan_args_slow_calls",
        "marg_ST_LE16_GP", "marg_ST_GT16_X87", "marg_SSE_ARG", "marg_SSE_RET", "marg_BOOL",
        "marg_GT6_GP", "marg_VARIADIC", "marg_INDIRECT", "marg_SRET_GT16", "marg_NONLEAF_ARG", "marg_BUILTIN",
        "cov_gp_st", "cov_gp_st_pct", "cov_gp_st_sse", "cov_gp_st_sse_pct",
        "cov_gp_st_sse_bool", "cov_gp_st_sse_bool_pct", "cov_indirect", "cov_indirect_pct", "cov_variadic", "cov_variadic_pct",
        "top1_combo", "top1_calls", "top2_combo", "top2_calls", "top3_combo", "top3_calls"
    ]
    with open(f"{OUT_DIR}/summary_4d_cold_calls.tsv", "w") as f:
        f.write("\t".join(hdr) + "\n")
        for c in ["raddbg", "radbin", "lnk", "sqlite3", "shell", "lua33", "musl1336"]:
            r = summarize_0c.summarize_4d_tsv(f"{STAGE}/results/4d/census_4d_{c}.tsv")
            ov = r["ov"]
            ft = max(1, ov["full_cold_total"])
            marg = {m["reason"]: int(m["calls"]) for m in r["marg"]}
            cu = stock_totals[c]["cycles_u"]
            sp = stock_totals[c]["sym_pct"]
            m_full = cu * sp.get("wf_emit_call_full_cold", 0.0) / 100.0 / 1e6
            m_scan = cu * sp.get("wf_call_scan_args_slow_cold", 0.0) / 100.0 / 1e6
            m_slow = cu * sp.get("wf_expr_call_slow_cold", 0.0) / 100.0 / 1e6
            top = r["combos"]
            t1 = (top[0]["combo_name"], top[0]["calls"]) if len(top) > 0 else ("-", "0")
            t2 = (top[1]["combo_name"], top[1]["calls"]) if len(top) > 1 else ("-", "0")
            t3 = (top[2]["combo_name"], top[2]["calls"]) if len(top) > 2 else ("-", "0")
            cov = r["cov"]
            row = [
                c, f"{m_full:.3f}", f"{m_scan:.3f}", f"{m_slow:.3f}", f"{m_full+m_scan+m_slow:.3f}",
                str(ov["direct_hot_total"]), str(ov["direct_hot_fast"]), str(ov["slow_cold_entered"]),
                str(ov["slow_lane1_var_leaf"]), str(ov["slow_lane2_st_fp_leaf"]),
                str(ov["full_cold_total"]), str(ov["full_entry_slow_direct"]),
                str(ov["full_entry_slow_indirect"]), str(ov["full_entry_postfix_indirect"]),
                str(ov["scan_args_slow_calls"]),
                str(marg["ST_LE16_GP"]), str(marg["ST_GT16_X87_I128"]), str(marg["SSE_ARG"]),
                str(marg["SSE_RET"]), str(marg["BOOL"]), str(marg["GT6_GP"]),
                str(marg["VARIADIC"]), str(marg["INDIRECT"]), str(marg["SRET_GT16_X87_I128"]),
                str(marg["NONLEAF_ARG"]), str(marg["BUILTIN"]),
                str(cov["cov_direct_gp_struct_only"]), f"{100.0*cov['cov_direct_gp_struct_only']/ft:.1f}",
                str(cov["cov_direct_gp_struct_plus_sse"]), f"{100.0*cov['cov_direct_gp_struct_plus_sse']/ft:.1f}",
                str(cov["cov_direct_gp_struct_plus_sse_bool"]), f"{100.0*cov['cov_direct_gp_struct_plus_sse_bool']/ft:.1f}",
                str(cov["cov_indirect_all"]), f"{100.0*cov['cov_indirect_all']/ft:.1f}",
                str(cov["cov_variadic_all"]), f"{100.0*cov['cov_variadic_all']/ft:.1f}",
                t1[0], t1[1], t2[0], t2[1], t3[0], t3[1]
            ]
            f.write("\t".join(row) + "\n")

if __name__ == "__main__":
    ensure_dir(OUT_DIR)
    st = build_stock_7corpus()
    build_4a(st)
    build_4b()
    build_4c(st)
    build_4d(st)
    print("ALL 6 SUMMARY TSVs GENERATED SUCCESSFULLY ->", OUT_DIR)
