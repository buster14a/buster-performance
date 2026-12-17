#!/usr/bin/env python3
"""Apply disposable measurement-only #5254/#5282/#5289 census hooks to an isolated copy of buster."""
import os
import shutil
import sys

def replace_once(path: str, old: str, new: str, tag: str) -> None:
    with open(path, "r", encoding="utf-8") as f:
        s = f.read()
    cnt = s.count(old)
    if cnt != 1:
        sys.exit(f"PATCH ERROR [{tag}] in {path}: expected 1 occurrence, found {cnt}")
    s = s.replace(old, new, 1)
    with open(path, "w", encoding="utf-8") as f:
        f.write(s)

def main() -> None:
    if len(sys.argv) != 4:
        sys.exit("usage: apply_probe_5254.py SRC_REPO DST_PROBE_REPO PROBE_HDR_H")
    src_repo, dst_repo, probe_hdr = sys.argv[1], sys.argv[2], sys.argv[3]
    if os.path.exists(dst_repo):
        shutil.rmtree(dst_repo)
    shutil.copytree(src_repo, dst_repo)
    shutil.copy2(probe_hdr, os.path.join(dst_repo, "src/buster/compiler/probe_hdr_5254.h"))

    base_h = os.path.join(dst_repo, "src/buster/compiler/c_wavefront_base.h")
    wf_c   = os.path.join(dst_repo, "src/buster/compiler/c_wavefront.c")
    pp_c   = os.path.join(dst_repo, "src/buster/compiler/c_wavefront_pp.c")
    low_c  = os.path.join(dst_repo, "src/buster/compiler/c_wavefront_lower.c")
    cc_c   = os.path.join(dst_repo, "tools/wavefront/wf_cc.c")

    # 1. Include probe_hdr_5254.h right after predefs_baked.h in c_wavefront.c, and route wf_perf_push/pop
    replace_once(
        base_h,
        """static inline uint32_t wf_perf_push(WfEngine* eng, uint32_t new_stage)
{
    uint32_t result = WF_STG_COUNT;
#if BUSTER_WF_ENABLE_TRACE
    if (__builtin_expect(eng->perf_stages != NULL, 0))
    {
        result = eng->perf_stages->cur_stage;
        if (result != new_stage)
        {
            wf_perf_switch_cold(eng, new_stage);
        }
    }
#else
    (void)eng;
    (void)new_stage;
#endif
    return result;
}

static inline void wf_perf_pop(WfEngine* eng, uint32_t prev_stage)
{
#if BUSTER_WF_ENABLE_TRACE
    if (__builtin_expect(eng->perf_stages != NULL, 0))
    {
        if (eng->perf_stages->cur_stage != prev_stage)
        {
            wf_perf_switch_cold(eng, prev_stage);
        }
    }
#else
    (void)eng;
    (void)prev_stage;
#endif
}""",
        """#ifdef BUSTER_WF_HDR_PROBE
static inline uint32_t wf_xperf_push_stage(uint32_t stg);
static inline void wf_xperf_pop_stage(uint32_t prev_stg);
#endif

static inline uint32_t wf_perf_push(WfEngine* eng, uint32_t new_stage)
{
    uint32_t result = WF_STG_COUNT;
#ifdef BUSTER_WF_HDR_PROBE
    result = wf_xperf_push_stage(new_stage);
    (void)eng;
#elif BUSTER_WF_ENABLE_TRACE
    if (__builtin_expect(eng->perf_stages != NULL, 0))
    {
        result = eng->perf_stages->cur_stage;
        if (result != new_stage)
        {
            wf_perf_switch_cold(eng, new_stage);
        }
    }
#else
    (void)eng;
    (void)new_stage;
#endif
    return result;
}

static inline void wf_perf_pop(WfEngine* eng, uint32_t prev_stage)
{
#ifdef BUSTER_WF_HDR_PROBE
    wf_xperf_pop_stage(prev_stage);
    (void)eng;
#elif BUSTER_WF_ENABLE_TRACE
    if (__builtin_expect(eng->perf_stages != NULL, 0))
    {
        if (eng->perf_stages->cur_stage != prev_stage)
        {
            wf_perf_switch_cold(eng, prev_stage);
        }
    }
#else
    (void)eng;
    (void)prev_stage;
#endif
}""",
        "base_h_perf_hooks",
    )

    replace_once(
        wf_c,
        """#ifndef BUSTER_WF_NO_BAKED_PREDEFS
#include "buster/compiler/c_wavefront_predefs_baked.h"
#endif""",
        """#ifndef BUSTER_WF_NO_BAKED_PREDEFS
#include "buster/compiler/c_wavefront_predefs_baked.h"
#endif
#ifdef BUSTER_WF_HDR_PROBE
#include "buster/compiler/probe_hdr_5254.h"
static inline uint32_t wf_xperf_push_stage(uint32_t stg)
{
    return wf_xperf_push(wf_xperf_map_stg(stg));
}
static inline void wf_xperf_pop_stage(uint32_t prev_stg)
{
    wf_xperf_pop(prev_stg);
}
#endif""",
        "wf_c_include_probe",
    )

    # 2. Hook wf_compile_memory in c_wavefront.c
    replace_once(
        wf_c,
        """static bool wf_compile_memory(WfEngine* eng, bool timed)
{
    wf_prepare_unit_cold(eng);""",
        """static bool wf_compile_memory(WfEngine* eng, bool timed)
{
#ifdef BUSTER_WF_HDR_PROBE
    if (g_wf_hdr_probe.audit_on || g_wf_hdr_probe.perf_on)
    {
        wf_hdr_reset_unit_cold();
        g_wf_hdr_probe.raw_lex_bytes[WF_ORIG_MAIN] = eng->src_len;
    }
#endif
    wf_prepare_unit_cold(eng);""",
        "wf_c_compile_reset",
    )

    replace_once(
        wf_c,
        """                fill = wf_drain_pp_spill(eng, fill, cap, &pending_exp);""",
        """                const uint32_t sp_prev = fill;
                fill = wf_drain_pp_spill(eng, fill, cap, &pending_exp);
#ifdef BUSTER_WF_HDR_PROBE
                if (fill > sp_prev)
                {
                    memset(g_wf_hdr_probe.tile_origin + sp_prev, g_wf_hdr_probe.last_spill_origin, fill - sp_prev);
                }
#endif""",
        "wf_c_spill_orig",
    )

    replace_once(
        wf_c,
        """            const uint32_t ps_lex = wf_perf_push(eng, WF_STG_LEX);""",
        """#ifdef BUSTER_WF_HDR_PROBE
            g_wf_hdr_probe.cur_fe_origin = wf_hdr_cur_origin(eng);
#endif
            const uint32_t ps_lex = wf_perf_push(eng, WF_STG_LEX);""",
        "wf_c_lex_orig",
    )

    replace_once(
        wf_c,
        """            if (use_raw ? (raw_end > 0u) : (n > fill))
            {
                const uint32_t ps_int = wf_perf_push(eng, WF_STG_INTERN);""",
        """            if (use_raw ? (raw_end > 0u) : (n > fill))
            {
#ifdef BUSTER_WF_HDR_PROBE
                const uint8_t chk_orig = wf_hdr_cur_origin(eng);
                g_wf_hdr_probe.cur_fe_origin = chk_orig;
                const uint32_t chk_pre_n = use_raw ? raw_end : (n - fill);
                g_wf_hdr_probe.pre_pp_toks[chk_orig] += chk_pre_n;
                if (g_wf_hdr_probe.audit_on && chk_orig != WF_ORIG_HDR && !g_wf_hdr_probe.saw_non_hdr_fe)
                {
                    g_wf_hdr_probe.saw_non_hdr_fe = true;
                    if (g_wf_hdr_probe.saw_any_hdr && !g_wf_hdr_probe.snap_fe_pre.captured)
                    {
                        wf_hdr_capture_snap_cold(eng, &g_wf_hdr_probe.snap_fe_pre);
                    }
                }
#endif
                const uint32_t ps_int = wf_perf_push(eng, WF_STG_INTERN);""",
        "wf_c_intern_orig_and_fe_snap",
    )

    replace_once(
        wf_c,
        """                const uint64_t t2b = timed ? wf_now_ns() : 0u;
                wf_perf_pop(eng, ps_pp);""",
        """                const uint64_t t2b = timed ? wf_now_ns() : 0u;
                wf_perf_pop(eng, ps_pp);
#ifdef BUSTER_WF_HDR_PROBE
                if (fill > prev_fill)
                {
                    const uint32_t dtok = fill - prev_fill;
                    memset(g_wf_hdr_probe.tile_origin + prev_fill, chk_orig, dtok);
                    g_wf_hdr_probe.exp_toks[chk_orig] += dtok;
                    if (chk_orig == WF_ORIG_HDR)
                    {
                        g_wf_hdr_probe.saw_any_hdr_tok = true;
                        if (!g_wf_hdr_probe.saw_non_hdr_fe)
                        {
                            g_wf_hdr_probe.exp_toks_hdr_pre += dtok;
                        }
                        else
                        {
                            g_wf_hdr_probe.exp_toks_hdr_late += dtok;
                        }
                    }
                }
                g_wf_hdr_probe.last_spill_origin = chk_orig;
#endif""",
        "wf_c_pp_tag_orig",
    )

    replace_once(
        wf_c,
        """            for (uint32_t di = 0u; di < defer_n; di += 1u)
            {
                eng->pp_work_out[di].kind = tile->kind[lower_end + di];
                eng->pp_work_out[di].data = tile->data[lower_end + di];
            }""",
        """            for (uint32_t di = 0u; di < defer_n; di += 1u)
            {
                eng->pp_work_out[di].kind = tile->kind[lower_end + di];
                eng->pp_work_out[di].data = tile->data[lower_end + di];
#ifdef BUSTER_WF_HDR_PROBE
                g_wf_hdr_probe.defer_origin[di] = g_wf_hdr_probe.tile_origin[lower_end + di];
#endif
            }""",
        "wf_c_defer_save_orig",
    )

    replace_once(
        wf_c,
        """        const uint64_t t3 = timed ? wf_now_ns() : 0u;
        wf_perf_pop(eng, ps_st);""",
        """        const uint64_t t3 = timed ? wf_now_ns() : 0u;
        wf_perf_pop(eng, ps_st);
#ifdef BUSTER_WF_HDR_PROBE
        wf_hdr_distribute_struct_cold(lower_end);
#endif""",
        "wf_c_struct_distribute",
    )

    replace_once(
        wf_c,
        """                    for (uint32_t di = 0u; di < defer_n; di += 1u)
                    {
                        tile->kind[lower_end + di] = eng->pp_work_out[di].kind;
                        tile->data[lower_end + di] = eng->pp_work_out[di].data;
                    }""",
        """                    for (uint32_t di = 0u; di < defer_n; di += 1u)
                    {
                        tile->kind[lower_end + di] = eng->pp_work_out[di].kind;
                        tile->data[lower_end + di] = eng->pp_work_out[di].data;
#ifdef BUSTER_WF_HDR_PROBE
                        g_wf_hdr_probe.tile_origin[lower_end + di] = g_wf_hdr_probe.defer_origin[di];
#endif
                    }""",
        "wf_c_defer_restore_grow",
    )

    replace_once(
        wf_c,
        """            if (rem_lower > 0u)
            {
                memmove(tile->kind, tile->kind + consumed, rem_lower);
                memmove(tile->data, tile->data + consumed, (size_t)rem_lower * sizeof(uint32_t));
            }""",
        """            if (rem_lower > 0u)
            {
                memmove(tile->kind, tile->kind + consumed, rem_lower);
                memmove(tile->data, tile->data + consumed, (size_t)rem_lower * sizeof(uint32_t));
#ifdef BUSTER_WF_HDR_PROBE
                memmove(g_wf_hdr_probe.tile_origin, g_wf_hdr_probe.tile_origin + consumed, rem_lower);
#endif
            }""",
        "wf_c_carry_orig",
    )

    replace_once(
        wf_c,
        """            for (uint32_t di = 0u; di < defer_n; di += 1u)
            {
                tile->kind[rem_lower + di] = eng->pp_work_out[di].kind;
                tile->data[rem_lower + di] = eng->pp_work_out[di].data;
            }""",
        """            for (uint32_t di = 0u; di < defer_n; di += 1u)
            {
                tile->kind[rem_lower + di] = eng->pp_work_out[di].kind;
                tile->data[rem_lower + di] = eng->pp_work_out[di].data;
#ifdef BUSTER_WF_HDR_PROBE
                g_wf_hdr_probe.tile_origin[rem_lower + di] = g_wf_hdr_probe.defer_origin[di];
#endif
            }""",
        "wf_c_defer_restore_carry",
    )

    replace_once(
        wf_c,
        """    const uint64_t te0 = timed ? wf_now_ns() : 0u;
    const bool built = !eng->failed && wf_build_elf(eng);""",
        """#ifdef BUSTER_WF_HDR_PROBE
    if (g_wf_hdr_probe.audit_on && !eng->failed)
    {
        if (!g_wf_hdr_probe.snap_fe_pre.captured) { wf_hdr_capture_snap_cold(eng, &g_wf_hdr_probe.snap_fe_pre); }
        if (!g_wf_hdr_probe.snap_fs_pre.captured) { wf_hdr_capture_snap_cold(eng, &g_wf_hdr_probe.snap_fs_pre); }
        if (!g_wf_hdr_probe.snap_first_fn.captured) { wf_hdr_capture_snap_cold(eng, &g_wf_hdr_probe.snap_first_fn); }
        wf_hdr_capture_snap_cold(eng, &g_wf_hdr_probe.snap_end);
    }
#endif
    const uint64_t te0 = timed ? wf_now_ns() : 0u;
    const bool built = !eng->failed && wf_build_elf(eng);""",
        "wf_c_end_snaps",
    )

    # 3. Hook wf_pp_handle_include_cold and wf_pp_pop_include_cold in c_wavefront_pp.c
    replace_once(
        pp_c,
        """static uint64_t wf_pp_handle_include_cold(WfEngine* eng, uint64_t q, uint64_t next, bool is_next)
{
    wf_hdr_rec_note_include_cold(eng, q, next, is_next);
    const uint64_t r = wf_pp_handle_include_impl_cold(eng, q, next, is_next);
    wf_hdr_rec_resume_check(eng);
    return r;
}""",
        """static uint64_t wf_pp_handle_include_cold(WfEngine* eng, uint64_t q, uint64_t next, bool is_next)
{
#ifdef BUSTER_WF_HDR_PROBE
    const uint8_t guess_o = wf_hdr_guess_inc_origin(eng, q, next);
    if (g_wf_hdr_probe.audit_on && guess_o == WF_ORIG_INCC && !g_wf_hdr_probe.saw_non_hdr_fe)
    {
        g_wf_hdr_probe.saw_non_hdr_fe = true;
        if (g_wf_hdr_probe.saw_any_hdr && !g_wf_hdr_probe.snap_fe_pre.captured)
        {
            wf_hdr_capture_snap_cold(eng, &g_wf_hdr_probe.snap_fe_pre);
        }
    }
    const uint32_t depth_before = eng->inc_depth;
    (void)wf_xperf_push(guess_o == WF_ORIG_INCC ? WF_XSTG_INCIO_INCC : WF_XSTG_INCIO_HDR);
#endif
    wf_hdr_rec_note_include_cold(eng, q, next, is_next);
    const uint64_t r = wf_pp_handle_include_impl_cold(eng, q, next, is_next);
    wf_hdr_rec_resume_check(eng);
#ifdef BUSTER_WF_HDR_PROBE
    const uint8_t new_o = wf_hdr_cur_origin(eng);
    if (eng->inc_depth > depth_before)
    {
        g_wf_hdr_probe.inc_visits[new_o] += 1u;
        if (new_o == WF_ORIG_HDR)
        {
            g_wf_hdr_probe.saw_any_hdr = true;
        }
    }
    else
    {
        g_wf_hdr_probe.inc_visits[guess_o] += 1u;
        if (guess_o == WF_ORIG_HDR)
        {
            g_wf_hdr_probe.saw_any_hdr = true;
        }
    }
    g_wf_hdr_probe.cur_fe_origin = new_o;
    if (g_wf_hdr_probe.perf_on)
    {
        wf_xperf_switch_cold(WF_XSTG_LEX_MAIN + new_o);
    }
#endif
    return r;
}""",
        "pp_c_include_hook",
    )

    replace_once(
        pp_c,
        """        const WfIncFrame* const pop_fr = &eng->inc_stack[eng->inc_depth];""",
        """        const WfIncFrame* const pop_fr = &eng->inc_stack[eng->inc_depth];
#ifdef BUSTER_WF_HDR_PROBE
        {
            const uint8_t po = wf_hdr_cur_origin(eng);
            if (pop_fr->src_end > pop_fr->src_start)
            {
                g_wf_hdr_probe.raw_lex_bytes[po] += (uint64_t)(pop_fr->src_end - pop_fr->src_start);
            }
        }
#endif""",
        "pp_c_pop_bytes",
    )

    # 4. Hook c_wavefront_lower.c
    replace_once(
        low_c,
        """    const uint32_t prev_stg = wf_perf_push(eng, WF_STG_FUNC_BODY);
    const bool is_static = (flags_nparams & 1u) != 0u;""",
        """#ifdef BUSTER_WF_HDR_PROBE
    g_wf_hdr_probe.fn_emitted[g_wf_hdr_probe.cur_fn_origin] += 1u;
#endif
    const uint32_t prev_stg = wf_perf_push(eng, WF_STG_FUNC_BODY);
    const bool is_static = (flags_nparams & 1u) != 0u;""",
        "low_c_fn_emit_cnt",
    )

    replace_once(
        low_c,
        """                WfDeferredInline* const defs = (WfDeferredInline*)eng->inl_defs;
                defs[eng->inl_def_count++] = (WfDeferredInline){""",
        """                WfDeferredInline* const defs = (WfDeferredInline*)eng->inl_defs;
#ifdef BUSTER_WF_HDR_PROBE
                if (eng->inl_def_count < 65536u)
                {
                    g_wf_hdr_probe.inl_origin[eng->inl_def_count] = g_wf_hdr_probe.tile_origin[body_start];
                }
#endif
                defs[eng->inl_def_count++] = (WfDeferredInline){""",
        "low_c_defer_inl1",
    )

    replace_once(
        low_c,
        """                    WfDeferredInline* const defs = (WfDeferredInline*)eng->inl_defs;
                    defs[eng->inl_def_count++] = (WfDeferredInline){""",
        """                    WfDeferredInline* const defs = (WfDeferredInline*)eng->inl_defs;
#ifdef BUSTER_WF_HDR_PROBE
                    const uint8_t lz_io = g_wf_hdr_probe.tile_origin[body_start];
                    if (eng->inl_def_count < 65536u)
                    {
                        g_wf_hdr_probe.inl_origin[eng->inl_def_count] = lz_io;
                    }
                    g_wf_hdr_probe.fn_defs[lz_io] += 1u;
                    if (g_wf_hdr_probe.audit_on && !g_wf_hdr_probe.saw_first_fn && lz_io != WF_ORIG_HDR)
                    {
                        g_wf_hdr_probe.saw_first_fn = true;
                        wf_hdr_capture_snap_cold(eng, &g_wf_hdr_probe.snap_first_fn);
                    }
#endif
                    defs[eng->inl_def_count++] = (WfDeferredInline){""",
        "low_c_defer_inl2",
    )

    replace_once(
        low_c,
        """        const uint32_t prev_stg = wf_perf_push(eng, WF_STG_FUNC_BODY);
        const WfFnJob* const qfn = eng->qfn;
        const uint32_t* const qpids = eng->qfn_pids;
        const uint32_t* const qptys = eng->qfn_ptys;
        // A unity unit keeps a plain static function back until something names it, as every unit does a static
        // inline one. One that earlier code already named is lowered here, and so is one that `used` and the like
        // keep in the object.
        const bool lazy = eng->lazy_static_fns;
        for (uint32_t i = 0u; i < n; i += 1u)
        {
            const WfFnJob job = qfn[i];""",
        """#ifdef BUSTER_WF_HDR_PROBE
        g_wf_hdr_probe.cur_fn_origin = g_wf_hdr_probe.qfn_origin[0];
#endif
        const uint32_t prev_stg = wf_perf_push(eng, WF_STG_FUNC_BODY);
        const WfFnJob* const qfn = eng->qfn;
        const uint32_t* const qpids = eng->qfn_pids;
        const uint32_t* const qptys = eng->qfn_ptys;
        // A unity unit keeps a plain static function back until something names it, as every unit does a static
        // inline one. One that earlier code already named is lowered here, and so is one that `used` and the like
        // keep in the object.
        const bool lazy = eng->lazy_static_fns;
        for (uint32_t i = 0u; i < n; i += 1u)
        {
            const WfFnJob job = qfn[i];
#ifdef BUSTER_WF_HDR_PROBE
            if (g_wf_hdr_probe.cur_fn_origin != g_wf_hdr_probe.qfn_origin[i])
            {
                g_wf_hdr_probe.cur_fn_origin = g_wf_hdr_probe.qfn_origin[i];
                if (g_wf_hdr_probe.perf_on)
                {
                    wf_xperf_switch_cold(WF_XSTG_FB_MAIN + g_wf_hdr_probe.cur_fn_origin);
                }
            }
#endif""",
        "low_c_flush_qfn_orig",
    )

    replace_once(
        low_c,
        """    const uint32_t prev_stg = wf_perf_push(eng, WF_STG_FILE_SCOPE);""",
        """#ifdef BUSTER_WF_HDR_PROBE
    g_wf_hdr_probe.cur_fs_origin = eng->stream_init.active
        ? g_wf_hdr_probe.stream_init_origin
        : (eng->tile->count > 0u ? g_wf_hdr_probe.tile_origin[0] : WF_ORIG_MAIN);
#endif
    const uint32_t prev_stg = wf_perf_push(eng, WF_STG_FILE_SCOPE);""",
        "low_c_fs_push",
    )

    replace_once(
        low_c,
        """                if (count >= 16384u)
                {
                    sp_pos = wf_try_begin_stream_init_cold(eng, count);
                }""",
        """                if (count >= 16384u)
                {
#ifdef BUSTER_WF_HDR_PROBE
                    g_wf_hdr_probe.stream_init_origin = g_wf_hdr_probe.tile_origin[0];
#endif
                    sp_pos = wf_try_begin_stream_init_cold(eng, count);
                }""",
        "low_c_stream_init_orig",
    )

    replace_once(
        low_c,
        """            while (p < safe_limit)
            {
                const uint8_t k0 = kinds[p];""",
        """            while (p < safe_limit)
            {
#ifdef BUSTER_WF_HDR_PROBE
                const uint8_t item_orig = g_wf_hdr_probe.tile_origin[p];
                if (item_orig != g_wf_hdr_probe.cur_fs_origin)
                {
                    g_wf_hdr_probe.cur_fs_origin = item_orig;
                    if (g_wf_hdr_probe.perf_on)
                    {
                        wf_xperf_switch_cold(WF_XSTG_FS_MAIN + item_orig);
                    }
                }
                if (g_wf_hdr_probe.audit_on && !g_wf_hdr_probe.saw_non_hdr_fs && g_wf_hdr_probe.saw_any_hdr_tok && item_orig != WF_ORIG_HDR)
                {
                    g_wf_hdr_probe.saw_non_hdr_fs = true;
                    wf_hdr_capture_snap_cold(eng, &g_wf_hdr_probe.snap_fs_pre);
                }
                g_wf_hdr_probe.fs_items[item_orig] += 1u;
#endif
                const uint8_t k0 = kinds[p];""",
        "low_c_fs_loop_orig",
    )

    replace_once(
        low_c,
        """                        const uint32_t body_start = p;
                        const uint32_t body_end = wf_next_bit_long(tile->rbrace_b0_mask, p + 1u, count);
                        p = body_end < count ? body_end + 1u : count;
                        const uint32_t fn_flags = (nparams << 2) | (has_special_param ? 2u : 0u) | (decl_flags & 1u);
                        const bool defer_inline = !eng->emitting_deferred && (decl_flags & 4u) != 0u &&
                                                  ((decl_flags & 1u) != 0u || (decl_flags & 8u) != 0u || eng->decl_is_gnu_inline);
                        if (__builtin_expect(defer_inline && wf_defer_static_inline_cold(eng, name_id, base_ty, fn_flags | 1u, dst_pids, dst_ptys, nparams, is_variadic, body_start, body_end), 0))
                        {
                            continue;
                        }""",
        """                        const uint32_t body_start = p;
                        const uint32_t body_end = wf_next_bit_long(tile->rbrace_b0_mask, p + 1u, count);
                        p = body_end < count ? body_end + 1u : count;
#ifdef BUSTER_WF_HDR_PROBE
                        g_wf_hdr_probe.fn_defs[item_orig] += 1u;
                        if (g_wf_hdr_probe.audit_on && !g_wf_hdr_probe.saw_first_fn && item_orig != WF_ORIG_HDR)
                        {
                            g_wf_hdr_probe.saw_first_fn = true;
                            wf_hdr_capture_snap_cold(eng, &g_wf_hdr_probe.snap_first_fn);
                        }
#endif
                        const uint32_t fn_flags = (nparams << 2) | (has_special_param ? 2u : 0u) | (decl_flags & 1u);
                        const bool defer_inline = !eng->emitting_deferred && (decl_flags & 4u) != 0u &&
                                                  ((decl_flags & 1u) != 0u || (decl_flags & 8u) != 0u || eng->decl_is_gnu_inline);
                        if (__builtin_expect(defer_inline && wf_defer_static_inline_cold(eng, name_id, base_ty, fn_flags | 1u, dst_pids, dst_ptys, nparams, is_variadic, body_start, body_end), 0))
                        {
                            continue;
                        }""",
        "low_c_first_fn_snap",
    )

    replace_once(
        low_c,
        """                        const uint32_t qi = eng->qfn_count++;
                        eng->qfn[qi] = (WfFnJob){""",
        """                        const uint32_t qi = eng->qfn_count++;
#ifdef BUSTER_WF_HDR_PROBE
                        g_wf_hdr_probe.qfn_origin[qi] = item_orig;
#endif
                        eng->qfn[qi] = (WfFnJob){""",
        "low_c_qfn_orig",
    )

    replace_once(
        low_c,
        """                const uint8_t unit_pack = eng->pragma_pack;
                eng->pragma_pack = d->pack;
                wf_lower_function(eng, d->name_id, d->ret_ty, fn_flags, bpos, bpos + d->tok_count - 1u);""",
        """                const uint8_t unit_pack = eng->pragma_pack;
                eng->pragma_pack = d->pack;
#ifdef BUSTER_WF_HDR_PROBE
                g_wf_hdr_probe.cur_fn_origin = di < 65536u ? g_wf_hdr_probe.inl_origin[di] : WF_ORIG_MAIN;
#endif
                wf_lower_function(eng, d->name_id, d->ret_ty, fn_flags, bpos, bpos + d->tok_count - 1u);""",
        "low_c_emit_inl_orig",
    )

    # 5. Hook wf_cc.c for --probe-perf / --probe-audit / --probe-hdrlist / --probe-label
    replace_once(
        cc_c,
        """        else if ((strcmp(a, "--lanes") == 0 || strcmp(a, "--lane-cpus") == 0) && i + 1 < argc)
        {
            i += 1;
        }""",
        """        else if ((strcmp(a, "--lanes") == 0 || strcmp(a, "--lane-cpus") == 0) && i + 1 < argc)
        {
            i += 1;
        }
#ifdef BUSTER_WF_HDR_PROBE
        else if (strcmp(a, "--probe-perf") == 0 && i + 1 < argc)
        {
            g_wf_hdr_probe.perf_out_path = argv[++i];
        }
        else if (strcmp(a, "--probe-audit") == 0 && i + 1 < argc)
        {
            g_wf_hdr_probe.audit_out_path = argv[++i];
            g_wf_hdr_probe.audit_on = true;
        }
        else if (strcmp(a, "--probe-hdrlist") == 0 && i + 1 < argc)
        {
            g_wf_hdr_probe.hdrlist_out_path = argv[++i];
            g_wf_hdr_probe.audit_on = true;
        }
        else if (strcmp(a, "--probe-label") == 0 && i + 1 < argc)
        {
            g_wf_hdr_probe.unit_label = argv[++i];
        }
#endif""",
        "cc_c_args",
    )

    replace_once(
        cc_c,
        """        int single_fd = -1;
        uint64_t single_sz = 0u;""",
        """#ifdef BUSTER_WF_HDR_PROBE
        if (g_wf_hdr_probe.perf_out_path != NULL && g_wf_hdr_probe.perf_out_path[0] != '\\0')
        {
            if (!wf_xperf_open_cold(true))
            {
                fprintf(stderr, "fatal: wf_xperf_open_cold failed\\n");
                _exit(2);
            }
            (void)wf_xperf_push(WF_XSTG_INIT);
        }
#endif
        int single_fd = -1;
        uint64_t single_sz = 0u;""",
        "cc_c_perf_start",
    )

    replace_once(
        cc_c,
        """                char obuf[1024];
                for (uint32_t fi = 0u; fi < in_count; fi += 1u)""",
        """#ifdef BUSTER_WF_HDR_PROBE
                if (g_wf_hdr_probe.perf_on)
                {
                    wf_xperf_switch_cold(WF_XSTG_OTHER);
                }
#endif
                char obuf[1024];
                for (uint32_t fi = 0u; fi < in_count; fi += 1u)""",
        "cc_c_init_end",
    )

    replace_once(
        cc_c,
        """                    if (!built || !wf_write_elf_file(&eng, dst_o) || (cli->dep_write && !wf_cli_write_depfile(cli, &eng, in_files[fi], dst_o)))""",
        """                    const bool wrote_ok = built && wf_write_elf_file(&eng, dst_o);
#ifdef BUSTER_WF_HDR_PROBE
                    if (wrote_ok && g_wf_hdr_probe.audit_on)
                    {
                        const char* const ulbl = (in_count == 1u && g_wf_hdr_probe.unit_label != NULL) ? g_wf_hdr_probe.unit_label : in_files[fi];
                        wf_hdr_write_audit_row_cold(&eng, g_wf_hdr_probe.audit_out_path, g_wf_hdr_probe.hdrlist_out_path, ulbl);
                    }
#endif
                    if (!wrote_ok || (cli->dep_write && !wf_cli_write_depfile(cli, &eng, in_files[fi], dst_o)))""",
        "cc_c_audit_write",
    )

    replace_once(
        cc_c,
        """                    if (preamble_stats)
                    {
                        wf_pre_pool_report(&eng, stderr);
                    }
                    _exit(0);""",
        """#ifdef BUSTER_WF_HDR_PROBE
                    if (g_wf_hdr_probe.perf_on)
                    {
                        wf_xperf_close_cold();
                        const char* const ulbl = g_wf_hdr_probe.unit_label != NULL ? g_wf_hdr_probe.unit_label : in_files[0];
                        wf_hdr_write_perf_row_cold(g_wf_hdr_probe.perf_out_path, ulbl);
                    }
#endif
                    if (preamble_stats)
                    {
                        wf_pre_pool_report(&eng, stderr);
                    }
                    _exit(0);""",
        "cc_c_perf_end",
    )

    print("PATCHED probe_repo OK")

if __name__ == "__main__":
    main()
