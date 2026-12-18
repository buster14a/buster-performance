#!/usr/bin/env python3
"""Parse `perf script -F period,ip,sym` DWARF call-graph output into exact
single-stage ownership (WF_STG_PP vs WF_STG_LEX vs WF_STG_INTERN vs OTHER)."""
import sys
from collections import defaultdict

PP_ROOTS = {
    "wf_pp_expand_raw_to_tile", "wf_pp_expand_tile",
    "wf_pp_phase2_slow_stop_cold", "wf_pp_tag7_burst_cold", "wf_pp_tag8_patch_fast",
    "wf_pp_exec_mac_soa", "wf_pp_compile_tmpl_cold", "wf_pp_compile_tmpl_complex_cold",
    "wf_pp_expand_raw_rec_cold", "wf_pp_finish_defer_cold", "wf_pp_spill_run_cold",
}
LEX_ROOTS = {
    "wf_lex_tile", "wf_lex_tile_core", "wf_handle_directive",
    "wf_pp_eval_if_cold", "wf_pp_eval_if_long_cold", "wf_pp_eval_if_regrown_cold",
    "wf_pp_handle_include_impl_cold", "wf_pp_handle_include_cold",
    "wf_pp_define_full_cold", "wf_warp_inactive_if", "wf_hdr_apply_replay_cold",
    "wf_hdr_cont_advance_cold", "wf_pp_push_cached_hdr_cold", "wf_pp_push_fd_cold",
    "wf_pp_push_file_by_path_cold", "wf_lex_hex_bytes", "wf_pp_seed_predefines_cold",
    "wf_pp_seed_base_predefines_cold", "wf_pp_seed_cli_predefs_cold",
}
INTERN_ROOTS = {"wf_intern_tile", "wf_intern_block_scan", "wf_intern_tile_batch_mac_cold"}

def classify_stack(frames):
    for sym in frames:
        if sym in PP_ROOTS:
            return "WF_STG_PP"
    for sym in frames:
        if sym in LEX_ROOTS:
            return "WF_STG_LEX"
    for sym in frames:
        if sym in INTERN_ROOTS:
            return "WF_STG_INTERN"
    return "OTHER"

def main():
    out_path = sys.argv[1]
    total_period = 0
    by_stage = defaultdict(int)
    by_sym_stage = defaultdict(lambda: defaultdict(int))
    by_sym_caller_pp = defaultdict(lambda: defaultdict(int))
    pp_bucket_d_sub = defaultdict(int)

    cur_period = 0
    cur_frames = []

    def flush():
        nonlocal total_period
        if not cur_frames or cur_period == 0:
            return
        total_period += cur_period
        self_sym = cur_frames[0]
        stg = classify_stack(cur_frames)
        by_stage[stg] += cur_period
        by_sym_stage[self_sym][stg] += cur_period
        if stg == "WF_STG_PP":
            caller = cur_frames[1] if len(cur_frames) > 1 else "(root)"
            by_sym_caller_pp[self_sym][caller] += cur_period
            entry = self_sym
            for i in range(len(cur_frames) - 1, -1, -1):
                if cur_frames[i] in ("wf_pp_expand_raw_to_tile", "wf_pp_expand_tile") and i > 0:
                    entry = cur_frames[i - 1]
                    break
            pp_bucket_d_sub[entry] += cur_period

    for raw in sys.stdin:
        s = raw.strip()
        if not s:
            flush()
            cur_period = 0
            cur_frames = []
            continue
        if s.isdigit():
            flush()
            cur_frames = []
            cur_period = int(s)
            continue
        parts = s.split(None, 2)
        if len(parts) >= 2:
            sym = parts[1].split("+0x")[0]
            cur_frames.append(sym)
    flush()

    with open(out_path, "w") as f:
        f.write(f"# total_period\t{total_period}\n")
        for stg in ("WF_STG_PP", "WF_STG_LEX", "WF_STG_INTERN", "OTHER"):
            pct = (100.0 * by_stage[stg] / total_period) if total_period else 0.0
            f.write(f"# stage\t{stg}\t{by_stage[stg]}\t{pct:.4f}\n")
        f.write("symbol\ttotal_period\ttotal_pct\tpp_period\tpp_share_of_sym_pct\tpp_pct_of_total\tlex_period\tintern_period\tother_period\ttop_pp_caller\n")
        rows = sorted(by_sym_stage.items(), key=lambda kv: -sum(kv[1].values()))
        for sym, d in rows:
            tot = sum(d.values())
            pp = d["WF_STG_PP"]
            lx = d["WF_STG_LEX"]
            it = d["WF_STG_INTERN"]
            ot = d["OTHER"]
            if pp == 0 and tot * 10000 < total_period:
                continue
            tot_pct = (100.0 * tot / total_period) if total_period else 0.0
            pp_sh = (100.0 * pp / tot) if tot else 0.0
            pp_tot = (100.0 * pp / total_period) if total_period else 0.0
            top_c = ""
            if pp > 0:
                c_items = sorted(by_sym_caller_pp[sym].items(), key=lambda x: -x[1])[:3]
                top_c = ";".join(f"{k}:{100.0*v/pp:.1f}%" for k, v in c_items)
            f.write(f"{sym}\t{tot}\t{tot_pct:.4f}\t{pp}\t{pp_sh:.2f}\t{pp_tot:.4f}\t{lx}\t{it}\t{ot}\t{top_c}\n")
        f.write("\n# PP_DIRECT_CALLEE_INCLUSIVE\n")
        f.write("entry_sym\tpp_incl_period\tpp_incl_pct_of_pp\tpp_incl_pct_of_total\n")
        pp_tot_all = by_stage["WF_STG_PP"]
        for entry, val in sorted(pp_bucket_d_sub.items(), key=lambda x: -x[1]):
            p_pp = (100.0 * val / pp_tot_all) if pp_tot_all else 0.0
            p_all = (100.0 * val / total_period) if total_period else 0.0
            f.write(f"{entry}\t{val}\t{p_pp:.4f}\t{p_all:.4f}\n")

if __name__ == "__main__":
    main()
