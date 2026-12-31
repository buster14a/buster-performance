#!/usr/bin/env python3
"""
Trial B (#7195) guard-control patcher adapted from one-executable-review-2026-12-31@f3f56df70b scripts/proto.py
for frozen buster f52284f6477a5f5e152c898d10e7bf29f80410f1 (#6998 64-bit p, complete micro-op store audit,
and B4 64-byte SIMD block guards in lex/pp).

Modes:
  b1  (w)  : walk mode test before atom, postfix, applied-operator, and direct statement switches
  b2p (p)  : FAITHFUL scripts/proto.py replay — ONLY the 4 scalar helper insertions in encode.c
             (wf_mop_put, wf_store_mop32, wf_store_mop_at, wf_emit_mop_fast)
  b3p (wp) : FAITHFUL scripts/proto.py replay — b1 + b2p
  b2  (p+) : EXTENDED micro-op store control — encode.c helpers + lower.c scalar wf_em_raw
             and grouped/vector batch store guards (call args, switch table, realign, prolog, epilog)
  b3  (wp+): EXTENDED control — b1 + b2
  b4  (lp) : lexer & preprocessor 64-byte SIMD block position test only
             (wf_lex_tile_core, wf_pp_read_body, inner wf_pp_expand_raw_to_tile loop on src_k + win_base)
"""
import os
import sys

def sub(root, rel, old, new, count=1):
    path = os.path.join(root, "src/buster/compiler", rel)
    s = open(path, encoding="utf-8").read()
    got = s.count(old)
    assert got == count, f"{rel}: expected {count} occurrences of {old[:70]!r}, got {got}"
    open(path, "w", encoding="utf-8").write(s.replace(old, new, count))

def apply_mode(root, mode):
    assert mode in ("b1", "b2p", "b3p", "b2", "b3", "b4"), mode
    has_w = mode in ("b1", "b3p", "b3")
    has_p_base = mode in ("b2p", "b3p", "b2", "b3")
    has_p_ext = mode in ("b2", "b3")
    has_lp = mode == "b4"

    # Shared opaque runtime fields (fits in existing 4-byte padding between expr_cond_false_lbl and lane_checks -> +0 B sizeof(WfEngine))
    sub(
        root,
        "engine.h",
        "    uint32_t expr_cond_false_lbl;\n",
        "    uint32_t expr_cond_false_lbl;\n    uint8_t proto_mode;\n    uint8_t proto_dbg;\n",
    )
    sub(
        root,
        "cli.c",
        "    eng->in_files = cli->in_files;\n",
        "    eng->in_files = cli->in_files;\n"
        "    eng->proto_mode = cli->in_count == 77777u;\n"
        "    eng->proto_dbg = cli->in_count == 77778u;\n",
    )

    if has_w:
        # Cold handler in lower.c
        sub(
            root,
            "lower.c",
            "// 16-byte register-only return value (RAX = v,",
            "BUSTER_WF_PRESERVE_COLD_OZ\n"
            "static void wf_proto_action_cold(WfEngine* eng)\n"
            "{\n"
            "    __asm__ volatile(\"\" : : \"r\"(eng) : \"memory\");\n"
            "}\n\n"
            "// 16-byte register-only return value (RAX = v,",
        )

        # Adapted for #6998 64-bit p: preserve full uint64_t p across expr_io[0] without 32-bit truncation
        st = (
            "eng->expr_io[0] = p; "
            "eng->expr_io[1] = vtop; "
            "eng->expr_io[2] = (uint64_t)d_osp; "
            "eng->expr_io[3] = (uint64_t)slot; "
            "eng->expr_io[4] = (uint64_t)otop; "
            "eng->expr_os = os; "
            "wf_proto_action_cold(eng); "
            "p = eng->expr_io[0]; "
            "vtop = eng->expr_io[1]; "
            "d_osp = (uint32_t)eng->expr_io[2]; "
            "slot = (uint32_t)eng->expr_io[3]; "
            "otop = (uint32_t)eng->expr_io[4]; "
            "os = eng->expr_os;"
        )
        # Site 1: Atom switch in wf_eval_expr
        sub(
            root,
            "lower_walk_expr.c",
            "                const uint8_t k = kinds[p];\n#if BUSTER_WF_WALK_IR\n",
            "#if BUSTER_WF_WALK_MOPS && !BUSTER_WF_WALK_REST\n"
            "                if (BUSTER_UNLIKELY(eng->proto_mode != 0u))\n"
            "                {\n"
            "                    " + st + " ik = kinds[p]; break;\n"
            "                }\n"
            "#endif\n"
            "                const uint8_t k = kinds[p];\n#if BUSTER_WF_WALK_IR\n",
        )
        # Site 2: Postfix switch in wf_eval_expr
        sub(
            root,
            "lower_walk_expr.c",
            "                    if (BUSTER_LIKELY((ik | 1u) == WF_TOK_ARROW && ",
            "#if BUSTER_WF_WALK_MOPS && !BUSTER_WF_WALK_REST\n"
            "                    if (BUSTER_UNLIKELY(eng->proto_mode != 0u))\n"
            "                    {\n"
            "                        " + st + " ik = kinds[p]; next_op = wf_op_lut32[ik]; more = (int32_t)next_op < 0; continue;\n"
            "                    }\n"
            "#endif\n"
            "                    if (BUSTER_LIKELY((ik | 1u) == WF_TOK_ARROW && ",
        )
        # Site 3: Applied-operator switch in wf_eval_expr
        sub(
            root,
            "lower_walk_expr.c",
            "                    WfApplied applied;\n",
            "#if BUSTER_WF_WALK_MOPS && !BUSTER_WF_WALK_REST\n"
            "                    if (BUSTER_UNLIKELY(eng->proto_mode != 0u))\n"
            "                    {\n"
            "                        " + st + " continue;\n"
            "                    }\n"
            "#endif\n"
            "                    WfApplied applied;\n",
        )
        # Site 4: Direct statement switch in wf_lower_function_body_impl
        sub(
            root,
            "lower_walk_body.c",
            "        const uint8_t k = kinds[p];\n        switch (k)\n",
            "        const uint8_t k = kinds[p];\n"
            "#if !BUSTER_WF_WALK_IR\n"
            "        if (BUSTER_UNLIKELY(eng->proto_mode != 0u))\n"
            "        {\n"
            "            eng->expr_io[0] = (uint64_t)p; eng->expr_io[1] = (uint64_t)ctrl_st; wf_proto_action_cold(eng); "
            "p = (uint32_t)eng->expr_io[0]; ctrl_st = (uint32_t)eng->expr_io[1]; continue;\n"
            "        }\n"
            "#endif\n"
            "        switch (k)\n",
        )

    if has_p_base:
        def guard(indent, arg):
            return (
                f"{indent}if (BUSTER_UNLIKELY(eng->proto_dbg != 0u))\n"
                f"{indent}{{\n"
                f"{indent}    wf_proto_pos_cold(eng, {arg});\n"
                f"{indent}}}\n"
            )

        # Cold handler + the 4 original scripts/proto.py encode.c scalar micro-op helpers
        sub(
            root,
            "encode.c",
            "static inline __attribute__((always_inline)) void wf_mop_put(WfEngine* eng, uint64_t idx, uint64_t mop)\n{\n",
            "BUSTER_WF_PRESERVE_COLD_OZ\n"
            "static void wf_proto_pos_cold(WfEngine* eng, uint64_t c)\n"
            "{\n"
            "    __asm__ volatile(\"\" : : \"r\"(eng), \"r\"(c) : \"memory\");\n"
            "}\n\n"
            "static inline __attribute__((always_inline)) void wf_mop_put(WfEngine* eng, uint64_t idx, uint64_t mop)\n{\n"
            + guard("    ", "idx"),
        )
        sub(
            root,
            "encode.c",
            "static inline __attribute__((always_inline)) void wf_store_mop32(WfEngine* eng, uint64_t mc, uint32_t lo, uint32_t hi)\n{\n",
            "static inline __attribute__((always_inline)) void wf_store_mop32(WfEngine* eng, uint64_t mc, uint32_t lo, uint32_t hi)\n{\n"
            + guard("    ", "mc"),
        )
        sub(
            root,
            "encode.c",
            "static inline __attribute__((always_inline)) void wf_store_mop_at(WfEngine* eng, uint32_t mc, uint32_t lo, WfVal place)\n{\n",
            "static inline __attribute__((always_inline)) void wf_store_mop_at(WfEngine* eng, uint32_t mc, uint32_t lo, WfVal place)\n{\n"
            + guard("    ", "(uint64_t)mc"),
        )
        sub(
            root,
            "encode.c",
            "static inline __attribute__((always_inline)) void wf_emit_mop_fast(WfEngine* eng, uint64_t mop)\n{\n    const uint32_t c = eng->mop_count;\n",
            "static inline __attribute__((always_inline)) void wf_emit_mop_fast(WfEngine* eng, uint64_t mop)\n{\n    const uint32_t c = eng->mop_count;\n"
            + guard("    ", "(uint64_t)c"),
        )

    if has_p_ext:
        def guard_ext(indent, arg):
            return (
                f"{indent}if (BUSTER_UNLIKELY(eng->proto_dbg != 0u))\n"
                f"{indent}{{\n"
                f"{indent}    wf_proto_pos_cold(eng, {arg});\n"
                f"{indent}}}\n"
            )

        sub(
            root,
            "encode.c",
            "static inline void wf_emit_mop(WfEngine* eng, uint64_t mop)\n{\n    const uint32_t c = eng->mop_count;\n",
            "static inline void wf_emit_mop(WfEngine* eng, uint64_t mop)\n{\n    const uint32_t c = eng->mop_count;\n"
            + guard_ext("    ", "(uint64_t)c"),
        )

        # Site 6: lower.c wf_em_raw (covers wf_em_raw, wf_em_rr, wf_em_d, wf_em_store, wf_em_store_if — 213 sites, zero duplicates!)
        sub(
            root,
            "lower.c",
            "static inline __attribute__((always_inline)) void wf_em_raw(WfEngine* eng, uint32_t lo, uint32_t hi)\n{\n    const uint32_t c = eng->mop_count;\n",
            "static inline __attribute__((always_inline)) void wf_em_raw(WfEngine* eng, uint32_t lo, uint32_t hi)\n{\n    const uint32_t c = eng->mop_count;\n"
            + guard_ext("    ", "(uint64_t)c"),
        )
        # Site 7: lower.c wf_call_load_args_warm SIMD batch store (grouped: 1 branch for up to 6 arg mops)
        sub(
            root,
            "lower.c",
            "        _mm512_storeu_si512((void*)(eng->mops + mc), _mm512_maskz_compress_epi64(needed, mops));\n",
            guard_ext("        ", "(uint64_t)mc")
            + "        _mm512_storeu_si512((void*)(eng->mops + mc), _mm512_maskz_compress_epi64(needed, mops));\n",
        )
        # Site 8: lower.c wf_emit_switch_table_cold bulk table fill (grouped: 1 branch for entire jump table)
        sub(
            root,
            "lower.c",
            "    uint64_t* const slots = eng->mops + eng->mop_count;\n",
            guard_ext("    ", "(uint64_t)eng->mop_count")
            + "    uint64_t* const slots = eng->mops + eng->mop_count;\n",
        )
        # Site 9: lower.c wf_realign_frame_cold direct stub label + end_mop stores (inner loop already uses wf_store_mop32)
        sub(
            root,
            "lower.c",
            "        eng->mops[mc++] = wf_mop_pack(WF_MOP_LABEL, 0u, 0u, 0u, 0u, BUSTER_WF_MOP_FLAG_LABEL, (int32_t)stub_lbl);\n",
            guard_ext("        ", "(uint64_t)mc")
            + "        eng->mops[mc++] = wf_mop_pack(WF_MOP_LABEL, 0u, 0u, 0u, 0u, BUSTER_WF_MOP_FLAG_LABEL, (int32_t)stub_lbl);\n",
        )
        # Site 10: lower.c wf_lower_function prologue SIMD store (grouped: 1 branch for 2-mop 128b prologue store)
        sub(
            root,
            "lower.c",
            "    const uint64_t* const pmops = wf_prolog_mops[used_callee];\n    _mm_storeu_si128((__m128i*)(eng->mops + mc),",
            guard_ext("    ", "(uint64_t)mc")
            + "    const uint64_t* const pmops = wf_prolog_mops[used_callee];\n    _mm_storeu_si128((__m128i*)(eng->mops + mc),",
        )
        # Site 11: lower.c wf_lower_function epilogue SIMD store (grouped: 1 branch for 2-mop 128b epilogue store)
        sub(
            root,
            "lower.c",
            "    const uint64_t* const emops = wf_epilog_mops[ep_callee];\n    _mm_storeu_si128((__m128i*)(eng->mops + emc),",
            guard_ext("    ", "(uint64_t)emc")
            + "    const uint64_t* const emops = wf_epilog_mops[ep_callee];\n    _mm_storeu_si128((__m128i*)(eng->mops + emc),",
        )

    if has_lp:
        # Cold handler in lex.c (included before pp.c in unit.c)
        sub(
            root,
            "lex.c",
            "BUSTER_WF_HOT_FE\nstatic __attribute__((noinline)) uint32_t wf_lex_tile_core(",
            "BUSTER_WF_PRESERVE_COLD_OZ\n"
            "static void wf_proto_lp_cold(WfEngine* eng, uint64_t pos)\n"
            "{\n"
            "    __asm__ volatile(\"\" : : \"r\"(eng), \"r\"(pos) : \"memory\");\n"
            "}\n\n"
            "BUSTER_WF_HOT_FE\nstatic __attribute__((noinline)) uint32_t wf_lex_tile_core(",
        )
        # Site 1: wf_lex_tile_core — 1 per 64-byte source block loaded at src + pos (short tail counts as 1)
        sub(
            root,
            "lex.c",
            "    while ((BUSTER_LIKELY(pos < checked) || BUSTER_UNLIKELY(wf_lex_check_more(eng, pos, &checked))) && count < limit)\n    {\n",
            "    while ((BUSTER_LIKELY(pos < checked) || BUSTER_UNLIKELY(wf_lex_check_more(eng, pos, &checked))) && count < limit)\n    {\n"
            "        if (BUSTER_UNLIKELY(eng->proto_dbg != 0u))\n"
            "        {\n"
            "            wf_proto_lp_cold(eng, pos);\n"
            "        }\n",
        )
        # Site 2: wf_pp_read_body — 1 per 64-byte macro-body source block loaded at text + p (short block rem < 64 counts as 1)
        sub(
            root,
            "pp.c",
            "    while (p < n && !r->stop && !wf_pp_body_failed(eng, r) && r->tw <= cap)\n    {\n",
            "    while (p < n && !r->stop && !wf_pp_body_failed(eng, r) && r->tw <= cap)\n    {\n"
            "        if (BUSTER_UNLIKELY(eng->proto_dbg != 0u))\n"
            "        {\n"
            "            wf_proto_lp_cold(eng, (uint64_t)(r->place + p));\n"
            "        }\n",
        )
        # Site 3: wf_pp_expand_raw_to_tile inner loop ONLY — 1 per 64 token-kind bytes at src_k + win_base (short block rem < 64 counts as 1)
        sub(
            root,
            "pp.c",
            "                while (in_i < src_end)\n                {\n                    const uint32_t win_base = in_i;\n",
            "                while (in_i < src_end)\n                {\n                    const uint32_t win_base = in_i;\n"
            "                    if (BUSTER_UNLIKELY(eng->proto_dbg != 0u))\n"
            "                    {\n"
            "                        wf_proto_lp_cold(eng, (uint64_t)win_base);\n"
            "                    }\n",
        )

if __name__ == "__main__":
    apply_mode(sys.argv[1], sys.argv[2])
