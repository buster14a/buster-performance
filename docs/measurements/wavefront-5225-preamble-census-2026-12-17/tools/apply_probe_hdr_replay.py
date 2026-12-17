#!/usr/bin/env python3
"""Patch an exported clean src/ copy to build probe-hdr-wf-cc (#5272 & #5273)."""
import pathlib, shutil, sys


def must_replace(text: str, old: str, new: str, label: str) -> str:
    n = text.count(old)
    if n != 1:
        sys.exit(f"PATCH ERROR [{label}]: expected 1 match, found {n}")
    return text.replace(old, new, 1)


def main() -> None:
    if len(sys.argv) != 4:
        sys.exit("usage: apply_probe_hdr_replay.py <clean_src> <dst_src> <probe_hdr_replay.h>")
    clean_src = pathlib.Path(sys.argv[1])
    dst_src = pathlib.Path(sys.argv[2])
    hdr_path = pathlib.Path(sys.argv[3])
    if dst_src.exists():
        shutil.rmtree(dst_src)
    shutil.copytree(clean_src, dst_src)
    shutil.copy2(hdr_path, dst_src / "src/buster/compiler/probe_hdr_replay.h")

    # 1. Include probe_hdr_replay.h in c_wavefront.c right after c_wavefront_base.h
    wf_c = dst_src / "src/buster/compiler/c_wavefront.c"
    t = wf_c.read_text()
    t = must_replace(
        t,
        '#include "buster/compiler/c_wavefront_base.h"\n',
        '#include "buster/compiler/c_wavefront_base.h"\n#include "buster/compiler/probe_hdr_replay.h"\n',
        "include probe_hdr_replay.h",
    )

    # Instrument wf_engine_reset_warm macro teardown loop (#5272)
    t = must_replace(
        t,
        "static void wf_engine_reset_warm(WfEngine* eng)\n{\n    eng->warm_reset_count += 1u;",
        "static void wf_engine_reset_warm(WfEngine* eng)\n{\n"
        "    const uint64_t _ph_rst_t0 = probe_h_cycles();\n"
        "    g_ph.reset_calls += 1u;\n"
        "    eng->warm_reset_count += 1u;",
        "reset_warm entry",
    )
    t = must_replace(
        t,
        "    if (persist_idents)\n    {\n        // M2.6a: Keep T1S/T1M/T1L/L2/str_pool",
        "    if (persist_idents)\n    {\n"
        "        g_ph.reset_persist_calls += 1u;\n"
        "        g_ph.reset_bit_words_bytes_sum += (uint64_t)bit_words;\n"
        "        // M2.6a: Keep T1S/T1M/T1L/L2/str_pool",
        "reset_warm persist count",
    )
    t = must_replace(
        t,
        "            if (old_mac_cnt >= m_start)\n            {\n                WfMacFast* const restrict mfid = eng->mac_fast_id;",
        "            if (old_mac_cnt >= m_start)\n            {\n"
        "                const uint64_t _ph_ml_t0 = probe_h_cycles();\n"
        "                g_ph.reset_mac_iters_total += (uint64_t)(old_mac_cnt - m_start + 1u);\n"
        "                if (eng->pre_hwm_macro >= m_start && old_mac_cnt > eng->pre_hwm_macro)\n"
        "                    g_ph.reset_mac_iters_above_pre += (uint64_t)(old_mac_cnt - eng->pre_hwm_macro);\n"
        "                else if (eng->pre_hwm_macro < m_start)\n"
        "                    g_ph.reset_mac_iters_above_pre += (uint64_t)(old_mac_cnt - m_start + 1u);\n"
        "                if (need_imv) g_ph.reset_mac_need_imv_calls += 1u;\n"
        "                WfMacFast* const restrict mfid = eng->mac_fast_id;",
        "reset_warm mac_loop start",
    )
    t = must_replace(
        t,
        "                        moi[mid_id] = 0u;\n                        memset(&mfid[mid_id], 0, sizeof(WfMacFast));\n                    }\n                }\n            }",
        "                        moi[mid_id] = 0u;\n                        memset(&mfid[mid_id], 0, sizeof(WfMacFast));\n                    }\n                }\n"
        "                g_ph.reset_mac_loop_cycles += probe_h_cycles() - _ph_ml_t0;\n"
        "            }",
        "reset_warm mac_loop end",
    )
    t = must_replace(
        t,
        "    eng->tile->alt_kind = eng->tile->buf1_kind;\n    eng->tile->alt_data = eng->tile->buf1_data;\n}\n\nstatic void wf_unmap_source",
        "    eng->tile->alt_kind = eng->tile->buf1_kind;\n    eng->tile->alt_data = eng->tile->buf1_data;\n"
        "    g_ph.reset_cycles += probe_h_cycles() - _ph_rst_t0;\n}\n\nstatic void wf_unmap_source",
        "reset_warm exit",
    )
    wf_c.write_text(t)

    # 2. Instrument c_wavefront_pp.c
    pp_c = dst_src / "src/buster/compiler/c_wavefront_pp.c"
    t = pp_c.read_text()

    # 2a. wf_hdr_try_match_cold
    t = must_replace(
        t,
        "static const WfHdrVariant* wf_hdr_try_match_cold(WfEngine* eng, uint64_t dev, uint64_t ino, uint32_t dir_idx)\n{\n    const WfHdrVariant* result;\n    bool done = false;",
        "static const WfHdrVariant* wf_hdr_try_match_cold(WfEngine* eng, uint64_t dev, uint64_t ino, uint32_t dir_idx)\n{\n"
        "    const uint64_t _ph_tm_t0 = probe_h_cycles();\n"
        "    uint64_t _ph_tm_oh = 0u;\n"
        "    uint32_t _ph_vars_checked = 0u;\n"
        "    g_ph.try_match_calls += 1u;\n"
        "    const WfHdrVariant* result;\n    bool done = false;",
        "try_match entry",
    )
    t = must_replace(
        t,
        "            while (cur != 0u)\n            {\n                const WfHdrVariant* const v = &pool->vars[cur - 1u];\n                cur = v->next_var;",
        "            while (cur != 0u)\n            {\n"
        "                const uint32_t _ph_vid = (uint32_t)(cur - 1u);\n"
        "                _ph_vars_checked += 1u;\n"
        "                const WfHdrVariant* const v = &pool->vars[cur - 1u];\n                cur = v->next_var;",
        "try_match loop",
    )
    # Track seg 0 fast_id validation details in wf_hdr_try_match_cold
    old_tm_fast = """                if (__builtin_expect(fast_id, 1))
                {
                    // M2.6a: Direct O(1) bitset check over permanent batch_id (zero hash lookups or str compares!).
                    const uint64_t* const def_bits = eng->is_defined_bits;
                    const uint64_t* const mac_bits = eng->is_macro_bits;
                    for (uint32_t di = 0u; di < dep_n; di += 1u)
                    {
                        const WfHdrDep* const d = &deps[di];
                        const uint32_t id = d->batch_id;
                        const bool is_def = (id != 0u) && (((def_bits[id >> 6] >> (id & 63u)) & 1u) != 0u);
                        if (d->kind == 0u)
                        {
                            if (is_def)
                            {
                                match = false;
                                break;
                            }
                        }
                        else
                        {
                            if (!is_def)
                            {
                                match = false;
                                break;
                            }
                            if (d->kind == 1u)
                            {
                                const uint32_t mid = (((mac_bits[id >> 6] >> (id & 63u)) & 1u) != 0u) ? eng->macro_of_ident[id] : 0u;
                                if (mid == 0u || eng->macro_def_hash[mid] != d->def_hash)
                                {
                                    match = false;
                                    break;
                                }
                            }
                        }
                    }
                    if (!match)
                    {
                        continue;
                    }
                    if (eng->has_macros)
                    {
                        const WfHdrSym* const restrict syms = pool->syms + v->sym_start;
                        uint64_t bad = 0u;
                        uint32_t si = 0u;
                        for (; si + 4u <= sym_n; si += 4u)
                        {
                            const uint32_t i0 = syms[si].must_not_be_macro ? syms[si].batch_id : 0u;
                            const uint32_t i1 = syms[si + 1u].must_not_be_macro ? syms[si + 1u].batch_id : 0u;
                            const uint32_t i2 = syms[si + 2u].must_not_be_macro ? syms[si + 2u].batch_id : 0u;
                            const uint32_t i3 = syms[si + 3u].must_not_be_macro ? syms[si + 3u].batch_id : 0u;
                            bad |= ((mac_bits[i0 >> 6] >> (i0 & 63u)) |
                                    (mac_bits[i1 >> 6] >> (i1 & 63u)) |
                                    (mac_bits[i2 >> 6] >> (i2 & 63u)) |
                                    (mac_bits[i3 >> 6] >> (i3 & 63u))) & 1u;
                        }
                        for (; si < sym_n; si += 1u)
                        {
                            const uint32_t id = syms[si].must_not_be_macro ? syms[si].batch_id : 0u;
                            bad |= (mac_bits[id >> 6] >> (id & 63u)) & 1u;
                        }
                        if (bad != 0u)
                        {
                            match = false;
                        }
                    }
                    if (match)
                    {
                        result = v;
                        done = true;
                        break;
                    }
                    continue;
                }"""

    new_tm_fast = """                if (__builtin_expect(fast_id, 1))
                {
                    const uint64_t _ph_s0_t0 = probe_h_cycles();
                    const char* _ph_fstage = "pass";
                    int32_t _ph_fdep = -1;
                    uint32_t _ph_dchk = 0u;
                    bool _ph_sym_rch = false;
                    // M2.6a: Direct O(1) bitset check over permanent batch_id (zero hash lookups or str compares!).
                    const uint64_t* const def_bits = eng->is_defined_bits;
                    const uint64_t* const mac_bits = eng->is_macro_bits;
                    for (uint32_t di = 0u; di < dep_n; di += 1u)
                    {
                        _ph_dchk += 1u;
                        const WfHdrDep* const d = &deps[di];
                        const uint32_t id = d->batch_id;
                        const bool is_def = (id != 0u) && (((def_bits[id >> 6] >> (id & 63u)) & 1u) != 0u);
                        if (d->kind == 0u)
                        {
                            if (is_def)
                            {
                                match = false;
                                _ph_fstage = "dep_k0";
                                _ph_fdep = (int32_t)di;
                                break;
                            }
                        }
                        else
                        {
                            if (!is_def)
                            {
                                match = false;
                                _ph_fstage = (d->kind == 1u) ? "dep_k1" : "dep_k2";
                                _ph_fdep = (int32_t)di;
                                break;
                            }
                            if (d->kind == 1u)
                            {
                                const uint32_t mid = (((mac_bits[id >> 6] >> (id & 63u)) & 1u) != 0u) ? eng->macro_of_ident[id] : 0u;
                                if (mid == 0u || eng->macro_def_hash[mid] != d->def_hash)
                                {
                                    match = false;
                                    _ph_fstage = "dep_k1";
                                    _ph_fdep = (int32_t)di;
                                    break;
                                }
                            }
                        }
                    }
                    if (!match)
                    {
                        const uint64_t _ph_s0_dt = probe_h_cycles() - _ph_s0_t0;
                        const uint64_t _ph_oh0 = probe_h_cycles();
                        probe_h_record_seg(&g_ph.try_seg0, g_ph.f_try_seg0, _ph_vid, true, pool, v, 0u, dep_n, 0u, sym_n, false, _ph_fstage, _ph_fdep, _ph_dchk, false, _ph_s0_dt);
                        _ph_tm_oh += probe_h_cycles() - _ph_oh0;
                        continue;
                    }
                    if (eng->has_macros)
                    {
                        _ph_sym_rch = true;
                        const WfHdrSym* const restrict syms = pool->syms + v->sym_start;
                        uint64_t bad = 0u;
                        uint32_t si = 0u;
                        for (; si + 4u <= sym_n; si += 4u)
                        {
                            const uint32_t i0 = syms[si].must_not_be_macro ? syms[si].batch_id : 0u;
                            const uint32_t i1 = syms[si + 1u].must_not_be_macro ? syms[si + 1u].batch_id : 0u;
                            const uint32_t i2 = syms[si + 2u].must_not_be_macro ? syms[si + 2u].batch_id : 0u;
                            const uint32_t i3 = syms[si + 3u].must_not_be_macro ? syms[si + 3u].batch_id : 0u;
                            bad |= ((mac_bits[i0 >> 6] >> (i0 & 63u)) |
                                    (mac_bits[i1 >> 6] >> (i1 & 63u)) |
                                    (mac_bits[i2 >> 6] >> (i2 & 63u)) |
                                    (mac_bits[i3 >> 6] >> (i3 & 63u))) & 1u;
                        }
                        for (; si < sym_n; si += 1u)
                        {
                            const uint32_t id = syms[si].must_not_be_macro ? syms[si].batch_id : 0u;
                            bad |= (mac_bits[id >> 6] >> (id & 63u)) & 1u;
                        }
                        if (bad != 0u)
                        {
                            match = false;
                            _ph_fstage = "sym_mnbm";
                        }
                    }
                    {
                        const uint64_t _ph_s0_dt = probe_h_cycles() - _ph_s0_t0;
                        const uint64_t _ph_oh0 = probe_h_cycles();
                        probe_h_record_seg(&g_ph.try_seg0, g_ph.f_try_seg0, _ph_vid, true, pool, v, 0u, dep_n, 0u, sym_n, match, _ph_fstage, _ph_fdep, _ph_dchk, _ph_sym_rch, _ph_s0_dt);
                        _ph_tm_oh += probe_h_cycles() - _ph_oh0;
                    }
                    if (match)
                    {
                        result = v;
                        done = true;
                        break;
                    }
                    continue;
                }"""
    t = must_replace(t, old_tm_fast, new_tm_fast, "try_match fast_id block")

    t = must_replace(
        t,
        "                // Check all macro dependencies (1-instruction bloom reject for undef deps!):",
        "                g_ph.try_seg0.calls += 1u;\n"
        "                g_ph.try_seg0.fast_id_false += 1u;\n"
        "                // Check all macro dependencies (1-instruction bloom reject for undef deps!):",
        "try_match hash fallback note",
    )
    t = must_replace(
        t,
        "            if (!done)\n            {\n                result = NULL;\n            }\n        }\n    }\n    return result;\n}",
        "            if (!done)\n            {\n                result = NULL;\n            }\n        }\n    }\n"
        "    if (result != NULL) g_ph.try_match_hits += 1u; else g_ph.try_match_misses += 1u;\n"
        "    g_ph.try_vars_checked_hist[_ph_vars_checked < 5u ? _ph_vars_checked : 5u] += 1u;\n"
        "    const uint64_t _ph_tm_dt = probe_h_cycles() - _ph_tm_t0;\n"
        "    g_ph.try_match_cycles += (_ph_tm_dt > _ph_tm_oh) ? (_ph_tm_dt - _ph_tm_oh) : 0u;\n"
        "    return result;\n}",
        "try_match exit",
    )

    # 2b. wf_hdr_bake_mac_seg_cold (#5272 O(N^2) linear scan census)
    t = must_replace(
        t,
        "    uint16_t result = 0xffffu;\n    const uint32_t cnt = nmac - mi;",
        "    const uint64_t _ph_bk_t0 = probe_h_cycles();\n"
        "    g_ph.bake_calls += 1u;\n"
        "    uint64_t _ph_bk_sum_j = 0u;\n"
        "    uint16_t result = 0xffffu;\n    const uint32_t cnt = nmac - mi;",
        "bake entry",
    )
    t = must_replace(
        t,
        "            for (uint32_t j = 0u; j < nbw; j += 1u)\n            {\n                if (bb[j].w == w)",
        "            for (uint32_t j = 0u; j < nbw; j += 1u)\n            {\n                _ph_bk_sum_j += 1u;\n                if (bb[j].w == w)",
        "bake inner j count",
    )
    t = must_replace(
        t,
        "            result = (uint16_t)(sidx + 1u);\n        }\n    }\n    return result;\n}",
        "            result = (uint16_t)(sidx + 1u);\n"
        "            const uint64_t _ph_bk_dt = probe_h_cycles() - _ph_bk_t0;\n"
        "            bool _ph_cfull = false; uint32_t _ph_nruns = 0u, _ph_r4 = 0u, _ph_r8 = 0u;\n"
        "            probe_h_check_runs(d_id, cnt, &_ph_cfull, &_ph_nruns, &_ph_r4, &_ph_r8);\n"
        "            g_ph.bake_ok += 1u;\n"
        "            g_ph.bake_cycles += _ph_bk_dt;\n"
        "            g_ph.bake_sum_cnt += cnt;\n"
        "            g_ph.bake_sum_nbw += nbw;\n"
        "            g_ph.bake_sum_nbl += nbl;\n"
        "            g_ph.bake_sum_j += _ph_bk_sum_j;\n"
        "            if (cnt > g_ph.bake_max_cnt) g_ph.bake_max_cnt = cnt;\n"
        "            if (nbw > g_ph.bake_max_nbw) g_ph.bake_max_nbw = nbw;\n"
        "            if (_ph_bk_sum_j > g_ph.bake_max_j) g_ph.bake_max_j = _ph_bk_sum_j;\n"
        "            if (_ph_cfull) g_ph.bake_contig_full += 1u;\n"
        "            if (g_ph.f_bakes != NULL) fprintf(g_ph.f_bakes, \"%u\\t%u\\t%u\\t%u\\t%llu\\t1\\t%u\\t%u\\t%llu\\n\", g_ph.cur_unit_idx, cnt, nbw, nbl, (unsigned long long)_ph_bk_sum_j, _ph_cfull ? 1u : 0u, _ph_nruns, (unsigned long long)_ph_bk_dt);\n"
        "        }\n    }\n"
        "    if (result == 0xffffu)\n"
        "    {\n"
        "        const uint64_t _ph_bk_dt = probe_h_cycles() - _ph_bk_t0;\n"
        "        g_ph.bake_abort += 1u;\n"
        "        g_ph.bake_cycles += _ph_bk_dt;\n"
        "        g_ph.bake_sum_j += _ph_bk_sum_j;\n"
        "        if (g_ph.f_bakes != NULL) fprintf(g_ph.f_bakes, \"%u\\t%u\\t0\\t0\\t%llu\\t0\\t0\\t0\\t%llu\\n\", g_ph.cur_unit_idx, cnt, (unsigned long long)_ph_bk_sum_j, (unsigned long long)_ph_bk_dt);\n"
        "    }\n"
        "    return result;\n}",
        "bake exit",
    )

    # 2c. wf_hdr_replay_seg_cold (#5272 dual-check overlap invariant, cnt/nbw/nbl, contiguity, cycles)
    t = must_replace(
        t,
        "    WfHdrReplayPool* const pool = eng->hdr_pool;\n    WfTile* const tile = eng->tile;\n    const bool parent_rec = eng->hdr_rec_active;",
        "    const uint64_t _ph_rp_t0 = probe_h_cycles();\n"
        "    uint64_t _ph_rp_oh = 0u;\n"
        "    g_ph.replay_calls += 1u;\n"
        "    WfHdrReplayPool* const pool = eng->hdr_pool;\n    WfTile* const tile = eng->tile;\n    const bool parent_rec = eng->hdr_rec_active;",
        "replay entry",
    )
    t = must_replace(
        t,
        "    const uint32_t nmac = sg.mac_b;\n    uint32_t mi = sg.mac_a;",
        "    const uint32_t nmac = sg.mac_b;\n    uint32_t mi = sg.mac_a;\n"
        "    if (nmac == mi) g_ph.replay_cnt0 += 1u;",
        "replay cnt0",
    )
    t = must_replace(
        t,
        "                has_def = true;\n                any_def = true;\n                mi = nmac;\n            }\n        }",
        "                has_def = true;\n                any_def = true;\n                mi = nmac;\n"
        "                g_ph.replay_fast_empty1 += 1u;\n            }\n        }",
        "replay fast_empty1",
    )
    t = must_replace(
        t,
        "                uint32_t any_ov = 0u;\n                uint32_t any_low = 0u;\n                for (uint32_t k = 0u; k < cnt; k += 1u)\n                {\n                    const uint32_t bk = b_ids[k];\n                    any_ov |= (uint32_t)mac_of_id[bk];\n                    any_low |= (uint32_t)(bk <= sid_hwm);\n                }\n                if (__builtin_expect(any_ov == 0u, 1))",
        "                uint32_t any_ov = 0u;\n                uint32_t any_low = 0u;\n                for (uint32_t k = 0u; k < cnt; k += 1u)\n                {\n                    const uint32_t bk = b_ids[k];\n                    any_ov |= (uint32_t)mac_of_id[bk];\n                    any_low |= (uint32_t)(bk <= sid_hwm);\n                }\n"
        "                {\n"
        "                    const uint64_t _ph_oh0 = probe_h_cycles();\n"
        "                    const WfBakedBit* const _ph_bb = pool->baked_bits + bs->bit_off;\n"
        "                    const uint32_t _ph_nbw = bs->bit_cnt;\n"
        "                    uint64_t _ph_ov_imb = 0u;\n"
        "                    for (uint32_t _ph_k = 0u; _ph_k < _ph_nbw; _ph_k += 1u) _ph_ov_imb |= imb[_ph_bb[_ph_k].w] & _ph_bb[_ph_k].m;\n"
        "                    const bool _ph_b_moi = (any_ov != 0u);\n"
        "                    const bool _ph_b_imb = (_ph_ov_imb != 0u);\n"
        "                    g_ph.replay_inv_checked += 1u;\n"
        "                    if (_ph_b_moi == _ph_b_imb) g_ph.replay_inv_agree += 1u;\n"
        "                    else {\n"
        "                        g_ph.replay_inv_mismatch += 1u;\n"
        "                        if (_ph_b_moi && !_ph_b_imb) g_ph.replay_inv_mismatch_moi1_imb0 += 1u;\n"
        "                        else g_ph.replay_inv_mismatch_moi0_imb1 += 1u;\n"
        "                    }\n"
        "                    g_ph.replay_baked_calls += 1u;\n"
        "                    g_ph.replay_sum_cnt += cnt;\n"
        "                    g_ph.replay_sum_nbw += _ph_nbw;\n"
        "                    g_ph.replay_sum_nbl += bs->bl_cnt;\n"
        "                    if (any_ov != 0u) { g_ph.replay_any_ov_cnt += 1u; g_ph.replay_baked_ov_fallback += 1u; }\n"
        "                    if (any_low != 0u) g_ph.replay_any_low_cnt += 1u;\n"
        "                    if (has_pdep) g_ph.replay_has_pdep_cnt += 1u;\n"
        "                    bool _ph_cfull = false; uint32_t _ph_nruns = 0u, _ph_r4 = 0u, _ph_r8 = 0u;\n"
        "                    probe_h_check_runs(b_ids, cnt, &_ph_cfull, &_ph_nruns, &_ph_r4, &_ph_r8);\n"
        "                    if (_ph_cfull) { g_ph.replay_contig_full_calls += 1u; g_ph.replay_contig_full_macs += cnt; }\n"
        "                    g_ph.replay_sum_runs += _ph_nruns;\n"
        "                    g_ph.replay_macs_in_run4 += _ph_r4;\n"
        "                    g_ph.replay_macs_in_run8 += _ph_r8;\n"
        "                    _ph_rp_oh += probe_h_cycles() - _ph_oh0;\n"
        "                }\n"
        "                if (__builtin_expect(any_ov == 0u, 1))",
        "replay baked dual-check + contiguity",
    )
    t = must_replace(
        t,
        "        if (__builtin_expect(!has_pdep, 1))\n        {\n            for (; mi < nmac; mi += 1u)",
        "        if (mi < nmac) { g_ph.replay_slow_calls += 1u; g_ph.replay_sum_slow_macs += (nmac - mi); }\n"
        "        if (__builtin_expect(!has_pdep, 1))\n        {\n            for (; mi < nmac; mi += 1u)",
        "replay slow count",
    )
    t = must_replace(
        t,
        "    const uint32_t nfill = fill + fit;\n    tile->count = nfill;\n    return nfill;\n}",
        "    const uint32_t nfill = fill + fit;\n    tile->count = nfill;\n"
        "    const uint64_t _ph_rp_dt = probe_h_cycles() - _ph_rp_t0;\n"
        "    g_ph.replay_cycles += (_ph_rp_dt > _ph_rp_oh) ? (_ph_rp_dt - _ph_rp_oh) : 0u;\n"
        "    return nfill;\n}",
        "replay exit",
    )

    # 2d. wf_hdr_seg_ok_cold (#5273 exact pre-build gate!)
    old_seg_ok = """static bool wf_hdr_seg_ok_cold(const WfEngine* eng, const WfHdrVariant* v, uint32_t seg)
{
    const WfHdrReplayPool* const pool = eng->hdr_pool;
    const WfHdrSeg sg = wf_hdr_seg_bounds(pool, v, seg);
    const bool fast_id = eng->batch_ident_persist && v->batch_epoch != 0u && v->batch_epoch == eng->batch_ident_epoch;
    bool ok = ((eng->is_macro_bits[0] & v->used_kw_mask[0]) | (eng->is_macro_bits[1] & v->used_kw_mask[1])) == 0u;
    for (uint32_t di = sg.dep_a; ok && di < sg.dep_b; di += 1u)
    {
        const WfHdrDep* const d = &pool->deps[v->dep_start + di];
        const uint32_t id = fast_id ? d->batch_id : wf_lookup_ident_ro_len_hash(eng, pool->strs + d->name_off, d->name_len, d->hash);
        const bool is_def = id != 0u && (((eng->is_defined_bits[id >> 6] >> (id & 63u)) & 1u) != 0u);
        if (d->kind == 0u)
        {
            ok = !is_def;
        }
        else
        {
            ok = is_def;
            if (ok && d->kind == 1u)
            {
                const uint32_t mid = (((eng->is_macro_bits[id >> 6] >> (id & 63u)) & 1u) != 0u) ? eng->macro_of_ident[id] : 0u;
                ok = mid != 0u && eng->macro_def_hash[mid] == d->def_hash;
            }
        }
    }
    if (ok && eng->has_macros)
    {
        if (__builtin_expect(fast_id, 1))
        {
            const WfHdrSym* const restrict syms = pool->syms + v->sym_start;
            const uint64_t* const restrict mac_bits = eng->is_macro_bits;
            uint64_t bad = 0u;
            uint32_t si = sg.sym_a;
            for (; si + 4u <= sg.sym_b; si += 4u)
            {
                const uint32_t i0 = syms[si].must_not_be_macro ? syms[si].batch_id : 0u;
                const uint32_t i1 = syms[si + 1u].must_not_be_macro ? syms[si + 1u].batch_id : 0u;
                const uint32_t i2 = syms[si + 2u].must_not_be_macro ? syms[si + 2u].batch_id : 0u;
                const uint32_t i3 = syms[si + 3u].must_not_be_macro ? syms[si + 3u].batch_id : 0u;
                bad |= ((mac_bits[i0 >> 6] >> (i0 & 63u)) |
                        (mac_bits[i1 >> 6] >> (i1 & 63u)) |
                        (mac_bits[i2 >> 6] >> (i2 & 63u)) |
                        (mac_bits[i3 >> 6] >> (i3 & 63u))) & 1u;
            }
            for (; si < sg.sym_b; si += 1u)
            {
                const uint32_t id = syms[si].must_not_be_macro ? syms[si].batch_id : 0u;
                bad |= (mac_bits[id >> 6] >> (id & 63u)) & 1u;
            }
            if (bad != 0u)
            {
                ok = false;
            }
        }
        else
        {
            for (uint32_t si = sg.sym_a; ok && si < sg.sym_b; si += 1u)
            {
                const WfHdrSym* const sy = &pool->syms[v->sym_start + si];
                if (sy->must_not_be_macro != 0u)
                {
                    const uint32_t id = wf_lookup_ident_ro_len_hash(eng, pool->strs + sy->name_off, sy->name_len, sy->hash);
                    ok = id == 0u || (((eng->is_macro_bits[id >> 6] >> (id & 63u)) & 1u) == 0u);
                }
            }
        }
    }
    return ok;
}"""

    new_seg_ok = """static bool wf_hdr_seg_ok_cold(const WfEngine* eng, const WfHdrVariant* v, uint32_t seg)
{
    const uint64_t _ph_so_t0 = probe_h_cycles();
    const WfHdrReplayPool* const pool = eng->hdr_pool;
    const WfHdrSeg sg = wf_hdr_seg_bounds(pool, v, seg);
    const bool fast_id = eng->batch_ident_persist && v->batch_epoch != 0u && v->batch_epoch == eng->batch_ident_epoch;
    bool ok = ((eng->is_macro_bits[0] & v->used_kw_mask[0]) | (eng->is_macro_bits[1] & v->used_kw_mask[1])) == 0u;
    const char* _ph_fstage = ok ? "pass" : "kw_mask";
    int32_t _ph_fdep = -1;
    uint32_t _ph_dchk = 0u;
    bool _ph_sym_rch = false;
    for (uint32_t di = sg.dep_a; ok && di < sg.dep_b; di += 1u)
    {
        _ph_dchk += 1u;
        const WfHdrDep* const d = &pool->deps[v->dep_start + di];
        const uint32_t id = fast_id ? d->batch_id : wf_lookup_ident_ro_len_hash(eng, pool->strs + d->name_off, d->name_len, d->hash);
        const bool is_def = id != 0u && (((eng->is_defined_bits[id >> 6] >> (id & 63u)) & 1u) != 0u);
        if (d->kind == 0u)
        {
            ok = !is_def;
            if (!ok) { _ph_fstage = "dep_k0"; _ph_fdep = (int32_t)(di - sg.dep_a); }
        }
        else
        {
            ok = is_def;
            if (!ok) { _ph_fstage = (d->kind == 1u) ? "dep_k1" : "dep_k2"; _ph_fdep = (int32_t)(di - sg.dep_a); }
            if (ok && d->kind == 1u)
            {
                const uint32_t mid = (((eng->is_macro_bits[id >> 6] >> (id & 63u)) & 1u) != 0u) ? eng->macro_of_ident[id] : 0u;
                ok = mid != 0u && eng->macro_def_hash[mid] == d->def_hash;
                if (!ok) { _ph_fstage = "dep_k1"; _ph_fdep = (int32_t)(di - sg.dep_a); }
            }
        }
    }
    if (ok && eng->has_macros)
    {
        _ph_sym_rch = true;
        if (__builtin_expect(fast_id, 1))
        {
            const WfHdrSym* const restrict syms = pool->syms + v->sym_start;
            const uint64_t* const restrict mac_bits = eng->is_macro_bits;
            uint64_t bad = 0u;
            uint32_t si = sg.sym_a;
            for (; si + 4u <= sg.sym_b; si += 4u)
            {
                const uint32_t i0 = syms[si].must_not_be_macro ? syms[si].batch_id : 0u;
                const uint32_t i1 = syms[si + 1u].must_not_be_macro ? syms[si + 1u].batch_id : 0u;
                const uint32_t i2 = syms[si + 2u].must_not_be_macro ? syms[si + 2u].batch_id : 0u;
                const uint32_t i3 = syms[si + 3u].must_not_be_macro ? syms[si + 3u].batch_id : 0u;
                bad |= ((mac_bits[i0 >> 6] >> (i0 & 63u)) |
                        (mac_bits[i1 >> 6] >> (i1 & 63u)) |
                        (mac_bits[i2 >> 6] >> (i2 & 63u)) |
                        (mac_bits[i3 >> 6] >> (i3 & 63u))) & 1u;
            }
            for (; si < sg.sym_b; si += 1u)
            {
                const uint32_t id = syms[si].must_not_be_macro ? syms[si].batch_id : 0u;
                bad |= (mac_bits[id >> 6] >> (id & 63u)) & 1u;
            }
            if (bad != 0u)
            {
                ok = false;
                _ph_fstage = "sym_mnbm";
            }
        }
        else
        {
            for (uint32_t si = sg.sym_a; ok && si < sg.sym_b; si += 1u)
            {
                const WfHdrSym* const sy = &pool->syms[v->sym_start + si];
                if (sy->must_not_be_macro != 0u)
                {
                    const uint32_t id = wf_lookup_ident_ro_len_hash(eng, pool->strs + sy->name_off, sy->name_len, sy->hash);
                    ok = id == 0u || (((eng->is_macro_bits[id >> 6] >> (id & 63u)) & 1u) == 0u);
                    if (!ok) _ph_fstage = "sym_mnbm";
                }
            }
        }
    }
    const uint64_t _ph_so_dt = probe_h_cycles() - _ph_so_t0;
    probe_h_record_seg(&g_ph.seg_ok, g_ph.f_seg_ok, seg, fast_id, pool, v, sg.dep_a, sg.dep_b, sg.sym_a, sg.sym_b, ok, _ph_fstage, _ph_fdep, _ph_dchk, _ph_sym_rch, _ph_so_dt);
    return ok;
}"""
    t = must_replace(t, old_seg_ok, new_seg_ok, "wf_hdr_seg_ok_cold")

    # 2e. wf_cond_hdr_try_cold
    t = must_replace(
        t,
        "    bool allow_build, uint64_t* out_pos)\n{\n    bool result;\n    bool done = false;",
        "    bool allow_build, uint64_t* out_pos)\n{\n"
        "    const uint64_t _ph_ch_t0 = probe_h_cycles();\n"
        "    g_ph.cond_calls += 1u;\n"
        "    bool result;\n    bool done = false;",
        "cond_hdr entry",
    )
    t = must_replace(
        t,
        "            }\n        }\n    }\n    return result;\n}\n\nBUSTER_WF_WARM_FE\nstatic uint64_t wf_pp_push_cached_hdr_cold",
        "            }\n        }\n    }\n"
        "    if (result) g_ph.cond_hits += 1u;\n"
        "    g_ph.cond_cycles += probe_h_cycles() - _ph_ch_t0;\n"
        "    return result;\n}\n\nBUSTER_WF_WARM_FE\nstatic uint64_t wf_pp_push_cached_hdr_cold",
        "cond_hdr exit",
    )
    pp_c.write_text(t)

    # 3. Hook init/unit_idx/dump in tools/wavefront/wf_cc.c
    wf_cc = dst_src / "tools/wavefront/wf_cc.c"
    t = wf_cc.read_text()
    t = must_replace(
        t,
        '    cli->tool = "buster-wf-cc";',
        '    probe_h_init();\n    cli->tool = "buster-wf-cc";',
        "wf_cc init",
    )
    t = must_replace(
        t,
        "                for (uint32_t fi = 0u; fi < in_count; fi += 1u)\n                {",
        "                for (uint32_t fi = 0u; fi < in_count; fi += 1u)\n                {\n                    g_ph.cur_unit_idx = fi;",
        "wf_cc unit_idx",
    )
    t = must_replace(
        t,
        "                    _exit(0);\n                }",
        "                    probe_h_dump_summary(&eng);\n                    _exit(0);\n                }",
        "wf_cc finish",
    )
    wf_cc.write_text(t)
    print("OK: patched probe-hdr-replay cleanly into", dst_src)


if __name__ == "__main__":
    main()
