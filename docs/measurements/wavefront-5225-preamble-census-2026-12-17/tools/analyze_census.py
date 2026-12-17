#!/usr/bin/env python3
"""Comprehensive deterministic analyzer for the #5225/#5216/#5272/#5273 pre-build census."""
import collections, csv, json, pathlib, statistics, sys


def read_tsv(path: pathlib.Path):
    if not path.exists():
        return []
    with path.open("r", newline="") as f:
        return list(csv.DictReader(f, delimiter="\t"))


def pctile(vals, p):
    if not vals:
        return 0.0
    s = sorted(vals)
    k = (len(s) - 1) * p / 100.0
    lo = int(k)
    hi = min(lo + 1, len(s) - 1)
    return s[lo] + (s[hi] - s[lo]) * (k - lo)


def analyze_restores(corpus, out_dir: pathlib.Path):
    rows = read_tsv(out_dir / f"pre_{corpus}" / "restores.tsv")
    print(f"\n=== RESTORES BREAKDOWN ({corpus}, n={len(rows)}) ===")
    groups = collections.defaultdict(list)
    for r in rows:
        is_cc = int(r["is_cap_chain"])
        se = int(r["same_ent"])
        pmc = int(r["pre_mac_clean"])
        cpl = int(r["cp_lines"])
        lca = int(r["lca_ready_id"])
        if is_cc:
            g = "cap_chain_restore"
        elif se and pmc:
            g = "same_ent_mac_clean"
        elif se and not pmc:
            g = "same_ent_mac_dirty"
        elif cpl > 0 and lca >= 0:
            g = "diff_ent_shared_lca_ready"
        elif cpl > 0:
            g = "diff_ent_shared_lca_unready"
        else:
            g = "diff_ent_unrelated"
        groups[g].append(r)

    hdr = "group\tcalls\tcyc_total\tcyc_dense\tcyc_hdr_ht\tcyc_arr_ht\tcyc_sp_mac\tcyc_sp_bind\tcyc_sp_oth\tcyc_other\tsnap_bytes\tdense_copied\tdense_skipped\tsrc_copied\tsrc_skipped\tsp_mac_ids\tsp_bind_ids\tavg_cp_frac"
    print(hdr)
    for g in [
        "same_ent_mac_clean",
        "same_ent_mac_dirty",
        "diff_ent_shared_lca_ready",
        "diff_ent_shared_lca_unready",
        "diff_ent_unrelated",
        "cap_chain_restore",
    ]:
        rs = groups.get(g, [])
        if not rs:
            continue
        def s(k): return sum(int(x[k]) for x in rs)
        cp_fracs = [int(x["cp_lines"]) / max(1, int(x["cur_lines"])) for x in rs]
        avg_cpf = statistics.mean(cp_fracs) if cp_fracs else 0.0
        print(
            f"{g}\t{len(rs)}\t{s('cyc_total')}\t{s('cyc_dense')}\t{s('cyc_hdr_ht')}\t{s('cyc_arr_ht')}\t"
            f"{s('cyc_sp_mac')}\t{s('cyc_sp_bind')}\t{s('cyc_sp_other')}\t{s('cyc_other')}\t"
            f"{s('snap_len')}\t{s('dense_copied')}\t{s('dense_skipped')}\t{s('src_copied')}\t{s('src_skipped')}\t"
            f"{s('sp_mac_ids')}\t{s('sp_bind_ids')}\t{avg_cpf:.3f}"
        )


def analyze_resets(corpus, out_dir: pathlib.Path):
    rows = read_tsv(out_dir / f"pre_{corpus}" / "resets.tsv")
    units = read_tsv(out_dir / f"pre_{corpus}" / "units.tsv")
    u_by_idx = {int(u["unit_idx"]): u for u in units}
    print(f"\n=== WARM RESETS & STICKY WATERMARK AUDIT ({corpus}, n={len(rows)}) ===")
    if not rows:
        return
    def s(k): return sum(int(x[k]) for x in rows)
    n = len(rows)
    print(
        f"cycles_total={s('cyc_total')}  mac_scatter={s('cyc_mac')}  bitsets={s('cyc_bits')}  "
        f"members={s('cyc_memb')}  dirty_lists={s('cyc_dirty')}  sections={s('cyc_sec')}  "
        f"proto_arr_hdr={s('cyc_pah')}  predef_snap={s('cyc_snap')}"
    )
    print("table\ttotal_cleared_items\tpost_pre_dirty_items\tpost_pre_ratio\ttotal_cleared_bytes")
    tables = [
        ("macro_of_ident+mac_fast_id", "mac_cleared_cnt", "mac_post_pre", s("mac_cleared_cnt") * 10),
        ("binds", "bind_dirty", "bind_post_pre", s("bind_cleared_bytes")),
        ("ident_sym_idx", "sym_dirty", "sym_post_pre", s("sym_cleared_bytes")),
        ("tag_struct_id", "tag_dirty", "tag_post_pre", s("tag_cleared_bytes")),
        ("ident_ty_extra", "ty_dirty", "ty_post_pre", s("ty_cleared_bytes")),
        ("fn_proto_idx", "proto_cnt", "proto_post_pre", s("proto_cnt") * 2),
        ("arr_ht", "arr_cnt", "arr_post_pre", s("arr_cnt") * 2),
        ("hdr_cache_ht", "hdr_cnt", "hdr_post_pre", (s("hdr_cnt") + s("hdr_ang_cnt")) * 2),
        ("members", "memb_dirty", "memb_post_pre", s("memb_dirty") * 64),
    ]
    for name, k_all, k_post, clr_b in tables:
        a = s(k_all)
        p = s(k_post)
        ratio = (p / a) if a > 0 else 0.0
        print(f"{name}\t{a}\t{p}\t{ratio:.4f}\t{clr_b}")
    print(
        f"is_macro+is_defined_bits_cleared_bytes={s('bit_words_bytes') * 2}  "
        f"defined_bloom_copied_bytes={s('bloom_bytes')}  "
        f"rodata+data+tdata_zeroed_bytes={s('rodata_z') + s('data_z') + s('tdata_z')}  "
        f"memb_l1_dirty_bits={s('memb_l1_bits')}"
    )

    # Check sticky eligibility on same_ent units
    same_total = 0
    sticky_clean_all = 0
    sticky_clean_no_pmut = 0
    sticky_clean_no_pmac = 0
    mac_mut_lines = collections.Counter()
    pmut_lines = collections.Counter()
    pmut_bits = collections.Counter()
    for r in rows:
        uid = int(r["unit_idx"])
        u = u_by_idx.get(uid)
        pmut = int(r["pre_mut_mask"], 16)
        pmac = int(r["pre_mac_dirty"])
        hoist = int(r["prev_hoist_cnt"])
        if int(r["prev_ent_id"]) >= 0:
            if pmac:
                mac_mut_lines[int(r["first_mac_mut_line"])] += 1
            if pmut:
                pmut_lines[int(r["first_pmut_line"])] += 1
                pmut_bits[r["pre_mut_mask"]] += 1
        if u is not None and int(u["same_ent"]) == 1:
            same_total += 1
            if pmut == 0:
                sticky_clean_no_pmut += 1
            if pmac == 0:
                sticky_clean_no_pmac += 1
            if pmut == 0 and pmac == 0 and hoist == 0:
                sticky_clean_all += 1
    print(
        f"same_ent_units={same_total}  pmut==0:{sticky_clean_no_pmut}  pmac_dirty==0:{sticky_clean_no_pmac}  "
        f"sticky_eligible(pmut==0&!pmac&hoist==0):{sticky_clean_all}"
    )
    print("first_mac_mut_line_hist:", dict(mac_mut_lines.most_common(15)))
    print("first_pmut_line_hist:", dict(pmut_lines.most_common(15)))
    print("pre_mut_mask_hist:", dict(pmut_bits.most_common(10)))


def analyze_units_and_lua(corpus, out_dir: pathlib.Path):
    rows = read_tsv(out_dir / f"pre_{corpus}" / "units.tsv")
    dirs = read_tsv(out_dir / f"pre_{corpus}" / "leading_dirs.tsv")
    np_rows = read_tsv(out_dir / f"pre_{corpus}_np" / "units.tsv")
    print(f"\n=== UNIT STAGE & PREAMBLE SUMMARY ({corpus}, n={len(rows)}) ===")
    if not rows:
        return
    def s(rs, k): return sum(int(x[k]) for x in rs)
    print(
        f"pooled_totals: reset={s(rows,'cyc_reset')} scan={s(rows,'cyc_scan')} "
        f"cap_chain_rest={s(rows,'cyc_cap_chain_rest')} cap_compile={s(rows,'cyc_cap_compile')} "
        f"cap_pack={s(rows,'cyc_cap_pack')} restore={s(rows,'cyc_restore')} "
        f"compile={s(rows,'cyc_compile')} write_elf={s(rows,'cyc_write_elf')}"
    )
    print(
        f"pooled_stages: READ={s(rows,'stg_read')} LEX={s(rows,'stg_lex')} INTERN={s(rows,'stg_intern')} "
        f"PP={s(rows,'stg_pp')} STRUCT={s(rows,'stg_struct')} FILE_SCOPE={s(rows,'stg_file_scope')} "
        f"FUNC_BODY={s(rows,'stg_func_body')} ENCODE={s(rows,'stg_encode')} ELF_WRITE={s(rows,'stg_elf_write')} "
        f"HDR_FE={s(rows,'hdr_fe_cyc')}"
    )
    if np_rows:
        print(
            f"nopool_stages: READ={s(np_rows,'stg_read')} LEX={s(np_rows,'stg_lex')} INTERN={s(np_rows,'stg_intern')} "
            f"PP={s(np_rows,'stg_pp')} STRUCT={s(np_rows,'stg_struct')} FILE_SCOPE={s(np_rows,'stg_file_scope')} "
            f"FUNC_BODY={s(np_rows,'stg_func_body')} ENCODE={s(np_rows,'stg_encode')} ELF_WRITE={s(np_rows,'stg_elf_write')} "
            f"HDR_FE={s(np_rows,'hdr_fe_cyc')} reset={s(np_rows,'cyc_reset')} compile={s(np_rows,'cyc_compile')}"
        )
    # Show all no-block units
    nb = [r for r in rows if r["action"] == "no-block"]
    if nb:
        print(f"no-block units ({len(nb)}):")
        d_by = {int(d["unit_idx"]): d for d in dirs}
        for r in nb[:25]:
            uid = int(r["unit_idx"])
            dd = d_by.get(uid, {})
            print(f"  [{uid}] {pathlib.Path(r['unit_path']).name} stop={r['scan_stop']} n_inc={r['raw_n_inc']} lde={r['lead_def_empty']} ldv={r['lead_def_val']} ldc={r['lead_def_complex']} lop={r['lead_other_pp']} dirs={dd.get('raw_dirs','')[:120]}")
    # Show hoist-touched or refused
    ht = [r for r in rows if r["action"] == "hoist-touched" or int(r["did_cap_refused"]) == 1]
    if ht:
        print(f"hoist-touched / refused ({len(ht)}):")
        d_by = {int(d["unit_idx"]): d for d in dirs}
        for r in ht[:20]:
            uid = int(r["unit_idx"])
            dd = d_by.get(uid, {})
            print(f"  [{uid}] {pathlib.Path(r['unit_path']).name} action={r['action']} ref={r['refusal_reason']} hoist_fail={dd.get('hoist_fail','-')} dirs={dd.get('raw_dirs','')[:100]}")
    if corpus == "lua":
        print("\n--- LUA 33 UNIT-BY-UNIT ---")
        d_by = {int(d["unit_idx"]): d for d in dirs}
        np_by = {int(u["unit_idx"]): u for u in np_rows}
        print("idx\tunit\taction\tent\tmatched/tot\thoist\tp_fe\tnp_fe\tp_hdr_fe\tnp_hdr_fe\tcap_cyc\trest_cyc\traw_dirs")
        for r in rows:
            uid = int(r["unit_idx"])
            dd = d_by.get(uid, {})
            nr = np_by.get(uid, {})
            p_fe = int(r["stg_lex"]) + int(r["stg_intern"]) + int(r["stg_pp"]) + int(r["stg_file_scope"])
            np_fe = (int(nr["stg_lex"]) + int(nr["stg_intern"]) + int(nr["stg_pp"]) + int(nr["stg_file_scope"])) if nr else 0
            cap_c = int(r["cyc_cap_chain_rest"]) + int(r["cyc_cap_compile"]) + int(r["cyc_cap_pack"])
            print(
                f"{uid}\t{pathlib.Path(r['unit_path']).name}\t{r['action']}\t{r['ent_id']}\t"
                f"{r['matched_lines']}/{r['scan_lines']}(raw={r['raw_n_inc']})\t{dd.get('hoisted_names','-')}\t"
                f"{p_fe}\t{np_fe}\t{r['hdr_fe_cyc']}\t{nr.get('hdr_fe_cyc','0')}\t{cap_c}\t{r['cyc_restore']}\t{dd.get('raw_dirs','')[:110]}"
            )


def analyze_pmu(corpus, out_dir: pathlib.Path):
    print(f"\n=== BRACKETED PMU ({corpus}) ===")
    for mode in ("reset_l1", "reset_l2", "restore_l1", "restore_l2"):
        fp = out_dir / f"pmu_{corpus}" / f"pmu_{mode}.tsv"
        if fp.exists():
            print(fp.read_text().strip())


def analyze_hdr(tag, out_dir: pathlib.Path):
    fp = out_dir / f"hdr_{tag}" / "hdr_replay_summary.tsv"
    if not fp.exists():
        return
    print(f"\n=== HEADER REPLAY / VALIDATION / BAKING ({tag}) ===")
    kv = {}
    for r in read_tsv(fp):
        kv[r["metric"]] = r["value"]
    for k in [
        "clock_mode", "total_proc_cycles", "hdr_pool_unique_headers", "hdr_pool_total_variants",
        "hdr_pool_headers_with_1_vars", "hdr_pool_headers_with_2_vars", "hdr_pool_headers_with_3_vars", "hdr_pool_headers_with_4_vars",
        "seg_ok_calls", "seg_ok_cycles", "seg_ok_fast_id_true", "seg_ok_fast_id_false",
        "seg_ok_passed", "seg_ok_failed_kw", "seg_ok_failed_dep_k0", "seg_ok_failed_dep_k1", "seg_ok_failed_dep_k2", "seg_ok_failed_sym_mnbm",
        "seg_ok_sum_dep_total", "seg_ok_sum_dep_k0", "seg_ok_sum_dep_k1", "seg_ok_sum_dep_k2", "seg_ok_sum_dep_checked",
        "seg_ok_sum_sym_total", "seg_ok_sum_sym_mnbm", "seg_ok_sum_distinct_sym_words", "seg_ok_sum_distinct_dep02_words",
        "seg_ok_sym_loop_reached", "seg_ok_sum_sym_mnbm_when_checked", "seg_ok_sum_distinct_sym_words_when_checked",
        "try_match_calls", "try_match_hits", "try_match_misses", "try_match_cycles",
        "try_vars_checked_0", "try_vars_checked_1", "try_vars_checked_2", "try_vars_checked_3", "try_vars_checked_4",
        "try_seg0_calls", "try_seg0_cycles", "try_seg0_fast_id_true", "try_seg0_fast_id_false", "try_seg0_passed",
        "try_seg0_sum_dep_total", "try_seg0_sum_dep_k0", "try_seg0_sum_dep_k1", "try_seg0_sum_dep_k2",
        "try_seg0_sum_sym_mnbm", "try_seg0_sum_distinct_sym_words", "try_seg0_sum_distinct_dep02_words",
        "cond_calls", "cond_hits", "cond_cycles",
        "replay_calls", "replay_cycles", "replay_cnt0", "replay_fast_empty1", "replay_baked_calls",
        "replay_baked_ov_fallback", "replay_slow_calls", "replay_sum_cnt", "replay_sum_nbw", "replay_sum_nbl",
        "replay_any_ov_cnt", "replay_any_low_cnt", "replay_has_pdep_cnt",
        "replay_inv_checked", "replay_inv_agree", "replay_inv_mismatch",
        "replay_contig_full_calls", "replay_contig_full_macs", "replay_sum_runs", "replay_macs_in_run4", "replay_macs_in_run8",
        "bake_calls", "bake_ok", "bake_abort", "bake_cycles", "bake_sum_cnt", "bake_sum_nbw", "bake_sum_j",
        "bake_max_cnt", "bake_max_nbw", "bake_max_j", "bake_contig_full",
        "reset_calls", "reset_persist_calls", "reset_cycles", "reset_mac_loop_cycles",
        "reset_mac_iters_total", "reset_mac_iters_above_pre", "reset_mac_need_imv_calls",
    ]:
        if k in kv:
            print(f"  {k}: {kv[k]}")
    # Fail dep idx histogram for seg_ok and try_seg0
    for pref in ("seg_ok", "try_seg0"):
        hist = {i: int(kv.get(f"{pref}_fail_dep_idx_{i}", 0)) for i in range(18) if int(kv.get(f"{pref}_fail_dep_idx_{i}", 0)) > 0}
        if hist:
            print(f"  {pref}_fail_dep_idx_hist: {hist}")
    # Percentiles from seg_ok_events.tsv
    ev_rows = read_tsv(out_dir / f"hdr_{tag}" / "seg_ok_events.tsv")
    if ev_rows:
        for col in ("dep_total", "sym_mnbm", "distinct_sym_w", "distinct_dep02_w"):
            vs = [int(r[col]) for r in ev_rows]
            print(f"  seg_ok_{col}_dist: mean={statistics.mean(vs):.2f} p50={pctile(vs,50):.1f} p95={pctile(vs,95):.1f} max={max(vs)}")
    bk_rows = read_tsv(out_dir / f"hdr_{tag}" / "bake_events.tsv")
    if bk_rows:
        for col in ("cnt", "nbw", "sum_j"):
            vs = [int(r[col]) for r in bk_rows if int(r["ok"]) == 1]
            if vs:
                print(f"  bake_{col}_dist: n={len(vs)} mean={statistics.mean(vs):.2f} p50={pctile(vs,50):.1f} p95={pctile(vs,95):.1f} max={max(vs)}")


def main():
    out_dir = pathlib.Path(sys.argv[1])
    for c in ("musl", "lua", "ctest"):
        if (out_dir / f"pre_{c}" / "units.tsv").exists():
            analyze_units_and_lua(c, out_dir)
            analyze_restores(c, out_dir)
            analyze_resets(c, out_dir)
    for c in ("musl", "lua"):
        if (out_dir / f"pmu_{c}").exists():
            analyze_pmu(c, out_dir)
    for t in ("musl", "musl_shuf", "lua", "lua_shuf", "ctest", "single_sqlite", "single_lvm"):
        if (out_dir / f"hdr_{t}" / "hdr_replay_summary.tsv").exists():
            analyze_hdr(t, out_dir)


if __name__ == "__main__":
    main()
