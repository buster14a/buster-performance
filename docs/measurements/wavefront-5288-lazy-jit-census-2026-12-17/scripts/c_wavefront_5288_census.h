// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Disposable pre-build census probe for buster#5288 (never committed to buster).
#ifndef BUSTER_C_WAVEFRONT_5288_CENSUS_H
#define BUSTER_C_WAVEFRONT_5288_CENSUS_H

#if defined(BUSTER_WF_5288_META) || defined(BUSTER_WF_5288_EXEC)

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define WF_5288_MAX_UNIT_FNS 16384u
#define WF_5288_MAX_GLOBAL_FNS 65536u

typedef struct Wf5288FnRec Wf5288FnRec;
struct Wf5288FnRec
{
    uint32_t gid;
    uint32_t tu_fn_idx;
    uint32_t sym_idx;
    uint32_t body_tokens;
    uint32_t mops;
    uint32_t text_bytes;
    uint32_t tile_batch_id;
    uint64_t func_body_rdtsc;
    uint64_t tile_enc_rdtsc;
    uint64_t direct_enc_rdtsc;
    uint8_t is_static;
    uint8_t is_deferred;
    uint8_t addr_taken;
    uint8_t pad0;
    char name[192];
};

static Wf5288FnRec g_wf5288_fns[WF_5288_MAX_UNIT_FNS];
static uint64_t g_wf5288_acc_body[WF_5288_MAX_UNIT_FNS];
static uint64_t g_wf5288_acc_tenc[WF_5288_MAX_UNIT_FNS];
static uint64_t g_wf5288_acc_denc[WF_5288_MAX_UNIT_FNS];
static uint32_t g_wf5288_fn_count = 0u;
static uint32_t g_wf5288_batch_start = 0u;
static uint32_t g_wf5288_tile_batch_id = 0u;
static uint32_t g_wf5288_gid_loaded = 0u;
static uint32_t g_wf5288_next_gid = 0u;
static uint32_t g_wf5288_unit_base_gid = 0u;
static uint32_t g_wf5288_suppress = 0u;
static uint32_t g_wf5288_acc_reps = 0u;
static uint32_t g_wf5288_acc_cur = 0u;
static uint64_t g_wf5288_rdtscp_overhead = 0u;

static uint32_t g_wf5288_enc_depth = 0u;
static uint64_t g_wf5288_enc_t0 = 0u;
static uint64_t g_wf5288_enc_rdtsc_total = 0u;
static uint64_t g_wf5288_enc_rdtsc_batch_base = 0u;
static uint64_t g_wf5288_fn_t0 = 0u;
static uint64_t g_wf5288_fn_enc0 = 0u;
static uint64_t g_wf5288_fn_mops0 = 0u;
static uint32_t g_wf5288_cur_fn_slot = 0u;
static char g_wf5288_unit_name[256] = "unknown";

static inline uint64_t wf_5288_rdtscp(void)
{
    uint32_t lo = 0u;
    uint32_t hi = 0u;
    uint32_t aux = 0u;
    __asm__ volatile("rdtscp" : "=a"(lo), "=d"(hi), "=c"(aux) : : "memory");
    return ((uint64_t)hi << 32) | (uint64_t)lo;
}

static void wf_5288_ensure_gid_loaded(void)
{
    if (g_wf5288_gid_loaded == 0u)
    {
        g_wf5288_gid_loaded = 1u;
        const char* const gpath = getenv("WF_5288_GID_FILE");
        if (gpath != NULL && gpath[0] != '\0')
        {
            FILE* const fp = fopen(gpath, "rb");
            if (fp != NULL)
            {
                unsigned long v = 0ul;
                if (fscanf(fp, "%lu", &v) == 1)
                {
                    g_wf5288_next_gid = (uint32_t)v;
                }
                fclose(fp);
            }
        }
        uint64_t best = UINT64_MAX;
        for (uint32_t i = 0u; i < 256u; i += 1u)
        {
            const uint64_t a = wf_5288_rdtscp();
            const uint64_t b = wf_5288_rdtscp();
            const uint64_t d = b - a;
            if (d < best)
            {
                best = d;
            }
        }
        g_wf5288_rdtscp_overhead = best;
    }
}

static void wf_5288_save_gid(void)
{
    const char* const gpath = getenv("WF_5288_GID_FILE");
    if (gpath != NULL && gpath[0] != '\0')
    {
        FILE* const fp = fopen(gpath, "wb");
        if (fp != NULL)
        {
            fprintf(fp, "%u\n", g_wf5288_next_gid);
            fclose(fp);
        }
    }
}

static void wf_5288_unit_begin(const char* path)
{
    wf_5288_ensure_gid_loaded();
    const char* base = path != NULL ? strrchr(path, '/') : NULL;
    base = base != NULL ? (base + 1) : (path != NULL ? path : "unknown");
    snprintf(g_wf5288_unit_name, sizeof(g_wf5288_unit_name), "%s", base);
    if (g_wf5288_acc_cur == 0u)
    {
        g_wf5288_unit_base_gid = g_wf5288_next_gid;
    }
    else
    {
        g_wf5288_next_gid = g_wf5288_unit_base_gid;
    }
    g_wf5288_fn_count = 0u;
    g_wf5288_batch_start = 0u;
    g_wf5288_tile_batch_id = 0u;
    g_wf5288_enc_depth = 0u;
    g_wf5288_enc_rdtsc_total = 0u;
    g_wf5288_enc_rdtsc_batch_base = 0u;
}

static inline void wf_5288_enc_begin(void)
{
    if (g_wf5288_enc_depth == 0u)
    {
        g_wf5288_enc_t0 = wf_5288_rdtscp();
    }
    g_wf5288_enc_depth += 1u;
}

static inline void wf_5288_enc_end(void)
{
    if (g_wf5288_enc_depth > 0u)
    {
        g_wf5288_enc_depth -= 1u;
        if (g_wf5288_enc_depth == 0u)
        {
            const uint64_t t1 = wf_5288_rdtscp();
            g_wf5288_enc_rdtsc_total += (t1 - g_wf5288_enc_t0);
        }
    }
}

static uint32_t wf_5288_fn_begin(const WfEngine* eng, bool is_static, uint32_t body_start, uint32_t body_end)
{
    uint32_t gid = 0u;
    if (!eng->pre_capturing && g_wf5288_suppress == 0u)
    {
        wf_5288_ensure_gid_loaded();
        gid = g_wf5288_next_gid++;
        if (gid >= WF_5288_MAX_GLOBAL_FNS)
        {
            fprintf(stderr, "wf_5288: FATAL global fn count >= %u\n", WF_5288_MAX_GLOBAL_FNS);
            _exit(2);
        }
        if (g_wf5288_fn_count >= WF_5288_MAX_UNIT_FNS)
        {
            fprintf(stderr, "wf_5288: FATAL unit fn count >= %u\n", WF_5288_MAX_UNIT_FNS);
            _exit(2);
        }
        const uint32_t slot = g_wf5288_fn_count++;
        g_wf5288_cur_fn_slot = slot;
        Wf5288FnRec* const r = &g_wf5288_fns[slot];
        memset(r, 0, sizeof(*r));
        r->gid = gid;
        r->tu_fn_idx = slot;
        r->body_tokens = body_end > body_start ? (body_end - body_start) : 0u;
        r->is_static = is_static ? 1u : 0u;
        r->is_deferred = eng->emitting_deferred ? 1u : 0u;
        g_wf5288_fn_mops0 = eng->stats.total_mops + (uint64_t)eng->mop_count;
        g_wf5288_fn_enc0 = g_wf5288_enc_rdtsc_total;
        g_wf5288_fn_t0 = wf_5288_rdtscp();
    }
    return gid;
}

static void wf_5288_fn_end(const WfEngine* eng, uint32_t fn_id)
{
    if (!eng->pre_capturing && g_wf5288_suppress == 0u && g_wf5288_cur_fn_slot < g_wf5288_fn_count)
    {
        const uint64_t t1 = wf_5288_rdtscp();
        const uint64_t enc_delta = g_wf5288_enc_rdtsc_total - g_wf5288_fn_enc0;
        const uint64_t raw_delta = t1 - g_wf5288_fn_t0;
        Wf5288FnRec* const r = &g_wf5288_fns[g_wf5288_cur_fn_slot];
        r->func_body_rdtsc = raw_delta > enc_delta ? (raw_delta - enc_delta) : 0u;
        r->direct_enc_rdtsc = enc_delta;
        const uint64_t mops_now = eng->stats.total_mops + (uint64_t)eng->mop_count;
        r->mops = mops_now >= g_wf5288_fn_mops0 ? (uint32_t)(mops_now - g_wf5288_fn_mops0) : 0u;
        const uint32_t sym_idx = eng->ident_sym_idx[fn_id];
        r->sym_idx = sym_idx;

        const uint8_t* nm = NULL;
        uint32_t sl = 0u;
        if (sym_idx != 0u && sym_idx < eng->sym_count)
        {
            const uint32_t noff = eng->syms[sym_idx].name_off;
            if ((noff & BUSTER_WF_IDENT_SRC_BIT) != 0u)
            {
                const uint32_t id = noff & ~BUSTER_WF_IDENT_SRC_BIT;
                nm = wf_ident_ptr(eng, id);
                sl = (uint32_t)eng->ident_str_len[id];
            }
            else if (noff != 0u && (noff < eng->str_pool_used || noff >= eng->asm_str_top))
            {
                nm = eng->str_pool + noff;
                sl = (uint32_t)strlen((const char*)nm);
            }
        }
        if (nm == NULL && fn_id != 0u)
        {
            nm = wf_ident_ptr(eng, fn_id);
            sl = (uint32_t)eng->ident_str_len[fn_id];
        }
        if (nm != NULL)
        {
            const uint32_t cl = sl < (sizeof(r->name) - 1u) ? sl : (uint32_t)(sizeof(r->name) - 1u);
            memcpy(r->name, nm, cl);
            r->name[cl] = '\0';
        }
        else
        {
            snprintf(r->name, sizeof(r->name), "fn_%u", r->gid);
        }
    }
}

static void wf_5288_on_fn_fixup(uint32_t sym_idx, uint32_t text_bytes)
{
    if (g_wf5288_suppress == 0u)
    {
        for (uint32_t i = g_wf5288_batch_start; i < g_wf5288_fn_count; i += 1u)
        {
            if (g_wf5288_fns[i].sym_idx == sym_idx && g_wf5288_fns[i].text_bytes == 0u)
            {
                g_wf5288_fns[i].text_bytes = text_bytes;
                break;
            }
        }
    }
}

static void wf_5288_on_tile_flush_done(void)
{
    const uint64_t batch_enc = g_wf5288_enc_rdtsc_total - g_wf5288_enc_rdtsc_batch_base;
    g_wf5288_enc_rdtsc_batch_base = g_wf5288_enc_rdtsc_total;
    if (g_wf5288_suppress == 0u && g_wf5288_fn_count > g_wf5288_batch_start)
    {
        uint64_t batch_mops = 0u;
        for (uint32_t i = g_wf5288_batch_start; i < g_wf5288_fn_count; i += 1u)
        {
            batch_mops += (uint64_t)g_wf5288_fns[i].mops;
        }
        for (uint32_t i = g_wf5288_batch_start; i < g_wf5288_fn_count; i += 1u)
        {
            g_wf5288_fns[i].tile_batch_id = g_wf5288_tile_batch_id;
            g_wf5288_fns[i].tile_enc_rdtsc = batch_mops > 0u
                ? (batch_enc * (uint64_t)g_wf5288_fns[i].mops + batch_mops / 2u) / batch_mops
                : 0u;
        }
        g_wf5288_batch_start = g_wf5288_fn_count;
        g_wf5288_tile_batch_id += 1u;
    }
}

static void wf_5288_on_unit_elf_done(const WfEngine* eng)
{
    if (!eng->pre_capturing && g_wf5288_suppress == 0u)
    {
        if (g_wf5288_acc_reps > 1u)
        {
            if (g_wf5288_acc_cur == 0u)
            {
                for (uint32_t i = 0u; i < g_wf5288_fn_count; i += 1u)
                {
                    g_wf5288_acc_body[i] = g_wf5288_fns[i].func_body_rdtsc;
                    g_wf5288_acc_tenc[i] = g_wf5288_fns[i].tile_enc_rdtsc;
                    g_wf5288_acc_denc[i] = g_wf5288_fns[i].direct_enc_rdtsc;
                }
            }
            else
            {
                for (uint32_t i = 0u; i < g_wf5288_fn_count; i += 1u)
                {
                    g_wf5288_acc_body[i] += g_wf5288_fns[i].func_body_rdtsc;
                    g_wf5288_acc_tenc[i] += g_wf5288_fns[i].tile_enc_rdtsc;
                    g_wf5288_acc_denc[i] += g_wf5288_fns[i].direct_enc_rdtsc;
                }
            }
            if (g_wf5288_acc_cur + 1u < g_wf5288_acc_reps)
            {
                g_wf5288_fn_count = 0u;
                g_wf5288_batch_start = 0u;
                g_wf5288_enc_rdtsc_total = 0u;
                g_wf5288_enc_rdtsc_batch_base = 0u;
                return;
            }
            for (uint32_t i = 0u; i < g_wf5288_fn_count; i += 1u)
            {
                g_wf5288_fns[i].func_body_rdtsc = (g_wf5288_acc_body[i] + g_wf5288_acc_reps / 2u) / g_wf5288_acc_reps;
                g_wf5288_fns[i].tile_enc_rdtsc = (g_wf5288_acc_tenc[i] + g_wf5288_acc_reps / 2u) / g_wf5288_acc_reps;
                g_wf5288_fns[i].direct_enc_rdtsc = (g_wf5288_acc_denc[i] + g_wf5288_acc_reps / 2u) / g_wf5288_acc_reps;
            }
        }

        static uint8_t sym_at[65536];
        const uint32_t slim = eng->sym_count < 65536u ? eng->sym_count : 65536u;
        memset(sym_at, 0, slim);
        for (uint32_t i = 0u; i < eng->data_reloc_count; i += 1u)
        {
            const uint32_t si = eng->data_relocs[i].sym_idx;
            if ((si & UINT32_C(0x80000000)) == 0u && si < slim)
            {
                sym_at[si] = 1u;
            }
        }
        for (uint32_t i = 0u; i < eng->reloc_count; i += 1u)
        {
            const uint32_t si = eng->relocs[i].sym_idx;
            if ((si & UINT32_C(0x80000000)) == 0u && si < slim && eng->relocs[i].type != R_X86_64_PLT32)
            {
                sym_at[si] = 1u;
            }
        }
        uint64_t sum_text = 0u;
        uint64_t sum_body = 0u;
        uint64_t sum_tenc = 0u;
        for (uint32_t i = 0u; i < g_wf5288_fn_count; i += 1u)
        {
            Wf5288FnRec* const r = &g_wf5288_fns[i];
            if (r->sym_idx < slim)
            {
                r->addr_taken = sym_at[r->sym_idx];
                if (r->text_bytes == 0u && r->sym_idx < eng->sym_count)
                {
                    r->text_bytes = eng->syms[r->sym_idx].size;
                }
            }
            sum_text += r->text_bytes;
            sum_body += r->func_body_rdtsc;
            sum_tenc += r->tile_enc_rdtsc;
        }

        uint32_t pruned_fns = 0u;
        uint64_t pruned_toks = 0u;
        const WfDeferredInline* const inl_defs = (const WfDeferredInline*)eng->inl_defs;
        for (uint32_t i = 0u; i < eng->inl_def_count && inl_defs != NULL; i += 1u)
        {
            if (!inl_defs[i].emitted)
            {
                pruned_fns += 1u;
                pruned_toks += inl_defs[i].tok_count;
            }
        }

#if defined(BUSTER_WF_5288_META)
        const char* const out_path = getenv("WF_5288_META_OUT");
#else
        const char* const out_path = getenv("WF_5288_EXEC_MAP_OUT");
#endif
        if (out_path != NULL && out_path[0] != '\0')
        {
            FILE* const fp = fopen(out_path, "ab");
            if (fp != NULL)
            {
                for (uint32_t i = 0u; i < g_wf5288_fn_count; i += 1u)
                {
                    const Wf5288FnRec* const r = &g_wf5288_fns[i];
                    fprintf(fp, "%u\t%s\t%u\t%s\t%u\t%u\t%u\t%u\t%u\t%u\t%llu\t%llu\t%llu\n",
                            r->gid, g_wf5288_unit_name, r->tu_fn_idx, r->name,
                            (unsigned)r->is_static, (unsigned)r->is_deferred, (unsigned)r->addr_taken,
                            r->body_tokens, r->mops, r->text_bytes,
                            (unsigned long long)r->func_body_rdtsc,
                            (unsigned long long)r->tile_enc_rdtsc,
                            (unsigned long long)r->direct_enc_rdtsc);
                }
                fclose(fp);
            }
        }
        const char* const unit_path = getenv("WF_5288_UNIT_OUT");
        if (unit_path != NULL && unit_path[0] != '\0')
        {
            FILE* const fp = fopen(unit_path, "ab");
            if (fp != NULL)
            {
                fprintf(fp, "%s\t%u\t%u\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\n",
                        g_wf5288_unit_name, g_wf5288_fn_count, pruned_fns,
                        (unsigned long long)pruned_toks,
                        (unsigned long long)eng->text_used,
                        (unsigned long long)sum_text,
                        (unsigned long long)sum_body,
                        (unsigned long long)sum_tenc,
                        (unsigned long long)g_wf5288_rdtscp_overhead);
                fclose(fp);
            }
        }
        wf_5288_save_gid();
        g_wf5288_fn_count = 0u;
        g_wf5288_batch_start = 0u;
        g_wf5288_enc_rdtsc_total = 0u;
        g_wf5288_enc_rdtsc_batch_base = 0u;
    }
}

#endif
#endif
