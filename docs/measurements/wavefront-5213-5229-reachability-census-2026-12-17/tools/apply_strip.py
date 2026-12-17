#!/usr/bin/env python3
import os
import sys

def patch_file(path, reps):
    with open(path, "r") as f:
        s = f.read()
    for desc, old, new in reps:
        cnt = s.count(old)
        if cnt != 1:
            raise RuntimeError(f"{path}: {desc}: expected 1 match, got {cnt}")
        s = s.replace(old, new, 1)
    with open(path, "w") as f:
        f.write(s)

root = sys.argv[1]
comp = os.path.join(root, "src/buster/compiler")

# 1. Include c_wavefront_strip_probe.h and call wf_strip_init_once() in c_wavefront.c
patch_file(os.path.join(comp, "c_wavefront.c"), [
    ("include strip probe header",
     '#include "buster/compiler/c_wavefront_lex.c"',
     '#include "buster/compiler/c_wavefront_strip_probe.h"\n#include "buster/compiler/c_wavefront_lex.c"'),
    ("init strip table in wf_engine_init",
     "    return wf_engine_init_ex(eng, slab_bytes, 0u);",
     "#ifdef BUSTER_STRIP_PROBE\n    wf_strip_init_once();\n#endif\n    return wf_engine_init_ex(eng, slab_bytes, 0u);"),
])

# 2. Hook wf_lex_tile_core in c_wavefront_lex.c
patch_file(os.path.join(comp, "c_wavefront_lex.c"), [
    ("bind strip cursor on entry",
     "    uint32_t sp_lit_off = 0u;\n    uint32_t sp_lit_aux = 0u;\n\n    while (pos < len && count < limit)\n    {",
     """    uint32_t sp_lit_off = 0u;
    uint32_t sp_lit_aux = 0u;
#ifdef BUSTER_STRIP_PROBE
    WfStripCursor scur;
    wf_strip_cursor_bind(&scur, eng, pos);
#endif

    while (pos < len && count < limit)
    {
#ifdef BUSTER_STRIP_PROBE
        uint32_t step_bytes = 64u;
        if (__builtin_expect(pos + 64u > scur.next_s, 0))
        {
            if (pos > scur.next_s)
            {
                wf_strip_cursor_advance(&scur, pos);
            }
            if (pos == scur.next_s)
            {
                if (prev_len != 0u)
                {
                    out_len[count - 1u] = (uint8_t)prev_len;
                    prev_len = 0u;
                }
                if (count + 2u > limit)
                {
                    break;
                }
                out_kind[count] = WF_TOK_LBRACE;
                out_len[count] = 1u;
                out_data[count] = (uint32_t)scur.next_s;
                out_kind[count + 1u] = WF_TOK_RBRACE;
                out_len[count + 1u] = 1u;
                out_data[count + 1u] = (uint32_t)scur.next_e;
                count += 2u;
                g_wf_strip.total_skips_fired += 1u;
                g_wf_strip.total_bytes_skipped += (scur.next_e - scur.next_s + 1u);
                pos = scur.next_e + 1u;
                wf_strip_cursor_advance(&scur, pos);
                continue;
            }
            if (pos < scur.next_s && pos + 64u > scur.next_s)
            {
                step_bytes = (uint32_t)(scur.next_s - pos);
            }
        }
#endif"""),
    ("mask boundary block before skip_start",
     "        uint64_t hi_mask = (uint64_t)_mm512_movepi8_mask(cls);\n\n        uint64_t skip_m = ~UINT64_C(0);",
     """        uint64_t hi_mask = (uint64_t)_mm512_movepi8_mask(cls);
#ifdef BUSTER_STRIP_PROBE
        uint64_t keep_d = ~UINT64_C(0);
        if (__builtin_expect(step_bytes < 64u, 0))
        {
            keep_d = (UINT64_C(1) << step_bytes) - 1u;
            ws |= ~keep_d;
            word &= keep_d;
            hi_mask &= keep_d;
        }
#endif

        uint64_t skip_m = ~UINT64_C(0);"""),
    ("mask emit_op_mask on boundary block",
     "        uint64_t emit_mask = skip_m;\n        uint64_t emit_op_mask = ~UINT64_C(0);",
     """        uint64_t emit_mask = skip_m;
#ifdef BUSTER_STRIP_PROBE
        uint64_t emit_op_mask = step_bytes < 64u ? (keep_d >> 1) : ~UINT64_C(0);
#else
        uint64_t emit_op_mask = ~UINT64_C(0);
#endif"""),
    ("mask comment slash/star on boundary block",
     "            const uint64_t slash = _mm512_cmpeq_epi8_mask(v, _mm512_set1_epi8('/'));\n            const uint64_t star = _mm512_cmpeq_epi8_mask(v, _mm512_set1_epi8('*'));",
     """#ifdef BUSTER_STRIP_PROBE
            const uint64_t slash = _mm512_cmpeq_epi8_mask(v, _mm512_set1_epi8('/')) & keep_d;
            const uint64_t star = _mm512_cmpeq_epi8_mask(v, _mm512_set1_epi8('*')) & keep_d;
#else
            const uint64_t slash = _mm512_cmpeq_epi8_mask(v, _mm512_set1_epi8('/'));
            const uint64_t star = _mm512_cmpeq_epi8_mask(v, _mm512_set1_epi8('*'));
#endif"""),
    ("rebind after wf_handle_directive #1",
     "                    pos = wf_handle_directive(eng, pos + sp);\n                    count = tile->count;\n                    len = (uint64_t)eng->cur_src_end;",
     "                    pos = wf_handle_directive(eng, pos + sp);\n                    count = tile->count;\n                    len = (uint64_t)eng->cur_src_end;\n#ifdef BUSTER_STRIP_PROBE\n                    wf_strip_cursor_bind(&scur, eng, pos);\n#endif"),
    ("advance by step_bytes",
     "                prev_len = (uint32_t)__builtin_clzll(~word);\n                pos += 64u;\n                continue;",
     """                prev_len = (uint32_t)__builtin_clzll(~word);
#ifdef BUSTER_STRIP_PROBE
                pos += step_bytes;
#else
                pos += 64u;
#endif
                continue;"""),
    ("rebind after wf_handle_directive #2",
     "                    pos = wf_handle_directive(eng, pos);\n                    count = tile->count;\n                    len = (uint64_t)eng->cur_src_end;",
     "                    pos = wf_handle_directive(eng, pos);\n                    count = tile->count;\n                    len = (uint64_t)eng->cur_src_end;\n#ifdef BUSTER_STRIP_PROBE\n                    wf_strip_cursor_bind(&scur, eng, pos);\n#endif"),
    ("rebind after wf_consume_special_rare",
     "                pos = wf_consume_special_rare(eng, pos);\n                count = tile->count;\n                len = (uint64_t)eng->cur_src_end;",
     "                pos = wf_consume_special_rare(eng, pos);\n                count = tile->count;\n                len = (uint64_t)eng->cur_src_end;\n#ifdef BUSTER_STRIP_PROBE\n                wf_strip_cursor_bind(&scur, eng, pos);\n#endif"),
])

# 3. Optional WF_STRIP_LOG diagnostic in wf_driver.c before _exit(0)
patch_file(os.path.join(root, "tools/wavefront/wf_driver.c"), [
    ("log strip stats before _exit",
     "                                                                        fflush(stdout);\n                                                                        _exit(0);",
     """                                                                        fflush(stdout);
#ifdef BUSTER_STRIP_PROBE
                                                                        if (getenv("WF_STRIP_LOG") != NULL)
                                                                        {
                                                                            fprintf(stderr, "[strip-probe] files=%u spans=%u fired=%llu bytes_skipped=%llu\\n",
                                                                                    g_wf_strip.file_cnt, g_wf_strip.span_cnt,
                                                                                    (unsigned long long)g_wf_strip.total_skips_fired,
                                                                                    (unsigned long long)g_wf_strip.total_bytes_skipped);
                                                                        }
#endif
                                                                        _exit(0);"""),
])
print("STRIP PATCH APPLIED CLEANLY")
