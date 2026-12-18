#!/usr/bin/env python3
"""Generate disposable instrumented src_b for #5244 Part 2 (lazy per-function wf_structure_tile census)."""
import os, shutil, sys

src_root = sys.argv[1]
dst_root = sys.argv[2]
if os.path.exists(dst_root):
    shutil.rmtree(dst_root)
shutil.copytree(src_root, dst_root)

probe_h = r'''#ifndef BUSTER_WF_PROBE_B_H
#define BUSTER_WF_PROBE_B_H

typedef struct {
    // wf_structure_tile calls by site: 0=main tile (3985), 1=20570 (!far_store or params_lazy), 2=20612 (far_store body)
    uint64_t calls_tile;
    uint64_t toks_tile;
    uint64_t consumed_tile;
    uint64_t tail_calls_tile;

    uint64_t calls_20570_params;
    uint64_t toks_20570_params;
    uint64_t tail_calls_20570_params;

    uint64_t calls_20570_near;
    uint64_t toks_20570_near;
    uint64_t tail_calls_20570_near;

    uint64_t calls_20612_far;
    uint64_t toks_20612_far;
    uint64_t tail_calls_20612_far;

    // Function lowering counts
    uint64_t imm_funcs;
    uint64_t imm_body_toks;
    uint64_t def_stored_funcs;
    uint64_t def_stored_toks;
    uint64_t def_emitted_funcs;
    uint64_t def_emitted_toks;
    uint64_t def_unemitted_funcs;
    uint64_t def_unemitted_toks;

    // Buckets for emitted deferred function body tokens: <=16, <=32, <=64, <=128, <=256, <=512, >512
    uint64_t def_emitted_buckets[7];
    // Buckets for ALL emitted functions (imm + def_emitted)
    uint64_t all_emitted_buckets[7];
    uint64_t all_emitted_mod64_nz;

    // Array of emitted function body lengths for exact median/p90 (capped at 65536)
    uint32_t def_em_lens[65536];
    uint32_t def_em_len_n;
    uint32_t all_em_lens[65536];
    uint32_t all_em_len_n;

    uint32_t cur_site; // 0=tile, 1=20570_params, 2=20570_near, 3=20612_far
    uint64_t unity_units;
    uint64_t total_units;
} WfProbeB;

static WfProbeB g_b;

static inline uint32_t b_bucket(uint32_t n) {
    if (n <= 16u) return 0u;
    if (n <= 32u) return 1u;
    if (n <= 64u) return 2u;
    if (n <= 128u) return 3u;
    if (n <= 256u) return 4u;
    if (n <= 512u) return 5u;
    return 6u;
}

static inline void b_note_struct(uint32_t site, uint32_t count) {
    g_b.cur_site = site;
    const bool has_tail = ((count & 63u) != 0u);
    if (site == 0u) {
        g_b.calls_tile += 1u;
        g_b.toks_tile += count;
        if (has_tail) g_b.tail_calls_tile += 1u;
    } else if (site == 1u) {
        g_b.calls_20570_params += 1u;
        g_b.toks_20570_params += count;
        if (has_tail) g_b.tail_calls_20570_params += 1u;
    } else if (site == 2u) {
        g_b.calls_20570_near += 1u;
        g_b.toks_20570_near += count;
        if (has_tail) g_b.tail_calls_20570_near += 1u;
    } else if (site == 3u) {
        g_b.calls_20612_far += 1u;
        g_b.toks_20612_far += count;
        if (has_tail) g_b.tail_calls_20612_far += 1u;
    }
}

static inline void b_note_lower_fn(bool emitting_deferred, uint32_t tok_count) {
    if (!emitting_deferred) {
        g_b.imm_funcs += 1u;
        g_b.imm_body_toks += tok_count;
    }
    g_b.all_emitted_buckets[b_bucket(tok_count)] += 1u;
    if ((tok_count & 63u) != 0u) g_b.all_emitted_mod64_nz += 1u;
    if (g_b.all_em_len_n < 65536u) g_b.all_em_lens[g_b.all_em_len_n++] = tok_count;
}

static int b_cmp_u32(const void* a, const void* b) {
    const uint32_t x = *(const uint32_t*)a, y = *(const uint32_t*)b;
    return (x > y) - (x < y);
}

static inline void b_print_report(void) {
    wf_libc_need();
    uint32_t def_med = 0u, def_p90 = 0u, def_max = 0u;
    if (g_b.def_em_len_n > 0u) {
        qsort(g_b.def_em_lens, g_b.def_em_len_n, sizeof(uint32_t), b_cmp_u32);
        def_med = g_b.def_em_lens[g_b.def_em_len_n / 2u];
        def_p90 = g_b.def_em_lens[(uint32_t)((uint64_t)g_b.def_em_len_n * 90u / 100u)];
        def_max = g_b.def_em_lens[g_b.def_em_len_n - 1u];
    }
    uint32_t all_med = 0u, all_p90 = 0u, all_max = 0u;
    if (g_b.all_em_len_n > 0u) {
        qsort(g_b.all_em_lens, g_b.all_em_len_n, sizeof(uint32_t), b_cmp_u32);
        all_med = g_b.all_em_lens[g_b.all_em_len_n / 2u];
        all_p90 = g_b.all_em_lens[(uint32_t)((uint64_t)g_b.all_em_len_n * 90u / 100u)];
        all_max = g_b.all_em_lens[g_b.all_em_len_n - 1u];
    }
    fprintf(stderr,
        "B_PROBE"
        " units=%llu unity_units=%llu"
        " calls_tile=%llu toks_tile=%llu consumed_tile=%llu tail_tile=%llu"
        " calls_20570_params=%llu toks_20570_params=%llu tail_20570_params=%llu"
        " calls_20570_near=%llu toks_20570_near=%llu tail_20570_near=%llu"
        " calls_20612_far=%llu toks_20612_far=%llu tail_20612_far=%llu"
        " imm_funcs=%llu imm_body_toks=%llu"
        " def_stored_funcs=%llu def_stored_toks=%llu"
        " def_emitted_funcs=%llu def_emitted_toks=%llu"
        " def_unemitted_funcs=%llu def_unemitted_toks=%llu"
        " def_med=%u def_p90=%u def_max=%u"
        " all_med=%u all_p90=%u all_max=%u all_mod64_nz=%llu"
        " def_bkt=%llu,%llu,%llu,%llu,%llu,%llu,%llu"
        " all_bkt=%llu,%llu,%llu,%llu,%llu,%llu,%llu\n",
        (unsigned long long)g_b.total_units, (unsigned long long)g_b.unity_units,
        (unsigned long long)g_b.calls_tile, (unsigned long long)g_b.toks_tile,
        (unsigned long long)g_b.consumed_tile, (unsigned long long)g_b.tail_calls_tile,
        (unsigned long long)g_b.calls_20570_params, (unsigned long long)g_b.toks_20570_params, (unsigned long long)g_b.tail_calls_20570_params,
        (unsigned long long)g_b.calls_20570_near, (unsigned long long)g_b.toks_20570_near, (unsigned long long)g_b.tail_calls_20570_near,
        (unsigned long long)g_b.calls_20612_far, (unsigned long long)g_b.toks_20612_far, (unsigned long long)g_b.tail_calls_20612_far,
        (unsigned long long)g_b.imm_funcs, (unsigned long long)g_b.imm_body_toks,
        (unsigned long long)g_b.def_stored_funcs, (unsigned long long)g_b.def_stored_toks,
        (unsigned long long)g_b.def_emitted_funcs, (unsigned long long)g_b.def_emitted_toks,
        (unsigned long long)g_b.def_unemitted_funcs, (unsigned long long)g_b.def_unemitted_toks,
        def_med, def_p90, def_max,
        all_med, all_p90, all_max, (unsigned long long)g_b.all_emitted_mod64_nz,
        (unsigned long long)g_b.def_emitted_buckets[0], (unsigned long long)g_b.def_emitted_buckets[1],
        (unsigned long long)g_b.def_emitted_buckets[2], (unsigned long long)g_b.def_emitted_buckets[3],
        (unsigned long long)g_b.def_emitted_buckets[4], (unsigned long long)g_b.def_emitted_buckets[5],
        (unsigned long long)g_b.def_emitted_buckets[6],
        (unsigned long long)g_b.all_emitted_buckets[0], (unsigned long long)g_b.all_emitted_buckets[1],
        (unsigned long long)g_b.all_emitted_buckets[2], (unsigned long long)g_b.all_emitted_buckets[3],
        (unsigned long long)g_b.all_emitted_buckets[4], (unsigned long long)g_b.all_emitted_buckets[5],
        (unsigned long long)g_b.all_emitted_buckets[6]);
}

#endif
'''
open(os.path.join(dst_root, "src/buster/compiler/wf_probe_b.h"), "w").write(probe_h)

# Patch c_wavefront_lower.c
low_p = os.path.join(dst_root, "src/buster/compiler/c_wavefront_lower.c")
s = open(low_p).read()

# Include header before wf_structure_tile
old_st = "BUSTER_WF_HOT_FE\nstatic void wf_structure_tile(WfEngine* eng)"
new_st = "#include \"wf_probe_b.h\"\n\nBUSTER_WF_HOT_FE\nstatic void wf_structure_tile(WfEngine* eng)"
assert old_st in s, "old_st not found"
s = s.replace(old_st, new_st, 1)

# Hook wf_lower_function
old_lf = "    const uint32_t body_len = body_end - body_start;"
new_lf = "    const uint32_t body_len = body_end - body_start;\n    b_note_lower_fn(eng->emitting_deferred, body_len + 1u);"
assert old_lf in s, "old_lf not found"
s = s.replace(old_lf, new_lf, 1)

# Hook 20570 and 20612 in wf_emit_referenced_inlines_cold
old_20570 = """                    eng->carry_brace = 0u;
                    eng->carry_paren = 0u;
                    wf_structure_tile(eng);
                }
                if (d->params_lazy)"""
new_20570 = """                    eng->carry_brace = 0u;
                    eng->carry_paren = 0u;
                    b_note_struct(far_store ? 1u : 2u, own_count);
                    wf_structure_tile(eng);
                }
                if (d->params_lazy)"""
assert old_20570 in s, "old_20570 not found"
s = s.replace(old_20570, new_20570, 1)

old_20612 = """                    eng->carry_brace = 0u;
                    eng->carry_paren = 0u;
                    wf_structure_tile(eng);
                }
                eng->decl_is_weak = false;"""
new_20612 = """                    eng->carry_brace = 0u;
                    eng->carry_paren = 0u;
                    b_note_struct(3u, d->tok_count);
                    wf_structure_tile(eng);
                }
                eng->decl_is_weak = false;"""
assert old_20612 in s, "old_20612 not found"
s = s.replace(old_20612, new_20612, 1)

open(low_p, "w").write(s)

# Patch c_wavefront.c: main tile call at 3985, consumed tracking, and TU-end deferred accounting
wf_p = os.path.join(dst_root, "src/buster/compiler/c_wavefront.c")
sw = open(wf_p).read()

old_3985 = """        eng->carry_brace = 0u;
        eng->carry_paren = 0u;
        wf_structure_tile(eng);
        const uint64_t t3 = timed ? wf_now_ns() : 0u;
        wf_perf_pop(eng, ps_st);
        const uint32_t consumed = wf_lower_tile(eng, true_eof && !has_defer);"""

new_3985 = """        eng->carry_brace = 0u;
        eng->carry_paren = 0u;
        b_note_struct(0u, lower_end);
        wf_structure_tile(eng);
        const uint64_t t3 = timed ? wf_now_ns() : 0u;
        wf_perf_pop(eng, ps_st);
        const uint32_t consumed = wf_lower_tile(eng, true_eof && !has_defer);
        g_b.consumed_tile += consumed;"""
assert old_3985 in sw, "old_3985 not found"
sw = sw.replace(old_3985, new_3985, 1)

old_end = """    if (!eng->failed && eng->inl_def_count > 0u)
    {
        const uint64_t ti0 = timed ? wf_now_ns() : 0u;
        wf_emit_referenced_inlines_cold(eng);
        if (timed)
        {
            eng->stats.lower_ns += wf_now_ns() - ti0;
        }
    }"""

new_end = """    if (!eng->failed && eng->inl_def_count > 0u)
    {
        const uint64_t ti0 = timed ? wf_now_ns() : 0u;
        wf_emit_referenced_inlines_cold(eng);
        if (timed)
        {
            eng->stats.lower_ns += wf_now_ns() - ti0;
        }
    }
    if (!eng->failed)
    {
        g_b.total_units += 1u;
        if (eng->lazy_static_fns) g_b.unity_units += 1u;
        const WfDeferredInline* const bdefs = (const WfDeferredInline*)eng->inl_defs;
        if (bdefs != NULL)
        {
            for (uint32_t di = 0u; di < eng->inl_def_count; di += 1u)
            {
                const uint32_t tc = bdefs[di].tok_count;
                g_b.def_stored_funcs += 1u;
                g_b.def_stored_toks += tc;
                if (bdefs[di].emitted)
                {
                    g_b.def_emitted_funcs += 1u;
                    g_b.def_emitted_toks += tc;
                    g_b.def_emitted_buckets[b_bucket(tc)] += 1u;
                    if (g_b.def_em_len_n < 65536u) g_b.def_em_lens[g_b.def_em_len_n++] = tc;
                }
                else
                {
                    g_b.def_unemitted_funcs += 1u;
                    g_b.def_unemitted_toks += tc;
                }
            }
        }
    }"""
assert old_end in sw, "old_end not found"
sw = sw.replace(old_end, new_end, 1)
open(wf_p, "w").write(sw)

# Patch wf_cc.c to print report
cc_p = os.path.join(dst_root, "tools/wavefront/wf_cc.c")
scc = open(cc_p).read()
scc = scc.replace("                    _exit(0);\n", "                    b_print_report();\n                    _exit(0);\n", 1)
open(cc_p, "w").write(scc)
print("src_b generated OK")
