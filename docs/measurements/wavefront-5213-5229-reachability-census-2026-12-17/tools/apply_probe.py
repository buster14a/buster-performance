#!/usr/bin/env python3
import os, sys

ROOT = sys.argv[1]

def patch_file(rel, replacements):
    path = os.path.join(ROOT, rel)
    with open(path, "r") as f:
        text = f.read()
    for desc, old, new in replacements:
        cnt = text.count(old)
        if cnt != 1:
            raise RuntimeError(f"{rel}: pattern '{desc}' matched {cnt} times (expected 1)")
        text = text.replace(old, new, 1)
    with open(path, "w") as f:
        f.write(text)
    print(f"Patched {rel} ({len(replacements)} hunks)")

# 1. c_wavefront_base.h
patch_file("src/buster/compiler/c_wavefront_base.h", [
    ("WfFnJob cp_fn_idx",
     "    uint32_t keep; // `used`, `constructor` or `destructor`: lowered where it stands in a unity unit too\n};",
     "    uint32_t keep; // `used`, `constructor` or `destructor`: lowered where it stands in a unity unit too\n#ifdef BUSTER_CENSUS_PROBE\n    uint32_t cp_fn_idx;\n#endif\n};"),
    ("WfEngine cp ptr",
     "    char fail_text[576]; // a failure that names its input (a header not found); fail_reason points here\n};",
     "    char fail_text[576]; // a failure that names its input (a header not found); fail_reason points here\n#ifdef BUSTER_CENSUS_PROBE\n    struct WfCensusProbe* cp;\n#endif\n};"),
    ("WfDeferredInline cp_fn_idx",
     "    uint8_t pack; // `#pragma pack` at the definition: the body's own records are laid out under it\n};",
     "    uint8_t pack; // `#pragma pack` at the definition: the body's own records are laid out under it\n#ifdef BUSTER_CENSUS_PROBE\n    uint32_t cp_fn_idx;\n#endif\n};"),
])

# 2. c_wavefront.c
patch_file("src/buster/compiler/c_wavefront.c", [
    ("include probe decl",
     '#include "buster/compiler/c_wavefront_lex.c"',
     '#ifdef BUSTER_CENSUS_PROBE\n#define BUSTER_CENSUS_PROBE_DECL\n#include "buster/compiler/c_wavefront_census_probe.h"\n#undef BUSTER_CENSUS_PROBE_DECL\n#endif\n#include "buster/compiler/c_wavefront_lex.c"'),
    ("include probe impl",
     '#include "buster/compiler/c_wavefront_encode.c"',
     '#ifdef BUSTER_CENSUS_PROBE\n#define BUSTER_CENSUS_PROBE_IMPL\n#include "buster/compiler/c_wavefront_census_probe.h"\n#undef BUSTER_CENSUS_PROBE_IMPL\n#endif\n#include "buster/compiler/c_wavefront_encode.c"'),
    ("reset probe in wf_read_source_into_slab",
     "static bool wf_read_source_into_slab(WfEngine* eng, const char* path)\n{",
     "static bool wf_read_source_into_slab(WfEngine* eng, const char* path)\n{\n#ifdef BUSTER_CENSUS_PROBE\n    wf_cp_reset_unit(eng, path);\n#endif"),
    ("stage tsc lex",
     "            const uint32_t ps_lex = wf_perf_push(eng, WF_STG_LEX);\n            const uint64_t t0 = timed ? wf_now_ns() : 0u;\n            if (use_raw)",
     "            const uint32_t ps_lex = wf_perf_push(eng, WF_STG_LEX);\n            const uint64_t t0 = timed ? wf_now_ns() : 0u;\n#ifdef BUSTER_CENSUS_PROBE\n            const uint64_t cp_tl0 = (eng->cp != NULL && eng->cp->dump_enabled) ? wf_cp_rdtscp() : 0u;\n#endif\n            if (use_raw)"),
    ("stage tsc lex end",
     "            const uint64_t t1 = timed ? wf_now_ns() : 0u;\n            wf_perf_pop(eng, ps_lex);",
     "            const uint64_t t1 = timed ? wf_now_ns() : 0u;\n#ifdef BUSTER_CENSUS_PROBE\n            if (cp_tl0 != 0u) { eng->cp->tsc_lex += wf_cp_rdtscp() - cp_tl0; }\n#endif\n            wf_perf_pop(eng, ps_lex);"),
    ("stage tsc intern",
     "                const uint32_t ps_int = wf_perf_push(eng, WF_STG_INTERN);\n                if (use_raw)",
     "                const uint32_t ps_int = wf_perf_push(eng, WF_STG_INTERN);\n#ifdef BUSTER_CENSUS_PROBE\n                const uint64_t cp_ti0 = (eng->cp != NULL && eng->cp->dump_enabled) ? wf_cp_rdtscp() : 0u;\n#endif\n                if (use_raw)"),
    ("stage tsc intern end",
     "                const uint64_t t2 = timed ? wf_now_ns() : 0u;\n                wf_perf_pop(eng, ps_int);",
     "                const uint64_t t2 = timed ? wf_now_ns() : 0u;\n#ifdef BUSTER_CENSUS_PROBE\n                if (cp_ti0 != 0u) { eng->cp->tsc_intern += wf_cp_rdtscp() - cp_ti0; }\n#endif\n                wf_perf_pop(eng, ps_int);"),
    ("stage tsc pp",
     "                const uint32_t ps_pp = wf_perf_push(eng, WF_STG_PP);\n                const bool chunk_eof",
     "                const uint32_t ps_pp = wf_perf_push(eng, WF_STG_PP);\n#ifdef BUSTER_CENSUS_PROBE\n                const uint64_t cp_tp0 = (eng->cp != NULL && eng->cp->dump_enabled) ? wf_cp_rdtscp() : 0u;\n#endif\n                const bool chunk_eof"),
    ("stage tsc pp end",
     "                const uint64_t t2b = timed ? wf_now_ns() : 0u;\n                wf_perf_pop(eng, ps_pp);",
     "                const uint64_t t2b = timed ? wf_now_ns() : 0u;\n#ifdef BUSTER_CENSUS_PROBE\n                if (cp_tp0 != 0u) { eng->cp->tsc_pp += wf_cp_rdtscp() - cp_tp0; }\n#endif\n                wf_perf_pop(eng, ps_pp);"),
    ("stage tsc struct & lower",
     "        const uint32_t ps_st = wf_perf_push(eng, WF_STG_STRUCT);\n        const uint64_t t2 = timed ? wf_now_ns() : 0u;",
     "        const uint32_t ps_st = wf_perf_push(eng, WF_STG_STRUCT);\n        const uint64_t t2 = timed ? wf_now_ns() : 0u;\n#ifdef BUSTER_CENSUS_PROBE\n        const uint64_t cp_ts0 = (eng->cp != NULL && eng->cp->dump_enabled) ? wf_cp_rdtscp() : 0u;\n#endif"),
    ("stage tsc struct end & exp toks",
     "        const uint64_t t3 = timed ? wf_now_ns() : 0u;\n        wf_perf_pop(eng, ps_st);\n        const uint32_t consumed = wf_lower_tile(eng, true_eof && !has_defer);",
     "        const uint64_t t3 = timed ? wf_now_ns() : 0u;\n#ifdef BUSTER_CENSUS_PROBE\n        if (cp_ts0 != 0u) { eng->cp->tsc_struct += wf_cp_rdtscp() - cp_ts0; }\n        const uint64_t cp_tfs0 = (eng->cp != NULL && eng->cp->dump_enabled) ? wf_cp_rdtscp() : 0u;\n        const uint64_t cp_fb0 = (eng->cp != NULL) ? eng->cp->tsc_func_body : 0u;\n        const uint64_t cp_en0 = (eng->cp != NULL) ? eng->cp->encode_tsc_running : 0u;\n#endif\n        wf_perf_pop(eng, ps_st);\n        const uint32_t consumed = wf_lower_tile(eng, true_eof && !has_defer);\n#ifdef BUSTER_CENSUS_PROBE\n        if (eng->cp != NULL && eng->cp->dump_enabled) {\n            eng->cp->total_exp_toks += consumed;\n            const uint64_t dt = wf_cp_rdtscp() - cp_tfs0;\n            const uint64_t sub = (eng->cp->tsc_func_body - cp_fb0) + (eng->cp->encode_tsc_running - cp_en0);\n            eng->cp->tsc_file_scope += dt > sub ? (dt - sub) : 0u;\n        }\n#endif"),
    ("preamble restore flag",
     "                    eng->pre_skip = skip;\n                    ent->hits += 1u;",
     "#ifdef BUSTER_CENSUS_PROBE\n                    if (eng->cp != NULL) { eng->cp->preamble_restored = true; }\n#endif\n                    eng->pre_skip = skip;\n                    ent->hits += 1u;"),
])

# 3. c_wavefront_lex.c
patch_file("src/buster/compiler/c_wavefront_lex.c", [
    ("warp_inactive_if bytes",
     "#else\n    (void)start_pos;\n#endif\n    return out_pos;",
     "#else\n    (void)start_pos;\n#endif\n#ifdef BUSTER_CENSUS_PROBE\n    if (eng->cp != NULL && eng->cp->dump_enabled && out_pos > start_pos) { eng->cp->total_skipped_if_bytes += out_pos - start_pos; }\n#endif\n    return out_pos;"),
    ("handle_directive note",
     "#if BUSTER_WF_ENABLE_TRACE\n        if (__builtin_expect(eng->census != NULL, 0))\n        {\n            wf_census_dir_line_cold(eng, src, hp, len);\n        }\n#endif",
     "#if BUSTER_WF_ENABLE_TRACE\n        if (__builtin_expect(eng->census != NULL, 0))\n        {\n            wf_census_dir_line_cold(eng, src, hp, len);\n        }\n#endif\n#ifdef BUSTER_CENSUS_PROBE\n        wf_cp_note_dir(eng, pos, wf_cp_classify_dir_at(src, pos, len));\n#endif"),
    ("lex_tile bytes & raw toks",
     "    const uint32_t limit = max_tokens < hard_cap ? max_tokens : hard_cap;",
     "    const uint32_t limit = max_tokens < hard_cap ? max_tokens : hard_cap;\n#ifdef BUSTER_CENSUS_PROBE\n    const uint64_t cp_lpos0 = eng->lex_pos;\n    const uint32_t cp_inc0 = eng->inc_depth;\n    const uint64_t cp_skip0 = (eng->cp != NULL) ? eng->cp->total_skipped_if_bytes : 0u;\n#endif"),
    ("lex_tile end",
     "    eng->stats.total_tokens += (count - start_count);\n    return count;",
     "    eng->stats.total_tokens += (count - start_count);\n#ifdef BUSTER_CENSUS_PROBE\n    if (eng->cp != NULL && eng->cp->dump_enabled) {\n        eng->cp->total_raw_toks += (count - start_count);\n        if (eng->inc_depth == cp_inc0 && eng->lex_pos > cp_lpos0) {\n            const uint64_t raw_b = eng->lex_pos - cp_lpos0;\n            const uint64_t sk_b = eng->cp->total_skipped_if_bytes - cp_skip0;\n            eng->cp->total_lexed_bytes += raw_b > sk_b ? (raw_b - sk_b) : 0u;\n        }\n    }\n#endif\n    return count;"),
])

# 4. c_wavefront_intern.c
patch_file("src/buster/compiler/c_wavefront_intern.c", [
    ("intern save raw_tok_off & counts",
     "    WfTile* const tile = eng->tile;\n    const uint32_t count = tile->count;\n    const bool saw_char = tile->saw_char;",
     "    WfTile* const tile = eng->tile;\n    const uint32_t count = tile->count;\n    const bool saw_char = tile->saw_char;\n#ifdef BUSTER_CENSUS_PROBE\n    if (eng->cp != NULL && eng->cp->dump_enabled && count > start_count) {\n        memcpy(eng->cp->raw_tok_off + start_count, tile->data + start_count, (size_t)(count - start_count) * sizeof(uint32_t));\n        eng->cp->total_intern_toks += (count - start_count);\n        for (uint32_t ci = start_count; ci < count; ci += 1u) {\n            if (tile->kind[ci] == WF_TOK_IDENT) { eng->cp->total_intern_idents += 1u; }\n        }\n    }\n#endif"),
    ("compact_skipped also compact raw_tok_off",
     "    if (__builtin_expect(saw_float_hole || tile->exp_hole, 0))\n    {\n        tile->exp_hole = false;\n        wf_compact_skipped_cold(tile, start_count);\n    }",
     "    if (__builtin_expect(saw_float_hole || tile->exp_hole, 0))\n    {\n        tile->exp_hole = false;\n#ifdef BUSTER_CENSUS_PROBE\n        if (eng->cp != NULL && eng->cp->dump_enabled) {\n            uint32_t cw = start_count;\n            for (uint32_t cr = start_count; cr < tile->count; cr += 1u) {\n                if (tile->kind[cr] != WF_TOK_OTHER) { eng->cp->raw_tok_off[cw++] = eng->cp->raw_tok_off[cr]; }\n            }\n        }\n#endif\n        wf_compact_skipped_cold(tile, start_count);\n    }"),
])

# 5. c_wavefront_pp.c
patch_file("src/buster/compiler/c_wavefront_pp.c", [
    ("tag macro brace 1",
     "                out[n++] = (WfPpTok){ .kind = k, .len = 1u, .flags = fl, .hs_len = 0u, .data = cur_off, .src_off = cur_off, .hs_off = 0u };",
     "#ifdef BUSTER_CENSUS_PROBE\n                const uint32_t cd_tag = (k == WF_TOK_LBRACE || k == WF_TOK_RBRACE) ? (cur_off | UINT32_C(0x80000000)) : cur_off;\n#else\n                const uint32_t cd_tag = cur_off;\n#endif\n                out[n++] = (WfPpTok){ .kind = k, .len = 1u, .flags = fl, .hs_len = 0u, .data = cd_tag, .src_off = cur_off, .hs_off = 0u };"),
    ("tag macro brace 2",
     "            out[n++] = (WfPpTok){ .kind = k, .len = (uint8_t)step, .flags = fl, .hs_len = 0u, .data = cur_off, .src_off = cur_off, .hs_off = 0u };",
     "#ifdef BUSTER_CENSUS_PROBE\n            const uint32_t cd_tag2 = (k == WF_TOK_LBRACE || k == WF_TOK_RBRACE) ? (cur_off | UINT32_C(0x80000000)) : cur_off;\n#else\n            const uint32_t cd_tag2 = cur_off;\n#endif\n            out[n++] = (WfPpTok){ .kind = k, .len = (uint8_t)step, .flags = fl, .hs_len = 0u, .data = cd_tag2, .src_off = cur_off, .hs_off = 0u };"),
    ("tag macro brace 3",
     "                    tk[tw] = k;\n                    tl[tw] = 1u;\n                    tfl[tw] = fl;\n                    td[tw] = cur_off;",
     "                    tk[tw] = k;\n                    tl[tw] = 1u;\n                    tfl[tw] = fl;\n#ifdef BUSTER_CENSUS_PROBE\n                    td[tw] = (k == WF_TOK_LBRACE || k == WF_TOK_RBRACE) ? (cur_off | UINT32_C(0x80000000)) : cur_off;\n#else\n                    td[tw] = cur_off;\n#endif"),
    ("tag macro brace 4",
     "                tk[tw] = k;\n                tl[tw] = (uint8_t)step;\n                tfl[tw] = fl;\n                td[tw] = cur_off;",
     "                tk[tw] = k;\n                tl[tw] = (uint8_t)step;\n                tfl[tw] = fl;\n#ifdef BUSTER_CENSUS_PROBE\n                td[tw] = (k == WF_TOK_LBRACE || k == WF_TOK_RBRACE) ? (cur_off | UINT32_C(0x80000000)) : cur_off;\n#else\n                td[tw] = cur_off;\n#endif"),
    ("note mac exp inline fast",
     "                                wf_census_mac_stop(eng, WF_CMAC_SINGLE, 1u);\n                                m_left &= m_left - 1u;",
     "#ifdef BUSTER_CENSUS_PROBE\n                                if (eng->cp != NULL) { wf_cp_note_mac_exp(eng, eng->cp->raw_tok_off[src_base + target], mac_id, out_k, out_n + b, out_n + b + 1u); }\n#endif\n                                wf_census_mac_stop(eng, WF_CMAC_SINGLE, 1u);\n                                m_left &= m_left - 1u;"),
    ("note mac exp dispatch start",
     "dispatch_macro:\n                {\n                    const uint32_t tag = (uint32_t)(uint8_t)mf64;",
     "dispatch_macro:\n                {\n#ifdef BUSTER_CENSUS_PROBE\n                    const uint32_t cp_mo0 = out_n;\n                    const uint32_t cp_moff = eng->cp != NULL ? eng->cp->raw_tok_off[src_base + in_i] : 0u;\n#endif\n                    const uint32_t tag = (uint32_t)(uint8_t)mf64;"),
    ("note mac exp dispatch end",
     "                        in_i = next_i;\n                    }\n                }\n            }",
     "                        in_i = next_i;\n                    }\n#ifdef BUSTER_CENSUS_PROBE\n                    if (!eng->pp_p2_state.spilled && out_n >= cp_mo0) { wf_cp_note_mac_exp(eng, cp_moff, mac_id, out_k, cp_mo0, out_n); }\n#endif\n                }\n            }"),
    ("note mac exp expand_tile tag2",
     "                        wf_census_mac_stop(eng, WF_CMAC_SINGLE, 1u);\n                    }\n                    else if (tag == 3u)",
     "#ifdef BUSTER_CENSUS_PROBE\n                        if (eng->cp != NULL) { wf_cp_note_mac_exp(eng, eng->cp->raw_tok_off[pos], mac_id, kinds, pos, pos + 1u); }\n#endif\n                        wf_census_mac_stop(eng, WF_CMAC_SINGLE, 1u);\n                    }\n                    else if (tag == 3u)"),
    ("note mac exp expand_tile tag3",
     "                            wf_census_mac_stop(eng, WF_CMAC_SINGLE, 1u);\n                        }\n                        else",
     "#ifdef BUSTER_CENSUS_PROBE\n                            if (eng->cp != NULL) { wf_cp_note_mac_exp(eng, eng->cp->raw_tok_off[pos], mac_id, kinds, pos, pos + 1u); }\n#endif\n                            wf_census_mac_stop(eng, WF_CMAC_SINGLE, 1u);\n                        }\n                        else"),
])

# 6. c_wavefront_encode.c
patch_file("src/buster/compiler/c_wavefront_encode.c", [
    ("encode_flush tsc start",
     "        const uint32_t prev_stg = wf_perf_push(eng, WF_STG_ENCODE);\n        eng->stats.total_mops += total;",
     "        const uint32_t prev_stg = wf_perf_push(eng, WF_STG_ENCODE);\n#ifdef BUSTER_CENSUS_PROBE\n        const uint64_t cp_ef0 = (eng->cp != NULL && eng->cp->dump_enabled) ? wf_cp_rdtscp() : 0u;\n#endif\n        eng->stats.total_mops += total;"),
    ("encode_flush tsc end",
     "            eng->mop_count = 0u;\n            wf_perf_pop(eng, prev_stg);",
     "            eng->mop_count = 0u;\n#ifdef BUSTER_CENSUS_PROBE\n            if (cp_ef0 != 0u) { const uint64_t dt = wf_cp_rdtscp() - cp_ef0; eng->cp->encode_tsc_running += dt; eng->cp->tsc_encode += dt; }\n#endif\n            wf_perf_pop(eng, prev_stg);"),
    ("flush_and_patch tsc start",
     "static void wf_flush_and_patch_tile(WfEngine* eng)\n{\n    const uint32_t prev_stg = wf_perf_push(eng, WF_STG_ENCODE);",
     "static void wf_flush_and_patch_tile(WfEngine* eng)\n{\n    const uint32_t prev_stg = wf_perf_push(eng, WF_STG_ENCODE);\n#ifdef BUSTER_CENSUS_PROBE\n    const uint64_t cp_fp0 = (eng->cp != NULL && eng->cp->dump_enabled) ? wf_cp_rdtscp() : 0u;\n    const uint64_t cp_er0 = (eng->cp != NULL) ? eng->cp->encode_tsc_running : 0u;\n#endif"),
    ("flush_and_patch tsc end",
     "    eng->label_data_fixup_count = 0u;\n    wf_perf_pop(eng, prev_stg);",
     "    eng->label_data_fixup_count = 0u;\n#ifdef BUSTER_CENSUS_PROBE\n    if (cp_fp0 != 0u) {\n        const uint64_t dt = wf_cp_rdtscp() - cp_fp0;\n        const uint64_t sub = eng->cp->encode_tsc_running - cp_er0;\n        const uint64_t extra = dt > sub ? (dt - sub) : 0u;\n        eng->cp->encode_tsc_running += extra;\n        eng->cp->tsc_encode += extra;\n    }\n#endif\n    wf_perf_pop(eng, prev_stg);"),
    ("note data reloc owner",
     "            result = idx;\n        }\n        else",
     "#ifdef BUSTER_CENSUS_PROBE\n            wf_cp_note_drel(eng, idx);\n#endif\n            result = idx;\n        }\n        else"),
    ("dump unit in wf_build_elf",
     "        // Sym 0 = NULL; Sym 1..4 = section symbols (.text, .rodata, .data, .bss).",
     "#ifdef BUSTER_CENSUS_PROBE\n        wf_cp_dump_unit(eng);\n#endif\n        // Sym 0 = NULL; Sym 1..4 = section symbols (.text, .rodata, .data, .bss)."),
])

# 7. c_wavefront_lower.c
patch_file("src/buster/compiler/c_wavefront_lower.c", [
    ("wf_lower_function tsc start",
     "    const uint64_t mops_before = eng->stats.total_mops + (uint64_t)eng->mop_count;",
     "    const uint64_t mops_before = eng->stats.total_mops + (uint64_t)eng->mop_count;\n#ifdef BUSTER_CENSUS_PROBE\n    const uint32_t cp_fi = (eng->cp != NULL) ? eng->cp->cur_def_fn_idx : UINT32_MAX;\n    if (eng->cp != NULL) { eng->cp->cur_lowering_fn_idx = cp_fi; }\n    const uint64_t cp_lf0 = (eng->cp != NULL && eng->cp->dump_enabled) ? wf_cp_rdtscp() : 0u;\n    const uint64_t cp_le0 = (eng->cp != NULL) ? eng->cp->encode_tsc_running : 0u;\n#endif"),
    ("wf_lower_function tsc end",
     "    wf_finish_func_sym_cold(eng, fn_id, ret_type, is_static, fn_start_lbl, fn_end_lbl);\n    wf_perf_pop(eng, prev_stg);",
     "    wf_finish_func_sym_cold(eng, fn_id, ret_type, is_static, fn_start_lbl, fn_end_lbl);\n#ifdef BUSTER_CENSUS_PROBE\n    if (cp_lf0 != 0u) {\n        const uint64_t dt = wf_cp_rdtscp() - cp_lf0;\n        const uint64_t enc_sub = eng->cp->encode_tsc_running - cp_le0;\n        const uint64_t pure = dt > enc_sub ? (dt - enc_sub) : 0u;\n        eng->cp->tsc_func_body += pure;\n        const uint64_t mdelta = (eng->stats.total_mops + (uint64_t)eng->mop_count) - mops_before;\n        if (cp_fi != UINT32_MAX && cp_fi < eng->cp->fn_count) {\n            WfCpFn* const cf = &eng->cp->fns[cp_fi];\n            cf->was_lowered = 1u;\n            cf->lower_tsc += pure;\n            cf->fn_mops += mdelta;\n            cf->sym_idx = eng->ident_sym_idx[fn_id];\n            cf->mac_gen_changed = (eng->pp_macro_gen != cf->def_mac_gen) ? 1u : 0u;\n        }\n    }\n    if (eng->cp != NULL) { eng->cp->cur_lowering_fn_idx = UINT32_MAX; }\n#endif\n    wf_perf_pop(eng, prev_stg);"),
    ("wf_inl_store_body tsc",
     "static inline uint32_t wf_inl_store_body(WfEngine* eng, const WfTile* tile, uint32_t body_start, uint32_t tok_count)\n{\n    uint32_t toff = eng->inl_tok_used;",
     "static inline uint32_t wf_inl_store_body(WfEngine* eng, const WfTile* tile, uint32_t body_start, uint32_t tok_count)\n{\n#ifdef BUSTER_CENSUS_PROBE\n    const uint64_t cp_is0 = (eng->cp != NULL && eng->cp->dump_enabled) ? wf_cp_rdtscp() : 0u;\n#endif\n    uint32_t toff = eng->inl_tok_used;"),
    ("wf_inl_store_body tsc end",
     "    memcpy(eng->inl_data + toff, tile->data + body_start, (size_t)tok_count * sizeof(uint32_t));\n    return toff;",
     "    memcpy(eng->inl_data + toff, tile->data + body_start, (size_t)tok_count * sizeof(uint32_t));\n#ifdef BUSTER_CENSUS_PROBE\n    if (cp_is0 != 0u) {\n        const uint64_t dt = wf_cp_rdtscp() - cp_is0;\n        eng->cp->inl_store_tsc_total += dt;\n        const uint32_t cfi = eng->cp->cur_def_fn_idx;\n        if (cfi != UINT32_MAX && cfi < eng->cp->fn_count) { eng->cp->fns[cfi].inl_store_tsc += dt; }\n    }\n#endif\n    return toff;"),
    ("wf_defer_static_inline_cold tsc start",
     "    bool result;\n    bool done = false;\n    // In a unity unit wf_flush_queued_fns keeps functions back as well.",
     "    bool result;\n    bool done = false;\n#ifdef BUSTER_CENSUS_PROBE\n    const uint64_t cp_df0 = (eng->cp != NULL && eng->cp->dump_enabled) ? wf_cp_rdtscp() : 0u;\n#endif\n    // In a unity unit wf_flush_queued_fns keeps functions back as well."),
    ("wf_defer_static_inline_cold set cp_fn_idx",
     "                    .params_lazy = false,\n                    .pack = eng->pragma_pack,\n                };",
     "                    .params_lazy = false,\n                    .pack = eng->pragma_pack,\n#ifdef BUSTER_CENSUS_PROBE\n                    .cp_fn_idx = eng->cp != NULL ? eng->cp->cur_def_fn_idx : UINT32_MAX,\n#endif\n                };\n#ifdef BUSTER_CENSUS_PROBE\n                if (cp_df0 != 0u) {\n                    const uint64_t dt = wf_cp_rdtscp() - cp_df0;\n                    eng->cp->defer_cold_tsc_total += dt;\n                    const uint32_t cfi = eng->cp->cur_def_fn_idx;\n                    if (cfi != UINT32_MAX && cfi < eng->cp->fn_count) {\n                        eng->cp->fns[cfi].was_deferred = 1u;\n                        eng->cp->fns[cfi].defer_tsc += dt;\n                    }\n                }\n#endif"),
    ("wf_try_defer_inline_lazy_cold tsc start",
     "    uint32_t next_p = 0u;\n    const WfTile* const tile = eng->tile;",
     "    uint32_t next_p = 0u;\n#ifdef BUSTER_CENSUS_PROBE\n    const uint64_t cp_lz0 = (eng->cp != NULL && eng->cp->dump_enabled) ? wf_cp_rdtscp() : 0u;\n#endif\n    const WfTile* const tile = eng->tile;"),
    ("wf_try_defer_inline_lazy_cold record fn def",
     "    const uint32_t body_end = wf_next_bit_long(tile->rbrace_b0_mask, body_start + 1u, count);",
     "    const uint32_t body_end = wf_next_bit_long(tile->rbrace_b0_mask, body_start + 1u, count);\n#ifdef BUSTER_CENSUS_PROBE\n    uint32_t cp_lz_fi = UINT32_MAX;\n#endif"),
    ("wf_try_defer_inline_lazy_cold record before store",
     "        if (no_params)\n        {\n            if (wf_defer_static_inline_cold(",
     "#ifdef BUSTER_CENSUS_PROBE\n        cp_lz_fi = wf_cp_record_fn_def(eng, name_id, 1u | 4u, eng->decl_is_weak, eng->decl_keep_fn, eng->decl_alias_target_id != 0u, body_start, body_end);\n#endif\n        if (no_params)\n        {\n            if (wf_defer_static_inline_cold("),
    ("wf_try_defer_inline_lazy_cold set cp_fn_idx",
     "                        .params_lazy = true,\n                        .pack = eng->pragma_pack,\n                    };",
     "                        .params_lazy = true,\n                        .pack = eng->pragma_pack,\n#ifdef BUSTER_CENSUS_PROBE\n                        .cp_fn_idx = cp_lz_fi,\n#endif\n                    };"),
    ("wf_try_defer_inline_lazy_cold update deferred or rollback",
     "        if (deferred)\n        {\n#if BUSTER_WF_ENABLE_TRACE",
     "        if (deferred)\n        {\n#ifdef BUSTER_CENSUS_PROBE\n            if (cp_lz0 != 0u && cp_lz_fi != UINT32_MAX && cp_lz_fi < eng->cp->fn_count) {\n                const uint64_t dt = wf_cp_rdtscp() - cp_lz0;\n                eng->cp->fns[cp_lz_fi].was_deferred = 1u;\n                if (eng->cp->fns[cp_lz_fi].defer_tsc == 0u) {\n                    eng->cp->defer_cold_tsc_total += dt;\n                    eng->cp->fns[cp_lz_fi].defer_tsc = dt;\n                }\n                eng->cp->fns[cp_lz_fi].is_keep_decl = eng->decl_keep_fn ? 1u : eng->cp->fns[cp_lz_fi].is_keep_decl;\n            }\n#endif\n#if BUSTER_WF_ENABLE_TRACE"),
    ("wf_try_defer_inline_lazy_cold rollback if not deferred",
     "            next_p = body_end + 1u;\n        }\n    }\n    return next_p;",
     "            next_p = body_end + 1u;\n        }\n#ifdef BUSTER_CENSUS_PROBE\n        else if (cp_lz_fi != UINT32_MAX && eng->cp != NULL && eng->cp->fn_count == cp_lz_fi + 1u) {\n            eng->cp->fn_count -= 1u;\n        }\n#endif\n    }\n    return next_p;"),
    ("wf_flush_queued_fns pass cp_fn_idx",
     "        for (uint32_t i = 0u; i < n; i += 1u)\n        {\n            const WfFnJob job = qfn[i];",
     "        for (uint32_t i = 0u; i < n; i += 1u)\n        {\n            const WfFnJob job = qfn[i];\n#ifdef BUSTER_CENSUS_PROBE\n            if (eng->cp != NULL) { eng->cp->cur_def_fn_idx = job.cp_fn_idx; }\n#endif"),
    ("wf_lower_tile site B record fn def",
     "                        const uint32_t body_start = p;\n                        const uint32_t body_end = wf_next_bit_long(tile->rbrace_b0_mask, p + 1u, count);",
     "                        const uint32_t body_start = p;\n                        const uint32_t body_end = wf_next_bit_long(tile->rbrace_b0_mask, p + 1u, count);\n#ifdef BUSTER_CENSUS_PROBE\n                        const uint32_t cp_fi = wf_cp_record_fn_def(eng, name_id, decl_flags, eng->decl_is_weak, eng->decl_keep_fn, eng->decl_alias_target_id != 0u, body_start, body_end);\n#endif"),
    ("wf_lower_tile site B save cp_fn_idx in qfn",
     "                            .keep = eng->decl_keep_fn,\n                        };",
     "                            .keep = eng->decl_keep_fn,\n#ifdef BUSTER_CENSUS_PROBE\n                            .cp_fn_idx = cp_fi,\n#endif\n                        };"),
    ("wf_emit_referenced_inlines_cold pass cp_fn_idx",
     "                wf_lower_function(eng, d->name_id, d->ret_ty, fn_flags, bpos, bpos + d->tok_count - 1u);",
     "#ifdef BUSTER_CENSUS_PROBE\n                if (eng->cp != NULL) { eng->cp->cur_def_fn_idx = d->cp_fn_idx; }\n#endif\n                wf_lower_function(eng, d->name_id, d->ret_ty, fn_flags, bpos, bpos + d->tok_count - 1u);"),
])

# 8. tools/wavefront/wf_driver.c: add --no-hdr-replay and --perf-stages-batch
batch_perf_fn = r'''
static int wf_run_perf_stages_batch_cmd(int argc, char** argv)
{
    if (argc < 5)
    {
        fprintf(stderr, "usage: buster-wf --perf-stages-batch <reps> [flags...] -- <files...>\n");
        return 1;
    }
    const uint32_t reps = (uint32_t)strtoul(argv[2], NULL, 10);
    if (reps == 0u || !wf_engine_init(&eng, BUSTER_WF_SLAB_BYTES))
    {
        return 1;
    }
    const char* files[2048];
    uint32_t file_count = 0u;
    bool after_sep = false;
    for (int i = 3; i < argc; i += 1)
    {
        const char* const a = argv[i];
        if (!after_sep && strcmp(a, "--") == 0) { after_sep = true; continue; }
        if (!after_sep)
        {
            if (strcmp(a, "-nostdinc") == 0) { eng.pp_nostdinc = true; continue; }
            if (strcmp(a, "-ffreestanding") == 0) { continue; }
            if (strcmp(a, "--no-preamble-pool") == 0) { eng.pre_pool_off = true; continue; }
            if (strncmp(a, "-I", 2u) == 0)
            {
                const char* dir = a[2] != '\0' ? (a + 2) : (i + 1 < argc ? argv[++i] : NULL);
                if (dir != NULL && eng.inc_dir_count < BUSTER_WF_MAX_INC_DIRS) { eng.inc_dirs[eng.inc_dir_count++] = dir; }
                continue;
            }
            if ((strcmp(a, "-isystem") == 0 || strcmp(a, "-iquote") == 0) && i + 1 < argc)
            {
                if (eng.inc_dir_count < BUSTER_WF_MAX_INC_DIRS) { eng.inc_dirs[eng.inc_dir_count++] = argv[++i]; }
                continue;
            }
            if (strncmp(a, "-D", 2u) == 0)
            {
                const char* def = a[2] != '\0' ? (a + 2) : (i + 1 < argc ? argv[++i] : NULL);
                if (def != NULL && eng.cli_define_count < BUSTER_WF_MAX_CLI_DEFS) { eng.cli_defines[eng.cli_define_count++] = def; }
                continue;
            }
            if (strncmp(a, "-U", 2u) == 0)
            {
                const char* ud = a[2] != '\0' ? (a + 2) : (i + 1 < argc ? argv[++i] : NULL);
                if (ud != NULL && eng.cli_undef_count < 64u) { eng.cli_undefs[eng.cli_undef_count++] = ud; }
                continue;
            }
            if (strncmp(a, "-std=c", 6u) == 0) { eng.pp_strict_ansi = true; continue; }
            if (a[0] == '-') { continue; }
        }
        if (file_count < 2048u) { files[file_count++] = a; }
    }
    if (file_count == 0u) { return 1; }
    eng.batch_mode = file_count > 1u;
    for (uint32_t fi = 0u; fi < file_count; fi += 1u)
    {
        if (fi != 0u) { wf_engine_reset_warm(&eng); }
        if (!wf_compile_unit_pooled(&eng, files[fi], false))
        {
            fprintf(stderr, "batch perf warmup failed on %s: %s\n", files[fi], eng.fail_reason ? eng.fail_reason : "io");
            return 1;
        }
    }
    static const WfPerfEvSpec pass0[4] = {
        { PERF_TYPE_HARDWARE, PERF_COUNT_HW_CPU_CYCLES, "cycles:u" },
        { PERF_TYPE_HARDWARE, PERF_COUNT_HW_INSTRUCTIONS, "instructions:u" },
        { PERF_TYPE_HARDWARE, PERF_COUNT_HW_BRANCH_INSTRUCTIONS, "branches:u" },
        { PERF_TYPE_HARDWARE, PERF_COUNT_HW_BRANCH_MISSES, "branch_misses:u" },
    };
    if (!wf_perf_open_group(&g_perf_stages, pass0, 4u)) { perror("perf_event_open"); return 1; }
    eng.perf_stages = &g_perf_stages;
    const uint64_t t0 = wf_now_ns();
    for (uint32_t r = 0u; r < reps; r += 1u)
    {
        for (uint32_t fi = 0u; fi < file_count; fi += 1u)
        {
            wf_engine_reset_warm(&eng);
            if (!wf_compile_unit_pooled(&eng, files[fi], false))
            {
                eng.perf_stages = NULL;
                wf_perf_close_group(&g_perf_stages);
                return 1;
            }
        }
    }
    const uint64_t t1 = wf_now_ns();
    eng.perf_stages = NULL;
    double min_run = 100.0;
    for (uint32_t s = 0u; s < WF_STG_COUNT; s += 1u)
    {
        if (g_perf_stages.stage_enabled[s] > 0u)
        {
            const double rp = 100.0 * (double)g_perf_stages.stage_running[s] / (double)g_perf_stages.stage_enabled[s];
            if (rp < min_run) { min_run = rp; }
        }
    }
    printf("=== PERF-STAGES-BATCH (%u units, %u reps, %.3f ms/iter, min_running=%.2f%%) ===\n",
           file_count, reps, (double)(t1 - t0) / (double)reps / 1e6, min_run);
    printf("%-11s %9s %9s %6s %9s %9s\n", "STAGE", "CYCLES_M", "INSNS_M", "IPC", "BRANCH_M", "BMISS_K");
    uint64_t sum[4] = { 0 };
    for (uint32_t s = 0u; s < WF_STG_COUNT; s += 1u)
    {
        for (uint32_t e = 0u; e < 4u; e += 1u) { sum[e] += g_perf_stages.stage_val[s][e]; }
        const double cyc = (double)g_perf_stages.stage_val[s][0] / (double)reps;
        const double ins = (double)g_perf_stages.stage_val[s][1] / (double)reps;
        const double br = (double)g_perf_stages.stage_val[s][2] / (double)reps;
        const double bm = (double)g_perf_stages.stage_val[s][3] / (double)reps;
        printf("%-11s %9.3f %9.3f %6.2f %9.3f %9.2f\n", g_wf_stage_names[s], cyc / 1e6, ins / 1e6, cyc > 0.0 ? ins / cyc : 0.0, br / 1e6, bm / 1e3);
    }
    const double sc = (double)sum[0] / (double)reps;
    const double si = (double)sum[1] / (double)reps;
    const double sb = (double)sum[2] / (double)reps;
    const double sm = (double)sum[3] / (double)reps;
    printf("%-11s %9.3f %9.3f %6.2f %9.3f %9.2f\n", "SUM_STAGES", sc / 1e6, si / 1e6, sc > 0.0 ? si / sc : 0.0, sb / 1e6, sm / 1e3);
    wf_perf_close_group(&g_perf_stages);
    return min_run < 99.5 ? 1 : 0;
}
'''

patch_file("tools/wavefront/wf_driver.c", [
    ("insert perf-stages-batch fn",
     "int main(int argc, char** argv)",
     batch_perf_fn + "\nint main(int argc, char** argv)"),
    ("dispatch perf-stages-batch",
     "    if (argc >= 2 && strcmp(argv[1], \"--perf-stages\") == 0)\n    {\n        result = wf_run_perf_stages_cmd(argc, argv);\n    }",
     "    if (argc >= 2 && strcmp(argv[1], \"--perf-stages\") == 0)\n    {\n        result = wf_run_perf_stages_cmd(argc, argv);\n    }\n    else if (argc >= 2 && strcmp(argv[1], \"--perf-stages-batch\") == 0)\n    {\n        result = wf_run_perf_stages_batch_cmd(argc, argv);\n    }"),
    ("add --no-hdr-replay flag",
     "                                                            else if (strcmp(a, \"--no-preamble-pool\") == 0)\n                                                            {\n                                                                preamble_pool = false;\n                                                            }",
     "                                                            else if (strcmp(a, \"--no-preamble-pool\") == 0)\n                                                            {\n                                                                preamble_pool = false;\n                                                            }\n                                                            else if (strcmp(a, \"--no-hdr-replay\") == 0)\n                                                            {\n                                                                eng.dep_track = true;\n                                                            }"),
])
print("ALL PATCHES APPLIED CLEANLY")
