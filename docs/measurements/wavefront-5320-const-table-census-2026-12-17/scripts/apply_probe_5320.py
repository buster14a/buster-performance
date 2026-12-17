#!/usr/bin/env python3
"""Create probe_repo/ from repo/ with read-only #5320 Step 0 census hooks (zero struct layout changes)."""
import os
import shutil
import sys

def replace_once(path, old, new):
    with open(path, "r", encoding="utf-8") as f:
        text = f.read()
    cnt = text.count(old)
    if cnt != 1:
        raise RuntimeError(f"{path}: expected 1 occurrence, found {cnt} for:\n{old[:160]}")
    with open(path, "w", encoding="utf-8") as f:
        f.write(text.replace(old, new, 1))

def main():
    base_dir = sys.argv[1]
    src_repo = os.path.join(base_dir, "repo")
    dst_repo = os.path.join(base_dir, "probe_repo")
    probe_h = os.path.join(base_dir, "probe_5320.h")
    if os.path.exists(dst_repo):
        shutil.rmtree(dst_repo)
    shutil.copytree(src_repo, dst_repo)
    shutil.copy2(probe_h, os.path.join(dst_repo, "src/buster/compiler/probe_5320.h"))

    comp = os.path.join(dst_repo, "src/buster/compiler")

    # 1. c_wavefront_base.h: declare static probe arrays outside WfTile/WfRawBytes (zero layout change!)
    replace_once(
        os.path.join(comp, "c_wavefront_base.h"),
        """struct WfRawBytes
{
    uint32_t offset;
    uint32_t length;
};""",
        """struct WfRawBytes
{
    uint32_t offset;
    uint32_t length;
};
#ifdef BUSTER_WF_CENSUS_5320
typedef struct WfP5320RbMeta { uint32_t src_start; uint32_t src_end; uint8_t is_hex; } WfP5320RbMeta;
static uint8_t g_p5320_from_macro[BUSTER_WF_TILE_MAX + BUSTER_WF_TILE_PAD] __attribute__((aligned(64)));
static WfP5320RbMeta g_p5320_rb_meta[16384];
#endif""",
    )

    # 2. c_wavefront_lex.c: capture raw_bytes src_start/src_end/is_hex into g_p5320_rb_meta
    replace_once(
        os.path.join(comp, "c_wavefront_lex.c"),
        """                            uint8_t* const dst = eng->raw_byte_buf + out_base;
                            const uint32_t total = hex ? wf_lex_hex_bytes(&p, end, dst, out_limit)
                                                       : wf_lex_decimal_bytes(&p, end, dst, out_limit);
                            if (total < 16u)
                            {
                                result = false;
                            }
                            else
                            {
                                const uint32_t rb_idx = eng->raw_bytes_count;
                                eng->raw_bytes[rb_idx] = (WfRawBytes){ .offset = out_base, .length = total };""",
        """                            uint8_t* const dst = eng->raw_byte_buf + out_base;
#ifdef BUSTER_WF_CENSUS_5320
                            const uint32_t p5320_rb_s = (uint32_t)(p - src);
#endif
                            const uint32_t total = hex ? wf_lex_hex_bytes(&p, end, dst, out_limit)
                                                       : wf_lex_decimal_bytes(&p, end, dst, out_limit);
                            if (total < 16u)
                            {
                                result = false;
                            }
                            else
                            {
                                const uint32_t rb_idx = eng->raw_bytes_count;
                                eng->raw_bytes[rb_idx] = (WfRawBytes){ .offset = out_base, .length = total };
#ifdef BUSTER_WF_CENSUS_5320
                                if (rb_idx < 16384u)
                                {
                                    g_p5320_rb_meta[rb_idx] = (WfP5320RbMeta){
                                        .src_start = p5320_rb_s, .src_end = (uint32_t)(p - src),
                                        .is_hex = hex ? 1u : 0u
                                    };
                                }
#endif""",
    )

    # 3. c_wavefront_pp.c: mark g_p5320_from_macro accurately in wf_pp_expand_raw_to_tile and wf_pp_expand_tile
    replace_once(
        os.path.join(comp, "c_wavefront_pp.c"),
        """        if (__builtin_expect(((uint8_t)eng->hdr_rec_active | eng->pp_dep_capture_on) != 0u, 0))
        {
            out_n = wf_pp_expand_raw_rec_cold(eng, src_k, src_d, src_end, out_k, out_d, out_n);
            finished = true;
        }""",
        """        if (__builtin_expect(((uint8_t)eng->hdr_rec_active | eng->pp_dep_capture_on) != 0u, 0))
        {
#ifdef BUSTER_WF_CENSUS_5320
            const uint32_t p5320_rn0 = out_n;
#endif
            out_n = wf_pp_expand_raw_rec_cold(eng, src_k, src_d, src_end, out_k, out_d, out_n);
#ifdef BUSTER_WF_CENSUS_5320
            if (out_n > p5320_rn0) memset(g_p5320_from_macro + p5320_rn0, 0, out_n - p5320_rn0);
#endif
            finished = true;
        }""",
    )
    replace_once(
        os.path.join(comp, "c_wavefront_pp.c"),
        """                if (__builtin_expect(out_n + win_len <= out_cap_eff, 1))
                {
                    _mm512_storeu_si512((void*)(out_k + out_n), vk);
                    _mm512_storeu_si512((void*)(out_d + out_n), _mm512_loadu_si512((const void*)(src_d + win_base)));
                    _mm512_storeu_si512((void*)(out_d + out_n + 16u), _mm512_loadu_si512((const void*)(src_d + win_base + 16u)));
                    _mm512_storeu_si512((void*)(out_d + out_n + 32u), _mm512_loadu_si512((const void*)(src_d + win_base + 32u)));
                    _mm512_storeu_si512((void*)(out_d + out_n + 48u), _mm512_loadu_si512((const void*)(src_d + win_base + 48u)));

                    while (m_left != 0u)
                    {
                        const uint32_t b = (uint32_t)_tzcnt_u64(m_left);
                        target = win_base + b;
                        mac_id = src_d[target];
                        memcpy(&mf64, &mac_fast_id[mac_id], sizeof(mf64));
                        const uint32_t tag = (uint32_t)(uint8_t)mf64;
                        if (__builtin_expect((tag - 2u) <= 1u, 1))
                        {
                            const uint32_t td = (uint32_t)(mf64 >> 32);
                            const uint32_t check_id = (tag == 3u) ? td : 0u;
                            if (__builtin_expect(!wf_pp_id_is_macro_bit(eng, check_id), 1))
                            {
                                const uint8_t tk = (uint8_t)(mf64 >> 8);
                                out_k[out_n + b] = tk;
                                out_d[out_n + b] = td;""",
        """                if (__builtin_expect(out_n + win_len <= out_cap_eff, 1))
                {
                    _mm512_storeu_si512((void*)(out_k + out_n), vk);
                    _mm512_storeu_si512((void*)(out_d + out_n), _mm512_loadu_si512((const void*)(src_d + win_base)));
                    _mm512_storeu_si512((void*)(out_d + out_n + 16u), _mm512_loadu_si512((const void*)(src_d + win_base + 16u)));
                    _mm512_storeu_si512((void*)(out_d + out_n + 32u), _mm512_loadu_si512((const void*)(src_d + win_base + 32u)));
                    _mm512_storeu_si512((void*)(out_d + out_n + 48u), _mm512_loadu_si512((const void*)(src_d + win_base + 48u)));
#ifdef BUSTER_WF_CENSUS_5320
                    memset(g_p5320_from_macro + out_n, 0, win_len);
#endif

                    while (m_left != 0u)
                    {
                        const uint32_t b = (uint32_t)_tzcnt_u64(m_left);
                        target = win_base + b;
                        mac_id = src_d[target];
                        memcpy(&mf64, &mac_fast_id[mac_id], sizeof(mf64));
                        const uint32_t tag = (uint32_t)(uint8_t)mf64;
                        if (__builtin_expect((tag - 2u) <= 1u, 1))
                        {
                            const uint32_t td = (uint32_t)(mf64 >> 32);
                            const uint32_t check_id = (tag == 3u) ? td : 0u;
                            if (__builtin_expect(!wf_pp_id_is_macro_bit(eng, check_id), 1))
                            {
                                const uint8_t tk = (uint8_t)(mf64 >> 8);
                                out_k[out_n + b] = tk;
                                out_d[out_n + b] = td;
#ifdef BUSTER_WF_CENSUS_5320
                                g_p5320_from_macro[out_n + b] = 1u;
#endif""",
    )
    replace_once(
        os.path.join(comp, "c_wavefront_pp.c"),
        """                    if (m_left == 0u)
                    {
                        out_n = wf_pp_spill_run_cold(eng, win_base, win_len, out_n);
                        if (eng->pp_p2_state.spilled) out_cap_eff = 0u;
                        in_i = win_end;
                        continue;
                    }
                    const uint32_t b = (uint32_t)_tzcnt_u64(m_left);
                    target = win_base + b;
                    mac_id = src_d[target];
                    memcpy(&mf64, &mac_fast_id[mac_id], sizeof(mf64));
                    if (b != 0u)
                    {
                        out_n = wf_pp_spill_run_cold(eng, win_base, b, out_n);
                        if (eng->pp_p2_state.spilled) out_cap_eff = 0u;
                    }""",
        """                    if (m_left == 0u)
                    {
#ifdef BUSTER_WF_CENSUS_5320
                        const uint32_t p5320_sn0 = out_n;
#endif
                        out_n = wf_pp_spill_run_cold(eng, win_base, win_len, out_n);
#ifdef BUSTER_WF_CENSUS_5320
                        if (out_n > p5320_sn0) memset(g_p5320_from_macro + p5320_sn0, 0, out_n - p5320_sn0);
#endif
                        if (eng->pp_p2_state.spilled) out_cap_eff = 0u;
                        in_i = win_end;
                        continue;
                    }
                    const uint32_t b = (uint32_t)_tzcnt_u64(m_left);
                    target = win_base + b;
                    mac_id = src_d[target];
                    memcpy(&mf64, &mac_fast_id[mac_id], sizeof(mf64));
                    if (b != 0u)
                    {
#ifdef BUSTER_WF_CENSUS_5320
                        const uint32_t p5320_sn1 = out_n;
#endif
                        out_n = wf_pp_spill_run_cold(eng, win_base, b, out_n);
#ifdef BUSTER_WF_CENSUS_5320
                        if (out_n > p5320_sn1) memset(g_p5320_from_macro + p5320_sn1, 0, out_n - p5320_sn1);
#endif
                        if (eng->pp_p2_state.spilled) out_cap_eff = 0u;
                    }""",
    )
    replace_once(
        os.path.join(comp, "c_wavefront_pp.c"),
        """dispatch_macro:
                {
                    const uint32_t tag = (uint32_t)(uint8_t)mf64;
                    bool handled = false;""",
        """dispatch_macro:
                {
#ifdef BUSTER_WF_CENSUS_5320
                    const uint32_t p5320_dm0 = out_n;
#endif
                    const uint32_t tag = (uint32_t)(uint8_t)mf64;
                    bool handled = false;""",
    )
    replace_once(
        os.path.join(comp, "c_wavefront_pp.c"),
        """                        if (__builtin_expect(next_i == UINT32_MAX, 0))
                        {
                            out_n = wf_pp_finish_defer_cold(eng, &eng->pp_p2_state, src_k, src_d, src_base, src_end, out_k, out_d, out_n, max_tile);
                            finished = true;
                            break;
                        }
                        in_i = next_i;
                    }
                }
            }""",
        """                        if (__builtin_expect(next_i == UINT32_MAX, 0))
                        {
#ifdef BUSTER_WF_CENSUS_5320
                            if (out_n > p5320_dm0) memset(g_p5320_from_macro + p5320_dm0, 1, out_n - p5320_dm0);
                            const uint32_t p5320_df0 = out_n;
#endif
                            out_n = wf_pp_finish_defer_cold(eng, &eng->pp_p2_state, src_k, src_d, src_base, src_end, out_k, out_d, out_n, max_tile);
#ifdef BUSTER_WF_CENSUS_5320
                            if (out_n > p5320_df0) memset(g_p5320_from_macro + p5320_df0, 0, out_n - p5320_df0);
#endif
                            finished = true;
                            break;
                        }
                        in_i = next_i;
                    }
#ifdef BUSTER_WF_CENSUS_5320
                    if (out_n > p5320_dm0) memset(g_p5320_from_macro + p5320_dm0, 1, out_n - p5320_dm0);
#endif
                }
            }""",
    )
    replace_once(
        os.path.join(comp, "c_wavefront_pp.c"),
        """    eng->pp_deferred_macro = false;
    eng->pp_deferred_pos = count;
    if (eng->has_macros && start_count < count)""",
        """    eng->pp_deferred_macro = false;
    eng->pp_deferred_pos = count;
#ifdef BUSTER_WF_CENSUS_5320
    if (start_count < count) memset(g_p5320_from_macro + start_count, 0, count - start_count);
#endif
    if (eng->has_macros && start_count < count)""",
    )
    replace_once(
        os.path.join(comp, "c_wavefront_pp.c"),
        """                    if (__builtin_expect(tag == 2u, 1))
                    {
                        const uint8_t tk = (uint8_t)(mf64 >> 8);
                        kinds[pos] = tk;
                        datas[pos] = (uint32_t)(mf64 >> 32);
                        if (__builtin_expect(tk == WF_TOK_FLOAT, 0)) tile->saw_float = true;
                        wf_census_mac_stop(eng, WF_CMAC_SINGLE, 1u);
                    }
                    else if (tag == 3u)
                    {
                        const uint32_t td = (uint32_t)(mf64 >> 32);
                        if (__builtin_expect(!wf_pp_id_is_macro_bit(eng, td), 1))
                        {
                            kinds[pos] = (uint8_t)(mf64 >> 8);
                            datas[pos] = td;
                            wf_census_mac_stop(eng, WF_CMAC_SINGLE, 1u);
                        }""",
        """                    if (__builtin_expect(tag == 2u, 1))
                    {
                        const uint8_t tk = (uint8_t)(mf64 >> 8);
                        kinds[pos] = tk;
                        datas[pos] = (uint32_t)(mf64 >> 32);
#ifdef BUSTER_WF_CENSUS_5320
                        g_p5320_from_macro[pos] = 1u;
#endif
                        if (__builtin_expect(tk == WF_TOK_FLOAT, 0)) tile->saw_float = true;
                        wf_census_mac_stop(eng, WF_CMAC_SINGLE, 1u);
                    }
                    else if (tag == 3u)
                    {
                        const uint32_t td = (uint32_t)(mf64 >> 32);
                        if (__builtin_expect(!wf_pp_id_is_macro_bit(eng, td), 1))
                        {
                            kinds[pos] = (uint8_t)(mf64 >> 8);
                            datas[pos] = td;
#ifdef BUSTER_WF_CENSUS_5320
                            g_p5320_from_macro[pos] = 1u;
#endif
                            wf_census_mac_stop(eng, WF_CMAC_SINGLE, 1u);
                        }""",
    )

    # 4. c_wavefront.c: include probe_5320.h, begin/end unit, spill, defer, memmove, tile totals
    replace_once(
        os.path.join(comp, "c_wavefront.c"),
        """#include "buster/compiler/c_wavefront_encode.c"
#include "buster/compiler/c_wavefront_lower.c\"""",
        """#include "buster/compiler/c_wavefront_encode.c"
#ifdef BUSTER_WF_CENSUS_5320
#include "buster/compiler/probe_5320.h"
#endif
#include "buster/compiler/c_wavefront_lower.c\"""",
    )
    replace_once(
        os.path.join(comp, "c_wavefront.c"),
        """        tile->kind[fill] = t.kind;
        tile->data[fill] = t.data;
        if (t.kind == WF_TOK_FLOAT) tile->saw_float = true;
        fill += 1u;""",
        """        tile->kind[fill] = t.kind;
        tile->data[fill] = t.data;
#ifdef BUSTER_WF_CENSUS_5320
        g_p5320_from_macro[fill] = 1u;
#endif
        if (t.kind == WF_TOK_FLOAT) tile->saw_float = true;
        fill += 1u;""",
    )
    replace_once(
        os.path.join(comp, "c_wavefront.c"),
        """    const uint32_t base_target = eng->tile_target != 0u ? eng->tile_target : (eng->pipe_mode ? 16384u : 49152u);""",
        """#ifdef BUSTER_WF_CENSUS_5320
    p5320_begin_unit(eng);
#endif
    const uint32_t base_target = eng->tile_target != 0u ? eng->tile_target : (eng->pipe_mode ? 16384u : 49152u);""",
    )
    replace_once(
        os.path.join(comp, "c_wavefront.c"),
        """        if (__builtin_expect(defer_n > 0u, 0))
        {
            for (uint32_t di = 0u; di < defer_n; di += 1u)
            {
                eng->pp_work_out[di].kind = tile->kind[lower_end + di];
                eng->pp_work_out[di].data = tile->data[lower_end + di];
            }
        }""",
        """        if (__builtin_expect(defer_n > 0u, 0))
        {
            for (uint32_t di = 0u; di < defer_n; di += 1u)
            {
                eng->pp_work_out[di].kind = tile->kind[lower_end + di];
                eng->pp_work_out[di].data = tile->data[lower_end + di];
#ifdef BUSTER_WF_CENSUS_5320
                g_p5320_defer_mac[di] = g_p5320_from_macro[lower_end + di];
#endif
            }
        }""",
    )
    replace_once(
        os.path.join(comp, "c_wavefront.c"),
        """        const uint32_t consumed = wf_lower_tile(eng, true_eof && !has_defer);""",
        """        const uint32_t consumed = wf_lower_tile(eng, true_eof && !has_defer);
#ifdef BUSTER_WF_CENSUS_5320
        g_p5320_tot.total_exp_toks += consumed;
        for (uint32_t p5i = 0u; p5i < consumed; p5i += 1u)
        {
            if (g_p5320_from_macro[p5i] != 0u) g_p5320_tot.total_exp_toks_macro += 1u;
        }
#endif""",
    )
    replace_once(
        os.path.join(comp, "c_wavefront.c"),
        """                    // Giant top-level item (e.g. sqlite3VdbeExec): restore deferred tail and grow cur_target!
                    for (uint32_t di = 0u; di < defer_n; di += 1u)
                    {
                        tile->kind[lower_end + di] = eng->pp_work_out[di].kind;
                        tile->data[lower_end + di] = eng->pp_work_out[di].data;
                    }""",
        """                    // Giant top-level item (e.g. sqlite3VdbeExec): restore deferred tail and grow cur_target!
                    for (uint32_t di = 0u; di < defer_n; di += 1u)
                    {
                        tile->kind[lower_end + di] = eng->pp_work_out[di].kind;
                        tile->data[lower_end + di] = eng->pp_work_out[di].data;
#ifdef BUSTER_WF_CENSUS_5320
                        g_p5320_from_macro[lower_end + di] = g_p5320_defer_mac[di];
#endif
                    }""",
    )
    replace_once(
        os.path.join(comp, "c_wavefront.c"),
        """            if (rem_lower > 0u)
            {
                memmove(tile->kind, tile->kind + consumed, rem_lower);
                memmove(tile->data, tile->data + consumed, (size_t)rem_lower * sizeof(uint32_t));
            }""",
        """            if (rem_lower > 0u)
            {
                memmove(tile->kind, tile->kind + consumed, rem_lower);
                memmove(tile->data, tile->data + consumed, (size_t)rem_lower * sizeof(uint32_t));
#ifdef BUSTER_WF_CENSUS_5320
                memmove(g_p5320_from_macro, g_p5320_from_macro + consumed, rem_lower);
#endif
            }""",
    )
    replace_once(
        os.path.join(comp, "c_wavefront.c"),
        """            for (uint32_t di = 0u; di < defer_n; di += 1u)
            {
                tile->kind[rem_lower + di] = eng->pp_work_out[di].kind;
                tile->data[rem_lower + di] = eng->pp_work_out[di].data;
            }""",
        """            for (uint32_t di = 0u; di < defer_n; di += 1u)
            {
                tile->kind[rem_lower + di] = eng->pp_work_out[di].kind;
                tile->data[rem_lower + di] = eng->pp_work_out[di].data;
#ifdef BUSTER_WF_CENSUS_5320
                g_p5320_from_macro[rem_lower + di] = g_p5320_defer_mac[di];
#endif
            }""",
    )
    replace_once(
        os.path.join(comp, "c_wavefront.c"),
        """    const bool built = !eng->failed && wf_build_elf(eng);""",
        """#ifdef BUSTER_WF_CENSUS_5320
    if (!eng->failed) p5320_end_unit(eng);
#endif
    const bool built = !eng->failed && wf_build_elf(eng);""",
    )

    # 5. c_wavefront_lower.c hooks
    replace_once(
        os.path.join(comp, "c_wavefront_lower.c"),
        """        if (!done)
        {
            p += 1u; // consume outer `{`
            WfInitFrame st[16];
            uint32_t sp = 1u;
            st[0] = wf_make_init_frame_cold(eng, (int32_t)data_off, ty, true);
            st[0].trailing_rparen = root_trailing_rparen;
            const bool root_unbounded = st[0].is_array && st[0].count == 0u;
            p = wf_init_global_step_cold(eng, st, &sp, data_off, root_unbounded, &written, p, limit, limit);
            *pos_io = p;
            result = written;
        }""",
        """        if (!done)
        {
#ifdef BUSTER_WF_CENSUS_5320
            const bool p5320_top = (g_p5320_init_depth == 0u && kinds[p] == WF_TOK_LBRACE);
            const uint32_t p5320_lb_tok = p;
            g_p5320_init_depth += 1u;
            WfP5320StreamState* p5320_prev_step = g_p5320_active_step;
            if (p5320_top)
            {
                memset(&g_p5320_cur_mem, 0, sizeof(g_p5320_cur_mem));
                g_p5320_cur_mem.active = true;
                g_p5320_cur_mem.name_id = g_p5320_cur_decl_name;
                g_p5320_cur_mem.is_static = g_p5320_cur_decl_static;
                g_p5320_cur_mem.is_local_static = g_p5320_cur_decl_local;
                g_p5320_cur_mem.assign_off = g_p5320_cur_assign_off;
                g_p5320_cur_mem.lbrace_off = tile->data[p5320_lb_tok];
                g_p5320_cur_mem.lbrace_mac = g_p5320_from_macro[p5320_lb_tok];
                g_p5320_active_step = &g_p5320_cur_mem;
            }
#endif
            p += 1u; // consume outer `{`
            WfInitFrame st[16];
            uint32_t sp = 1u;
            st[0] = wf_make_init_frame_cold(eng, (int32_t)data_off, ty, true);
            st[0].trailing_rparen = root_trailing_rparen;
            const bool root_unbounded = st[0].is_array && st[0].count == 0u;
            p = wf_init_global_step_cold(eng, st, &sp, data_off, root_unbounded, &written, p, limit, limit);
#ifdef BUSTER_WF_CENSUS_5320
            g_p5320_active_step = p5320_prev_step;
            g_p5320_init_depth -= 1u;
            if (p5320_top && p > p5320_lb_tok + 1u)
            {
                const uint32_t p5320_rb_tok = (p > 1u + root_trailing_rparen) ? (p - 1u - root_trailing_rparen) : (p - 1u);
                p5320_accum_slice(eng, &g_p5320_cur_mem, p5320_lb_tok + 1u, p5320_rb_tok);
                p5320_emit_table(eng, &g_p5320_cur_mem, ty, written, tile->data[p5320_rb_tok], g_p5320_from_macro[p5320_rb_tok]);
            }
#endif
            *pos_io = p;
            result = written;
        }""",
    )
    replace_once(
        os.path.join(comp, "c_wavefront_lower.c"),
        """        if (kinds[p] == WF_TOK_INT && p + 1u < stop_at && kinds[p + 1u] == WF_TOK_COMMA)
            {
                const uint32_t np = wf_init_flat_int_array_avx512(eng, fr, data_off, root_unbounded, &written, p, stop_at);
                if (np != p)
                {
                    p = np;
                    continue;
                }
            }
            if (kinds[p] == WF_TOK_LBRACE &&
                (fr->elem_ty & (BUSTER_WF_TY_STRUCT | BUSTER_WF_TY_ARRAY | BUSTER_WF_TY_PTR_MASK)) == BUSTER_WF_TY_STRUCT &&
                (fr->count == 0u || fr->idx + 3u < fr->count) && p + 3u <= limit)
            {
                const uint32_t esid = (fr->elem_ty & BUSTER_WF_TY_SID_MASK) >> BUSTER_WF_TY_ID_SHIFT;
                const uint8_t k1 = kinds[p + 1u];
                if (esid != 0u && esid <= eng->struct_count && (eng->structs[esid].complete & 4u) == 0u &&
                    (k1 == WF_TOK_IDENT || k1 == WF_TOK_INT || k1 == WF_TOK_INT64 || k1 == WF_TOK_CHAR || k1 == WF_TOK_MINUS))
                {
                    const uint32_t np = wf_init_flat_struct_array_avx512(eng, fr, data_off, root_unbounded, &written, p, stop_at, limit);
                    if (np != p)
                    {
                        p = np;
                        continue;
                    }
                }
            }
            if (kinds[p] == WF_TOK_LBRACE && p + 4u <= limit && kinds[p + 1u] == WF_TOK_LBRACE &&
                (fr->elem_ty & BUSTER_WF_TY_ARRAY) != 0u &&
                (fr->count == 0u || fr->idx + 3u < fr->count))
            {
                const uint32_t np = wf_init_flat_2d_struct_array_cold(eng, fr, data_off, root_unbounded, &written, p, stop_at, limit);
                if (np != p)
                {
                    p = np;
                    continue;
                }
            }""",
        """        if (kinds[p] == WF_TOK_INT && p + 1u < stop_at && kinds[p + 1u] == WF_TOK_COMMA)
            {
                const uint32_t np = wf_init_flat_int_array_avx512(eng, fr, data_off, root_unbounded, &written, p, stop_at);
                if (np != p)
                {
#ifdef BUSTER_WF_CENSUS_5320
                    if (g_p5320_active_step != NULL) g_p5320_active_step->toks_flat_int += (np - p);
#endif
                    p = np;
                    continue;
                }
            }
            if (kinds[p] == WF_TOK_LBRACE &&
                (fr->elem_ty & (BUSTER_WF_TY_STRUCT | BUSTER_WF_TY_ARRAY | BUSTER_WF_TY_PTR_MASK)) == BUSTER_WF_TY_STRUCT &&
                (fr->count == 0u || fr->idx + 3u < fr->count) && p + 3u <= limit)
            {
                const uint32_t esid = (fr->elem_ty & BUSTER_WF_TY_SID_MASK) >> BUSTER_WF_TY_ID_SHIFT;
                const uint8_t k1 = kinds[p + 1u];
                if (esid != 0u && esid <= eng->struct_count && (eng->structs[esid].complete & 4u) == 0u &&
                    (k1 == WF_TOK_IDENT || k1 == WF_TOK_INT || k1 == WF_TOK_INT64 || k1 == WF_TOK_CHAR || k1 == WF_TOK_MINUS))
                {
                    const uint32_t np = wf_init_flat_struct_array_avx512(eng, fr, data_off, root_unbounded, &written, p, stop_at, limit);
                    if (np != p)
                    {
#ifdef BUSTER_WF_CENSUS_5320
                        if (g_p5320_active_step != NULL) g_p5320_active_step->toks_flat_struct += (np - p);
#endif
                        p = np;
                        continue;
                    }
                }
            }
            if (kinds[p] == WF_TOK_LBRACE && p + 4u <= limit && kinds[p + 1u] == WF_TOK_LBRACE &&
                (fr->elem_ty & BUSTER_WF_TY_ARRAY) != 0u &&
                (fr->count == 0u || fr->idx + 3u < fr->count))
            {
                const uint32_t np = wf_init_flat_2d_struct_array_cold(eng, fr, data_off, root_unbounded, &written, p, stop_at, limit);
                if (np != p)
                {
#ifdef BUSTER_WF_CENSUS_5320
                    if (g_p5320_active_step != NULL) g_p5320_active_step->toks_flat_2d += (np - p);
#endif
                    p = np;
                    continue;
                }
            }""",
    )
    replace_once(
        os.path.join(comp, "c_wavefront_lower.c"),
        """    uint32_t sp = *sp_io;
    uint32_t written = *written_io;

    while (sp > 0u && p < stop_at)""",
        """    uint32_t sp = *sp_io;
    uint32_t written = *written_io;
#ifdef BUSTER_WF_CENSUS_5320
    const uint32_t p5320_step_p0 = p;
    const uint32_t p5320_fi0 = g_p5320_active_step != NULL ? g_p5320_active_step->toks_flat_int : 0u;
    const uint32_t p5320_fs0 = g_p5320_active_step != NULL ? g_p5320_active_step->toks_flat_struct : 0u;
    const uint32_t p5320_f20 = g_p5320_active_step != NULL ? g_p5320_active_step->toks_flat_2d : 0u;
    uint32_t p5320_rb0 = 0u;
#endif

    while (sp > 0u && p < stop_at)""",
    )
    replace_once(
        os.path.join(comp, "c_wavefront_lower.c"),
        """        if (__builtin_expect(kinds[p] == WF_TOK_RAW_BYTES, 0))
        {
            wf_init_global_raw_bytes_cold(eng, st, &sp, data_off, root_unbounded, &written, datas[p++]);
            continue;
        }""",
        """        if (__builtin_expect(kinds[p] == WF_TOK_RAW_BYTES, 0))
        {
#ifdef BUSTER_WF_CENSUS_5320
            p5320_rb0 += 1u;
#endif
            wf_init_global_raw_bytes_cold(eng, st, &sp, data_off, root_unbounded, &written, datas[p++]);
            continue;
        }""",
    )
    replace_once(
        os.path.join(comp, "c_wavefront_lower.c"),
        """    *sp_io = sp;
    *written_io = written;
    return p;
}""",
        """#ifdef BUSTER_WF_CENSUS_5320
    if (g_p5320_active_step != NULL && p > p5320_step_p0)
    {
        const uint32_t p5320_tot = p - p5320_step_p0;
        const uint32_t p5320_spec = (g_p5320_active_step->toks_flat_int - p5320_fi0) +
                                    (g_p5320_active_step->toks_flat_struct - p5320_fs0) +
                                    (g_p5320_active_step->toks_flat_2d - p5320_f20) + p5320_rb0;
        if (p5320_tot > p5320_spec) g_p5320_active_step->toks_general_step += (p5320_tot - p5320_spec);
    }
#endif
    *sp_io = sp;
    *written_io = written;
    return p;
}""",
    )
    replace_once(
        os.path.join(comp, "c_wavefront_lower.c"),
        """                            eng->data_used = toff + bsz;
                            const uint32_t wr = wf_init_global_mem_cold(eng, toff, var_ty, &p, stmt_semi);""",
        """                            eng->data_used = toff + bsz;
#ifdef BUSTER_WF_CENSUS_5320
                            g_p5320_cur_decl_name = vid;
                            g_p5320_cur_decl_static = true;
                            g_p5320_cur_decl_local = true;
                            g_p5320_cur_assign_off = p > 0u ? datas[p - 1u] : 0u;
#endif
                            const uint32_t wr = wf_init_global_mem_cold(eng, toff, var_ty, &p, stmt_semi);""",
    )
    replace_once(
        os.path.join(comp, "c_wavefront_lower.c"),
        """                            eng->data_used = doff + bsz;
                            const uint32_t wr = wf_init_global_mem_cold(eng, doff, var_ty, &p, stmt_semi);""",
        """                            eng->data_used = doff + bsz;
#ifdef BUSTER_WF_CENSUS_5320
                            g_p5320_cur_decl_name = vid;
                            g_p5320_cur_decl_static = true;
                            g_p5320_cur_decl_local = true;
                            g_p5320_cur_assign_off = p > 0u ? datas[p - 1u] : 0u;
#endif
                            const uint32_t wr = wf_init_global_mem_cold(eng, doff, var_ty, &p, stmt_semi);""",
    )
    replace_once(
        os.path.join(comp, "c_wavefront_lower.c"),
        """                eng->data_used = toff + min_sz;
                written = wf_init_global_mem_cold(eng, toff, gty, &p, count);""",
        """                eng->data_used = toff + min_sz;
#ifdef BUSTER_WF_CENSUS_5320
                g_p5320_cur_decl_name = cur_name;
                g_p5320_cur_decl_static = is_static;
                g_p5320_cur_decl_local = false;
                g_p5320_cur_assign_off = p > 0u ? datas[p - 1u] : 0u;
#endif
                written = wf_init_global_mem_cold(eng, toff, gty, &p, count);""",
    )
    replace_once(
        os.path.join(comp, "c_wavefront_lower.c"),
        """                eng->data_used = doff + min_sz;
                written = wf_init_global_mem_cold(eng, doff, gty, &p, count);""",
        """                eng->data_used = doff + min_sz;
#ifdef BUSTER_WF_CENSUS_5320
                g_p5320_cur_decl_name = cur_name;
                g_p5320_cur_decl_static = is_static;
                g_p5320_cur_decl_local = false;
                g_p5320_cur_assign_off = p > 0u ? datas[p - 1u] : 0u;
#endif
                written = wf_init_global_mem_cold(eng, doff, gty, &p, count);""",
    )
    replace_once(
        os.path.join(comp, "c_wavefront_lower.c"),
        """            if (__builtin_expect(ne > 0u && p < count && kinds[p] == WF_TOK_RBRACE &&
                                 (p + 1u >= count || kinds[p + 1u] == WF_TOK_SEMI) &&
                                 (arr_n == 0u || ne <= arr_n), 1))
            {
                p += 1u;""",
        """            if (__builtin_expect(ne > 0u && p < count && kinds[p] == WF_TOK_RBRACE &&
                                 (p + 1u >= count || kinds[p + 1u] == WF_TOK_SEMI) &&
                                 (arr_n == 0u || ne <= arr_n), 1))
            {
#ifdef BUSTER_WF_CENSUS_5320
                const uint32_t p5320_fd_rb = p;
#endif
                p += 1u;""",
    )
    replace_once(
        os.path.join(comp, "c_wavefront_lower.c"),
        """                const uint32_t aty = wf_make_array_type_cold(eng, base_ty, final_n);
                wf_set_bind(eng, name_id, wf_bind_sym(WF_SYM_GLOBAL_DATA, aty));
                if (p < count && kinds[p] == WF_TOK_SEMI) p += 1u;
                result = p;
                done = true;""",
        """                const uint32_t aty = wf_make_array_type_cold(eng, base_ty, final_n);
                wf_set_bind(eng, name_id, wf_bind_sym(WF_SYM_GLOBAL_DATA, aty));
#ifdef BUSTER_WF_CENSUS_5320
                {
                    const uint32_t p5320_as = (arr_n == 0u) ? (start_p + 2u) : (start_p + 3u);
                    const uint32_t p5320_lb = p5320_as + 1u;
                    WfP5320StreamState p5320_fd;
                    memset(&p5320_fd, 0, sizeof(p5320_fd));
                    p5320_fd.active = true;
                    p5320_fd.is_static = (flags & 1u) != 0u;
                    p5320_fd.name_id = name_id;
                    p5320_fd.assign_off = datas[p5320_as];
                    p5320_fd.lbrace_off = datas[p5320_lb];
                    p5320_fd.lbrace_mac = g_p5320_from_macro[p5320_lb];
                    p5320_accum_slice(eng, &p5320_fd, p5320_lb + 1u, p5320_fd_rb);
                    p5320_fd.toks_fast_decl = p5320_fd.exp_toks > p5320_fd.rb_toks ? (p5320_fd.exp_toks - p5320_fd.rb_toks) : 0u;
                    p5320_emit_table(eng, &p5320_fd, aty, written, datas[p5320_fd_rb], g_p5320_from_macro[p5320_fd_rb]);
                }
#endif
                if (p < count && kinds[p] == WF_TOK_SEMI) p += 1u;
                result = p;
                done = true;""",
    )
    replace_once(
        os.path.join(comp, "c_wavefront_lower.c"),
        """    // 16-wide AVX-512 flat integer array fast lane (e.g. multi-megabyte embedded font/icon/LUT U8/U16/U32/U64 arrays).
    if (si->sp == 1u && si->st[0].is_array)
    {
        p = wf_init_flat_int_array_avx512(eng, &si->st[0], si->data_off, si->root_unbounded, &si->written, p, stop_at);
    }

    p = wf_init_global_step_cold(eng, si->st, &si->sp, si->data_off, si->root_unbounded, &si->written, p, stop_at, count);

    if (si->sp == 0u)
    {
        if (p < count && kinds[p] == WF_TOK_SEMI) p += 1u;""",
        """#ifdef BUSTER_WF_CENSUS_5320
    const uint32_t p5320_st_p0 = p;
    WfP5320StreamState* p5320_st_prev = g_p5320_active_step;
    if (g_p5320_stream.active) g_p5320_active_step = &g_p5320_stream;
#endif
    // 16-wide AVX-512 flat integer array fast lane (e.g. multi-megabyte embedded font/icon/LUT U8/U16/U32/U64 arrays).
    if (si->sp == 1u && si->st[0].is_array)
    {
        const uint32_t p5320_fi_s = p;
        p = wf_init_flat_int_array_avx512(eng, &si->st[0], si->data_off, si->root_unbounded, &si->written, p, stop_at);
#ifdef BUSTER_WF_CENSUS_5320
        if (g_p5320_stream.active && p > p5320_fi_s) g_p5320_stream.toks_flat_int += (p - p5320_fi_s);
#else
        (void)p5320_fi_s;
#endif
    }

    p = wf_init_global_step_cold(eng, si->st, &si->sp, si->data_off, si->root_unbounded, &si->written, p, stop_at, count);
#ifdef BUSTER_WF_CENSUS_5320
    g_p5320_active_step = p5320_st_prev;
    const uint32_t p5320_st_end = p;
    if (g_p5320_stream.active)
    {
        const uint32_t p5320_slice_end = (si->sp == 0u && p5320_st_end > p5320_st_p0) ? (p5320_st_end - 1u) : p5320_st_end;
        p5320_accum_slice(eng, &g_p5320_stream, p5320_st_p0, p5320_slice_end);
    }
#endif

    if (si->sp == 0u)
    {
        if (p < count && kinds[p] == WF_TOK_SEMI) p += 1u;""",
    )
    replace_once(
        os.path.join(comp, "c_wavefront_lower.c"),
        """        wf_set_bind(eng, si->cur_name, wf_bind_sym(WF_SYM_GLOBAL_DATA, gty));
        si->active = false;""",
        """        wf_set_bind(eng, si->cur_name, wf_bind_sym(WF_SYM_GLOBAL_DATA, gty));
#ifdef BUSTER_WF_CENSUS_5320
        if (g_p5320_stream.active)
        {
            const uint32_t p5320_rb = p5320_st_end > 0u ? (p5320_st_end - 1u) : 0u;
            p5320_emit_table(eng, &g_p5320_stream, gty, written, tile->data[p5320_rb], g_p5320_from_macro[p5320_rb]);
            g_p5320_stream.active = false;
        }
#endif
        si->active = false;""",
    )
    replace_once(
        os.path.join(comp, "c_wavefront_lower.c"),
        """                        si->st[0] = wf_make_init_frame_cold(eng, (int32_t)doff, gty, true);
                        si->root_unbounded = si->st[0].is_array && si->st[0].count == 0u;
                        result = wf_stream_init_continue_cold(eng, p, false);""",
        """                        si->st[0] = wf_make_init_frame_cold(eng, (int32_t)doff, gty, true);
                        si->root_unbounded = si->st[0].is_array && si->st[0].count == 0u;
#ifdef BUSTER_WF_CENSUS_5320
                        memset(&g_p5320_stream, 0, sizeof(g_p5320_stream));
                        g_p5320_stream.active = true;
                        g_p5320_stream.is_static = pt_st;
                        g_p5320_stream.is_local_static = false;
                        g_p5320_stream.name_id = cur_name;
                        g_p5320_stream.assign_off = datas[p - 2u];
                        g_p5320_stream.lbrace_off = datas[p - 1u];
                        g_p5320_stream.lbrace_mac = g_p5320_from_macro[p - 1u];
#endif
                        result = wf_stream_init_continue_cold(eng, p, false);""",
    )

    print("Successfully created probe_repo with zero-layout-change #5320 census instrumentation.")

if __name__ == "__main__":
    main()
