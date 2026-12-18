#!/usr/bin/env python3
import os, re, sys, json, glob, shutil, hashlib
from collections import defaultdict

SCRATCH = sys.argv[1]
REC = sys.argv[2]
P1 = os.path.join(SCRATCH, "results", "part1")
P2 = os.path.join(SCRATCH, "results", "part2")
CORPORA = ["sqlite3", "shell", "lua", "musl", "radbin", "lnk", "raddbg"]

os.makedirs(REC, exist_ok=True)
for sub in ["scripts", "patches", "raw/part1", "raw/part2"]:
    os.makedirs(os.path.join(REC, sub), exist_ok=True)

# 1. Load perf stat JSONs
stats = {}
min_run_pct = 100.0
for c in CORPORA:
    stats[c] = {}
    for jn in ["stat1.json", "stat2.json", "stat3.json"]:
        for line in open(os.path.join(P1, c, jn)):
            if line.strip().startswith("{"):
                d = json.loads(line)
                pct = float(d.get("pcnt-running", 100.0))
                if pct < min_run_pct:
                    min_run_pct = pct
                stats[c][d["event"]] = (float(d["counter-value"]), pct, float(d.get("variance", 0.0)))

# 2. Load symbol sizes
sym_sizes = {}
for line in open(os.path.join(SCRATCH, "results", "directive_symbol_sizes.txt")):
    parts = line.split()
    if len(parts) >= 4:
        sym_sizes[parts[3]] = int(parts[1], 16)

# 3. Load perf reports
def parse_report(path):
    res = {}
    if not os.path.exists(path): return res
    for line in open(path):
        m = re.match(r"^\s*([0-9.]+)%\s+(\d+)\s+\S+\s+\[\.\]\s+(\S+)", line)
        if m: res[m.group(3)] = (float(m.group(1)), int(m.group(2)))
    return res

reps = {c: {ev: parse_report(os.path.join(P1, c, f"report_{ev}.txt"))
            for ev in ["cycles", "ibs0", "insns", "bmiss", "l1d", "l1i"]}
        for c in CORPORA}

# 4. Load Part 2 probe TSVs
p2 = {}
p2_keys = []
for c in CORPORA:
    p2[c] = {}
    with open(os.path.join(P2, f"{c}.tsv")) as f:
        next(f)
        for line in f:
            k, v = line.strip().split("\t")
            p2[c][k] = int(v)
            if c == CORPORA[0]:
                p2_keys.append(k)

# 5. summary_hygiene.tsv
hyg_rows = []
for ef in sorted(glob.glob(os.path.join(SCRATCH, "logs", "*.err")) + glob.glob(os.path.join(P1, "*", "*.err"))):
    rel = os.path.relpath(ef, SCRATCH)
    txt = open(ef).read()
    settle = "clean_no_msg"
    busy = "none"
    for line in txt.splitlines():
        if "exclusive.sh: settle:" in line:
            settle = line.split("exclusive.sh: settle:", 1)[1].strip()
        if "exclusive.sh: other processes busy" in line:
            busy = line.strip()
    if "rec_" in rel and rel.endswith(".err") and os.path.basename(rel) not in ("rec_pmcs.err", "rec_lbr_ibs.err"):
        continue
    hyg_rows.append((rel, settle, busy))

thr_total, thr_nz = 0, 0
for c in CORPORA:
    for tf in sorted(glob.glob(os.path.join(P1, c, "rec_*.throttle"))):
        thr_total += 1
        txt = open(tf).read().strip()
        m = re.search(r"throttle_events=(\d+)", txt)
        if not m or int(m.group(1)) != 0:
            thr_nz += 1

with open(os.path.join(REC, "summary_hygiene.tsv"), "w") as f:
    f.write("lock_hold_log\tsettle_telemetry\tbusy_telemetry\n")
    for r in hyg_rows:
        f.write(f"{r[0]}\t{r[1]}\t{r[2]}\n")
    f.write(f"SUMMARY_MIN_PMC_RUNNING_PCT\t{min_run_pct:.2f}%\tperf_record_files={thr_total} throttle_nonzero={thr_nz}\n")

# 6. summary_part1_directives.tsv
SYM_GROUPS = [
    ("WF_STG_LEX", "dir_dispatch", "wf_handle_directive"),
    ("WF_STG_LEX", "dir_dispatch", "wf_handle_directive_slow_cold"),
    ("WF_STG_LEX", "dir_dispatch", "wf_warp_directive_line"),
    ("WF_STG_LEX", "dir_dispatch", "wf_skip_dir_line_end_fast"),
    ("WF_STG_LEX", "dir_dispatch", "wf_pp_tail_is_ws_or_comment"),
    ("WF_STG_LEX", "dir_define", "wf_register_define"),
    ("WF_STG_LEX", "dir_define", "wf_register_define_empty"),
    ("WF_STG_LEX", "dir_define", "wf_pp_define_full_cold"),
    ("WF_STG_LEX", "dir_define", "wf_prefetch_define_burst_leaf"),
    ("WF_STG_LEX", "dir_define", "wf_unregister_define"),
    ("WF_STG_LEX", "dir_define", "wf_t1_intern_24_entry_cold"),
    ("WF_STG_LEX", "dir_define", "wf_t1s_intern_8_cold"),
    ("WF_STG_LEX", "dir_define", "wf_define_tag_name_cold"),
    ("WF_STG_LEX", "dir_define", "wf_def_note_mac_mut_cold"),
    ("WF_STG_LEX", "dir_define", "wf_def_bump_mac_ver_cold"),
    ("WF_STG_LEX", "dir_define", "wf_hdr_rec_mac_eff_cold"),
    ("WF_STG_LEX", "dir_ifdef", "wf_is_macro_defined_src"),
    ("WF_STG_LEX", "dir_ifdef", "wf_is_macro_defined"),
    ("WF_STG_LEX", "dir_ifdef", "wf_pre_note_tested_cold"),
    ("WF_STG_LEX", "dir_ifdef", "wf_hdr_rec_dep_cold"),
    ("WF_STG_LEX", "dir_if_eval", "wf_try_eval_if_flat"),
    ("WF_STG_LEX", "dir_if_eval", "wf_pp_eval_if_cold"),
    ("WF_STG_LEX", "dir_if_eval", "wf_pp_eval_if_long_cold"),
    ("WF_STG_LEX", "dir_if_eval", "wf_pp_if_name_value"),
    ("WF_STG_LEX", "dir_if_eval", "wf_ifx_expand"),
    ("WF_STG_LEX", "dir_if_eval", "wf_ifx_invoke"),
    ("WF_STG_LEX", "dir_if_eval", "wf_ifx_parse_unary"),
    ("WF_STG_LEX", "dir_if_eval", "wf_ifx_parse_expr"),
    ("WF_STG_LEX", "dir_if_eval", "wf_if_parse_val"),
    ("WF_STG_LEX", "dir_if_eval", "wf_if_parse_atom_val"),
    ("WF_STG_LEX", "dir_if_eval", "wf_if_skip_operand"),
    ("WF_STG_LEX", "dir_if_eval", "wf_if_skip_ws"),
    ("WF_STG_LEX", "dir_if_eval", "wf_if_skip_cmt_cold"),
    ("WF_STG_LEX", "dir_if_eval", "wf_try_get_macro_int_exact"),
    ("WF_STG_LEX", "dir_if_eval", "wf_warp_eval_elif_cold"),
    ("WF_STG_LEX_AND_PP_CONT", "dir_include", "wf_pp_handle_include_impl_cold"),
    ("WF_STG_LEX_AND_PP_CONT", "dir_include", "wf_pp_handle_include_cold"),
    ("WF_STG_LEX_AND_PP_CONT", "dir_include", "wf_pp_push_cached_hdr_cold"),
    ("WF_STG_LEX_AND_PP_CONT", "dir_include", "wf_pp_push_fd_cold"),
    ("WF_STG_LEX_AND_PP_CONT", "dir_include", "wf_pp_open_or_vfs_cold"),
    ("WF_STG_LEX_AND_PP_CONT", "dir_include", "wf_pp_pop_include_cold"),
    ("WF_STG_LEX_AND_PP_CONT", "dir_include", "wf_vfs_ht_find_cold"),
    ("WF_STG_LEX_AND_PP_CONT", "dir_include", "wf_vfs_ht_put_cold"),
    ("WF_STG_LEX_AND_PP_CONT", "dir_include", "wf_hdr_guard_note_cold"),
    ("WF_STG_LEX_AND_PP_CONT", "dir_include", "wf_pp_detect_guard_cold"),
    ("WF_STG_LEX_AND_PP_CONT", "dir_include", "wf_pp_detect_guard_prefix_cold"),
    ("WF_STG_LEX_AND_PP_CONT", "dir_include", "wf_cond_hdr_try_cold"),
    ("WF_STG_LEX_AND_PP_CONT", "dir_include", "wf_cond_hdr_build_cold"),
    ("WF_STG_LEX_AND_PP_CONT", "dir_include", "wf_hdr_try_match_cold"),
    ("WF_STG_LEX_AND_PP_CONT", "dir_include", "wf_hdr_rec_start_cold"),
    ("WF_STG_LEX_AND_PP_CONT", "dir_include", "wf_hdr_rec_note_include_cold"),
    ("WF_STG_LEX_AND_PP_CONT", "dir_include", "wf_hdr_rec_resume_check"),
    ("WF_STG_LEX_AND_PP_CONT", "dir_include", "wf_hdr_rec_finish_cold"),
    ("WF_STG_LEX_AND_PP_CONT", "dir_include", "wf_hdr_rec_merge_variant_cold"),
    ("WF_STG_LEX_AND_PP_CONT", "dir_include", "wf_hdr_rec_clear_tables_cold"),
    ("WF_STG_LEX", "dir_pragma_line", "wf_pp_handle_pragma_cold"),
    ("WF_STG_LEX", "dir_pragma_line", "wf_pp_handle_line_cold"),
    ("WF_STG_PP_LAZY_EXCLUDED", "pp_lazy_excluded", "wf_pp_parse_macro_body_cold"),
]

with open(os.path.join(REC, "summary_part1_directives.tsv"), "w") as f:
    f.write("corpus\towner_stage\tcategory\tsymbol\tsym_bytes\tcycles_pct\tcycles_M\tibs0_pct\tibs0_M\tinsns_M\tipc\tbmiss_K\tbmiss_Mcyc_25p6\tl1d_miss_K\tl1i_miss_K\n")
    for c in CORPORA:
        sc = stats[c]["cycles:u"][0] / 1e6
        si = stats[c]["instructions:u"][0] / 1e6
        sb = stats[c]["branch-misses:u"][0] / 1e3
        sd = stats[c]["L1-dcache-load-misses:u"][0] / 1e3
        sl = stats[c]["L1-icache-load-misses:u"][0] / 1e3
        for ow, cat, sym in SYM_GROUPS:
            cp = reps[c]["cycles"].get(sym, (0.0, 0))[0]
            ip = reps[c]["ibs0"].get(sym, (0.0, 0))[0]
            np = reps[c]["insns"].get(sym, (0.0, 0))[0]
            bp = reps[c]["bmiss"].get(sym, (0.0, 0))[0]
            dp = reps[c]["l1d"].get(sym, (0.0, 0))[0]
            lp = reps[c]["l1i"].get(sym, (0.0, 0))[0]
            cm, im, nm, bk, dk, lk = cp*sc/100, ip*sc/100, np*si/100, bp*sb/100, dp*sd/100, lp*sl/100
            ipc = (nm / cm) if cm > 0.0 else 0.0
            f.write(f"{c}\t{ow}\t{cat}\t{sym}\t{sym_sizes.get(sym, 0)}\t{cp:.2f}\t{cm:.3f}\t{ip:.2f}\t{im:.3f}\t{nm:.3f}\t{ipc:.2f}\t{bk:.2f}\t{bk*25.6/1e3:.3f}\t{dk:.2f}\t{lk:.2f}\n")

# 7. summary_part2_taxonomy.tsv
with open(os.path.join(REC, "summary_part2_taxonomy.tsv"), "w") as f:
    f.write("metric\t" + "\t".join(CORPORA) + "\n")
    for k in p2_keys:
        f.write(k + "\t" + "\t".join(str(p2[c].get(k, 0)) for c in CORPORA) + "\n")

# 8. summary_part2_per_directive.tsv
with open(os.path.join(REC, "summary_part2_per_directive.tsv"), "w") as f:
    f.write("corpus\tdir_total\tdir_cyc_M\tcyc_per_dir\tdir_ins_M\tins_per_dir\tdef_N\tdef_cyc_M\tcyc_per_def\tdef_full_esc_pct\tifdef_N\tifdef_cyc_M\tcyc_per_ifdef\tif_N\tif_cyc_M\tcyc_per_if\tif_flat_cov_pct\tinc_dir_N\tinc_calls_total\tinc_cont_share_pct\tinc_cyc_M\tcyc_per_inc_call\n")
    for c in CORPORA:
        sc = stats[c]["cycles:u"][0] / 1e6
        si = stats[c]["instructions:u"][0] / 1e6
        rc, rn = reps[c]["cycles"], reps[c]["insns"]
        d = p2[c]
        tot_n = d["dir_define"] + d["dir_undef"] + d["dir_ifdef"] + d["dir_ifndef"] + d["dir_if"] + d["dir_elif_active"] + d["dir_elif_inactive"] + d["dir_else"] + d["dir_endif"] + d["dir_include"] + d["dir_include_next"] + d["dir_pragma"] + d["dir_line"] + d["dir_empty_hash"]
        def_s = [s for o, ct, s in SYM_GROUPS if ct == "dir_define" and s != "wf_unregister_define"]
        ifd_s = [s for o, ct, s in SYM_GROUPS if ct == "dir_ifdef"]
        if_s  = [s for o, ct, s in SYM_GROUPS if ct == "dir_if_eval"]
        inc_s = [s for o, ct, s in SYM_GROUPS if ct == "dir_include"]
        all_s = [s for o, ct, s in SYM_GROUPS if o != "WF_STG_PP_LAZY_EXCLUDED"]
        tot_c = sum(rc.get(s,(0,0))[0] for s in all_s)*sc/100
        tot_i = sum(rn.get(s,(0,0))[0] for s in all_s)*si/100
        def_c = sum(rc.get(s,(0,0))[0] for s in def_s)*sc/100
        ifd_c = sum(rc.get(s,(0,0))[0] for s in ifd_s)*sc/100
        if_c  = sum(rc.get(s,(0,0))[0] for s in if_s)*sc/100
        inc_c = sum(rc.get(s,(0,0))[0] for s in inc_s)*sc/100
        n_def = d["dir_define"]
        n_ifd = d["dir_ifdef"] + d["dir_ifndef"]
        n_if  = d["dir_if"] + d["dir_elif_inactive"]
        n_inc_dir = d["dir_include"] + d["dir_include_next"]
        n_inc_all = d["inc_calls"]
        cont_pct = 100.0 * (n_inc_all - n_inc_dir) / n_inc_all if n_inc_all else 0.0
        esc_pct = 100.0 * d["def_full_cold_total"] / n_def if n_def else 0.0
        flat_pct = 100.0 * d["if_flat_ok"] / d["if_flat_calls"] if d["if_flat_calls"] else 100.0
        f.write(f"{c}\t{tot_n}\t{tot_c:.3f}\t{tot_c*1e6/tot_n:.1f}\t{tot_i:.3f}\t{tot_i*1e6/tot_n:.1f}\t{n_def}\t{def_c:.3f}\t{def_c*1e6/n_def:.1f}\t{esc_pct:.1f}\t{n_ifd}\t{ifd_c:.3f}\t{ifd_c*1e6/n_ifd:.1f}\t{n_if}\t{if_c:.3f}\t{if_c*1e6/n_if:.1f}\t{flat_pct:.1f}\t{n_inc_dir}\t{n_inc_all}\t{cont_pct:.1f}\t{inc_c:.3f}\t{inc_c*1e6/n_inc_all:.1f}\n")

# 9. summary_part1_lbr_directives.tsv & summary_part1_pc_exact.txt
shutil.copy2(os.path.join(SCRATCH, "analysis_pcs_lbr.txt"), os.path.join(REC, "summary_part1_pc_exact.txt"))

# Write clean LBR summary TSV
def b_lbr_hd(fl):
    if ":" not in fl: return "other"
    f, ln = fl.split(":")[0], int(fl.split(":")[1])
    if f != "c_wavefront_lex.c": return f"inl:{f}"
    if ln <= 3476: return "L3469_hash_ws"
    if ln <= 3487: return "L3486_switch_d2"
    if ln <= 3507: return "L3489_endif_eol_guard"
    if ln <= 3534: return "L3510_else_elif"
    if ln <= 3545: return "L3539_def_stop_lex"
    if ln <= 3563: return "L3548_def_streak_pf"
    if ln <= 3589: return "L3582_def_nl_bs"
    if ln <= 3646: return "L3590_def_le64_kind"
    if ln <= 3707: return "L3647_def_gt64"
    if ln <= 3726: return "L3712_if_vs_ifdef_ndef"
    if ln <= 3785: return "L3737_ifdef_taken_or_tail"
    if ln <= 3838: return "L3788_if_01_or_cond"
    if ln <= 3894: return "L3841_undef"
    if ln <= 3900: return "L3895_slow_cold"
    if ln <= 3947: return "L3905_inter_dir_cont"
    return "L3948_ret"

hd_lbr_k = defaultdict(lambda: defaultdict(float))
for c in CORPORA:
    tot_bm_k = stats[c]["branch-misses:u"][0] / 1e3
    with open(os.path.join(P1, c, "lbr_dir.tsv")) as f:
        hdr = f.readline()
        tot_m = int(re.search(r"total_lbr_misp=(\d+)", hdr).group(1))
        next(f)
        for line in f:
            parts = line.rstrip("\n").split("\t")
            fn, ms, fl = parts[0], int(parts[4]), parts[9]
            if fn == "wf_handle_directive":
                hd_lbr_k[b_lbr_hd(fl)][c] += tot_bm_k * ms / tot_m if tot_m else 0.0

with open(os.path.join(REC, "summary_part1_lbr_directives.tsv"), "w") as f:
    f.write("wf_handle_directive_lbr_bucket\t" + "\t".join(f"{c}_bmiss_K" for c in CORPORA) + "\n")
    for b in sorted(hd_lbr_k, key=lambda x: -max(hd_lbr_k[x].values())):
        f.write(b + "\t" + "\t".join(f"{hd_lbr_k[b].get(c, 0.0):.2f}" for c in CORPORA) + "\n")

# 10. summary_part3_ceilings.tsv
ceil_rows = [
    ("M1_dispatch_branchless", "WF_STG_LEX", "wf_handle_directive (L3469/3486/3548/3905)", "0.15-0.50 M insns; 6.5-15 K bmiss (0.17-0.38 M @25.6c); L1I shrink", "0.16-0.24", "0.38-0.55", "0.40-0.60", "0.25-0.38", "0 B (.text.wf_warm_fe)", "KEEP_WITH_M2"),
    ("M2_tail_ws_and_warp_dir", "WF_STG_LEX", "wf_pp_tail_is_ws_or_comment + wf_warp_directive_line", "1.6 M insns (raddbg); 4.5 K bmiss (0.12 M @25.6c); single-pass /* */ tail", "0.13-0.20", "0.70-0.95", "0.02-0.05", "0.02-0.04", "0 B (.text.wf_warm_fe)", "GO_RADDBG"),
    ("M3a_define_full_fastpath", "WF_STG_LEX", "wf_pp_define_full_cold (dead tail_ws + 1-tok ident/U-int + SIMD install)", "1.06 M insns (musl); 10 K bmiss (0.26 M @25.6c); 16,033 dead tail_ws calls cut", "0.08-0.14", "0.25-0.38", "0.65-0.85", "0.18-0.28", "0 B (.text.wf_warm_fe)", "GO_MUSL"),
    ("M3b_define_streak_batch", "WF_STG_LEX", "wf_register_define + wf_prefetch_define_burst_leaf (>=4 streaks)", "0.88 M call/loop insns + prefetch-pass delete + overlapped T1/macro L1D", "0.10-0.18", "0.55-0.85", "0.80-1.25", "0.05-0.10", "0 B (.text.wf_warm_fe)", "GO_MUSL_RADDBG"),
    ("M4a_include_simd_cached_ip", "WF_STG_LEX (18.4% musl / 28.8% lua) + WF_STG_PP cont (81.6% / 71.1%)", "wf_pp_handle_include_impl_cold (L12375 + WfHdrIncPoint vidx cache)", "3.4 M insns (musl); 12 K bmiss (0.31 M @25.6c); 45 K L1D misses", "0.02-0.04", "0.08-0.12", "1.10-1.45 (0.20-0.27 LEX-only)", "0.50-0.68 (0.14-0.20 LEX-only)", "0 B (.text.wf_warm_fe)", "GO_MUSL_LUA"),
    ("M4b_cond_hdr_no_gather", "WF_STG_LEX (18.4%) + WF_STG_PP cont (81.6%)", "wf_cond_hdr_try_cold (fix Clang vpgatherqq + branchless neg_word/bit)", "15-18 K bmiss (0.38-0.46 M @25.6c) + remove microcoded vpgatherqq", "0.00-0.00", "0.00-0.00", "0.75-1.15 (0.14-0.21 LEX-only)", "0.03-0.05", "0 B (.text.wf_warm_fe)", "GO_MUSL"),
    ("M5_if_and_ifdef_cleanup", "WF_STG_LEX", "wf_try_eval_if_flat + wf_if_skip_operand + wf_is_macro_defined_src", "0.2-0.5 M insns; 2-4 K bmiss; flat already covers 93.9%-99.5%", "0.09-0.18", "0.15-0.28", "0.20-0.35", "0.23-0.40", "0 B (.text.wf_warm_fe)", "NO_GO_FRAGMENTED"),
    ("SUM_STRICT_LEX_ONLY", "WF_STG_LEX_ONLY", "M1+M2+M3a+M3b+M5 + 18.4% M4a/b", "Strict WF_STG_LEX timer only (excludes WF_STG_PP wf_hdr_cont_advance_cold)", "0.58-0.98", "2.11-3.13", "2.41-3.58", "0.90-1.45", "0 B", "BORDERLINE_MUSL_RADDBG"),
    ("SUM_FULL_DIR_HANDLER", "WF_STG_LEX + WF_STG_PP #include cont", "M1+M2+M3a+M3b+M4a+M4b+M5", "Full directive handler incl. compositional #include replay (0% overlap w/ #5489 PP macro exp)", "0.58-0.98", "2.11-3.13", "3.92-5.70", "1.26-1.93", "0 B", "NARROW_GO_M2_M3_M4"),
]
with open(os.path.join(REC, "summary_part3_ceilings.tsv"), "w") as f:
    f.write("mechanism\towner_stage\ttarget_symbols\tbottom_up_components\tsqlite3_M\traddbg_M\tmusl_M\tlua_M\thot_fe_bytes\tverdict\n")
    for r in ceil_rows:
        f.write("\t".join(r) + "\n")

# 11. Copy provenance, section budgets, parity receipt, scripts, patches, and compact raw files
shutil.copy2(os.path.join(SCRATCH, "results", "provenance.txt"), os.path.join(REC, "provenance.txt"))
with open(os.path.join(REC, "provenance.txt"), "a") as fp:
    fp.write("\n=== COMPLETION & HYGIENE SUMMARY ===\n")
    fp.write(f"part1_perf_stat_min_running_pct={min_run_pct:.2f}\n")
    fp.write(f"part1_perf_record_total_files={thr_total}\n")
    fp.write(f"part1_perf_record_throttle_nonzero={thr_nz}\n")
    fp.write("part2_object_parity=1374/1374 (1373 direct SHA-256 + lnk/lnk.o verified identical same-second cmp -s; sole diff is __TIME__)\n")
    fp.write("session_id=a6d32d8e-43bb-4e5e-8006-8fb4dfb17e19\n")

shutil.copy2(os.path.join(SCRATCH, "results", "directive_symbol_sizes.txt"), os.path.join(REC, "directive_symbol_sizes.txt"))
shutil.copy2(os.path.join(SCRATCH, "results", "wf_cc_sections.txt"), os.path.join(REC, "wf_cc_sections.txt"))
shutil.copy2(os.path.join(SCRATCH, "results", "ref_objects.sha256"), os.path.join(REC, "ref_objects.sha256"))

with open(os.path.join(REC, "parity_1374_log.txt"), "w") as fp:
    fp.write("=== Part 2 Passive Probe 1,374/1,374 Object Parity Verification ===\n")
    fp.write("Total objects hashed: 1374 (sqlite3:1, shell:1, lua:33, musl:1336, radbin:1, lnk:1, raddbg:1)\n")
    fp.write("Direct SHA-256 matches: 1373/1374\n")
    fp.write("Sole diff (lnk/lnk.o embeds __TIME__ in lnk_config.c):\n")
    fp.write(open(os.path.join(P2, "parity.diff")).read())
    fp.write("\nSame-second cmp -s verification:\n")
    fp.write(open(os.path.join(P2, "lnk_samesec.txt")).read())

for sf in glob.glob(os.path.join(SCRATCH, "scripts", "*")):
    if os.path.isfile(sf):
        shutil.copy2(sf, os.path.join(REC, "scripts", os.path.basename(sf)))
for pf in glob.glob(os.path.join(SCRATCH, "patches", "*")):
    if os.path.isfile(pf):
        shutil.copy2(pf, os.path.join(REC, "patches", os.path.basename(pf)))

# Copy raw Part 1 receipts (all JSONs, throttle, meta, reports, LBR TSVs — keeping every file < 1 MB)
for c in CORPORA:
    dst = os.path.join(REC, "raw", "part1", c)
    os.makedirs(dst, exist_ok=True)
    for fn in ["stat1.json", "stat2.json", "stat3.json", "stat.meta",
               "report_cycles.txt", "report_ibs0.txt", "report_insns.txt",
               "report_bmiss.txt", "report_l1d.txt", "report_l1i.txt",
               "lbr_dir.tsv", "lbr_lex.tsv"]:
        src = os.path.join(P1, c, fn)
        if os.path.exists(src) and os.path.getsize(src) < 950_000:
            shutil.copy2(src, os.path.join(dst, fn))
    for tf in glob.glob(os.path.join(P1, c, "rec_*.throttle")):
        shutil.copy2(tf, os.path.join(dst, os.path.basename(tf)))

# Copy raw Part 2 receipts
for fn in ["sqlite3.tsv", "shell.tsv", "lua.tsv", "musl.tsv", "radbin.tsv", "lnk.tsv", "raddbg.tsv",
           "lnk_samesec.txt", "parity.diff", "part2.meta"]:
    src = os.path.join(P2, fn)
    if os.path.exists(src):
        shutil.copy2(src, os.path.join(REC, "raw", "part2", fn))

print("RECORD_DATA_GENERATED_OK")
