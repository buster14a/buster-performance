#!/usr/bin/env python3
"""Apply throwaway M0 real-engine census instrumentation to a copied buster source tree."""
import os
import sys


def patch_file(path, replacements):
    with open(path, 'r') as f:
        text = f.read()
    for item in replacements:
        if len(item) == 4:
            desc, old, new, exp = item
        else:
            desc, old, new = item
            exp = 1
        if old not in text:
            raise RuntimeError(f'{path}: anchor NOT FOUND for [{desc}]:\n{old[:200]}')
        cnt = text.count(old)
        if exp != 0 and cnt != exp:
            raise RuntimeError(f'{path}: anchor matched {cnt} times (want {exp}) for [{desc}]')
        text = text.replace(old, new) if exp == 0 else text.replace(old, new, exp)
    with open(path, 'w') as f:
        f.write(text)
    print(f'patched {path} ({len(replacements)} hunks)')


def main():
    root = sys.argv[1]
    cdir = os.path.join(root, 'src', 'buster', 'compiler')

    # 1. engine.h
    patch_file(os.path.join(cdir, 'engine.h'), [
        ('include m0_census.h',
         '#include <stdint.h>\n',
         '#include <stdint.h>\n#include "m0_census.h"\n'),
        ('WfTile pos fields',
         '    uint32_t* buf1_data;\n',
         '    uint32_t* buf1_data;\n    uint32_t* pos;\n    uint32_t* alt_pos;\n    uint32_t* buf1_pos;\n'),
        ('WfTile pos_buf0',
         '    uint32_t data_buf0[BUSTER_WF_TILE_MAX + BUSTER_WF_TILE_PAD] __attribute__((aligned(64)));\n',
         '    uint32_t data_buf0[BUSTER_WF_TILE_MAX + BUSTER_WF_TILE_PAD] __attribute__((aligned(64)));\n'
         '    uint32_t pos_buf0[BUSTER_WF_TILE_MAX + BUSTER_WF_TILE_PAD] __attribute__((aligned(64)));\n'),
        ('WfDeferredInline pos_off',
         '    uint32_t tok_count;\n    uint8_t inl_flags;',
         '    uint32_t tok_count;\n    uint32_t pos_off;\n    uint8_t inl_flags;'),
        ('WfEngine m0 fields',
         '    uint32_t* lazy_tok_d;\n',
         '    uint32_t* lazy_tok_d;\n    uint32_t* lazy_tok_pos;\n'
         '    const uint32_t* tok_pos;\n'
         '    uint32_t cur_pos;\n    uint8_t cur_pos_dbg_flags;\n'
         '    uint32_t mop_pos[BUSTER_WF_MOP_RING_CAP + 64u];\n'
         '    uint8_t mop_flags_dbg[BUSTER_WF_MOP_RING_CAP + 64u];\n'
         '    uint32_t expr_vstk_pos[BUSTER_WF_EXPR_STACK_CAP];\n'
         '    uint32_t expr_ostk_pos[BUSTER_WF_EXPR_STACK_CAP];\n'
         '    uint32_t pp_defer_pos[BUSTER_WF_TILE_MAX];\n'),
    ])

    # 2. unit.c
    patch_file(os.path.join(cdir, 'unit.c'), [
        ('wf_grow_lazy_toks_cold pos',
         '        uint32_t* const nd = (uint32_t*)wf_grow_alloc_cold(eng, (uint64_t)(ncap + 64u) * sizeof(uint32_t));\n'
         '        if (nk != NULL && nd != NULL)\n'
         '        {\n'
         '            const uint32_t live = eng->lazy_tok_used;\n'
         '            if (live > 0u)\n'
         '            {\n'
         '                memcpy(nk, eng->lazy_tok_k, live);\n'
         '                memcpy(nd, eng->lazy_tok_d, (size_t)live * sizeof(uint32_t));\n'
         '            }\n'
         '            eng->lazy_tok_k = nk;\n'
         '            eng->lazy_tok_d = nd;',
         '        uint32_t* const nd = (uint32_t*)wf_grow_alloc_cold(eng, (uint64_t)(ncap + 64u) * sizeof(uint32_t));\n'
         '        uint32_t* const np = (uint32_t*)wf_grow_alloc_cold(eng, (uint64_t)(ncap + 64u) * sizeof(uint32_t));\n'
         '        if (nk != NULL && nd != NULL && np != NULL)\n'
         '        {\n'
         '            const uint32_t live = eng->lazy_tok_used;\n'
         '            if (live > 0u)\n'
         '            {\n'
         '                memcpy(nk, eng->lazy_tok_k, live);\n'
         '                memcpy(nd, eng->lazy_tok_d, (size_t)live * sizeof(uint32_t));\n'
         '                memcpy(np, eng->lazy_tok_pos, (size_t)live * sizeof(uint32_t));\n'
         '            }\n'
         '            eng->lazy_tok_k = nk;\n'
         '            eng->lazy_tok_d = nd;\n'
         '            eng->lazy_tok_pos = np;'),
        ('tile buf1_pos alloc',
         '            eng->tile->buf1_data = b1d != NULL ? (uint32_t*)(b1d + 192u) : NULL;\n'
         '            eng->tile->buf1_kind = b1k != NULL ? (b1k + 704u) : NULL;\n'
         '            eng->tile->kind = eng->tile->kind_buf0;\n'
         '            eng->tile->tok_len = eng->tile->tok_len_buf0;\n'
         '            eng->tile->data = eng->tile->data_buf0;\n'
         '            eng->tile->alt_kind = eng->tile->buf1_kind;\n'
         '            eng->tile->alt_data = eng->tile->buf1_data;',
         '            uint8_t* const b1p = (uint8_t*)wf_slab_alloc(s, tsz * 4u + 704u, 64u);\n'
         '            eng->tile->buf1_data = b1d != NULL ? (uint32_t*)(b1d + 192u) : NULL;\n'
         '            eng->tile->buf1_kind = b1k != NULL ? (b1k + 704u) : NULL;\n'
         '            eng->tile->buf1_pos = b1p != NULL ? (uint32_t*)(b1p + 192u) : NULL;\n'
         '            eng->tile->kind = eng->tile->kind_buf0;\n'
         '            eng->tile->tok_len = eng->tile->tok_len_buf0;\n'
         '            eng->tile->data = eng->tile->data_buf0;\n'
         '            eng->tile->pos = eng->tile->pos_buf0;\n'
         '            eng->tile->alt_kind = eng->tile->buf1_kind;\n'
         '            eng->tile->alt_data = eng->tile->buf1_data;\n'
         '            eng->tile->alt_pos = eng->tile->buf1_pos;'),
        ('lazy_tok_pos alloc',
         '        eng->lazy_tok_d = (uint32_t*)wf_slab_alloc(tab_s, (uint64_t)(eng->lazy_tok_cap + 64u) * sizeof(uint32_t), 64u);\n',
         '        eng->lazy_tok_d = (uint32_t*)wf_slab_alloc(tab_s, (uint64_t)(eng->lazy_tok_cap + 64u) * sizeof(uint32_t), 64u);\n'
         '        eng->lazy_tok_pos = (uint32_t*)wf_slab_alloc(s, (uint64_t)(eng->lazy_tok_cap + 64u) * sizeof(uint32_t), 64u);\n'),
        ('lazy_tile pos init',
         '            eng->lazy_tile->data = eng->lazy_tile->data_buf0;\n',
         '            eng->lazy_tile->data = eng->lazy_tile->data_buf0;\n            eng->lazy_tile->pos = eng->lazy_tile->pos_buf0;\n'),
        ('m0_reset in prepare_unit',
         'static void wf_prepare_unit_cold(WfEngine* eng)\n{\n',
         'static void wf_prepare_unit_cold(WfEngine* eng)\n{\n    m0_reset();\n'),
        ('m0_unit_path in wf_init_src_frame_0',
         'static void wf_init_src_frame_0(WfEngine* eng, const char* path, uint64_t sz)\n{\n',
         'static void wf_init_src_frame_0(WfEngine* eng, const char* path, uint64_t sz)\n{\n    g_m0.unit_path = path;\n'),
        ('save pos before intern in wf_compile_memory',
         '            uint8_t* const out_k = ltile->kind;\n'
         '            uint32_t* const out_d = ltile->data;\n'
         '            uint32_t raw_end = 0u;\n'
         '            uint32_t n = fill;\n'
         '            const uint32_t ps_lex = wf_perf_push(eng, WF_STG_LEX);\n'
         '            const uint64_t t0 = timed ? wf_now_ns() : 0u;\n'
         '            if (use_raw)\n'
         '            {\n'
         '                const uint32_t room = lex_cap - fill;\n'
         '                const uint32_t raw_cap = room < BUSTER_WF_PP_SUBTILE_CAP ? room : BUSTER_WF_PP_SUBTILE_CAP;\n'
         '                ltile->kind = ltile->alt_kind;\n'
         '                ltile->data = ltile->alt_data;\n'
         '                raw_end = wf_lex_tile(eng, 0u, raw_cap);\n'
         '            }\n'
         '            else\n'
         '            {\n'
         '                const uint32_t sub_cap = (BUSTER_WF_PP_SUBTILE_CAP != 0u && !eng->hdr_rec_active && eng->has_macros &&\n'
         '                                          fill + BUSTER_WF_PP_SUBTILE_CAP < lex_cap)\n'
         '                                             ? (fill + BUSTER_WF_PP_SUBTILE_CAP) : lex_cap;\n'
         '                n = wf_lex_tile(eng, fill, sub_cap);\n'
         '            }',
         '            uint8_t* const out_k = ltile->kind;\n'
         '            uint32_t* const out_d = ltile->data;\n'
         '            uint32_t* const out_p = ltile->pos;\n'
         '            uint32_t raw_end = 0u;\n'
         '            uint32_t n = fill;\n'
         '            const uint32_t ps_lex = wf_perf_push(eng, WF_STG_LEX);\n'
         '            const uint64_t t0 = timed ? wf_now_ns() : 0u;\n'
         '            if (use_raw)\n'
         '            {\n'
         '                const uint32_t room = lex_cap - fill;\n'
         '                const uint32_t raw_cap = room < BUSTER_WF_PP_SUBTILE_CAP ? room : BUSTER_WF_PP_SUBTILE_CAP;\n'
         '                ltile->kind = ltile->alt_kind;\n'
         '                ltile->data = ltile->alt_data;\n'
         '                ltile->pos = ltile->alt_pos;\n'
         '                raw_end = wf_lex_tile(eng, 0u, raw_cap);\n'
         '                if (raw_end > 0u) { memcpy(ltile->pos, ltile->data, (size_t)raw_end * 4u); g_m0.toks_lexed += raw_end; }\n'
         '            }\n'
         '            else\n'
         '            {\n'
         '                const uint32_t sub_cap = (BUSTER_WF_PP_SUBTILE_CAP != 0u && !eng->hdr_rec_active && eng->has_macros &&\n'
         '                                          fill + BUSTER_WF_PP_SUBTILE_CAP < lex_cap)\n'
         '                                             ? (fill + BUSTER_WF_PP_SUBTILE_CAP) : lex_cap;\n'
         '                n = wf_lex_tile(eng, fill, sub_cap);\n'
         '                if (n > fill) { memcpy(ltile->pos + fill, ltile->data + fill, (size_t)(n - fill) * 4u); g_m0.toks_lexed += (n - fill); }\n'
         '            }'),
        ('restore out_p on hdr_replay',
         '                if (use_raw)\n'
         '                {\n'
         '                    ltile->kind = out_k;\n'
         '                    ltile->data = out_d;\n'
         '                    ltile->count = fill;\n'
         '                }\n'
         '                const WfHdrVariant* const rv = eng->hdr_replay_var;',
         '                if (use_raw)\n'
         '                {\n'
         '                    ltile->kind = out_k;\n'
         '                    ltile->data = out_d;\n'
         '                    ltile->pos = out_p;\n'
         '                    ltile->count = fill;\n'
         '                }\n'
         '                const WfHdrVariant* const rv = eng->hdr_replay_var;'),
        ('restore out_p after raw intern',
         '                if (use_raw)\n'
         '                {\n'
         '                    wf_intern_tile(eng, 0u);\n'
         '                    raw_end = ltile->count;\n'
         '                    ltile->kind = out_k;\n'
         '                    ltile->data = out_d;\n'
         '                }',
         '                if (use_raw)\n'
         '                {\n'
         '                    wf_intern_tile(eng, 0u);\n'
         '                    raw_end = ltile->count;\n'
         '                    ltile->kind = out_k;\n'
         '                    ltile->data = out_d;\n'
         '                    ltile->pos = out_p;\n'
         '                }'),
        ('restore out_p on empty raw',
         '                if (use_raw)\n'
         '                {\n'
         '                    ltile->kind = out_k;\n'
         '                    ltile->data = out_d;\n'
         '                    ltile->count = fill;\n'
         '                }\n'
         '                if (eng->lex_stopped_at_dir)',
         '                if (use_raw)\n'
         '                {\n'
         '                    ltile->kind = out_k;\n'
         '                    ltile->data = out_d;\n'
         '                    ltile->pos = out_p;\n'
         '                    ltile->count = fill;\n'
         '                }\n'
         '                if (eng->lex_stopped_at_dir)'),
        ('save defer pos',
         '                eng->pp_work_out[di].kind = tile->kind[lower_end + di];\n'
         '                eng->pp_work_out[di].data = tile->data[lower_end + di];\n',
         '                eng->pp_work_out[di].kind = tile->kind[lower_end + di];\n'
         '                eng->pp_work_out[di].data = tile->data[lower_end + di];\n'
         '                eng->pp_defer_pos[di] = tile->pos[lower_end + di];\n'),
        ('restore defer pos on grow',
         '                        tile->kind[lower_end + di] = eng->pp_work_out[di].kind;\n'
         '                        tile->data[lower_end + di] = eng->pp_work_out[di].data;\n',
         '                        tile->kind[lower_end + di] = eng->pp_work_out[di].kind;\n'
         '                        tile->data[lower_end + di] = eng->pp_work_out[di].data;\n'
         '                        tile->pos[lower_end + di] = eng->pp_defer_pos[di];\n'),
        ('carry forward tile pos',
         '                memmove(tile->kind, tile->kind + consumed, rem_lower);\n'
         '                memmove(tile->data, tile->data + consumed, (size_t)rem_lower * sizeof(uint32_t));\n',
         '                memmove(tile->kind, tile->kind + consumed, rem_lower);\n'
         '                memmove(tile->data, tile->data + consumed, (size_t)rem_lower * sizeof(uint32_t));\n'
         '                memmove(tile->pos, tile->pos + consumed, (size_t)rem_lower * sizeof(uint32_t));\n'),
        ('restore defer pos after carry',
         '                tile->kind[rem_lower + di] = eng->pp_work_out[di].kind;\n'
         '                tile->data[rem_lower + di] = eng->pp_work_out[di].data;\n',
         '                tile->kind[rem_lower + di] = eng->pp_work_out[di].kind;\n'
         '                tile->data[rem_lower + di] = eng->pp_work_out[di].data;\n'
         '                tile->pos[rem_lower + di] = eng->pp_defer_pos[di];\n'),
    ])

    # 3. lex.c: count raw bytes & #line
    patch_file(os.path.join(cdir, 'lex.c'), [
        ('count raw_bytes special token',
         '                                out_data[count] = rb_idx;\n',
         '                                out_data[count] = rb_idx;\n                                g_m0.special_nonpos_toks++;\n'),
        ('count #line directives',
         '                            kind = DIR_LINE;\n',
         '                            kind = DIR_LINE;\n                            g_m0.line_directives++;\n'),
    ])

    # 4. intern.c: compact tile->pos alongside tile->data
    patch_file(os.path.join(cdir, 'intern.c'), [
        ('compact pos init',
         '    uint8_t* const lens = tile->tok_len;\n    uint32_t* const datas = tile->data;\n    const uint32_t count = tile->count;\n    uint32_t w = start_count;\n',
         '    uint8_t* const lens = tile->tok_len;\n    uint32_t* const datas = tile->data;\n    uint32_t* const poss = tile->pos;\n    const uint32_t count = tile->count;\n    uint32_t w = start_count;\n'),
        ('compact pos full64',
         '                _mm512_storeu_si512((void*)(datas + w + 48u), _mm512_loadu_si512((const void*)(datas + r + 48u)));\n',
         '                _mm512_storeu_si512((void*)(datas + w + 48u), _mm512_loadu_si512((const void*)(datas + r + 48u)));\n'
         '                if (poss != NULL) { memmove(poss + w, poss + r, 64u * 4u); }\n'),
        ('compact pos compress',
         '                if (m0 != 0u)\n'
         '                {\n'
         '                    _mm512_storeu_si512((void*)(datas + dw), _mm512_maskz_compress_epi32((__mmask16)m0, _mm512_loadu_si512((const void*)(datas + r))));\n'
         '                    dw += (uint32_t)__builtin_popcount(m0);\n'
         '                }\n'
         '                if (m1 != 0u)\n'
         '                {\n'
         '                    _mm512_storeu_si512((void*)(datas + dw), _mm512_maskz_compress_epi32((__mmask16)m1, _mm512_loadu_si512((const void*)(datas + r + 16u))));\n'
         '                    dw += (uint32_t)__builtin_popcount(m1);\n'
         '                }\n'
         '                if (m2 != 0u)\n'
         '                {\n'
         '                    _mm512_storeu_si512((void*)(datas + dw), _mm512_maskz_compress_epi32((__mmask16)m2, _mm512_loadu_si512((const void*)(datas + r + 32u))));\n'
         '                    dw += (uint32_t)__builtin_popcount(m2);\n'
         '                }\n'
         '                if (m3 != 0u)\n'
         '                {\n'
         '                    _mm512_storeu_si512((void*)(datas + dw), _mm512_maskz_compress_epi32((__mmask16)m3, _mm512_loadu_si512((const void*)(datas + r + 48u))));\n'
         '                    dw += (uint32_t)__builtin_popcount(m3);\n'
         '                }',
         '                if (m0 != 0u)\n'
         '                {\n'
         '                    _mm512_storeu_si512((void*)(datas + dw), _mm512_maskz_compress_epi32((__mmask16)m0, _mm512_loadu_si512((const void*)(datas + r))));\n'
         '                    if (poss != NULL) _mm512_storeu_si512((void*)(poss + dw), _mm512_maskz_compress_epi32((__mmask16)m0, _mm512_loadu_si512((const void*)(poss + r))));\n'
         '                    dw += (uint32_t)__builtin_popcount(m0);\n'
         '                }\n'
         '                if (m1 != 0u)\n'
         '                {\n'
         '                    _mm512_storeu_si512((void*)(datas + dw), _mm512_maskz_compress_epi32((__mmask16)m1, _mm512_loadu_si512((const void*)(datas + r + 16u))));\n'
         '                    if (poss != NULL) _mm512_storeu_si512((void*)(poss + dw), _mm512_maskz_compress_epi32((__mmask16)m1, _mm512_loadu_si512((const void*)(poss + r + 16u))));\n'
         '                    dw += (uint32_t)__builtin_popcount(m1);\n'
         '                }\n'
         '                if (m2 != 0u)\n'
         '                {\n'
         '                    _mm512_storeu_si512((void*)(datas + dw), _mm512_maskz_compress_epi32((__mmask16)m2, _mm512_loadu_si512((const void*)(datas + r + 32u))));\n'
         '                    if (poss != NULL) _mm512_storeu_si512((void*)(poss + dw), _mm512_maskz_compress_epi32((__mmask16)m2, _mm512_loadu_si512((const void*)(poss + r + 32u))));\n'
         '                    dw += (uint32_t)__builtin_popcount(m2);\n'
         '                }\n'
         '                if (m3 != 0u)\n'
         '                {\n'
         '                    _mm512_storeu_si512((void*)(datas + dw), _mm512_maskz_compress_epi32((__mmask16)m3, _mm512_loadu_si512((const void*)(datas + r + 48u))));\n'
         '                    if (poss != NULL) _mm512_storeu_si512((void*)(poss + dw), _mm512_maskz_compress_epi32((__mmask16)m3, _mm512_loadu_si512((const void*)(poss + r + 48u))));\n'
         '                    dw += (uint32_t)__builtin_popcount(m3);\n'
         '                }'),
        ('compact pos scalar 1',
         '                    datas[w] = datas[r];\n                }\n                w += 1u;\n            }\n        }\n    }\n    for (; r < count; r += 1u)',
         '                    datas[w] = datas[r];\n                    if (poss != NULL) poss[w] = poss[r];\n                }\n                w += 1u;\n            }\n        }\n    }\n    for (; r < count; r += 1u)'),
        ('compact pos scalar 2',
         '                datas[w] = datas[r];\n            }\n            w += 1u;\n        }\n    }\n    tile->count = w;',
         '                datas[w] = datas[r];\n                if (poss != NULL) poss[w] = poss[r];\n            }\n            w += 1u;\n        }\n    }\n    tile->count = w;'),
    ])

    # 5. pp.c: propagate tile->alt_pos -> tile->pos on detach and expand_raw_to_tile
    patch_file(os.path.join(cdir, 'pp.c'), [
        ('detach tail pos copy',
         '        wf_soa_copy_warm(tile->alt_kind, tile->alt_data, tile->kind + pos, tile->data + pos, rem);\n',
         '        wf_soa_copy_warm(tile->alt_kind, tile->alt_data, tile->kind + pos, tile->data + pos, rem);\n'
         '        if (tile->alt_pos != NULL && tile->pos != NULL) memcpy(tile->alt_pos, tile->pos + pos, (size_t)rem * 4u);\n'),
        ('expand_raw_to_tile pos ptrs',
         '    uint32_t* const out_d = tile->data;\n    bool finished = false;',
         '    uint32_t* const out_d = tile->data;\n    uint32_t* const out_p = tile->pos;\n    const uint32_t* const src_p = tile->alt_pos;\n    bool finished = false;'),
        ('expand_raw literal pos copy',
         '                    _mm512_storeu_si512((void*)(out_d + out_n + 48u), _mm512_loadu_si512((const void*)(src_d + win_base + 48u)));\n',
         '                    _mm512_storeu_si512((void*)(out_d + out_n + 48u), _mm512_loadu_si512((const void*)(src_d + win_base + 48u)));\n'
         '                    if (out_p != NULL && src_p != NULL) memcpy(out_p + out_n, src_p + win_base, (size_t)win_len * 4u);\n'),
        ('expand_raw macro fill inv_pos',
         '                    const uint32_t tag = (uint32_t)(uint8_t)mf64;\n                    bool handled = false;',
         '                    const uint32_t tag = (uint32_t)(uint8_t)mf64;\n'
         '                    const uint32_t m0_out_before = out_n;\n'
         '                    const uint32_t m0_inv_pos = (src_p != NULL) ? src_p[in_i] : 0u;\n'
         '                    bool handled = false;'),
        ('expand_raw macro post fill',
         '                        in_i = next_i;\n                    }\n                }\n            }\n        }\n    }',
         '                        in_i = next_i;\n                    }\n'
         '                    if (out_p != NULL && out_n > m0_out_before && out_n <= BUSTER_WF_TILE_MAX)\n'
         '                    {\n'
         '                        for (uint32_t mi = m0_out_before; mi < out_n; mi++) out_p[mi] = m0_inv_pos;\n'
         '                    }\n'
         '                }\n            }\n        }\n    }'),
    ])

    # 6. encode.c: record mop positions + flush stream + label base + finish report
    patch_file(os.path.join(cdir, 'encode.c'), [
        ('sib cold m0 record',
         '        if ((fl & 7u) != 0u)\n'
         '        {\n'
         '            if ((fl & BUSTER_WF_MOP_FLAG_LABEL) != 0u)',
         '        {\n'
         '            const uint8_t m0_is_lbl = (uint8_t)((fl & BUSTER_WF_MOP_FLAG_LABEL) != 0u);\n'
         '            const uint8_t m0_is_br = (uint8_t)((fl & BUSTER_WF_MOP_FLAG_BRANCH) != 0u);\n'
         '            const uint32_t m0_arg = (m0_is_lbl || m0_is_br) ? (imm + g_m0.lbl_base_offset) : 0u;\n'
         '            m0_push_mop(insn_off, (uint8_t)emit_len, eng->mop_pos[b + lane], eng->mop_flags_dbg[b + lane], m0_is_lbl, m0_is_br, m0_arg);\n'
         '        }\n'
         '        if ((fl & 7u) != 0u)\n'
         '        {\n'
         '            if ((fl & BUSTER_WF_MOP_FLAG_LABEL) != 0u)'),
        ('fast flush m0 record',
         '                const __m512i v_off = _mm512_add_epi32(_mm512_set1_epi32((int)text_pos), _mm512_cvtepu8_epi32(exc_b16));\n',
         '                const __m512i v_off = _mm512_add_epi32(_mm512_set1_epi32((int)text_pos), _mm512_cvtepu8_epi32(exc_b16));\n'
         '                {\n'
         '                    uint32_t m0_offs[16] __attribute__((aligned(64)));\n'
         '                    uint8_t m0_lens[16] __attribute__((aligned(16)));\n'
         '                    _mm512_store_si512((void*)m0_offs, v_off);\n'
         '                    _mm_store_si128((__m128i*)m0_lens, len_b16);\n'
         '                    const uint32_t m0_end_l = (b + 16u <= total) ? 16u : (total - b);\n'
         '                    for (uint32_t m0_l = 0u; m0_l < m0_end_l; m0_l++)\n'
         '                    {\n'
         '                        const uint64_t m0_mop = eng->mops[b + m0_l];\n'
         '                        const uint32_t m0_fl = ((uint32_t)m0_mop >> 20) & 0xfu;\n'
         '                        const uint8_t m0_il = (uint8_t)((m0_fl & BUSTER_WF_MOP_FLAG_LABEL) != 0u);\n'
         '                        const uint8_t m0_ib = (uint8_t)((m0_fl & BUSTER_WF_MOP_FLAG_BRANCH) != 0u);\n'
         '                        const uint32_t m0_im = (uint32_t)(m0_mop >> 32);\n'
         '                        const uint32_t m0_ar = (m0_il || m0_ib) ? (m0_im + g_m0.lbl_base_offset) : 0u;\n'
         '                        m0_push_mop(m0_offs[m0_l], m0_lens[m0_l], eng->mop_pos[b + m0_l], eng->mop_flags_dbg[b + m0_l], m0_il, m0_ib, m0_ar);\n'
         '                    }\n'
         '                }\n'),
        ('mop_put / store_mop32 / emit_mop_fast / emit_mop record pos',
         'static inline __attribute__((always_inline)) void wf_mop_put(WfEngine* eng, uint32_t idx, uint64_t mop)\n'
         '{\n'
         '    eng->mops[idx] = mop;\n'
         '}\n'
         '\n'
         '// Single 8-byte AoS MicroOp store (replaces dual 4-byte disp32 stores -> 3x smaller emitter code, 2x fewer store uops!).\n'
         'static inline __attribute__((always_inline)) void wf_store_mop32(WfEngine* eng, uint32_t mc, uint32_t lo, uint32_t hi)\n'
         '{\n'
         '    eng->mops[mc] = (uint64_t)lo | ((uint64_t)hi << 32);\n'
         '}\n'
         '\n'
         'static inline __attribute__((always_inline)) void wf_emit_mop_fast(WfEngine* eng, uint64_t mop)\n'
         '{\n'
         '    const uint32_t c = eng->mop_count;\n'
         '    eng->mops[c] = mop;\n'
         '    eng->mop_count = c + 1u;\n'
         '}\n'
         '\n'
         'static inline __attribute__((always_inline)) void wf_maybe_flush_mops(WfEngine* eng)\n'
         '{\n'
         '    if (BUSTER_UNLIKELY(eng->mop_count >= BUSTER_WF_MOP_MID_FLUSH_AT))\n'
         '    {\n'
         '        wf_encode_flush(eng);\n'
         '    }\n'
         '}\n'
         '\n'
         'static inline void wf_emit_mop(WfEngine* eng, uint64_t mop)\n'
         '{\n'
         '    const uint32_t c = eng->mop_count;\n'
         '    eng->mops[c] = mop;\n'
         '    eng->mop_count = c + 1u;',
         'static inline __attribute__((always_inline)) void wf_mop_put(WfEngine* eng, uint32_t idx, uint64_t mop)\n'
         '{\n'
         '    eng->mops[idx] = mop;\n'
         '    eng->mop_pos[idx] = eng->cur_pos;\n'
         '    eng->mop_flags_dbg[idx] = eng->cur_pos_dbg_flags;\n'
         '}\n'
         '\n'
         'static inline __attribute__((always_inline)) void wf_store_mop32(WfEngine* eng, uint32_t mc, uint32_t lo, uint32_t hi)\n'
         '{\n'
         '    eng->mops[mc] = (uint64_t)lo | ((uint64_t)hi << 32);\n'
         '    eng->mop_pos[mc] = eng->cur_pos;\n'
         '    eng->mop_flags_dbg[mc] = eng->cur_pos_dbg_flags;\n'
         '}\n'
         '\n'
         'static inline __attribute__((always_inline)) void wf_emit_mop_fast(WfEngine* eng, uint64_t mop)\n'
         '{\n'
         '    const uint32_t c = eng->mop_count;\n'
         '    eng->mops[c] = mop;\n'
         '    eng->mop_pos[c] = eng->cur_pos;\n'
         '    eng->mop_flags_dbg[c] = eng->cur_pos_dbg_flags;\n'
         '    eng->mop_count = c + 1u;\n'
         '}\n'
         '\n'
         'static inline __attribute__((always_inline)) void wf_maybe_flush_mops(WfEngine* eng)\n'
         '{\n'
         '    if (BUSTER_UNLIKELY(eng->mop_count >= BUSTER_WF_MOP_MID_FLUSH_AT))\n'
         '    {\n'
         '        wf_encode_flush(eng);\n'
         '    }\n'
         '}\n'
         '\n'
         'static inline void wf_emit_mop(WfEngine* eng, uint64_t mop)\n'
         '{\n'
         '    const uint32_t c = eng->mop_count;\n'
         '    eng->mops[c] = mop;\n'
         '    eng->mop_pos[c] = eng->cur_pos;\n'
         '    eng->mop_flags_dbg[c] = eng->cur_pos_dbg_flags;\n'
         '    eng->mop_count = c + 1u;'),
        ('bump lbl_base_offset on tile patch',
         '    eng->label_count = 0u;\n',
         '    g_m0.lbl_base_offset += eng->label_count + 1u;\n    eng->label_count = 0u;\n'),
        ('include report header',
         'static __attribute__((noinline)) bool wf_build_elf(WfEngine* eng)\n',
         '#include "m0_census_report.h"\nstatic __attribute__((noinline)) bool wf_build_elf(WfEngine* eng)\n'),
        ('call m0_finish_and_report',
         '                    eng->elf_out_size = total_size;\n',
         '                    eng->elf_out_size = total_size;\n                    m0_finish_and_report(eng, eh_layout.fdes);\n'),
    ])

    # 7. lower.c: wf_em_raw + lazy_tok_pos + inl_pos + bind_push locals + functions + params + epilogue + realign
    patch_file(os.path.join(cdir, 'lower.c'), [
        ('wf_em_raw record pos',
         'static inline __attribute__((always_inline)) void wf_em_raw(WfEngine* eng, uint32_t lo, uint32_t hi)\n'
         '{\n'
         '    const uint32_t c = eng->mop_count;\n'
         '    eng->mops[c] = (uint64_t)lo | ((uint64_t)hi << 32);\n'
         '    eng->mop_count = c + 1u;\n'
         '}',
         'static inline __attribute__((always_inline)) void wf_em_raw(WfEngine* eng, uint32_t lo, uint32_t hi)\n'
         '{\n'
         '    const uint32_t c = eng->mop_count;\n'
         '    eng->mops[c] = (uint64_t)lo | ((uint64_t)hi << 32);\n'
         '    eng->mop_pos[c] = eng->cur_pos;\n'
         '    eng->mop_flags_dbg[c] = eng->cur_pos_dbg_flags;\n'
         '    eng->mop_count = c + 1u;\n'
         '}'),
        ('defer inline store pos_off',
         '                uint32_t doff = 0u;\n'
         '                const uint32_t toff = wf_inl_store_body(eng, eng->tile, body_start, tok_count, &doff);\n'
         '                WfDeferredInline* const defs = (WfDeferredInline*)eng->inl_defs;\n'
         '                const uint8_t inl_flags = (is_variadic ? BUSTER_WF_INL_VARIADIC : 0u) |\n'
         '                                          (eng->lazy_static_fns ? BUSTER_WF_INL_DATA_PACKED : 0u) | extra_inl_flags;\n'
         '                defs[eng->inl_def_count++] = (WfDeferredInline){\n'
         '                    .name_id = name_id,\n'
         '                    .ret_ty = ret_ty,\n'
         '                    .fn_flags = fn_flags,\n'
         '                    .nparams = nparams,\n'
         '                    .param_off = poff,\n'
         '                    .tok_off = toff,\n'
         '                    .data_off = doff,\n'
         '                    .tok_count = tok_count,\n'
         '                    .inl_flags = inl_flags,',
         '                uint32_t doff = 0u;\n'
         '                const uint32_t toff = wf_inl_store_body(eng, eng->tile, body_start, tok_count, &doff);\n'
         '                const uint32_t m0_poff = m0_push_inl_pos(eng->tile->pos != NULL ? eng->tile->pos + body_start : NULL, tok_count);\n'
         '                if (eng->tile->pos != NULL) m0_record_lazy_deltas(eng->tile->pos + body_start, tok_count);\n'
         '                WfDeferredInline* const defs = (WfDeferredInline*)eng->inl_defs;\n'
         '                const uint8_t inl_flags = (is_variadic ? BUSTER_WF_INL_VARIADIC : 0u) |\n'
         '                                          (eng->lazy_static_fns ? BUSTER_WF_INL_DATA_PACKED : 0u) | extra_inl_flags;\n'
         '                defs[eng->inl_def_count++] = (WfDeferredInline){\n'
         '                    .name_id = name_id,\n'
         '                    .ret_ty = ret_ty,\n'
         '                    .fn_flags = fn_flags,\n'
         '                    .nparams = nparams,\n'
         '                    .param_off = poff,\n'
         '                    .tok_off = toff,\n'
         '                    .data_off = doff,\n'
         '                    .tok_count = tok_count,\n'
         '                    .pos_off = m0_poff,\n'
         '                    .inl_flags = inl_flags,'),
        ('defer inline replay !far_store pos',
         '                if (!far_store)\n'
         '                {\n'
         '                    if (BUSTER_UNLIKELY(data_packed))\n'
         '                    {\n'
         '                        wf_inl_expand_data_cold((const uint8_t*)eng->inl_data + d->tok_off, eng->inl_data + d->data_off,\n'
         '                                                own_kind + bpos, own_data + bpos, d->tok_count);\n'
         '                    }\n'
         '                    else\n'
         '                    {\n'
         '                        memcpy(own_kind + bpos, eng->inl_kind + d->tok_off, d->tok_count);\n'
         '                        memcpy(own_data + bpos, eng->inl_data + d->data_off, (size_t)d->tok_count * sizeof(uint32_t));\n'
         '                    }\n'
         '                }',
         '                if (!far_store)\n'
         '                {\n'
         '                    if (BUSTER_UNLIKELY(data_packed))\n'
         '                    {\n'
         '                        wf_inl_expand_data_cold((const uint8_t*)eng->inl_data + d->tok_off, eng->inl_data + d->data_off,\n'
         '                                                own_kind + bpos, own_data + bpos, d->tok_count);\n'
         '                    }\n'
         '                    else\n'
         '                    {\n'
         '                        memcpy(own_kind + bpos, eng->inl_kind + d->tok_off, d->tok_count);\n'
         '                        memcpy(own_data + bpos, eng->inl_data + d->data_off, (size_t)d->tok_count * sizeof(uint32_t));\n'
         '                    }\n'
         '                    if (tile->pos != NULL && g_m0.inl_pos != NULL) memcpy(tile->pos + bpos, g_m0.inl_pos + d->pos_off, (size_t)d->tok_count * 4u);\n'
         '                }'),
        ('defer inline replay far_store pos',
         '                        wf_inl_expand_data_cold((const uint8_t*)eng->inl_data + d->tok_off, eng->inl_data + d->data_off,\n'
         '                                                own_kind, own_data, d->tok_count);\n'
         '                        tile->kind = own_kind;\n'
         '                        tile->data = own_data;',
         '                        wf_inl_expand_data_cold((const uint8_t*)eng->inl_data + d->tok_off, eng->inl_data + d->data_off,\n'
         '                                                own_kind, own_data, d->tok_count);\n'
         '                        if (tile->pos != NULL && g_m0.inl_pos != NULL) memcpy(tile->pos, g_m0.inl_pos + d->pos_off, (size_t)d->tok_count * 4u);\n'
         '                        tile->kind = own_kind;\n'
         '                        tile->data = own_data;'),
        ('lazy_tok_d read 1',
         '            memcpy(dd, eng->lazy_tok_d + tok_off, (size_t)tok_len * sizeof(uint32_t));\n',
         '            memcpy(dd, eng->lazy_tok_d + tok_off, (size_t)tok_len * sizeof(uint32_t));\n'
         '            if (eng->lazy_tile->pos != NULL && eng->lazy_tok_pos != NULL) memcpy(eng->lazy_tile->pos, eng->lazy_tok_pos + tok_off, (size_t)tok_len * 4u);\n'),
        ('lazy_tok_d write struct body',
         '                            memcpy(eng->lazy_tok_d + off, datas + p + 1u, (size_t)blen * sizeof(uint32_t));\n',
         '                            memcpy(eng->lazy_tok_d + off, datas + p + 1u, (size_t)blen * sizeof(uint32_t));\n'
         '                            if (eng->lazy_tok_pos != NULL && tile->pos != NULL) { memcpy(eng->lazy_tok_pos + off, tile->pos + p + 1u, (size_t)blen * 4u); m0_record_lazy_deltas(tile->pos + p + 1u, blen); }\n'),
        ('lazy_tok_d write proto/qfn',
         'memcpy(eng->lazy_tok_d + off, datas + ps, (size_t)plen * sizeof(uint32_t));\n',
         'memcpy(eng->lazy_tok_d + off, datas + ps, (size_t)plen * sizeof(uint32_t));\n'
         'if (eng->lazy_tok_pos != NULL && tile->pos != NULL) { memcpy(eng->lazy_tok_pos + off, tile->pos + ps, (size_t)plen * 4u); m0_record_lazy_deltas(tile->pos + ps, plen); }\n', 3),
        ('lazy_tok_d write deferred fn',
         '        memcpy(eng->lazy_tok_d + off + lead, eng->tile->data + first, (size_t)len * sizeof(uint32_t));\n',
         '        memcpy(eng->lazy_tok_d + off + lead, eng->tile->data + first, (size_t)len * sizeof(uint32_t));\n'
         '        if (eng->lazy_tok_pos != NULL && eng->tile->pos != NULL) { eng->lazy_tok_pos[off] = 0u; memcpy(eng->lazy_tok_pos + off + lead, eng->tile->pos + first, (size_t)len * 4u); m0_record_lazy_deltas(eng->tile->pos + first, len); }\n'),
        ('lazy_tok_d write fast qfn simd',
         '                                                            _mm512_storeu_si512((void*)(eng->lazy_tok_d + off), _mm512_loadu_si512((const void*)(datas + ps)));\n',
         '                                                            _mm512_storeu_si512((void*)(eng->lazy_tok_d + off), _mm512_loadu_si512((const void*)(datas + ps)));\n'
         '                                                            if (eng->lazy_tok_pos != NULL && tile->pos != NULL) { memcpy(eng->lazy_tok_pos + off, tile->pos + ps, (size_t)plen * 4u); m0_record_lazy_deltas(tile->pos + ps, plen); }\n'),
        ('lazy_tok_d read own_data',
         '                    memcpy(own_data + 1u, eng->lazy_tok_d + d->param_off, (size_t)plen * sizeof(uint32_t));\n',
         '                    memcpy(own_data + 1u, eng->lazy_tok_d + d->param_off, (size_t)plen * sizeof(uint32_t));\n'
         '                    if (eng->lazy_tile->pos != NULL && eng->lazy_tok_pos != NULL) { eng->lazy_tile->pos[0] = 0u; memcpy(eng->lazy_tile->pos + 1u, eng->lazy_tok_pos + d->param_off, (size_t)plen * 4u); }\n'),
        ('wf_bind_push census locals',
         '    eng->binds[ident_id] = nb;\n}\n\nstatic inline __attribute__((always_inline)) void wf_bind_pop_to(WfEngine* eng, uint32_t mark)\n{\n    uint32_t uc = eng->undo_count;\n    if (uc > mark)',
         '    eng->binds[ident_id] = nb;\n'
         '    if (wf_bind_is_local_reg(nb) || wf_bind_is_local_stack(nb))\n'
         '    {\n'
         '        g_m0.locals_total++;\n'
         '        uint32_t lty = wf_val_type(nb);\n'
         '        m0_mark_type_rec(eng, lty, code, 0u);\n'
         '        if (wf_ty_is_vla(eng, lty)) g_m0.locals_vla++;\n'
         '        if (wf_bind_is_local_reg(nb))\n'
         '        {\n'
         '            g_m0.locals_reg++;\n'
         '            (void)m0_push_ev(3u, ident_id, eng->cur_pos, wf_val_reg(nb), eng->text_used, eng->text_used, eng->text_used + 32u);\n'
         '        }\n'
         '        else\n'
         '        {\n'
         '            g_m0.locals_mem++;\n'
         '            int32_t sl = wf_val_disp(nb);\n'
         '            m0_note_fbreg(sl);\n'
         '            (void)m0_push_ev(4u, ident_id, eng->cur_pos, (uint32_t)(sl - 16) & 0x1fffffu, eng->text_used, eng->text_used, eng->text_used + 32u);\n'
         '        }\n'
         '    }\n'
         '}\n\nstatic inline __attribute__((always_inline)) void wf_bind_pop_to(WfEngine* eng, uint32_t mark)\n{\n    uint32_t uc = eng->undo_count;\n    if (uc > mark && eng->cur_fn_name_id != 0u && mark > 0u) { g_m0.scopes_nonempty++; (void)m0_push_ev(5u, 0u, eng->cur_pos, 0u, eng->text_used, eng->text_used, eng->text_used + 32u); (void)m0_push_ev(6u, 0u, eng->cur_pos, 0u, 0u, 0u, 0u); }\n    if (uc > mark)'),
        ('switch table count and line 0',
         'static void wf_emit_switch_table_cold(WfEngine* eng, WfSwitchFrame sf, uint32_t rsz, uint64_t lo_key, uint32_t entries, uint32_t def_lbl)\n{\n',
         'static void wf_emit_switch_table_cold(WfEngine* eng, WfSwitchFrame sf, uint32_t rsz, uint64_t lo_key, uint32_t entries, uint32_t def_lbl)\n{\n    g_m0.switch_tables++;\n    const uint8_t m0_sv_fl = eng->cur_pos_dbg_flags;\n    eng->cur_pos_dbg_flags = M0_DBG_LINE_ZERO;\n'),
        ('switch table restore flags',
         '    wf_emit_mop_fast(eng, wf_mop_pack(WF_MOP_ADD_RR, 3u, WF_REG_RAX, WF_REG_R11, 0u, 0u, 0));\n',
         '    wf_emit_mop_fast(eng, wf_mop_pack(WF_MOP_ADD_RR, 3u, WF_REG_RAX, WF_REG_R11, 0u, 0u, 0));\n    (void)m0_sv_fl;\n'),
        ('realign stub line 0',
         '        eng->mops[mc++] = wf_mop_pack(WF_MOP_LABEL, 0u, 0u, 0u, 0u, BUSTER_WF_MOP_FLAG_LABEL, (int32_t)stub_lbl);\n',
         '        eng->cur_pos = 0u;\n        eng->cur_pos_dbg_flags = M0_DBG_LINE_ZERO;\n'
         '        eng->mops[mc] = wf_mop_pack(WF_MOP_LABEL, 0u, 0u, 0u, 0u, BUSTER_WF_MOP_FLAG_LABEL, (int32_t)stub_lbl);\n'
         '        eng->mop_pos[mc] = 0u; eng->mop_flags_dbg[mc] = M0_DBG_LINE_ZERO; mc++;\n'),
        ('realign epilogue move pos',
         '    memmove(eng->mops + epilogue_idx + 2u, eng->mops + epilogue_idx + 1u, (size_t)(2u + pushes) * sizeof(eng->mops[0]));\n',
         '    memmove(eng->mops + epilogue_idx + 2u, eng->mops + epilogue_idx + 1u, (size_t)(2u + pushes) * sizeof(eng->mops[0]));\n'
         '    memmove(eng->mop_pos + epilogue_idx + 2u, eng->mop_pos + epilogue_idx + 1u, (size_t)(2u + pushes) * 4u);\n'
         '    memmove(eng->mop_flags_dbg + epilogue_idx + 2u, eng->mop_flags_dbg + epilogue_idx + 1u, (size_t)(2u + pushes));\n'),
        ('wf_lower_function setup & prolog',
         '    eng->tok_kind = tile->kind;\n    eng->tok_data = tile->data;\n',
         '    eng->tok_kind = tile->kind;\n    eng->tok_data = tile->data;\n    eng->tok_pos = tile->pos;\n'
         '    const uint32_t m0_fn_pos = tile->pos != NULL ? tile->pos[body_start] : 0u;\n'
         '    eng->cur_pos = m0_fn_pos;\n    eng->cur_pos_dbg_flags = 0u;\n'
         '    g_m0.funcs_def++;\n    if (is_static) g_m0.funcs_static++; else g_m0.funcs_extern++;\n'
         '    m0_mark_type_rec(eng, ret_type, 0u, 0u);\n'
         '    const uint32_t m0_fn_ev = m0_push_ev(7u, fn_id, m0_fn_pos, 0u, eng->text_used, eng->text_used, eng->text_used + 64u);\n'
         '    g_m0.cur_fn_ev_idx = m0_fn_ev;\n'),
        ('wf_lower_function prolog mop_pos fill',
         '    mc += 4u + used_callee;\n    int32_t next_slot = -(int32_t)(used_callee * 8u);\n',
         '    for (uint32_t pi = eng->mop_count; pi < mc + 4u + used_callee; pi++) { eng->mop_pos[pi] = m0_fn_pos; eng->mop_flags_dbg[pi] = 0u; }\n'
         '    mc += 4u + used_callee;\n    int32_t next_slot = -(int32_t)(used_callee * 8u);\n'),
        ('wf_lower_function fast param census',
         '                wf_store_mop32(eng, mc++, mop | ((uint32_t)preg << 8) | ((uint32_t)in_r << 12), 0u);\n'
         '                binds[pid] = wf_bind_local_reg(preg, pty);\n'
         '            }\n'
         '            else\n'
         '            {\n'
         '                next_slot -= 8;\n'
         '                wf_store_mop32(eng, mc++, WF_MOP_STORE_DISP | (3u << 6) | ((uint32_t)in_r << 8) | ((uint32_t)WF_REG_RBP << 12), (uint32_t)next_slot);\n'
         '                binds[pid] = wf_bind_local_stack(next_slot, pty);\n'
         '            }',
         '                wf_store_mop32(eng, mc++, mop | ((uint32_t)preg << 8) | ((uint32_t)in_r << 12), 0u);\n'
         '                binds[pid] = wf_bind_local_reg(preg, pty);\n'
         '                g_m0.params_total++; g_m0.params_p_reg++;\n'
         '                m0_mark_type_rec(eng, pty, (WfTypeCode)(param_ids[a] >> BUSTER_WF_PARAM_CODE_SHIFT), 0u);\n'
         '                (void)m0_push_ev(0u, pid, m0_fn_pos, (uint32_t)(next_callee - 1u) | (a << 8), eng->text_used, eng->text_used + 8u, eng->text_used + 64u);\n'
         '            }\n'
         '            else\n'
         '            {\n'
         '                next_slot -= 8;\n'
         '                wf_store_mop32(eng, mc++, WF_MOP_STORE_DISP | (3u << 6) | ((uint32_t)in_r << 8) | ((uint32_t)WF_REG_RBP << 12), (uint32_t)next_slot);\n'
         '                binds[pid] = wf_bind_local_stack(next_slot, pty);\n'
         '                g_m0.params_total++; g_m0.params_p_mem++; m0_note_fbreg(next_slot);\n'
         '                m0_mark_type_rec(eng, pty, (WfTypeCode)(param_ids[a] >> BUSTER_WF_PARAM_CODE_SHIFT), 0u);\n'
         '                (void)m0_push_ev(1u, pid, m0_fn_pos, ((uint32_t)(next_slot - 16) & 0x1fffffu) | (a << 24), eng->text_used, eng->text_used + 8u, eng->text_used + 64u);\n'
         '            }'),
        ('wf_lower_function slow params census + prolog_end',
         '    else\n'
         '    {\n'
         '        mc = (uint32_t)wf_bind_params_slow_cold(eng, mc, nparams, used_callee, next_slot, ret_type);\n'
         '    }\n'
         '    const uint32_t epilogue_label = eng->label_count++;',
         '    else\n'
         '    {\n'
         '        mc = (uint32_t)wf_bind_params_slow_cold(eng, mc, nparams, used_callee, next_slot, ret_type);\n'
         '        for (uint32_t a = 0u; a < nparams; a++)\n'
         '        {\n'
         '            uint32_t pid = eng->cur_param_ids[a] & BUSTER_WF_PARAM_ID_MASK;\n'
         '            if (pid == 0u) continue;\n'
         '            g_m0.params_total++;\n'
         '            m0_mark_type_rec(eng, eng->cur_param_types[a], (WfTypeCode)(eng->cur_param_ids[a] >> BUSTER_WF_PARAM_CODE_SHIFT), 0u);\n'
         '            WfBind pb = eng->binds[pid];\n'
         '            if (wf_bind_is_local_reg(pb)) { g_m0.params_p_reg++; (void)m0_push_ev(0u, pid, m0_fn_pos, wf_val_reg(pb) | ((a < 6u ? a : 0u) << 8), eng->text_used, eng->text_used + 8u, eng->text_used + 64u); }\n'
         '            else if (a >= 6u) { g_m0.params_p_stk++; int32_t sl = wf_val_disp(pb); m0_note_fbreg(sl); (void)m0_push_ev(2u, pid, m0_fn_pos, (uint32_t)(sl - 16) & 0x1fffffu, eng->text_used, eng->text_used, eng->text_used + 64u); }\n'
         '            else { g_m0.params_p_mem++; int32_t sl = wf_val_disp(pb); m0_note_fbreg(sl); (void)m0_push_ev(1u, pid, m0_fn_pos, ((uint32_t)(sl - 16) & 0x1fffffu) | (a << 24), eng->text_used, eng->text_used + 8u, eng->text_used + 64u); }\n'
         '        }\n'
         '    }\n'
         '    g_m0.cur_fn_prolog_end_pending = 1u;\n'
         '    const uint32_t epilogue_label = eng->label_count++;'),
        ('wf_lower_function epilog & stats',
         '    eng->mop_count = emc + 3u + ep_callee;\n'
         '    if (BUSTER_UNLIKELY(eng->fn_local_align != 0u))',
         '    {\n'
         '        const uint32_t m0_ep_pos = tile->pos != NULL ? tile->pos[body_end] : m0_fn_pos;\n'
         '        for (uint32_t ei = 0u; ei < 3u + ep_callee; ei++)\n'
         '        {\n'
         '            eng->mop_pos[emc + ei] = m0_ep_pos;\n'
         '            eng->mop_flags_dbg[emc + ei] = (ei == 1u) ? M0_DBG_EPILOGUE_BEG : 0u;\n'
         '        }\n'
         '        if ((uint64_t)total_below_rbp > g_m0.max_frame_bytes) g_m0.max_frame_bytes = (uint64_t)total_below_rbp;\n'
         '        if (total_below_rbp > (1 << 20)) g_m0.frames_gt_1mib++;\n'
         '        if (ep_callee < 6u) g_m0.callee_hist[ep_callee]++;\n'
         '        g_m0.goto_labels += eng->goto_label_count;\n'
         '        (void)m0_push_ev(6u, 0u, m0_ep_pos, 0u, 0u, 0u, 0u);\n'
         '    }\n'
         '    eng->mop_count = emc + 3u + ep_callee;\n'
         '    if (BUSTER_UNLIKELY(eng->fn_local_align != 0u))'),
    ])

    # 8. lower_walk_body.c: statement cur_pos + fast assign plain-local + scopes
    patch_file(os.path.join(cdir, 'lower_walk_body.c'), [
        ('stmt cur_pos at loop top',
         '        const uint8_t k = kinds[p];\n',
         '        const uint8_t k = kinds[p];\n'
         '#if !BUSTER_WF_WALK_IR\n'
         '        if (tile->pos != NULL) { eng->cur_pos = tile->pos[p]; eng->cur_pos_dbg_flags = 0u; }\n'
         '#endif\n'),
        ('fast assign cur_pos for rhs and =',
         '                        if (l_is_reg || (rv_lo & (BUSTER_WF_VAL_LVAL | BUSTER_WF_VAL_IMM)) != 0u)\n'
         '                        {\n',
         '                        if (tile->pos != NULL) { eng->cur_pos = tile->pos[p + 2u]; eng->cur_pos_dbg_flags = (k2 == WF_TOK_IDENT) ? M0_DBG_PLAIN_LOCAL : 0u; }\n'
         '                        if (l_is_reg || (rv_lo & (BUSTER_WF_VAL_LVAL | BUSTER_WF_VAL_IMM)) != 0u)\n'
         '                        {\n'),
        ('scope block push census',
         '                wf_ctrl_push(&eng->ctrl[csp++], 5u, nbd, 0u, 0u, 0u, 0u, eng->undo_count);\n',
         '                wf_ctrl_push(&eng->ctrl[csp++], 5u, nbd, 0u, 0u, 0u, 0u, eng->undo_count);\n'
         '                g_m0.scopes_total++;\n'),
    ])

    # 9. lower_walk_expr.c: track vtop_pos & otop_pos across Pratt expression evaluation!
    patch_file(os.path.join(cdir, 'lower_walk_expr.c'), [
        ('vtop_pos and otop_pos decls',
         '        uint32_t mc = eng->mop_count;\n'
         '        WfVal vtop = wf_val_pack(0u, BUSTER_WF_VAL_IMM, wf_ty_scalar(2u, false), 0);\n',
         '        uint32_t mc = eng->mop_count;\n'
         '        WfVal vtop = wf_val_pack(0u, BUSTER_WF_VAL_IMM, wf_ty_scalar(2u, false), 0);\n'
         '        uint32_t vtop_pos = eng->cur_pos;\n'
         '        uint8_t vtop_pl = 0u;\n'
         '        uint32_t otop_pos = eng->cur_pos;\n'),
        ('ident atom pos',
         '                    const uint32_t id = eng->tok_data[p];\n'
         '                    const uint8_t k1 = kinds[p + 1u];\n',
         '                    const uint32_t id = eng->tok_data[p];\n'
         '                    const uint8_t k1 = kinds[p + 1u];\n'
         '                    vtop_pos = eng->tok_pos != NULL ? eng->tok_pos[p] : eng->cur_pos;\n'
         '                    vtop_pl = 0u;\n'
         '                    eng->cur_pos = vtop_pos; eng->cur_pos_dbg_flags = 0u;\n'),
        ('fast local atom mark',
         '                    if (BUSTER_LIKELY(wf_bind_is_fast(bv)))\n'
         '                    {\n'
         '                        vtop = bv;\n'
         '                    }',
         '                    if (BUSTER_LIKELY(wf_bind_is_fast(bv)))\n'
         '                    {\n'
         '                        vtop = bv;\n'
         '                        vtop_pl = M0_DBG_PLAIN_LOCAL;\n'
         '                    }'),
        ('int atom pos',
         '                    vtop = wf_val_pack(0u, BUSTER_WF_VAL_IMM, 2u, (int32_t)eng->tok_data[p++]);\n',
         '                    vtop_pos = eng->tok_pos != NULL ? eng->tok_pos[p] : eng->cur_pos;\n'
         '                    vtop_pl = 0u;\n'
         '                    vtop = wf_val_pack(0u, BUSTER_WF_VAL_IMM, 2u, (int32_t)eng->tok_data[p++]);\n'),
        ('unary push otop_pos',
         '                            eng->expr_ostk[sb + (d_osp & 0x3fu)] = otop;\n'
         '                            d_osp += 1u;\n'
         '                        }\n'
         '                    }\n'
         '                    otop = (d_osp & 0xff000000u) | 0xe0100u | (uint32_t)k;',
         '                            eng->expr_ostk[sb + (d_osp & 0x3fu)] = otop;\n'
         '#if !BUSTER_WF_WALK_IR\n'
         '                            eng->expr_ostk_pos[sb + (d_osp & 0x3fu)] = otop_pos;\n'
         '#endif\n'
         '                            d_osp += 1u;\n'
         '                        }\n'
         '                    }\n'
         '#if !BUSTER_WF_WALK_IR\n'
         '                    otop_pos = eng->tok_pos != NULL ? eng->tok_pos[p] : eng->cur_pos;\n'
         '#endif\n'
         '                    otop = (d_osp & 0xff000000u) | 0xe0100u | (uint32_t)k;'),
        ('postfix arrow/dot pos',
         '                            const uint32_t need_ld = (uint32_t)(is_arrow && (vtop & BUSTER_WF_VAL_LVAL) != 0u);\n'
         '                            wf_mop_put(eng, mc, wf_mop_pack(WF_MOP_LOAD_DISP, 3u, sv, base_reg, 0u, 0u, wf_val_disp(vtop)));\n'
         '                            mc += need_ld;',
         '                            const uint32_t need_ld = (uint32_t)(is_arrow && (vtop & BUSTER_WF_VAL_LVAL) != 0u);\n'
         '                            eng->cur_pos = vtop_pos; eng->cur_pos_dbg_flags = vtop_pl;\n'
         '                            wf_mop_put(eng, mc, wf_mop_pack(WF_MOP_LOAD_DISP, 3u, sv, base_reg, 0u, 0u, wf_val_disp(vtop)));\n'
         '                            mc += need_ld;\n'
         '                            vtop_pos = eng->tok_pos != NULL ? eng->tok_pos[p + 1u] : vtop_pos;\n'
         '                            vtop_pl = 0u;'),
        ('postfix slow pos',
         '                    eng->mop_count = mc;\n'
         '                    vtop = wf_expr_postfix_slow_io_cold(eng);',
         '                    eng->cur_pos = eng->tok_pos != NULL ? eng->tok_pos[p] : eng->cur_pos;\n'
         '                    eng->cur_pos_dbg_flags = 0u;\n'
         '                    eng->mop_count = mc;\n'
         '                    vtop = wf_expr_postfix_slow_io_cold(eng);\n'
         '                    vtop_pos = eng->cur_pos; vtop_pl = 0u;'),
        ('pop otop_pos on reduce',
         '                    if ((d_osp & 0x3fu) != 0u)\n'
         '                    {\n'
         '                        d_osp -= 1u;\n'
         '                        otop = eng->expr_ostk[sb + (d_osp & 0x3fu)];\n'
         '                    }\n'
         '                    else\n'
         '                    {\n'
         '                        otop = 0u;\n'
         '                    }',
         '                    const uint32_t op_pos = otop_pos ? otop_pos : eng->cur_pos;\n'
         '                    if ((d_osp & 0x3fu) != 0u)\n'
         '                    {\n'
         '                        d_osp -= 1u;\n'
         '                        otop = eng->expr_ostk[sb + (d_osp & 0x3fu)];\n'
         '                        const uint32_t popped_op = eng->expr_ostk_pos[sb + (d_osp & 0x3fu)];\n'
         '                        if (popped_op != 0u) otop_pos = popped_op;\n'
         '                    }\n'
         '                    else\n'
         '                    {\n'
         '                        otop = 0u;\n'
         '                    }'),
        ('assign reduce pos',
         '                                wf_store_mop32(eng, mc, load_lo | ((uint32_t)sreg_v << 8) | ((rv_lo & 15u) << 12), (uint32_t)(rv >> 32));\n'
         '                                mc += (uint32_t)((rv_lo & 0x3fu) != (uint32_t)sreg_v);\n'
         '                                if (!l_is_reg)\n'
         '                                {\n'
         '                                    const uint32_t st_op_sz = (UINT32_C(0xE4A4A6A5) >> (lsz << 3)) & 0xffu;\n'
         '                                    wf_store_mop32(eng, mc++, st_op_sz | ((uint32_t)sreg_v << 8) | ((lv_lo & 15u) << 12), (uint32_t)(lv >> 32));\n'
         '                                }',
         '                                if (vtop_pos != 0u) { eng->cur_pos = vtop_pos; eng->cur_pos_dbg_flags = vtop_pl; }\n'
         '                                wf_store_mop32(eng, mc, load_lo | ((uint32_t)sreg_v << 8) | ((rv_lo & 15u) << 12), (uint32_t)(rv >> 32));\n'
         '                                mc += (uint32_t)((rv_lo & 0x3fu) != (uint32_t)sreg_v);\n'
         '                                if (op_pos != 0u) { eng->cur_pos = op_pos; eng->cur_pos_dbg_flags = 0u; }\n'
         '                                if (!l_is_reg)\n'
         '                                {\n'
         '                                    const uint32_t st_op_sz = (UINT32_C(0xE4A4A6A5) >> (lsz << 3)) & 0xffu;\n'
         '                                    wf_store_mop32(eng, mc++, st_op_sz | ((uint32_t)sreg_v << 8) | ((lv_lo & 15u) << 12), (uint32_t)(lv >> 32));\n'
         '                                }\n'
         '                                vtop_pos = op_pos; vtop_pl = 0u;'),
        ('binop reduce pos',
         '                            wf_store_mop32(eng, mc, wf_load_mop_lut[(((lv_lo >> 4) & 3u) << 3) | l_tcls] | ((uint32_t)target_reg << 8) | ((lv_lo & 15u) << 12), (uint32_t)(lv >> 32));\n'
         '                            mc += (uint32_t)(!cmp_reg_lv && ((lv_lo & 0x3fu) != (uint32_t)target_reg));\n'
         '                            const uint8_t cc = wf_cc_lut[((l_eff | r_eff) >> 2) & 1u][(op_idx - 3u) & 7u];\n'
         '                            const uint32_t sz_bit = (l_eff & 1u) << 6;\n'
         '                            const uint32_t is_uns_shr = (op_idx == 10u && (l_eff & 4u) != 0u) ? 1u : 0u;\n'
         '                            wf_store_mop32(eng, mc++, ((rv_op_sz & 0xffu) - is_uns_shr) | sz_bit | ((uint32_t)op_dst << 8) | ((rv_lo & 15u) << 12), (uint32_t)(rv >> 32));\n'
         '                            wf_mop_put(eng, mc, wf_mop_pack(WF_MOP_SETCC, 2u, target_reg, 0u, cc, 0u, 0));',
         '                            { const uint32_t lvp = eng->expr_vstk_pos[sb + vsp]; if (lvp != 0u) { eng->cur_pos = lvp; eng->cur_pos_dbg_flags = ((lv_lo & BUSTER_WF_VAL_LVAL) != 0u) ? M0_DBG_PLAIN_LOCAL : 0u; } }\n'
         '                            wf_store_mop32(eng, mc, wf_load_mop_lut[(((lv_lo >> 4) & 3u) << 3) | l_tcls] | ((uint32_t)target_reg << 8) | ((lv_lo & 15u) << 12), (uint32_t)(lv >> 32));\n'
         '                            mc += (uint32_t)(!cmp_reg_lv && ((lv_lo & 0x3fu) != (uint32_t)target_reg));\n'
         '                            if (op_pos != 0u) { eng->cur_pos = op_pos; eng->cur_pos_dbg_flags = 0u; }\n'
         '                            const uint8_t cc = wf_cc_lut[((l_eff | r_eff) >> 2) & 1u][(op_idx - 3u) & 7u];\n'
         '                            const uint32_t sz_bit = (l_eff & 1u) << 6;\n'
         '                            const uint32_t is_uns_shr = (op_idx == 10u && (l_eff & 4u) != 0u) ? 1u : 0u;\n'
         '                            wf_store_mop32(eng, mc++, ((rv_op_sz & 0xffu) - is_uns_shr) | sz_bit | ((uint32_t)op_dst << 8) | ((rv_lo & 15u) << 12), (uint32_t)(rv >> 32));\n'
         '                            wf_mop_put(eng, mc, wf_mop_pack(WF_MOP_SETCC, 2u, target_reg, 0u, cc, 0u, 0));\n'
         '                            vtop_pos = op_pos; vtop_pl = 0u;'),
        ('cold binop/unary/sc set cur_pos = op_pos',
         '                        eng->mop_count = mc;\n                        vtop = wf_expr_binop_io_cold(eng);',
         '                        eng->cur_pos = op_pos; eng->cur_pos_dbg_flags = 0u;\n'
         '                        eng->mop_count = mc;\n                        vtop = wf_expr_binop_io_cold(eng);\n'
         '                        vtop_pos = op_pos; vtop_pl = 0u;'),
        ('cold unary set cur_pos',
         '                        eng->mop_count = mc;\n                        vtop = wf_expr_unary_io_cold(eng);',
         '                        eng->cur_pos = op_pos; eng->cur_pos_dbg_flags = 0u;\n'
         '                        eng->mop_count = mc;\n                        vtop = wf_expr_unary_io_cold(eng);\n'
         '                        vtop_pos = op_pos; vtop_pl = 0u;'),
        ('push vstk_pos and ostk_pos',
         '                eng->expr_vstk[sb + vsp++] = vtop;\n'
         '                if (otop != 0u)\n'
         '                {\n'
         '                    eng->expr_ostk[sb + (d_osp & 0x3fu)] = otop;\n'
         '                    d_osp += 1u;\n'
         '                }\n'
         '#endif\n'
         '                otop = push_op & ~UINT32_C(0x8000);',
         '                eng->expr_vstk_pos[sb + vsp] = vtop_pos;\n'
         '                eng->expr_vstk[sb + vsp++] = vtop;\n'
         '                if (otop != 0u)\n'
         '                {\n'
         '                    eng->expr_ostk[sb + (d_osp & 0x3fu)] = otop;\n'
         '                    eng->expr_ostk_pos[sb + (d_osp & 0x3fu)] = otop_pos;\n'
         '                    d_osp += 1u;\n'
         '                }\n'
         '                otop_pos = (eng->tok_pos != NULL && p > 0u) ? eng->tok_pos[p - 1u] : eng->cur_pos;\n'
         '#endif\n'
         '                otop = push_op & ~UINT32_C(0x8000);'),
    ])

    # 10. lower_c17.c: count cpuid & cmpxchg16b borrows
    patch_file(os.path.join(cdir, 'lower_c17.c'), [
        ('count cx16b',
         '                wf_emit_raw_cold(eng, cx16b, 5u);\n',
         '                g_m0.rbx_borrows_cx16++;\n                wf_emit_raw_cold(eng, cx16b, 5u);\n'),
        ('count cpuid',
         '        else if ((strcmp(tmpl, "cpuid") == 0 && wf_asm_cpuid_shape_cold(eng, ops, n_outs, n_ops, "=b", &leaf_src, &sub_src)) ||',
         '        else if ((strcmp(tmpl, "cpuid") == 0 && wf_asm_cpuid_shape_cold(eng, ops, n_outs, n_ops, "=b", &leaf_src, &sub_src) && (++g_m0.rbx_borrows_cpuid, true)) ||'),
    ])

    print('ALL M0 CENSUS PATCHES APPLIED SUCCESSFULLY')


if __name__ == '__main__':
    main()
