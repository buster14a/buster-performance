#!/usr/bin/env python3
"""Parse all raw outputs from Parts A1, A2, B, C into clean summary TSVs & verify hygiene."""
import os, sys, json, glob, statistics

OUT = sys.argv[1]
SUM = sys.argv[2]
os.makedirs(SUM, exist_ok=True)

ALL7 = ["sqlite3", "shell", "lua33", "musl1336", "radbin", "lnk", "raddbg"]
SIX  = ["sqlite3", "raddbg", "radbin", "lnk", "lua33", "musl1336"]
RAD3 = ["raddbg", "radbin", "lnk"]

def parse_pair_raw(raw_path):
    data = {}
    for line in open(raw_path):
        line = line.strip()
        if not line or line.startswith("first ") or line.startswith("warmup "):
            continue
        kv = {}
        for tok in line.split():
            if "=" in tok:
                k, v = tok.split("=", 1)
                kv[k] = v
        if "label" not in kv or "wall_ns" not in kv or "state" not in kv:
            continue
        lbl, st, ns = kv["label"], kv["state"], int(kv["wall_ns"])
        data.setdefault(lbl, {"self": [], "other": []})
        if st in ("self", "other"):
            data[lbl][st].append(ns)
    return data

def parse_perf_json(path):
    res = {}
    if not os.path.exists(path):
        return res
    for line in open(path):
        line = line.strip()
        if not line:
            continue
        try:
            d = json.loads(line)
        except Exception:
            continue
        ev = d.get("event", "")
        if not ev:
            continue
        try:
            val = float(d.get("counter-value", "nan"))
        except Exception:
            continue
        rp = float(d.get("pcnt-running", 100.0))
        res[ev] = (val, rp)
    return res

def parse_perf_stages(path):
    res = {}
    if not os.path.exists(path):
        return res
    cur_pass = 0
    for line in open(path):
        s = line.strip()
        if s.startswith("Pass 1"):
            cur_pass = 1; continue
        elif s.startswith("Pass 2"):
            cur_pass = 2; continue
        elif s.startswith("Pass 3"):
            cur_pass = 3; continue
        parts = s.split()
        if not parts:
            continue
        st = parts[0]
        if st in ("READ", "LEX", "INTERN", "PP", "STRUCT", "FILE_SCOPE", "FUNC_BODY", "ENCODE", "ELF_WRITE", "SUM_STAGES"):
            d = res.setdefault(st, {})
            try:
                if cur_pass == 1 and len(parts) >= 6:
                    d["cyc_M"] = float(parts[1])
                    d["ins_M"] = float(parts[2])
                    d["ipc"] = float(parts[3])
                    d["br_M"] = float(parts[4])
                    d["bmiss_K"] = float(parts[5])
                elif cur_pass == 2 and len(parts) >= 5:
                    d["l1d_ld_M"] = float(parts[1])
                    d["l1d_ms_K"] = float(parts[2])
                    d["l1i_ms_K"] = float(parts[3])
                    d["dtlb_ms_K"] = float(parts[4])
                elif cur_pass == 3 and len(parts) >= 5:
                    d["oc_miss_M"] = float(parts[1])
                    d["fe_noop_M"] = float(parts[2])
                    d["be_stal_M"] = float(parts[3])
                    d["retops_M"] = float(parts[4])
            except Exception:
                pass
    return res

def parse_kv_probe(path):
    res = {}
    cur = None
    if not os.path.exists(path):
        return res
    for line in open(path):
        line = line.strip()
        if line.startswith("=== CORPUS "):
            cur = line.split()[2]
        elif cur and (line.startswith("A2_PROBE ") or line.startswith("B_PROBE ") or line.startswith("C_PROBE ")):
            kv = {}
            for tok in line.split()[1:]:
                if "=" in tok:
                    k, v = tok.split("=", 1)
                    kv[k] = v
            res[cur] = kv
    return res

def parse_inline_attr(path):
    res = {}
    if not os.path.exists(path):
        return res
    lines = open(path).read().splitlines()
    if len(lines) < 2:
        return res
    hdr = lines[0].split("\t")
    for ln in lines[1:]:
        vals = ln.split("\t")
        if len(vals) == len(hdr):
            res[vals[0]] = dict(zip(hdr, vals))
    return res

def parse_krec_clear_page(path):
    """Return % of kernel cycles in clear_page_erms / clear_page_rep / clear_page*."""
    if not os.path.exists(path):
        return 0.0
    tot = 0.0
    for line in open(path):
        s = line.strip()
        if not s or s.startswith("#"):
            continue
        parts = s.split()
        if len(parts) >= 5 and parts[0].endswith("%"):
            sym = parts[-1]
            if "clear_page" in sym or "rep_stos" in sym:
                try:
                    tot += float(parts[0].rstrip("%"))
                except Exception:
                    pass
    return tot

def parse_cg_struct(path):
    """Parse cg_<c>_struct_callers.txt into dict of bucket -> sample_count, plus total."""
    res = {"total": 0, "tile_3985": 0, "emit_inline_main": 0, "emit_inline_tail": 0, "other_struct": 0}
    if not os.path.exists(path):
        return res
    for line in open(path):
        parts = line.strip().split("\t", 1)
        if len(parts) != 2:
            continue
        if parts[0] == "TOTAL_SAMPLES":
            res["total"] = int(parts[1])
            continue
        cnt = int(parts[0])
        desc = parts[1]
        is_tail = desc.startswith("tail <- ")
        if "wf_compile_memory" in desc:
            res["tile_3985"] += cnt
        elif "wf_emit_referenced_inlines_cold" in desc:
            if is_tail:
                res["emit_inline_tail"] += cnt
            else:
                res["emit_inline_main"] += cnt
        else:
            res["other_struct"] += cnt
    return res

# ---- 1. Part A1 ----
a1_dir = os.path.join(OUT, "part_a1")
if os.path.isdir(a1_dir):
    variants = ["stock", "m2048", "m1024", "m512", "m256"]
    pads = [0, 1040, 2096]
    rows = []
    for c in SIX:
        per_v_ratios = {v: [] for v in variants}
        per_v_ms = {v: [] for v in variants}
        for pad in pads:
            rp = os.path.join(a1_dir, f"pair_{c}_p{pad}.raw")
            if not os.path.exists(rp):
                continue
            d = parse_pair_raw(rp)
            st_med = statistics.median(d["stock"]["self"]) if "stock" in d and d["stock"]["self"] else 0.0
            for v in variants:
                if v in d and d[v]["self"]:
                    med = statistics.median(d[v]["self"])
                    ratio = med / st_med if st_med > 0 else 0.0
                    per_v_ratios[v].append(ratio)
                    per_v_ms[v].append(med / 1e6)
        for v in variants:
            if not per_v_ms[v]:
                continue
            ms_list = per_v_ms[v]
            rat_list = per_v_ratios[v]
            med_ms = statistics.median(ms_list)
            med_rat = statistics.median(rat_list)
            spd_pct = (1.0 - med_rat) * 100.0
            rows.append([
                c, v,
                *(f"{ms_list[i]:.3f}" if i < len(ms_list) else "-" for i in range(3)),
                f"{med_ms:.3f}",
                *(f"{rat_list[i]:.4f}" if i < len(rat_list) else "-" for i in range(3)),
                f"{med_rat:.4f}", f"{spd_pct:+.2f}%",
            ])
    with open(os.path.join(SUM, "summary_a1_mops_pair.tsv"), "w") as f:
        f.write("\t".join(["corpus", "variant", "p0_ms", "p1040_ms", "p2096_ms", "med3_ms",
                           "p0_ratio", "p1040_ratio", "p2096_ratio", "med3_ratio", "speedup_vs_stock"]) + "\n")
        for r in rows:
            f.write("\t".join(r) + "\n")

    pmc_rows = []
    min_rp = 100.0
    for c in SIX:
        for v in variants:
            pj = parse_perf_json(os.path.join(a1_dir, f"pmc_{v}_{c}.json"))
            st = parse_perf_stages(os.path.join(a1_dir, f"stages_{v}_{c}.txt"))
            if not pj and not st:
                continue
            def g(ev):
                global min_rp
                for k, (val, rp) in pj.items():
                    if ev in k:
                        if rp < min_rp: min_rp = rp
                        return val
                return 0.0
            cyc = g("cycles:u") / 1e6
            ins = g("instructions:u") / 1e6
            l1m = g("L1-dcache-load-misses") / 1e3
            l2m = g("event=0x64") / 1e3
            fb = st.get("FUNC_BODY", {})
            en = st.get("ENCODE", {})
            tot = st.get("SUM_STAGES", {})
            pmc_rows.append([
                c, v, f"{cyc:.3f}", f"{ins:.3f}", f"{l1m:.2f}", f"{l2m:.2f}",
                f"{fb.get('cyc_M', 0.0):.3f}", f"{fb.get('l1d_ms_K', 0.0):.2f}", f"{fb.get('l1i_ms_K', 0.0):.2f}", f"{fb.get('oc_miss_M', 0.0):.3f}",
                f"{en.get('cyc_M', 0.0):.3f}", f"{en.get('l1d_ms_K', 0.0):.2f}", f"{en.get('oc_miss_M', 0.0):.3f}",
                f"{tot.get('cyc_M', 0.0):.3f}"
            ])
    with open(os.path.join(SUM, "summary_a1_mops_stages_pmc.tsv"), "w") as f:
        f.write("\t".join(["corpus", "variant", "pmc_cyc_u_M", "pmc_ins_u_M", "pmc_L1D_miss_K", "pmc_L2DC_miss_K",
                           "stg_FB_cyc_M", "stg_FB_L1D_K", "stg_FB_L1I_K", "stg_FB_OC_M",
                           "stg_ENC_cyc_M", "stg_ENC_L1D_K", "stg_ENC_OC_M", "stg_SUM_cyc_M"]) + "\n")
        for r in pmc_rows:
            f.write("\t".join(r) + "\n")
    print(f"A1 parsed (min_running_pct={min_rp:.2f}%)")

# ---- 2. Part A2 (member_l1) ----
inl_attr = parse_inline_attr(os.path.join(OUT, "stock_perf", "inline_attribution.tsv"))
a2_probe = parse_kv_probe(os.path.join(OUT, "part_a2", "a2_probe_all7.txt"))
if a2_probe:
    with open(os.path.join(SUM, "summary_a2_member_l1.tsv"), "w") as f:
        f.write("\t".join([
            "corpus", "lookups_hot", "lookups_fi", "total_lookups",
            "stock_hits_hot", "stock_misses_hot", "stock_hit_pct_hot",
            "miss_lazy_mat", "miss_post_reset_comp", "miss_conflict_ins", "miss_conflict_lu", "conflict_frac_of_misses_pct",
            "bij8_dm4096_misses_hot", "bij8_miss_red_pct", "over_512k_puts",
            "sim_2w16B_1024_misses_hot", "sim_2w16B_miss_red_pct",
            "sim_2w8B_2048_misses_hot", "sim_2w8B_miss_red_pct",
            "sim_4w64B_512_misses_hot", "sim_4w64B_miss_red_pct",
            "max_distinct_lu", "max_distinct_slots",
            "reset_calls", "reset_dirty_bits",
            "cyc_lookup_inline_M", "cyc_lookup_l2_M", "cyc_l1_put_M", "cyc_member_tot_M", "cyc_reset_ml1_M", "cyc_reset_l2_M"
        ]) + "\n")
        for c in ALL7:
            kv = a2_probe.get(c)
            if not kv: continue
            lh = int(kv["lookups_hot"]); lfi = int(kv["lookups_fi"]); tot = lh + lfi
            sh = int(kv["live_hits_hot"]); sm = int(kv["live_misses_hot"])
            hit_pct = 100.0 * sh / lh if lh > 0 else 0.0
            mlz = int(kv["miss_lazy_mat"]); mpr = int(kv["miss_post_reset_compulsory"])
            mci = int(kv["miss_conflict_after_insert"]); mcl = int(kv["miss_conflict_after_lookup"])
            sm_all = sm + int(kv["live_misses_fi"])
            cfrac = 100.0 * (mci + mcl) / sm_all if sm_all > 0 else 0.0
            bm = int(kv["sim_bij8_dm4096_misses_hot"])
            bred = 100.0 * (sm - bm) / sm if sm > 0 else 0.0
            w2_16 = int(kv["sim_2w_1024_misses_hot"])
            w2_16_red = 100.0 * (sm - w2_16) / sm if sm > 0 else 0.0
            w2_8 = int(kv["sim_2w_2048_bij8_misses_hot"])
            w2_8_red = 100.0 * (sm - w2_8) / sm if sm > 0 else 0.0
            w4 = int(kv["sim_4w_512_misses_hot"])
            w4_red = 100.0 * (sm - w4) / sm if sm > 0 else 0.0
            ia = inl_attr.get(c, {})
            c_lu = float(ia.get("member_lookup_inline_Mcyc", 0.0)) + float(ia.get("member_lookup_fi_Mcyc", 0.0))
            c_l2 = float(ia.get("member_lookup_l2_Mcyc", 0.0)) + float(ia.get("member_lookup_l2_fi_Mcyc", 0.0))
            c_put = float(ia.get("member_l1_put_Mcyc", 0.0))
            c_tot = c_lu + c_l2 + c_put
            c_rml1 = float(ia.get("reset_member_l1_Mcyc", 0.0))
            c_rl2 = float(ia.get("reset_members_l2_Mcyc", 0.0))
            f.write("\t".join([
                c, str(lh), str(lfi), str(tot),
                str(sh), str(sm), f"{hit_pct:.2f}%",
                str(mlz), str(mpr), str(mci), str(mcl), f"{cfrac:.2f}%",
                str(bm), f"{bred:+.2f}%", kv["over_512k_puts"],
                str(w2_16), f"{w2_16_red:+.2f}%",
                str(w2_8), f"{w2_8_red:+.2f}%",
                str(w4), f"{w4_red:+.2f}%",
                kv["max_distinct_lu"], kv["max_distinct_slots"],
                kv["reset_calls"], kv["reset_dirty_bits"],
                f"{c_lu:.4f}", f"{c_l2:.4f}", f"{c_put:.4f}", f"{c_tot:.4f}", f"{c_rml1:.4f}", f"{c_rl2:.4f}"
            ]) + "\n")
    print("A2 parsed")

# ---- 3. Part B (wf_structure_tile) ----
b_probe = parse_kv_probe(os.path.join(OUT, "part_b", "b_probe_all7.txt"))
if b_probe:
    with open(os.path.join(SUM, "summary_b_struct.tsv"), "w") as f:
        f.write("\t".join([
            "corpus", "is_unity", "stg_STRUCT_M", "perf_struct_self_M", "cg_tile3985_M", "cg_emit_inl_M",
            "calls_tile", "toks_tile", "consumed_tile",
            "toks_non_deferred", "toks_def_unemitted", "toks_def_emitted",
            "pct_tile_wasted_unem", "pct_tile_dup_emitted",
            "calls_20570_params", "toks_20570_params", "calls_20570_near", "calls_20612_far",
            "imm_funcs", "def_emitted_funcs", "def_unemitted_funcs", "total_emitted_funcs",
            "avg_tok_per_def_em", "def_med_tok", "def_p90_tok",
            "est_tile_wasted_M", "est_tile_dup_M", "est_gross_removable_M"
        ]) + "\n")
        for c in ALL7:
            kv = b_probe.get(c)
            if not kv: continue
            # stages
            stg_p = os.path.join(OUT, "part_a1", f"stages_stock_{c}.txt")
            if not os.path.exists(stg_p):
                stg_p = os.path.join(OUT, "part_b", f"stages_stock_{c}.txt")
            st = parse_perf_stages(stg_p)
            stg_s = st.get("STRUCT", {}).get("cyc_M", 0.0)
            ia = inl_attr.get(c, {})
            cu = float(ia.get("cycles_u_M", 0.0))
            self_s = float(ia.get("structure_tile_Mcyc", 0.0)) + float(ia.get("structure_tail_cold_Mcyc", 0.0))
            cg = parse_cg_struct(os.path.join(OUT, "stock_perf", f"cg_{c}_struct_callers.txt"))
            cg_tot = cg["total"]
            cg_3985_M = cu * cg["tile_3985"] / cg_tot if cg_tot > 0 else 0.0
            cg_inl_M  = cu * (cg["emit_inline_main"] + cg["emit_inline_tail"]) / cg_tot if cg_tot > 0 else 0.0

            toks_tile = int(kv["toks_tile"])
            cons_tile = int(kv["consumed_tile"])
            def_unem  = int(kv["def_unemitted_toks"])
            def_em    = int(kv["def_emitted_toks"])
            non_def   = max(0, toks_tile - def_unem - def_em)
            pct_unem  = 100.0 * def_unem / toks_tile if toks_tile > 0 else 0.0
            pct_dup   = 100.0 * def_em / toks_tile if toks_tile > 0 else 0.0
            imm_f = int(kv["imm_funcs"]); dem_f = int(kv["def_emitted_funcs"]); dun_f = int(kv["def_unemitted_funcs"])
            avg_dem = (def_em / dem_f) if dem_f > 0 else 0.0
            # Price tile structuring proportionally using cg_3985_M (or stg_s if cg missing)
            tile_base_M = cg_3985_M if cg_3985_M > 0 else stg_s
            wasted_M = tile_base_M * (def_unem / toks_tile) if toks_tile > 0 else 0.0
            dup_M    = tile_base_M * (def_em / toks_tile) if toks_tile > 0 else 0.0
            f.write("\t".join([
                c, kv["unity_units"], f"{stg_s:.3f}", f"{self_s:.4f}", f"{cg_3985_M:.4f}", f"{cg_inl_M:.4f}",
                kv["calls_tile"], str(toks_tile), str(cons_tile),
                str(non_def), str(def_unem), str(def_em),
                f"{pct_unem:.2f}%", f"{pct_dup:.2f}%",
                kv["calls_20570_params"], kv["toks_20570_params"], kv["calls_20570_near"], kv["calls_20612_far"],
                str(imm_f), str(dem_f), str(dun_f), str(imm_f + dem_f),
                f"{avg_dem:.1f}", kv["def_med"], kv["def_p90"],
                f"{wasted_M:.4f}", f"{dup_M:.4f}", f"{wasted_M + dup_M:.4f}"
            ]) + "\n")
    print("B parsed")

# ---- 4. Part C (inl_data + #5304 + #5223 + hardware A/B) ----
c_probe = parse_kv_probe(os.path.join(OUT, "part_c", "c_probe_all7.txt"))
if c_probe:
    with open(os.path.join(SUM, "summary_c_inl_data.tsv"), "w") as f:
        f.write("\t".join([
            "corpus", "is_unity", "alloc_bytes", "span_used_5B", "written_exact_B",
            "stored_toks", "emitted_toks", "unemitted_toks", "read_pct_stored", "read_pct_span",
            "memcpy_store_B", "memcpy_copyback_B",
            "defs_total", "defs_le64", "defs_le64_pct", "defs_pad_ge_body", "align_gap_slots", "guard64_slots",
            "stock_data_MB", "dense_5304_data_MB", "a16g4_5304_data_MB", "data_bytes_saved_pct",
            "mc_data_thp_nz", "mc_kind_thp_nz", "mc_tot_4k", "smaps_tot_thp_MB", "vmhwm_MB",
            "tiles_total", "ret_gt0_tiles", "ret_gt0_MB", "ret_ge50_tiles", "ret_ge50_MB", "ret_ge75_tiles", "ret_ge75_MB"
        ]) + "\n")
        for c in ALL7:
            kv = c_probe.get(c)
            if not kv: continue
            cap = int(kv["inl_tok_cap_max"])
            used_max = int(kv["inl_tok_used_max"])
            used_sum = int(kv["inl_tok_used_sum"])
            st_t = int(kv["stored_toks"]); em_t = int(kv["emitted_toks"]); un_t = int(kv["unemitted_toks"])
            w_ex = int(kv["memcpy_st_k_b"]) + int(kv["memcpy_st_d_b"]) + int(kv["memset_pad_b"])
            rp_st = 100.0 * em_t / st_t if st_t > 0 else 0.0
            rp_sp = 100.0 * em_t / used_sum if used_sum > 0 else 0.0
            dtot = int(kv["defs_total"]); dle64 = int(kv["defs_le64"])
            le64_pct = 100.0 * dle64 / dtot if dtot > 0 else 0.0
            st_d_mb = int(kv["max_stock_toks"]) * 4.0 / 1e6
            dn_d_mb = int(kv["max_dense_d_toks"]) * 4.0 / 1e6
            a16_d_mb = int(kv["max_a16g4_d_toks"]) * 4.0 / 1e6
            saved_pct = 100.0 * (st_d_mb - a16_d_mb) / st_d_mb if st_d_mb > 0 else 0.0
            f.write("\t".join([
                c, kv["unity_units"], str(cap * 5), str(used_max * 5), str(w_ex),
                str(st_t), str(em_t), str(un_t), f"{rp_st:.2f}%", f"{rp_sp:.2f}%",
                str(int(kv["memcpy_st_k_b"]) + int(kv["memcpy_st_d_b"])),
                str(int(kv["memcpy_cb_k_b"]) + int(kv["memcpy_cb_d_b"])),
                str(dtot), str(dle64), f"{le64_pct:.2f}%", kv["defs_pad_ge_body"],
                kv["align_gap_slots"], kv["guard64_slots"],
                f"{st_d_mb:.3f}", f"{dn_d_mb:.3f}", f"{a16_d_mb:.3f}", f"{saved_pct:.2f}%",
                kv["mc_data_thp_nz"], kv["mc_kind_thp_nz"], kv["mc_tot_4k"],
                f"{int(kv['smaps_tot_thp_kb'])/1024.0:.2f}", f"{int(kv['vmhwm_kb'])/1024.0:.2f}",
                kv["tiles_total"], kv["max_ret_gt0_t"], f"{int(kv['max_ret_gt0_b'])/1e6:.3f}",
                kv["max_ret_ge50_t"], f"{int(kv['max_ret_ge50_b'])/1e6:.3f}",
                kv["max_ret_ge75_t"], f"{int(kv['max_ret_ge75_b'])/1e6:.3f}"
            ]) + "\n")

c_dir = os.path.join(OUT, "part_c")
if os.path.isdir(c_dir):
    cvars = ["stock", "c_5304", "c_4k", "c_5304_4k"]
    with open(os.path.join(SUM, "summary_c_5304_hw_ab.tsv"), "w") as f:
        f.write("\t".join([
            "corpus", "variant", "p0_ms", "p1040_ms", "p2096_ms", "med3_ms", "med3_ratio", "speedup",
            "cyc_u_M", "cyc_k_M", "cyc_tot_M", "clear_page_pct_k", "clear_page_M",
            "minor_faults", "dTLB_miss_K", "thp_fault_alloc_per_run"
        ]) + "\n")
        for c in RAD3:
            per_v_ms = {v: [] for v in cvars}
            per_v_rat = {v: [] for v in cvars}
            for pad in [0, 1040, 2096]:
                rp = os.path.join(c_dir, f"pair_{c}_p{pad}.raw")
                if not os.path.exists(rp): continue
                d = parse_pair_raw(rp)
                st_m = statistics.median(d["stock"]["self"]) if "stock" in d and d["stock"]["self"] else 0.0
                for v in cvars:
                    if v in d and d[v]["self"]:
                        m = statistics.median(d[v]["self"])
                        per_v_ms[v].append(m / 1e6)
                        per_v_rat[v].append(m / st_m if st_m > 0 else 0.0)
            for v in cvars:
                pj = parse_perf_json(os.path.join(c_dir, f"pmc_{v}_{c}.json"))
                if not pj and not per_v_ms[v]: continue
                def gc(ev):
                    for k, (val, rp) in pj.items():
                        if ev in k: return val
                    return 0.0
                cu = gc("cycles:u") / 1e6
                ck = gc("cycles:k") / 1e6
                flt = gc("minor-faults")
                dtlb = gc("dTLB-load-misses") / 1e3
                cp_pct = parse_krec_clear_page(os.path.join(c_dir, f"krec_{v}_{c}_report.txt"))
                cp_M = ck * cp_pct / 100.0
                thp_p = os.path.join(c_dir, f"thp_{v}_{c}.txt")
                thp_pr = "-"
                if os.path.exists(thp_p):
                    for tok in open(thp_p).read().split():
                        if tok.startswith("per_run="): thp_pr = tok.split("=")[1]
                ms_l = per_v_ms[v]; rt_l = per_v_rat[v]
                med_ms = statistics.median(ms_l) if ms_l else 0.0
                med_rt = statistics.median(rt_l) if rt_l else 0.0
                spd = (1.0 - med_rt) * 100.0 if med_rt > 0 else 0.0
                f.write("\t".join([
                    c, v,
                    *(f"{ms_l[i]:.3f}" if i < len(ms_l) else "-" for i in range(3)),
                    f"{med_ms:.3f}", f"{med_rt:.4f}", f"{spd:+.2f}%",
                    f"{cu:.3f}", f"{ck:.3f}", f"{cu + ck:.3f}", f"{cp_pct:.2f}%", f"{cp_M:.3f}",
                    f"{flt:.0f}", f"{dtlb:.2f}", thp_pr
                ]) + "\n")

    # Also parse c_5304_ng (full kind-guard removal + packed inl_data) if present
    if os.path.exists(os.path.join(c_dir, "pairng_raddbg_p0.raw")):
        ngvars = ["stock", "c_5304", "c_5304_ng"]
        with open(os.path.join(SUM, "summary_c_5304_ng_hw_ab.tsv"), "w") as f:
            f.write("\t".join([
                "corpus", "variant", "p0_ms", "p1040_ms", "p2096_ms", "med3_ms", "med3_ratio", "speedup",
                "cyc_u_M", "cyc_k_M", "cyc_tot_M", "clear_page_pct_k", "clear_page_M",
                "minor_faults", "dTLB_miss_K", "thp_fault_alloc_per_run"
            ]) + "\n")
            for c in RAD3:
                per_v_ms = {v: [] for v in ngvars}
                per_v_rat = {v: [] for v in ngvars}
                for pad in [0, 1040, 2096]:
                    rp = os.path.join(c_dir, f"pairng_{c}_p{pad}.raw")
                    if not os.path.exists(rp): continue
                    d = parse_pair_raw(rp)
                    st_m = statistics.median(d["stock"]["self"]) if "stock" in d and d["stock"]["self"] else 0.0
                    for v in ngvars:
                        if v in d and d[v]["self"]:
                            m = statistics.median(d[v]["self"])
                            per_v_ms[v].append(m / 1e6)
                            per_v_rat[v].append(m / st_m if st_m > 0 else 0.0)
                for v in ngvars:
                    pj = parse_perf_json(os.path.join(c_dir, f"pmc_{v}_{c}.json"))
                    if not pj and not per_v_ms[v]: continue
                    def gng(ev):
                        for k, (val, rp) in pj.items():
                            if ev in k: return val
                        return 0.0
                    cu = gng("cycles:u") / 1e6
                    ck = gng("cycles:k") / 1e6
                    flt = gng("minor-faults")
                    dtlb = gng("dTLB-load-misses") / 1e3
                    cp_pct = parse_krec_clear_page(os.path.join(c_dir, f"krec_{v}_{c}_report.txt"))
                    cp_M = ck * cp_pct / 100.0
                    thp_p = os.path.join(c_dir, f"thp_{v}_{c}.txt")
                    thp_pr = "-"
                    if os.path.exists(thp_p):
                        for tok in open(thp_p).read().split():
                            if tok.startswith("per_run="): thp_pr = tok.split("=")[1]
                    ms_l = per_v_ms[v]; rt_l = per_v_rat[v]
                    med_ms = statistics.median(ms_l) if ms_l else 0.0
                    med_rt = statistics.median(rt_l) if rt_l else 0.0
                    spd = (1.0 - med_rt) * 100.0 if med_rt > 0 else 0.0
                    f.write("\t".join([
                        c, v,
                        *(f"{ms_l[i]:.3f}" if i < len(ms_l) else "-" for i in range(3)),
                        f"{med_ms:.3f}", f"{med_rt:.4f}", f"{spd:+.2f}%",
                        f"{cu:.3f}", f"{ck:.3f}", f"{cu + ck:.3f}", f"{cp_pct:.2f}%", f"{cp_M:.3f}",
                        f"{flt:.0f}", f"{dtlb:.2f}", thp_pr
                    ]) + "\n")
    print("C parsed")
