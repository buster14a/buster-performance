#!/usr/bin/env python3
"""
Apply disposable Sub-Census 4C (#5270) complex-template census probe to a disposable repo copy.
Zero production changes; produces 100% SHA-256 byte-identical .o outputs.
"""
import os, shutil, sys

repo = sys.argv[1]
probe_hdr = sys.argv[2]
shutil.copyfile(probe_hdr, os.path.join(repo, "src/buster/compiler/probe_4c.h"))

def patch_file(rel, replacements):
    path = os.path.join(repo, rel)
    with open(path, "r") as f:
        text = f.read()
    for old, new in replacements:
        if old not in text:
            raise RuntimeError(f"Anchor not found in {rel}:\n{old[:240]}")
        if text.count(old) != 1:
            raise RuntimeError(f"Anchor matched {text.count(old)} times in {rel}:\n{old[:240]}")
        text = text.replace(old, new, 1)
    with open(path, "w") as f:
        f.write(text)
    print(f"patched {rel}")

# 1. Include probe_4c.h at top of c_wavefront_pp.c (after helpers or right after c_wavefront_intern.c in c_wavefront.c)
patch_file("src/buster/compiler/c_wavefront.c", [
    (
        '#include "buster/compiler/c_wavefront_pp.c"',
        '#include "buster/compiler/probe_4c.h"\n#include "buster/compiler/c_wavefront_pp.c"'
    ),
])

# 2. Instrument c_wavefront_pp.c
# 2a. Always populate eng->macro_def_hash[mid] on #define (even in single-TU mode!) so (name, def_hash) works everywhere
DEF_EMPTY_OLD = """                wf_pp_install_macro_hashed(eng, id, &m, is_new_ident, np, name_len, hash, t1e);
                if (__builtin_expect(eng->batch_mode || eng->hdr_cache_enabled, 0))
                {
                    const uint32_t mid = eng->macro_of_ident[id];
                    const uint64_t dh = UINT64_C(0x1111111111111111);
                    if (mid != 0u) eng->macro_def_hash[mid] = dh;
                    if (__builtin_expect(eng->hdr_rec_active, 0))
                    {
                        wf_hdr_rec_mac_eff_cold(eng, id, np, name_len, 1u, 0u, 0u, dh);
                    }
                }"""
DEF_EMPTY_NEW = """                wf_pp_install_macro_hashed(eng, id, &m, is_new_ident, np, name_len, hash, t1e);
                {
                    const uint32_t mid = eng->macro_of_ident[id];
                    const uint64_t dh = UINT64_C(0x1111111111111111);
                    if (mid != 0u && mid < eng->macro_cap) eng->macro_def_hash[mid] = dh;
                    if (__builtin_expect((eng->batch_mode || eng->hdr_cache_enabled) && eng->hdr_rec_active, 0))
                    {
                        wf_hdr_rec_mac_eff_cold(eng, id, np, name_len, 1u, 0u, 0u, dh);
                    }
                }"""

DEF_BODY_OLD = """                wf_pp_install_macro_hashed(eng, id, &m, is_new_ident, np, name_len, hash, t1e);
                const uint32_t mid = eng->macro_of_ident[id];
                if (__builtin_expect(eng->batch_mode || eng->hdr_cache_enabled, 0))
                {
                    const uint64_t dh = wf_hash_bytes64(src + after_name, (uint32_t)raw_len);
                    if (mid != 0u) eng->macro_def_hash[mid] = dh;
                    if (__builtin_expect(eng->hdr_rec_active, 0))
                    {
                        wf_hdr_rec_mac_eff_cold(eng, id, np, name_len, 3u, (uint32_t)after_name, (uint32_t)raw_len, dh);
                    }
                }"""
DEF_BODY_NEW = """                wf_pp_install_macro_hashed(eng, id, &m, is_new_ident, np, name_len, hash, t1e);
                const uint32_t mid = eng->macro_of_ident[id];
                {
                    const uint64_t dh = wf_hash_bytes64(src + after_name, (uint32_t)raw_len);
                    if (mid != 0u && mid < eng->macro_cap) eng->macro_def_hash[mid] = dh;
                    if (__builtin_expect((eng->batch_mode || eng->hdr_cache_enabled) && eng->hdr_rec_active, 0))
                    {
                        wf_hdr_rec_mac_eff_cold(eng, id, np, name_len, 3u, (uint32_t)after_name, (uint32_t)raw_len, dh);
                    }
                }"""

# 2b. Instrument nested-call AVX-512 param scan at c_wavefront_pp.c:12363-12386
NEST_SCAN_OLD = """                    const uint32_t sbs = sm->tok_start;
                    const uint32_t sbn = sm->tok_count;
                    uint16_t sm_raw_pmask = 0u;
                    uint16_t sm_nonraw_pmask = 0u;
                    const __m512i vpar_sm = _mm512_set1_epi8((char)WF_TOK_PP_PARAM);
                    for (uint32_t sbi = 0u; sbi < sbn; sbi += 64u)
                    {
                        const uint32_t rem = sbn - sbi;
                        const uint64_t lim = rem >= 64u ? ~UINT64_C(0) : ((UINT64_C(1) << rem) - 1u);
                        uint64_t pm = (uint64_t)_mm512_cmpeq_epi8_mask(_mm512_loadu_si512((const void*)(eng->pp_tok_kind + sbs + sbi)), vpar_sm) & lim;
                        while (pm != 0u)
                        {
                            const uint32_t pos = sbs + sbi + (uint32_t)__builtin_ctzll(pm);
                            pm &= pm - 1u;
                            const uint32_t pid = eng->pp_tok_data[pos];
                            if (pid >= sm->param_count) { ok = false; break; }
                            if ((eng->pp_tok_flags[pos] & (BUSTER_WF_PP_PARAM_RAW | BUSTER_WF_PP_PARAM_STR)) != 0u)
                                sm_raw_pmask |= (uint16_t)(1u << pid);
                            else
                                sm_nonraw_pmask |= (uint16_t)(1u << pid);
                        }
                        if (!ok) break;
                    }"""
NEST_SCAN_NEW = """                    const uint32_t sbs = sm->tok_start;
                    const uint32_t sbn = sm->tok_count;
                    uint16_t sm_raw_pmask = 0u;
                    uint16_t sm_nonraw_pmask = 0u;
                    const uint64_t wf4c_ns_t0 = wf4c_rdtsc_fence();
                    uint64_t wf4c_ns_iters = 0u;
                    uint64_t wf4c_ns_phits = 0u;
                    const __m512i vpar_sm = _mm512_set1_epi8((char)WF_TOK_PP_PARAM);
                    for (uint32_t sbi = 0u; sbi < sbn; sbi += 64u)
                    {
                        wf4c_ns_iters += 1u;
                        const uint32_t rem = sbn - sbi;
                        const uint64_t lim = rem >= 64u ? ~UINT64_C(0) : ((UINT64_C(1) << rem) - 1u);
                        uint64_t pm = (uint64_t)_mm512_cmpeq_epi8_mask(_mm512_loadu_si512((const void*)(eng->pp_tok_kind + sbs + sbi)), vpar_sm) & lim;
                        while (pm != 0u)
                        {
                            wf4c_ns_phits += 1u;
                            const uint32_t pos = sbs + sbi + (uint32_t)__builtin_ctzll(pm);
                            pm &= pm - 1u;
                            const uint32_t pid = eng->pp_tok_data[pos];
                            if (pid >= sm->param_count) { ok = false; break; }
                            if ((eng->pp_tok_flags[pos] & (BUSTER_WF_PP_PARAM_RAW | BUSTER_WF_PP_PARAM_STR)) != 0u)
                                sm_raw_pmask |= (uint16_t)(1u << pid);
                            else
                                sm_nonraw_pmask |= (uint16_t)(1u << pid);
                        }
                        if (!ok) break;
                    }
                    {
                        const uint64_t wf4c_ns_dt = wf4c_rdtsc_fence() - wf4c_ns_t0;
                        if (g_wf4c_cur_complex_entry != NULL)
                        {
                            g_wf4c_cur_complex_entry->nested_param_scans += 1u;
                            g_wf4c_cur_complex_entry->nested_scan_zmm_iters += wf4c_ns_iters;
                            g_wf4c_cur_complex_entry->nested_scan_param_hits += wf4c_ns_phits;
                            g_wf4c_cur_complex_entry->nested_scan_tsc += wf4c_ns_dt;
                        }
                    }"""

# 2c. Instrument wf_pp_compile_tmpl_cold: clean-path rejection reasons, batch cache hits, complex compile rdtsc + Pass-2 force-stream
TMPL_START_OLD = """    wf_pp_sync_mac_fast(eng, mid, mac);
    const bool is_func = (mac->mac_kind == WF_MAC_FUNC);
    bool done = false;
    const bool batch_cache_elig = eng->batch_ident_persist && eng->hdr_pool != NULL;
    const uint64_t def_hash = (batch_cache_elig && mid != 0u && mid < BUSTER_WF_MAX_MACROS) ? eng->macro_def_hash[mid] : 0u;
    const bool use_batch_cache = def_hash != 0u;
    bool cache_hit = false;
    if (use_batch_cache && wf_pp_batch_tmpl_lookup_cold(eng, mid, mac, mac_gen, def_hash))
    {
        done = true;
        cache_hit = true;
    }
    if (!done && ((mac->mac_kind != WF_MAC_SINGLE && mac->mac_kind != WF_MAC_OBJECT && !is_func) ||
                  (is_func && (mac->param_count > 16u || wf_pp_mac_has_va_paste(eng, mac))) ||
                  (mac->mac_kind != WF_MAC_SINGLE && mac->tok_count > 1024u)))
    {
        if (mid != 0u && mid < BUSTER_WF_MAX_MACROS) eng->macro_pdep[mid] = UINT32_MAX;
        mac->cached_gen = mac_gen;
        mac->cached_mode = 8u;
        done = true;
    }

    if (!done && (mac->flags & BUSTER_WF_MAC_HAS_PASTE) == 0u && mac->mac_kind != WF_MAC_SINGLE)"""

TMPL_START_NEW = """    wf_pp_sync_mac_fast(eng, mid, mac);
    g_wf4c_total_compile_tmpl_calls += 1u;
    Wf4cEntry* const wf4c_e = wf4c_get_entry(eng, mid, mac);
    uint8_t wf4c_rej = WF4C_REJ_NONE;
    const bool is_func = (mac->mac_kind == WF_MAC_FUNC);
    bool done = false;
    const bool batch_cache_elig = eng->batch_ident_persist && eng->hdr_pool != NULL;
    const uint64_t def_hash = (batch_cache_elig && mid != 0u && mid < BUSTER_WF_MAX_MACROS) ? eng->macro_def_hash[mid] : 0u;
    const bool use_batch_cache = def_hash != 0u;
    bool cache_hit = false;
    if (use_batch_cache && wf_pp_batch_tmpl_lookup_cold(eng, mid, mac, mac_gen, def_hash))
    {
        done = true;
        cache_hit = true;
        g_wf4c_total_batch_hits += 1u;
        if (wf4c_e != NULL) wf4c_e->batch_cache_hits += 1u;
    }
    if (!done && ((mac->mac_kind != WF_MAC_SINGLE && mac->mac_kind != WF_MAC_OBJECT && !is_func) ||
                  (is_func && (mac->param_count > 16u || wf_pp_mac_has_va_paste(eng, mac))) ||
                  (mac->mac_kind != WF_MAC_SINGLE && mac->tok_count > 1024u)))
    {
        if (mid != 0u && mid < BUSTER_WF_MAX_MACROS) eng->macro_pdep[mid] = UINT32_MAX;
        mac->cached_gen = mac_gen;
        mac->cached_mode = 8u;
        done = true;
        g_wf4c_total_limit_cm8 += 1u;
    }
    if (!done)
    {
        if ((mac->flags & BUSTER_WF_MAC_HAS_PASTE) != 0u) wf4c_rej = WF4C_REJ_HAS_PASTE;
        else if (mac->mac_kind == WF_MAC_SINGLE) wf4c_rej = WF4C_REJ_OUTER_SINGLE;
    }

    if (!done && (mac->flags & BUSTER_WF_MAC_HAS_PASTE) == 0u && mac->mac_kind != WF_MAC_SINGLE)"""

TMPL_REJ1_OLD = """                            if (out_n >= 128u) { clean = false; break; }"""
TMPL_REJ1_NEW = """                            if (out_n >= 128u) { clean = false; wf4c_rej = WF4C_REJ_STACK_LIMIT_128; break; }"""

TMPL_REJ2_OLD = """                    clean = false;
                    break;
                }
                wf_pp_pdep_add(pdeps, &npdeps, pdep_bloom, &pdep_ovf, self_id, bd);
            }
            else if (bk == WF_TOK_PP_PARAM)
            {
                const uint32_t bd = bds[i];
                if (!is_func || bd >= mac->param_count) { clean = false; break; }
                param_uses += 1u;
                if ((bfls[i] & BUSTER_WF_PP_PARAM_STR) != 0u) has_str = true;
                else exp_pmask |= (uint16_t)(1u << bd);
            }
            else if (bk == WF_TOK_FLOAT)
            {
                has_flt = true;
            }
            else if (bk == WF_TOK_MACRO_IDENT || bk == WF_TOK_OTHER || bk == WF_TOK_PP_EMPTY ||
                     bk == WF_TOK_PP_STR || bk == WF_TOK_PP_NUMBER || bk == WF_TOK_PP_PLACEMARKER)
            {
                clean = false;
                break;
            }
            if (did_fold)
            {
                if (out_n >= 128u) { clean = false; break; }"""

TMPL_REJ2_NEW = """                    if (sm != NULL)
                    {
                        if (sm->mac_kind == WF_MAC_OBJECT)
                        {
                            if (sm->cached_mode != 5u || sm->cached_gen != mac_gen) wf4c_rej = WF4C_REJ_NESTED_OBJ_UNCACHED;
                            else if (sm->cached_need == 0u || sm->cached_need > 32u || (did_fold ? out_n : i) + (uint32_t)sm->cached_need > 128u ||
                                     smid >= BUSTER_WF_MAX_MACROS || eng->macro_pdep[smid] == UINT32_MAX) wf4c_rej = WF4C_REJ_NESTED_OBJ_SIZE_DEP;
                            else wf4c_rej = WF4C_REJ_NESTED_OBJ_SUBMAC;
                        }
                        else if (sm->mac_kind == WF_MAC_FUNC) wf4c_rej = WF4C_REJ_NESTED_FUNC;
                        else if (sm->mac_kind == WF_MAC_DYNAMIC) wf4c_rej = WF4C_REJ_NESTED_DYNAMIC;
                        else if (sm->mac_kind == WF_MAC_SINGLE) wf4c_rej = WF4C_REJ_NESTED_SINGLE_NONPLAIN;
                        else if (sm->mac_kind == WF_MAC_EMPTY) wf4c_rej = WF4C_REJ_NESTED_EMPTY_LIMIT;
                        else wf4c_rej = WF4C_REJ_CLEAN_CAP_OR_OTHER;
                    }
                    else wf4c_rej = WF4C_REJ_CLEAN_CAP_OR_OTHER;
                    clean = false;
                    break;
                }
                wf_pp_pdep_add(pdeps, &npdeps, pdep_bloom, &pdep_ovf, self_id, bd);
            }
            else if (bk == WF_TOK_PP_PARAM)
            {
                const uint32_t bd = bds[i];
                if (!is_func || bd >= mac->param_count) { clean = false; wf4c_rej = WF4C_REJ_SPECIAL_TOK; break; }
                param_uses += 1u;
                if ((bfls[i] & BUSTER_WF_PP_PARAM_STR) != 0u) has_str = true;
                else exp_pmask |= (uint16_t)(1u << bd);
            }
            else if (bk == WF_TOK_FLOAT)
            {
                has_flt = true;
            }
            else if (bk == WF_TOK_MACRO_IDENT || bk == WF_TOK_OTHER || bk == WF_TOK_PP_EMPTY ||
                     bk == WF_TOK_PP_STR || bk == WF_TOK_PP_NUMBER || bk == WF_TOK_PP_PLACEMARKER)
            {
                clean = false;
                wf4c_rej = WF4C_REJ_SPECIAL_TOK;
                break;
            }
            if (did_fold)
            {
                if (out_n >= 128u) { clean = false; wf4c_rej = WF4C_REJ_STACK_LIMIT_128; break; }"""

TMPL_END_OLD = """                    mac->cached_mode = 8u;
                    done = true;
                }
            }
        }
    }

    if (!done)
    {
        wf_pp_compile_tmpl_complex_cold(eng, mid, mac, mac_gen);
    }
    if (use_batch_cache && !cache_hit)
    {
        wf_pp_batch_tmpl_store_cold(eng, mid, mac, def_hash);
    }"""

TMPL_END_NEW = """                    mac->cached_mode = 8u;
                    done = true;
                    g_wf4c_total_xlist_cm8 += 1u;
                }
            }
        }
    }

    bool wf4c_forced_stream = false;
    if (done && !cache_hit && mac->cached_mode != 8u)
    {
        g_wf4c_total_clean_compiles += 1u;
        if (wf4c_e != NULL) wf4c_e->clean_compiles += 1u;
    }
    if (!done)
    {
        if (wf4c_rej == WF4C_REJ_NONE) wf4c_rej = WF4C_REJ_CLEAN_CAP_OR_OTHER;
        if (wf4c_e != NULL && g_wf4c_active_top_level != 0u && wf4c_should_force_stream(wf4c_e->name_h, wf4c_e->def_hash))
        {
            // Pass 2: skip complex compile on this 1-shot top-level macro and time direct stream expansion instead!
            mac->cached_gen = mac_gen;
            mac->cached_mode = 3u;
            g_wf4c_timing_stream = wf4c_e;
            g_wf4c_total_forced_stream += 1u;
            wf4c_forced_stream = true;
        }
        else
        {
            g_wf4c_total_complex_calls += 1u;
            g_wf4c_rej_counts[wf4c_rej] += 1u;
            Wf4cEntry* const prev_ce = g_wf4c_cur_complex_entry;
            g_wf4c_cur_complex_entry = wf4c_e;
            const uint64_t t0 = wf4c_rdtsc_fence();
            wf_pp_compile_tmpl_complex_cold(eng, mid, mac, mac_gen);
            const uint64_t dt = wf4c_rdtsc_fence() - t0;
            g_wf4c_cur_complex_entry = prev_ce;
            if (wf4c_e != NULL)
            {
                wf4c_e->complex_compiles += 1u;
                if (g_wf4c_active_top_level != 0u) wf4c_e->complex_compiles_top += 1u;
                wf4c_e->compile_tsc += dt;
                if (wf4c_e->reject_reason == WF4C_REJ_NONE) wf4c_e->reject_reason = wf4c_rej;
                wf4c_e->outcome_cm = mac->cached_mode;
                wf4c_e->outcome_ft = (mid < BUSTER_WF_MAX_MACROS) ? eng->mac_fast[mid].fast_tag : 0u;
                if (g_wf4c_active_top_level != 0u && wf4c_e->complex_compiles == 1u)
                {
                    g_wf4c_timing_first_exec = wf4c_e;
                }
            }
        }
    }
    if (use_batch_cache && !cache_hit && !wf4c_forced_stream)
    {
        wf_pp_batch_tmpl_store_cold(eng, mid, mac, def_hash);
    }"""

# 2d. Instrument use counting & first-exec/stream timing in wf_pp_exec_mac_soa, wf_pp_phase2_slow_stop_cold,
#     wf_pp_expand_raw_to_tile (case 5, case 6), wf_pp_tag7_burst_cold, wf_pp_tag8_patch_fast, wf_pp_expand_xlist_soa_cold
SOA_COMPILE_OLD = """    uint8_t cm = 0u;
    if (!done)
    {
        const uint32_t mac_gen = eng->pp_macro_gen;
        if (__builtin_expect(!wf_pp_plan_valid(eng, mid, mac, mac_gen), 0))
        {
            wf_pp_compile_tmpl_cold(eng, mid, mac, mac_gen);
        }
        cm = mac->cached_mode;"""
SOA_COMPILE_NEW = """    uint8_t cm = 0u;
    const bool wf4c_entered_plan = !done;
    uint64_t wf4c_fe_t0 = 0u;
    Wf4cEntry* wf4c_fe_e = NULL;
    if (!done)
    {
        const uint32_t mac_gen = eng->pp_macro_gen;
        if (__builtin_expect(!wf_pp_plan_valid(eng, mid, mac, mac_gen), 0))
        {
            const uint32_t prev_tl = g_wf4c_active_top_level;
            g_wf4c_active_top_level = (ctx->active_cnt == 0u) ? 1u : 0u;
            wf_pp_compile_tmpl_cold(eng, mid, mac, mac_gen);
            g_wf4c_active_top_level = prev_tl;
        }
        if (ctx->active_cnt == 0u && g_wf4c_timing_first_exec != NULL)
        {
            wf4c_fe_e = g_wf4c_timing_first_exec;
            g_wf4c_timing_first_exec = NULL;
            wf4c_fe_t0 = wf4c_rdtsc_fence();
        }
        cm = mac->cached_mode;"""

SOA_RET_OLD = """    return res_next;
}

BUSTER_WF_PRESERVE_FE_COLD
static uint32_t wf_pp_spill_run_cold("""
SOA_RET_NEW = """    if (wf4c_fe_e != NULL)
    {
        wf4c_fe_e->first_exec_tsc += (wf4c_rdtsc_fence() - wf4c_fe_t0);
    }
    if (wf4c_entered_plan && !ctx->need_defer)
    {
        wf4c_note_use(eng, mid, mac, 1u, 0u);
    }
    return res_next;
}

BUSTER_WF_PRESERVE_FE_COLD
static uint32_t wf_pp_spill_run_cold("""

CASE_E_OLD = """        const uint32_t next_i = wf_pp_phase2_case_e_cold(
            eng, tile, st->start_count, st->src_k, st->src_d, st->src_base, st->count, in_i, st->is_eof,
            st->half, st->seg_cap, st->saved_cap, st->seg_in, st->exp_out,
            out_k, out_d, &out_n, max_tile, &spilled, &st->dl_cursor, &st->last_soff, &seg_defer);"""
CASE_E_NEW = """        Wf4cEntry* const wf4c_se = g_wf4c_timing_stream;
        g_wf4c_timing_stream = NULL;
        uint64_t wf4c_st0 = 0u;
        if (wf4c_se != NULL) wf4c_st0 = wf4c_rdtsc_fence();
        const uint32_t next_i = wf_pp_phase2_case_e_cold(
            eng, tile, st->start_count, st->src_k, st->src_d, st->src_base, st->count, in_i, st->is_eof,
            st->half, st->seg_cap, st->saved_cap, st->seg_in, st->exp_out,
            out_k, out_d, &out_n, max_tile, &spilled, &st->dl_cursor, &st->last_soff, &seg_defer);
        if (wf4c_se != NULL)
        {
            wf4c_se->stream_tsc += (wf4c_rdtsc_fence() - wf4c_st0);
            wf4c_se->stream_count += 1u;
        }"""

TAG5_OLD = """                                        wf_census_mac_stop(eng, WF_CMAC_FUNC_D1B, fn);
                                        in_i = after;
                                        handled = true;"""
TAG5_NEW = """                                        wf_census_mac_stop(eng, WF_CMAC_FUNC_D1B, fn);
                                        wf4c_note_use_id(eng, mac_id, 1u, 1u);
                                        in_i = after;
                                        handled = true;"""

TAG6_OLD = """                                    wf_census_mac_stop(eng, WF_CMAC_OBJ_FLAT, fn);
                                    in_i += 1u;
                                    handled = true;"""
TAG6_NEW = """                                    wf_census_mac_stop(eng, WF_CMAC_OBJ_FLAT, fn);
                                    wf4c_note_use_id(eng, mac_id, 1u, 1u);
                                    in_i += 1u;
                                    handled = true;"""

TAG7_OLD = """    return ((uint64_t)out_n << 32) | (uint64_t)in_i;
}

// Outlined preserve_most Tag-8"""
TAG7_NEW = """    if (n_burst != 0u) wf4c_note_use_id(eng, sm_id, n_burst, 1u);
    return ((uint64_t)out_n << 32) | (uint64_t)in_i;
}

// Outlined preserve_most Tag-8"""

TAG8_OLD = """            wf_census_mac_stop(eng, WF_CMAC_FUNC_D2_PLAIN, tbn);
            ret = ((uint64_t)(out_n + tbn) << 32) | (uint64_t)(need_end + 1u);"""
TAG8_NEW = """            wf_census_mac_stop(eng, WF_CMAC_FUNC_D2_PLAIN, tbn);
            wf4c_note_use_id(eng, src_d[in_i], 1u, 1u);
            ret = ((uint64_t)(out_n + tbn) << 32) | (uint64_t)(need_end + 1u);"""

XLIST_OLD = """                const uint32_t next_i = rparen_i + 1u;
                const uint32_t on_row0 = on;"""
XLIST_NEW = """                const uint32_t next_i = rparen_i + 1u;
                wf4c_note_use(eng, x_mid, xmac, 1u, 2u);
                const uint32_t on_row0 = on;"""

patch_file("src/buster/compiler/c_wavefront_pp.c", [
    (DEF_EMPTY_OLD, DEF_EMPTY_NEW),
    (DEF_BODY_OLD, DEF_BODY_NEW),
    (NEST_SCAN_OLD, NEST_SCAN_NEW),
    (TMPL_START_OLD, TMPL_START_NEW),
    (TMPL_REJ1_OLD, TMPL_REJ1_NEW),
    (TMPL_REJ2_OLD, TMPL_REJ2_NEW),
    (TMPL_END_OLD, TMPL_END_NEW),
    (SOA_COMPILE_OLD, SOA_COMPILE_NEW),
    (SOA_RET_OLD, SOA_RET_NEW),
    (CASE_E_OLD, CASE_E_NEW),
    (TAG5_OLD, TAG5_NEW),
    (TAG6_OLD, TAG6_NEW),
    (TAG7_OLD, TAG7_NEW),
    (TAG8_OLD, TAG8_NEW),
    (XLIST_OLD, XLIST_NEW),
])

# 3. tools/wavefront/wf_cc.c: bump g_wf4c_unit_id per unit in batch and dump report before _exit(0)
patch_file("tools/wavefront/wf_cc.c", [
    (
        "                    if (fi != 0u) wf_engine_reset_warm(&eng);",
        "                    if (fi != 0u) { wf_engine_reset_warm(&eng); g_wf4c_unit_id += 1u; }"
    ),
    (
        "                    if (preamble_stats) wf_pre_pool_report(&eng, stderr);\n                    _exit(0);",
        "                    if (preamble_stats) wf_pre_pool_report(&eng, stderr);\n                    wf4c_dump_report();\n                    _exit(0);"
    ),
])

print("4C patch complete.")
