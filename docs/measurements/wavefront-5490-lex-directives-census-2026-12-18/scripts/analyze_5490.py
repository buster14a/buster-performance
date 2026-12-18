#!/usr/bin/env python3
import json, os, re, sys, glob
from collections import defaultdict

ROOT = sys.argv[1]
P1 = os.path.join(ROOT, "results", "part1")
P2 = os.path.join(ROOT, "results", "part2")
CORPORA = ["sqlite3", "shell", "lua", "musl", "radbin", "lnk", "raddbg"]

# 1. Parse perf stat JSONs (strictly 4 PMCs/pass, verify 100.00% running share)
stats = {}
min_run_pct = 100.0
for c in CORPORA:
    stats[c] = {}
    for jn in ["stat1.json", "stat2.json", "stat3.json"]:
        p = os.path.join(P1, c, jn)
        with open(p) as f:
            for line in f:
                line = line.strip()
                if not line or not line.startswith("{"):
                    continue
                d = json.loads(line)
                ev = d["event"]
                val = float(d["counter-value"])
                pct = float(d.get("pcnt-running", 100.0))
                if pct < min_run_pct:
                    min_run_pct = pct
                stats[c][ev] = (val, pct, float(d.get("variance", 0.0)))

# 2. Verify throttle == 0 on all perf records
thr_total = 0
thr_nonzero = 0
for c in CORPORA:
    for tf in sorted(glob.glob(os.path.join(P1, c, "rec_*.throttle"))):
        thr_total += 1
        txt = open(tf).read()
        m = re.search(r"throttle_events=(\d+)", txt)
        if not m or int(m.group(1)) != 0:
            thr_nonzero += 1
            print(f"WARNING NONZERO THROTTLE: {tf}: {txt.strip()}")

print(f"=== HYGIENE CHECK ===")
print(f"min_pmc_running_pct = {min_run_pct:.2f}% | perf_record_files = {thr_total} | throttle_nonzero = {thr_nonzero}")
print()
print("=== COLD TOTAL PERF STAT (100.00% running share) ===")
print(f"{'corpus':<8s} {'cyc_M':>8s} {'ins_M':>8s} {'IPC':>5s} {'bmiss_K':>8s} {'L1Dm_K':>8s} {'L1Im_K':>8s} {'OCm_M':>7s} {'FE_no_M':>8s} {'BE_st_M':>8s}")
for c in CORPORA:
    s = stats[c]
    cyc = s["cycles:u"][0] / 1e6
    ins = s["instructions:u"][0] / 1e6
    bm = s["branch-misses:u"][0] / 1e3
    l1d = s["L1-dcache-load-misses:u"][0] / 1e3
    l1i = s["L1-icache-load-misses:u"][0] / 1e3
    oc = s["op_cache_hit_miss.op_cache_miss:u"][0] / 1e6
    fe = s["de_no_dispatch_per_slot.no_ops_from_frontend:u"][0] / 1e6
    be = s["de_no_dispatch_per_slot.backend_stalls:u"][0] / 1e6
    print(f"{c:<8s} {cyc:8.3f} {ins:8.3f} {ins/cyc:5.2f} {bm:8.1f} {l1d:8.1f} {l1i:8.1f} {oc:7.3f} {fe:8.2f} {be:8.2f}")

# 3. Parse perf report symbol percentages for cycles, ibs0, insns, bmiss, l1d, l1i
def parse_report(path):
    res = {}
    if not os.path.exists(path):
        return res
    for line in open(path):
        m = re.match(r"^\s*([0-9.]+)%\s+(\d+)\s+\S+\s+\[\.\]\s+(\S+)", line)
        if m:
            res[m.group(3)] = (float(m.group(1)), int(m.group(2)))
    return res

SYM_GROUPS = [
    # Dispatch
    ("WF_STG_LEX", "dir_dispatch", "wf_handle_directive"),
    ("WF_STG_LEX", "dir_dispatch", "wf_handle_directive_slow_cold"),
    ("WF_STG_LEX", "dir_dispatch", "wf_warp_directive_line"),
    ("WF_STG_LEX", "dir_dispatch", "wf_skip_dir_line_end_fast"),
    ("WF_STG_LEX", "dir_dispatch", "wf_pp_tail_is_ws_or_comment"),
    # #define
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
    # #ifdef
    ("WF_STG_LEX", "dir_ifdef", "wf_is_macro_defined_src"),
    ("WF_STG_LEX", "dir_ifdef", "wf_is_macro_defined"),
    ("WF_STG_LEX", "dir_ifdef", "wf_pre_note_tested_cold"),
    ("WF_STG_LEX", "dir_ifdef", "wf_hdr_rec_dep_cold"),
    # #if eval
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
    # #include
    ("WF_STG_LEX", "dir_include", "wf_pp_handle_include_impl_cold"),
    ("WF_STG_LEX", "dir_include", "wf_pp_handle_include_cold"),
    ("WF_STG_LEX", "dir_include", "wf_pp_push_cached_hdr_cold"),
    ("WF_STG_LEX", "dir_include", "wf_pp_push_fd_cold"),
    ("WF_STG_LEX", "dir_include", "wf_pp_open_or_vfs_cold"),
    ("WF_STG_LEX", "dir_include", "wf_pp_pop_include_cold"),
    ("WF_STG_LEX", "dir_include", "wf_vfs_ht_find_cold"),
    ("WF_STG_LEX", "dir_include", "wf_vfs_ht_put_cold"),
    ("WF_STG_LEX", "dir_include", "wf_hdr_guard_note_cold"),
    ("WF_STG_LEX", "dir_include", "wf_pp_detect_guard_cold"),
    ("WF_STG_LEX", "dir_include", "wf_pp_detect_guard_prefix_cold"),
    ("WF_STG_LEX", "dir_include", "wf_cond_hdr_try_cold"),
    ("WF_STG_LEX", "dir_include", "wf_cond_hdr_build_cold"),
    ("WF_STG_LEX", "dir_include", "wf_hdr_try_match_cold"),
    ("WF_STG_LEX", "dir_include", "wf_hdr_rec_start_cold"),
    ("WF_STG_LEX", "dir_include", "wf_hdr_rec_note_include_cold"),
    ("WF_STG_LEX", "dir_include", "wf_hdr_rec_resume_check"),
    ("WF_STG_LEX", "dir_include", "wf_hdr_rec_finish_cold"),
    ("WF_STG_LEX", "dir_include", "wf_hdr_rec_merge_variant_cold"),
    ("WF_STG_LEX", "dir_include", "wf_hdr_rec_clear_tables_cold"),
    # #pragma / #line
    ("WF_STG_LEX", "dir_pragma_line", "wf_pp_handle_pragma_cold"),
    ("WF_STG_LEX", "dir_pragma_line", "wf_pp_handle_line_cold"),
    # Excluded PP-owned lazy materialization (shown separately for single-stage discipline)
    ("WF_STG_PP_LAZY", "pp_lazy_excluded", "wf_pp_parse_macro_body_cold"),
]

reps = {}
for c in CORPORA:
    reps[c] = {}
    for ev in ["cycles", "ibs0", "insns", "bmiss", "l1d", "l1i"]:
        reps[c][ev] = parse_report(os.path.join(P1, c, f"report_{ev}.txt"))

print()
print("=== PART 1: WF_STG_LEX DIRECTIVE SUB-POOL CYCLES (M cyc, cycles:u / IBS0) ===")
cats = ["dir_dispatch", "dir_define", "dir_ifdef", "dir_if_eval", "dir_include", "dir_pragma_line"]
print(f"{'category':<18s}" + "".join(f"{c:>13s}" for c in CORPORA))
tot_cyc = defaultdict(float)
tot_ibs = defaultdict(float)
tot_ins = defaultdict(float)
tot_bm = defaultdict(float)
tot_l1d = defaultdict(float)
tot_l1i = defaultdict(float)

for cat in cats:
    row_c = []
    for c in CORPORA:
        sc = stats[c]["cycles:u"][0] / 1e6
        si = stats[c]["instructions:u"][0] / 1e6
        sb = stats[c]["branch-misses:u"][0] / 1e3
        sd = stats[c]["L1-dcache-load-misses:u"][0] / 1e3
        sl = stats[c]["L1-icache-load-misses:u"][0] / 1e3
        vc = sum(reps[c]["cycles"].get(sym, (0.0, 0))[0] for ow, ct, sym in SYM_GROUPS if ct == cat) * sc / 100.0
        vi = sum(reps[c]["ibs0"].get(sym, (0.0, 0))[0] for ow, ct, sym in SYM_GROUPS if ct == cat) * sc / 100.0
        vn = sum(reps[c]["insns"].get(sym, (0.0, 0))[0] for ow, ct, sym in SYM_GROUPS if ct == cat) * si / 100.0
        vb = sum(reps[c]["bmiss"].get(sym, (0.0, 0))[0] for ow, ct, sym in SYM_GROUPS if ct == cat) * sb / 100.0
        vd = sum(reps[c]["l1d"].get(sym, (0.0, 0))[0] for ow, ct, sym in SYM_GROUPS if ct == cat) * sd / 100.0
        vl = sum(reps[c]["l1i"].get(sym, (0.0, 0))[0] for ow, ct, sym in SYM_GROUPS if ct == cat) * sl / 100.0
        tot_cyc[c] += vc; tot_ibs[c] += vi; tot_ins[c] += vn; tot_bm[c] += vb; tot_l1d[c] += vd; tot_l1i[c] += vl
        row_c.append(f"{vc:5.3f}/{vi:5.3f}")
    print(f"{cat:<18s}" + "".join(f"{x:>13s}" for x in row_c))
print("-" * (18 + 13 * len(CORPORA)))
print(f"{'DIR_TOTAL cyc/ibs':<18s}" + "".join(f"{tot_cyc[c]:5.3f}/{tot_ibs[c]:5.3f}" for c in CORPORA))
print(f"{'DIR_TOTAL ins_M':<18s}" + "".join(f"{tot_ins[c]:13.3f}" for c in CORPORA))
print(f"{'DIR_TOTAL IPC':<18s}" + "".join(f"{(tot_ins[c]/tot_cyc[c] if tot_cyc[c] else 0):13.2f}" for c in CORPORA))
print(f"{'DIR_TOTAL bmiss_K':<18s}" + "".join(f"{tot_bm[c]:13.1f}" for c in CORPORA))
print(f"{'DIR_TOTAL bm@25.6':<18s}" + "".join(f"{tot_bm[c]*25.6/1e3:13.3f}" for c in CORPORA))
print(f"{'DIR_TOTAL L1Dm_K':<18s}" + "".join(f"{tot_l1d[c]:13.1f}" for c in CORPORA))
print(f"{'DIR_TOTAL L1Im_K':<18s}" + "".join(f"{tot_l1i[c]:13.1f}" for c in CORPORA))

print()
print("=== TOP DIRECTIVE SYMBOLS BY CYCLES:U (M cyc) ===")
print(f"{'symbol':<34s}" + "".join(f"{c:>10s}" for c in CORPORA))
for ow, cat, sym in SYM_GROUPS:
    vals = [reps[c]["cycles"].get(sym, (0.0, 0))[0] * (stats[c]["cycles:u"][0] / 1e6) / 100.0 for c in CORPORA]
    if max(vals) >= 0.025 or sym in ("wf_pp_tail_is_ws_or_comment", "wf_pp_eval_if_cold", "wf_register_define_empty", "wf_pp_parse_macro_body_cold"):
        tag = "*" if ow != "WF_STG_LEX" else ""
        print(f"{(sym+tag):<34s}" + "".join(f"{v:10.3f}" for v in vals))

# Check if any directive-adjacent symbols in report_cycles were NOT in SYM_GROUPS
known_syms = {s for _, _, s in SYM_GROUPS}
print()
print("=== CHECKING UNLISTED SYMBOLS (>=0.15% cycles:u in any corpus with wf_pp/wf_hdr/wf_vfs/wf_dir/wf_if/wf_def/wf_t1) ===")
unlisted = defaultdict(dict)
for c in CORPORA:
    sc = stats[c]["cycles:u"][0] / 1e6
    for sym, (pct, _) in reps[c]["cycles"].items():
        if sym not in known_syms and pct >= 0.15 and re.search(r"(dir|def|if|hdr|vfs|inc|guard|pre_|t1|intern|macro|pp_)", sym):
            unlisted[sym][c] = pct * sc / 100.0
for sym in sorted(unlisted, key=lambda s: -max(unlisted[s].values())):
    print(f"{sym:<38s}" + "".join(f"{unlisted[sym].get(c, 0.0):10.3f}" for c in CORPORA))

# 4. Parse Part 2 passive probe TSVs
p2 = {}
for c in CORPORA:
    p2[c] = {}
    with open(os.path.join(P2, f"{c}.tsv")) as f:
        next(f)
        for line in f:
            k, v = line.strip().split("\t")
            p2[c][k] = int(v)

print()
print("=== PART 2: DIRECTIVE TAXONOMY & COUNTS ===")
keys_show = [
    "handle_dir_calls", "handle_dir_iters", "handle_dir_hash_ws", "handle_dir_stop_lex_total",
    "stop_lex_define", "stop_lex_include", "stop_lex_undef", "stop_lex_pragma", "stop_lex_line",
    "dir_define", "dir_undef", "dir_ifdef", "dir_ifndef", "dir_if", "dir_elif_active", "dir_elif_inactive",
    "dir_else", "dir_endif", "dir_include", "dir_include_next", "dir_pragma", "dir_line", "dir_empty_hash",
    "def_kind_empty", "def_kind_1tok_int", "def_kind_1tok_ident", "def_kind_1tok_str_chr", "def_kind_1tok_other",
    "def_kind_multi_tok_obj", "def_kind_func_like",
    "def_fast_empty_eol", "def_fast_empty_ws_cmt", "def_fast_int_le64", "def_fast_int_gt64",
    "def_full_cold_total", "def_full_from_le64", "def_full_from_gt64", "def_full_from_slow",
    "def_esc_func_like", "def_esc_empty_cmt", "def_esc_paren_neg_L_int", "def_esc_plain_int_missed",
    "def_esc_u_or_wide_int", "def_esc_single_ident", "def_esc_single_str_chr", "def_esc_single_other",
    "def_esc_multi_le64", "def_esc_multi_gt64_1line", "def_esc_multiline_splice",
    "def_intern_calls", "def_intern_t1s", "def_intern_t1s_hit", "def_intern_t1s_cold",
    "def_intern_t1m", "def_intern_t1m_hit", "def_intern_t1m_ins_zc", "def_intern_t1m_ins_pool", "def_intern_t1m_cold",
    "def_intern_l2",
    "reg_def_calls", "reg_def_new_macro", "reg_def_redef_macro", "reg_def_persist_true",
    "reg_def_note_mut_cold", "reg_def_hdr_rec_eff_cold", "reg_def_bump_ver_cold", "reg_def_tag_name_cold",
    "def_full_new_macro", "def_full_redef_macro", "def_full_line_scan_ge8", "def_full_line_scan_cand",
    "def_full_batch_hash", "def_full_hdr_rec_eff",
    "def_pf_trigger_calls", "def_pf_lines_prefetched", "def_pf_bypassed_persist",
    "if_flat_calls", "if_flat_ok", "if_flat_fail", "if_cold_calls",
    "if_name_val_calls", "if_name_val_exact_hit", "if_name_val_ifx_ok", "if_name_val_ifx_fail",
    "if_esc_has_builtin", "if_esc_bitwise_or_arith", "if_esc_unary_sign_or_negcmp", "if_esc_char_lit",
    "if_esc_u_or_wide_int", "if_esc_func_macro", "if_esc_macro_val_fail", "if_esc_parens_or_depth",
    "if_esc_splice_or_skip", "if_esc_dep_track", "if_esc_other",
    "mix_burst_total", "mix_burst_h1", "mix_burst_h2", "mix_burst_h3", "mix_burst_h4_7", "mix_burst_h8_15",
    "mix_burst_h16_31", "mix_burst_h32p", "mix_burst_dirs_ge2", "mix_burst_dirs_ge4", "mix_burst_max",
    "burst_end_stop_lex", "burst_end_eof", "burst_end_code", "burst_end_line_cmt", "burst_end_block_cmt",
    "burst_end_ws_scan_loop", "burst_cont_immediate_hash", "burst_cont_1nl_hash", "burst_cont_ws_hash",
    "def_streak_total", "def_streak_h1", "def_streak_h2", "def_streak_h3", "def_streak_h4_7", "def_streak_h8_15",
    "def_streak_h16_31", "def_streak_h32p", "def_streak_defs_ge4", "def_streak_max",
    "idiom_ifndef_define", "idiom_ifndef_define_endif", "idiom_hdr_guard_top",
    "warp_dir_calls", "warp_dir_from_skip_fast", "warp_dir_from_def_gt64", "warp_dir_from_slow_cold",
    "warp_dir_from_skip_inactive", "warp_dir_fast1_clean_nl", "warp_dir_fast2_splice_nl", "warp_dir_slow_ev",
    "warp_dir_extra_chunks",
    "tail_ws_calls", "tail_ws_from_mask_fb", "tail_ws_from_def_gt64", "tail_ws_from_def_full_emp",
    "tail_ws_from_def_full_int", "tail_ws_ret_true_ws", "tail_ws_ret_true_lcmt", "tail_ws_ret_true_bcmt",
    "tail_ws_ret_false",
    "inc_calls", "inc_angled", "inc_quoted", "inc_computed", "inc_is_next",
    "inc_hit_ang_cache", "inc_hit_vfs_inline", "inc_vfs_inline_probes", "inc_hit_vfs_cold_ht",
    "inc_vfs_miss_open_call", "inc_open_resolved_vfs", "inc_open_disk_fd",
    "inc_act_hdr_ino_cached", "inc_act_vfs_guard_skip", "inc_act_cond_hdr_replay", "inc_act_hdr_var_replay",
    "inc_act_vfs_push_enter", "inc_act_fd_push_enter",
    "inc_push_cached_calls", "inc_push_cached_guard_skip", "inc_push_cached_entered",
    "inc_guard_note_calls", "inc_detect_guard_calls", "inc_pop_calls",
    "isdef_calls", "isdef_true", "isdef_false", "isdef_pre_note_calls", "isdef_hdr_rec_dep_calls",
]
print(f"{'metric':<28s}" + "".join(f"{c:>10s}" for c in CORPORA))
for k in keys_show:
    print(f"{k:<28s}" + "".join(f"{p2[c].get(k, 0):10d}" for c in CORPORA))
