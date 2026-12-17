// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Disposable pre-build census probe for #5213 and #5229 (measurement-only, zero .o change).
#ifdef BUSTER_CENSUS_PROBE_DECL
#ifndef BUSTER_WF_CENSUS_PROBE_DECL_H
#define BUSTER_WF_CENSUS_PROBE_DECL_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>

static inline uint64_t wf_cp_rdtscp(void)
{
    uint32_t lo = 0u;
    uint32_t hi = 0u;
    uint32_t aux = 0u;
    __asm__ __volatile__("rdtscp" : "=a"(lo), "=d"(hi), "=c"(aux));
    return ((uint64_t)hi << 32) | (uint64_t)lo;
}

typedef struct WfCpDir WfCpDir;
struct WfCpDir
{
    uint32_t pos;
    uint8_t dkind; // 1=define, 2=undef, 3=include, 4=if/ifdef/ifndef, 5=elif/else/endif, 6=pragma, 7=other
};

typedef struct WfCpMacExp WfCpMacExp;
struct WfCpMacExp
{
    uint32_t src_off;
    uint32_t out_toks;
    int16_t brace_delta;
    uint8_t flags; // bit0=__COUNTER__, bit1=unbal_brace
};

typedef struct WfCpFn WfCpFn;
struct WfCpFn
{
    uint32_t fn_idx;
    uint32_t name_id;
    char name[160];
    uint8_t is_static;
    uint8_t is_inline;
    uint8_t is_weak;
    uint8_t is_keep_decl;
    uint8_t is_keep_final;
    uint8_t has_alias;
    uint8_t brace_from_macro;
    uint8_t same_file;
    uint8_t in_include;
    uint8_t file_is_hdr;
    uint8_t warp_ok;
    uint8_t raw_has_hash;
    uint8_t raw_has_line_hash;
    uint8_t raw_has_unbal_mac;
    uint8_t raw_has_counter;
    uint8_t raw_has_pragma_op;
    uint8_t raw_has_digraph;
    uint8_t raw_has_splice;
    uint8_t was_deferred;
    uint8_t was_lowered;
    uint8_t mac_gen_changed;
    uint8_t elf_bind;
    uint32_t body_exp_toks;
    uint32_t raw_start;
    uint32_t raw_end;
    uint32_t raw_bytes;
    uint32_t file_rel_start;
    uint32_t file_rel_end;
    char file_path[256];
    uint32_t n_dir_define;
    uint32_t n_dir_undef;
    uint32_t n_dir_include;
    uint32_t n_dir_if;
    uint32_t n_dir_other;
    uint32_t raw_tok_cnt;
    uint32_t raw_ident_cnt;
    uint32_t raw_active_obj_macs;
    uint32_t raw_active_fn_macs_call;
    uint32_t raw_active_fn_macs_nocall;
    uint32_t actual_mac_exps;
    uint32_t def_mac_gen;
    uint32_t sym_idx;
    uint32_t text_off;
    uint32_t text_size;
    uint64_t defer_tsc;
    uint64_t inl_store_tsc;
    uint64_t lower_tsc;
    uint64_t fn_mops;
};

typedef struct WfCpDataRelOwner WfCpDataRelOwner;
struct WfCpDataRelOwner
{
    uint32_t drel_idx;
    uint32_t fn_idx;
};

typedef struct WfCensusProbe WfCensusProbe;
struct WfCensusProbe
{
    FILE* out_fp;
    FILE* body_fp;
    bool initialized;
    bool dump_enabled;
    char cur_tu_path[512];
    uint32_t tu_seq;
    bool preamble_restored;

    uint64_t total_lexed_bytes;
    uint64_t total_skipped_if_bytes;
    uint64_t total_raw_toks;
    uint64_t total_intern_toks;
    uint64_t total_intern_idents;
    uint64_t total_exp_toks;
    uint64_t total_mac_exps;

    uint64_t tsc_lex;
    uint64_t tsc_intern;
    uint64_t tsc_pp;
    uint64_t tsc_struct;
    uint64_t tsc_file_scope;
    uint64_t tsc_func_body;
    uint64_t tsc_encode;
    uint64_t encode_tsc_running;
    uint64_t inl_store_tsc_total;
    uint64_t defer_cold_tsc_total;

    WfCpDir* dirs;
    uint32_t dir_count;
    uint32_t dir_cap;
    uint32_t last_dir_pos;

    WfCpMacExp* mac_exps;
    uint32_t mac_exp_count;
    uint32_t mac_exp_cap;

    WfCpFn* fns;
    uint32_t fn_count;
    uint32_t fn_cap;

    uint32_t cur_def_fn_idx;
    uint32_t cur_lowering_fn_idx;

    WfCpDataRelOwner* drel_owners;
    uint32_t drel_owner_count;
    uint32_t drel_owner_cap;

    uint32_t raw_tok_off[BUSTER_WF_TILE_MAX + BUSTER_WF_TILE_PAD];
};

static WfCensusProbe g_wf_cp;

static void wf_cp_init_once(WfEngine* eng)
{
    WfCensusProbe* const cp = &g_wf_cp;
    if (!cp->initialized)
    {
        cp->initialized = true;
        const char* const out_path = getenv("WF_CENSUS_OUT");
        if (out_path != NULL && out_path[0] != '\0')
        {
            cp->out_fp = fopen(out_path, "w");
            cp->dump_enabled = (cp->out_fp != NULL);
        }
        const char* const body_path = getenv("WF_DUMP_BODIES");
        if (body_path != NULL && body_path[0] != '\0')
        {
            cp->body_fp = fopen(body_path, "wb");
        }
        cp->dir_cap = 262144u;
        cp->dirs = (WfCpDir*)malloc((size_t)cp->dir_cap * sizeof(WfCpDir));
        cp->mac_exp_cap = 524288u;
        cp->mac_exps = (WfCpMacExp*)malloc((size_t)cp->mac_exp_cap * sizeof(WfCpMacExp));
        cp->fn_cap = 32768u;
        cp->fns = (WfCpFn*)malloc((size_t)cp->fn_cap * sizeof(WfCpFn));
        cp->drel_owner_cap = 65536u;
        cp->drel_owners = (WfCpDataRelOwner*)malloc((size_t)cp->drel_owner_cap * sizeof(WfCpDataRelOwner));
        cp->cur_def_fn_idx = UINT32_MAX;
        cp->cur_lowering_fn_idx = UINT32_MAX;
        cp->last_dir_pos = UINT32_MAX;
    }
    eng->cp = cp;
}

static void wf_cp_reset_unit(WfEngine* eng, const char* path)
{
    wf_cp_init_once(eng);
    WfCensusProbe* const cp = eng->cp;
    cp->tu_seq += 1u;
    if (path != NULL)
    {
        snprintf(cp->cur_tu_path, sizeof(cp->cur_tu_path), "%s", path);
    }
    else
    {
        cp->cur_tu_path[0] = '\0';
    }
    cp->preamble_restored = false;
    cp->total_lexed_bytes = 0u;
    cp->total_skipped_if_bytes = 0u;
    cp->total_raw_toks = 0u;
    cp->total_intern_toks = 0u;
    cp->total_intern_idents = 0u;
    cp->total_exp_toks = 0u;
    cp->total_mac_exps = 0u;
    cp->tsc_lex = 0u;
    cp->tsc_intern = 0u;
    cp->tsc_pp = 0u;
    cp->tsc_struct = 0u;
    cp->tsc_file_scope = 0u;
    cp->tsc_func_body = 0u;
    cp->tsc_encode = 0u;
    cp->encode_tsc_running = 0u;
    cp->inl_store_tsc_total = 0u;
    cp->defer_cold_tsc_total = 0u;
    cp->dir_count = 0u;
    cp->last_dir_pos = UINT32_MAX;
    cp->mac_exp_count = 0u;
    cp->fn_count = 0u;
    cp->cur_def_fn_idx = UINT32_MAX;
    cp->cur_lowering_fn_idx = UINT32_MAX;
    cp->drel_owner_count = 0u;
}

static inline void wf_cp_note_dir(WfEngine* eng, uint64_t pos, uint8_t dkind)
{
    WfCensusProbe* const cp = eng->cp;
    if (cp != NULL && cp->dump_enabled && (uint32_t)pos != cp->last_dir_pos)
    {
        cp->last_dir_pos = (uint32_t)pos;
        if (cp->dir_count >= cp->dir_cap)
        {
            const uint32_t nc = cp->dir_cap * 2u;
            WfCpDir* const nd = (WfCpDir*)realloc(cp->dirs, (size_t)nc * sizeof(WfCpDir));
            if (nd != NULL)
            {
                cp->dirs = nd;
                cp->dir_cap = nc;
            }
        }
        if (cp->dir_count < cp->dir_cap)
        {
            cp->dirs[cp->dir_count++] = (WfCpDir){ .pos = (uint32_t)pos, .dkind = dkind };
        }
    }
}

static inline uint8_t wf_cp_classify_dir_at(const uint8_t* src, uint64_t pos, uint64_t len)
{
    uint8_t dkind = 7u;
    uint64_t q = pos + 1u;
    while (q < len && (src[q] == ' ' || src[q] == '\t'))
    {
        q += 1u;
    }
    const uint64_t ds = q;
    while (q < len && ((src[q] >= 'a' && src[q] <= 'z') || (src[q] >= 'A' && src[q] <= 'Z') || src[q] == '_'))
    {
        q += 1u;
    }
    const uint32_t dl = (uint32_t)(q - ds);
    if (dl == 6u && memcmp(src + ds, "define", 6u) == 0)
    {
        dkind = 1u;
    }
    else if (dl == 5u && memcmp(src + ds, "undef", 5u) == 0)
    {
        dkind = 2u;
    }
    else if ((dl == 7u && memcmp(src + ds, "include", 7u) == 0) ||
             (dl == 12u && memcmp(src + ds, "include_next", 12u) == 0))
    {
        dkind = 3u;
    }
    else if ((dl == 2u && memcmp(src + ds, "if", 2u) == 0) ||
             (dl == 5u && memcmp(src + ds, "ifdef", 5u) == 0) ||
             (dl == 6u && memcmp(src + ds, "ifndef", 6u) == 0))
    {
        dkind = 4u;
    }
    else if ((dl == 4u && (memcmp(src + ds, "elif", 4u) == 0 || memcmp(src + ds, "else", 4u) == 0)) ||
             (dl == 5u && memcmp(src + ds, "endif", 5u) == 0))
    {
        dkind = 5u;
    }
    else if (dl == 6u && memcmp(src + ds, "pragma", 6u) == 0)
    {
        dkind = 6u;
    }
    return dkind;
}

static inline void wf_cp_note_mac_exp(WfEngine* eng, uint32_t src_off, uint32_t mac_id, const uint8_t* out_k, uint32_t out_s, uint32_t out_e)
{
    WfCensusProbe* const cp = eng->cp;
    if (cp != NULL && cp->dump_enabled)
    {
        cp->total_mac_exps += 1u;
        int32_t bd = 0;
        for (uint32_t i = out_s; i < out_e; i += 1u)
        {
            if (out_k[i] == WF_TOK_LBRACE)
            {
                bd += 1;
            }
            else if (out_k[i] == WF_TOK_RBRACE)
            {
                bd -= 1;
            }
        }
        uint8_t fl = 0u;
        if (mac_id == eng->counter_ident_id)
        {
            fl |= 1u;
        }
        if (bd != 0)
        {
            fl |= 2u;
        }
        if (cp->mac_exp_count >= cp->mac_exp_cap)
        {
            const uint32_t nc = cp->mac_exp_cap * 2u;
            WfCpMacExp* const nm = (WfCpMacExp*)realloc(cp->mac_exps, (size_t)nc * sizeof(WfCpMacExp));
            if (nm != NULL)
            {
                cp->mac_exps = nm;
                cp->mac_exp_cap = nc;
            }
        }
        if (cp->mac_exp_count < cp->mac_exp_cap)
        {
            cp->mac_exps[cp->mac_exp_count++] = (WfCpMacExp){
                .src_off = src_off,
                .out_toks = out_e >= out_s ? (out_e - out_s) : 0u,
                .brace_delta = (int16_t)(bd > 32000 ? 32000 : (bd < -32000 ? -32000 : bd)),
                .flags = fl,
            };
        }
    }
}

static inline void wf_cp_note_drel(WfEngine* eng, uint32_t drel_idx)
{
    WfCensusProbe* const cp = eng->cp;
    if (cp != NULL && cp->dump_enabled && cp->cur_lowering_fn_idx != UINT32_MAX)
    {
        if (cp->drel_owner_count >= cp->drel_owner_cap)
        {
            const uint32_t nc = cp->drel_owner_cap * 2u;
            WfCpDataRelOwner* const no = (WfCpDataRelOwner*)realloc(cp->drel_owners, (size_t)nc * sizeof(WfCpDataRelOwner));
            if (no != NULL)
            {
                cp->drel_owners = no;
                cp->drel_owner_cap = nc;
            }
        }
        if (cp->drel_owner_count < cp->drel_owner_cap)
        {
            cp->drel_owners[cp->drel_owner_count++] = (WfCpDataRelOwner){
                .drel_idx = drel_idx,
                .fn_idx = cp->cur_lowering_fn_idx,
            };
        }
    }
}
#endif
#endif

#ifdef BUSTER_CENSUS_PROBE_IMPL
#ifndef BUSTER_WF_CENSUS_PROBE_IMPL_H
#define BUSTER_WF_CENSUS_PROBE_IMPL_H

static void wf_cp_resolve_file(const WfEngine* eng, uint32_t off, uint32_t* out_fs, uint32_t* out_fe,
                               uint8_t* out_in_inc, uint8_t* out_is_hdr, char* out_path, size_t path_sz)
{
    *out_fs = 0u;
    *out_fe = 0u;
    *out_in_inc = 0u;
    *out_is_hdr = 0u;
    out_path[0] = '\0';
    if (off < (uint32_t)eng->src_len)
    {
        *out_fs = 0u;
        *out_fe = (uint32_t)eng->src_len;
        *out_in_inc = 0u;
        snprintf(out_path, path_sz, "%s", eng->cp->cur_tu_path);
    }
    else
    {
        bool found = false;
        for (uint32_t i = 0u; i < eng->hdr_cache_count; i += 1u)
        {
            const WfHdrCacheEntry* const ce = &eng->hdr_cache[i];
            if (ce->src_end > ce->src_start && off >= ce->src_start && off < ce->src_end)
            {
                *out_fs = ce->src_start;
                *out_fe = ce->src_end;
                *out_in_inc = 1u;
                if (ce->path_off != 0u && ce->path_len != 0u)
                {
                    const size_t n = ce->path_len < path_sz - 1u ? ce->path_len : (path_sz - 1u);
                    memcpy(out_path, eng->src_arena + ce->path_off, n);
                    out_path[n] = '\0';
                }
                found = true;
                break;
            }
        }
        if (!found)
        {
            for (uint32_t i = 0u; i < eng->vfs_count; i += 1u)
            {
                const WfVfsEntry* const ve = &eng->vfs_entries[i];
                if (ve->src_end > ve->src_start && off >= ve->src_start && off < ve->src_end)
                {
                    *out_fs = ve->src_start;
                    *out_fe = ve->src_end;
                    *out_in_inc = 1u;
                    if (ve->path_off != 0u && ve->path_len != 0u)
                    {
                        const size_t n = ve->path_len < path_sz - 1u ? ve->path_len : (path_sz - 1u);
                        memcpy(out_path, eng->src_arena + ve->path_off, n);
                        out_path[n] = '\0';
                    }
                    break;
                }
            }
        }
    }
    const size_t pl = strlen(out_path);
    if (*out_in_inc != 0u)
    {
        // Unity builds `#include "foo.c"`; distinguish real headers (non-.c) from unity .c includes.
        *out_is_hdr = (pl >= 2u && out_path[pl - 2u] == '.' && out_path[pl - 1u] == 'c') ? 0u : 1u;
    }
}

static bool wf_cp_is_id_start(uint8_t c)
{
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_' || c == '$';
}

static bool wf_cp_is_id_cont(uint8_t c)
{
    return wf_cp_is_id_start(c) || (c >= '0' && c <= '9');
}

// Read-only macro check against eng's live macro tables at definition time (ZERO mutations to eng!).
static void wf_cp_check_raw_macro_ro(const WfEngine* eng, const uint8_t* name, uint32_t nlen, bool followed_by_lparen,
                                     uint32_t* obj_hits, uint32_t* fn_call_hits, uint32_t* fn_nocall_hits, uint8_t* has_counter)
{
    if (nlen == 11u && memcmp(name, "__COUNTER__", 11u) == 0)
    {
        *has_counter = 1u;
    }
    if (eng->has_macros && !eng->pp_baked_lazy && nlen > 0u)
    {
        // Compute same hash as wf_lookup_ident_bloom_hit_src (read-only lookup without materializing!).
        uint32_t hash = 0u;
        uint32_t id = 0u;
        if (nlen <= 8u)
        {
            const uint64_t k = wf_load_key8_src(name, nlen);
            hash = wf_t1s_hash8(k);
            const uint64_t bm = wf_bloom_mask(hash);
            if ((eng->defined_bloom[wf_bloom_word(hash)] & bm) == bm)
            {
                id = wf_t1s_lookup_ro(eng, k, name, nlen, hash);
            }
        }
        else
        {
            hash = wf_hash_long(name, nlen);
            const uint64_t bm = wf_bloom_mask(hash);
            if ((eng->defined_bloom[wf_bloom_word(hash)] & bm) == bm)
            {
                id = wf_lookup_ident_ro_len_hash(eng, name, nlen, hash);
            }
        }
        if (id != 0u && (((eng->is_macro_bits[id >> 6] >> (id & 63u)) & 1u) != 0u))
        {
            const uint32_t mid = eng->macro_of_ident[id];
            bool is_func = false;
            if (mid != 0u && mid <= eng->macro_count)
            {
                const WfMacro* const m = &eng->macros[mid];
                if (m->mac_kind == WF_MAC_FUNC)
                {
                    is_func = true;
                }
                else if (m->mac_kind == WF_MAC_LAZY)
                {
                    is_func = (m->tok_start < (uint32_t)BUSTER_WF_SRC_ARENA_BYTES && eng->src[m->tok_start] == '(');
                }
            }
            if (is_func)
            {
                if (followed_by_lparen)
                {
                    *fn_call_hits += 1u;
                }
                else
                {
                    *fn_nocall_hits += 1u;
                }
            }
            else
            {
                *obj_hits += 1u;
            }
        }
    }
}

static void wf_cp_analyze_raw_span(const WfEngine* eng, WfCpFn* fn, uint32_t f_start, uint32_t f_end)
{
    const uint8_t* const src = eng->src;
    const uint32_t rs = fn->raw_start;
    const uint32_t re = fn->raw_end;
    if (!fn->same_file || rs >= re || re >= f_end || src[rs] != '{' || src[re] != '}')
    {
        return;
    }

    // 1. Check active directives recorded inside [rs, re]
    const WfCensusProbe* const cp = eng->cp;
    for (uint32_t i = 0u; i < cp->dir_count; i += 1u)
    {
        const uint32_t dp = cp->dirs[i].pos;
        if (dp >= rs && dp <= re)
        {
            switch (cp->dirs[i].dkind)
            {
                case 1u: fn->n_dir_define += 1u; break;
                case 2u: fn->n_dir_undef += 1u; break;
                case 3u: fn->n_dir_include += 1u; break;
                case 4u:
                case 5u: fn->n_dir_if += 1u; break;
                default: fn->n_dir_other += 1u; break;
            }
        }
    }

    // 2. Check macro expansions recorded inside [rs, re]
    for (uint32_t i = 0u; i < cp->mac_exp_count; i += 1u)
    {
        const uint32_t mp = cp->mac_exps[i].src_off;
        if (mp >= rs && mp <= re)
        {
            fn->actual_mac_exps += 1u;
            if ((cp->mac_exps[i].flags & 1u) != 0u)
            {
                fn->raw_has_counter = 1u;
            }
            if ((cp->mac_exps[i].flags & 2u) != 0u || cp->mac_exps[i].brace_delta != 0)
            {
                fn->raw_has_unbal_mac = 1u;
            }
        }
    }

    // 3. Exact C17 raw-byte brace-warp from rs (up to f_end) to verify landing on exact re
    {
        uint32_t p = rs;
        int32_t depth = 0;
        uint32_t warp_end = UINT32_MAX;
        while (p < f_end)
        {
            const uint8_t c = src[p];
            if (c == '/' && p + 1u < f_end)
            {
                if (src[p + 1u] == '/')
                {
                    p += 2u;
                    while (p < f_end)
                    {
                        if (src[p] == '\n')
                        {
                            // check splice before newline
                            if (p > rs && (src[p - 1u] == '\\' || (p > rs + 1u && src[p - 1u] == '\r' && src[p - 2u] == '\\')))
                            {
                                p += 1u;
                                continue;
                            }
                            p += 1u;
                            break;
                        }
                        p += 1u;
                    }
                    continue;
                }
                if (src[p + 1u] == '*')
                {
                    p += 2u;
                    while (p + 1u < f_end && !(src[p] == '*' && src[p + 1u] == '/'))
                    {
                        p += 1u;
                    }
                    p = (p + 1u < f_end) ? (p + 2u) : f_end;
                    continue;
                }
            }
            if (c == '"' || c == '\'')
            {
                const uint8_t q = c;
                p += 1u;
                while (p < f_end)
                {
                    if (src[p] == '\\' && p + 1u < f_end)
                    {
                        p += 2u;
                        continue;
                    }
                    if (src[p] == q)
                    {
                        p += 1u;
                        break;
                    }
                    p += 1u;
                }
                continue;
            }
            if (c == '{')
            {
                depth += 1;
            }
            else if (c == '}')
            {
                depth -= 1;
                if (depth == 0)
                {
                    warp_end = p;
                    break;
                }
            }
            p += 1u;
        }
        fn->warp_ok = (warp_end == re) ? 1u : 0u;
    }

    // 4. Raw-span lexical & soundness scan on [rs, re]
    {
        uint32_t p = rs;
        bool at_line_start = false;
        while (p <= re)
        {
            const uint8_t c = src[p];
            if (c == '\n')
            {
                at_line_start = true;
                p += 1u;
                continue;
            }
            if (c == ' ' || c == '\t' || c == '\r' || c == '\f' || c == '\v')
            {
                p += 1u;
                continue;
            }
            if (c == '\\' && p + 1u <= re && (src[p + 1u] == '\n' || (src[p + 1u] == '\r' && p + 2u <= re && src[p + 2u] == '\n')))
            {
                fn->raw_has_splice = 1u;
                p += (src[p + 1u] == '\r') ? 3u : 2u;
                continue;
            }
            if (c == '/' && p + 1u <= re && src[p + 1u] == '/')
            {
                p += 2u;
                while (p <= re && src[p] != '\n')
                {
                    p += 1u;
                }
                continue;
            }
            if (c == '/' && p + 1u <= re && src[p + 1u] == '*')
            {
                p += 2u;
                while (p + 1u <= re && !(src[p] == '*' && src[p + 1u] == '/'))
                {
                    p += 1u;
                }
                p = (p + 1u <= re) ? (p + 2u) : (re + 1u);
                continue;
            }
            if (c == '"' || c == '\'')
            {
                const uint8_t q = c;
                fn->raw_tok_cnt += 1u;
                at_line_start = false;
                p += 1u;
                while (p <= re)
                {
                    if (src[p] == '\\' && p + 1u <= re)
                    {
                        p += 2u;
                        continue;
                    }
                    if (src[p] == q)
                    {
                        p += 1u;
                        break;
                    }
                    p += 1u;
                }
                continue;
            }
            if (c == '#')
            {
                fn->raw_has_hash = 1u;
                if (at_line_start)
                {
                    fn->raw_has_line_hash = 1u;
                }
                at_line_start = false;
                fn->raw_tok_cnt += 1u;
                p += 1u;
                continue;
            }
            if ((c == '<' && p + 1u <= re && src[p + 1u] == '%') ||
                (c == '%' && p + 1u <= re && (src[p + 1u] == '>' || src[p + 1u] == ':')))
            {
                fn->raw_has_digraph = 1u;
                at_line_start = false;
                fn->raw_tok_cnt += 1u;
                p += 2u;
                continue;
            }
            at_line_start = false;
            if (wf_cp_is_id_start(c))
            {
                const uint32_t s = p;
                p += 1u;
                while (p <= re && wf_cp_is_id_cont(src[p]))
                {
                    p += 1u;
                }
                const uint32_t nlen = p - s;
                fn->raw_tok_cnt += 1u;
                fn->raw_ident_cnt += 1u;
                if (nlen == 7u && memcmp(src + s, "_Pragma", 7u) == 0)
                {
                    fn->raw_has_pragma_op = 1u;
                }
                // Check if followed by '(' skipping whitespace/comments (for function-like macro rule)
                uint32_t la = p;
                while (la <= re)
                {
                    if (src[la] == ' ' || src[la] == '\t' || src[la] == '\n' || src[la] == '\r')
                    {
                        la += 1u;
                    }
                    else if (src[la] == '/' && la + 1u <= re && src[la + 1u] == '*')
                    {
                        la += 2u;
                        while (la + 1u <= re && !(src[la] == '*' && src[la + 1u] == '/'))
                        {
                            la += 1u;
                        }
                        la = (la + 1u <= re) ? (la + 2u) : (re + 1u);
                    }
                    else if (src[la] == '/' && la + 1u <= re && src[la + 1u] == '/')
                    {
                        la += 2u;
                        while (la <= re && src[la] != '\n')
                        {
                            la += 1u;
                        }
                    }
                    else
                    {
                        break;
                    }
                }
                const bool flp = (la <= re && src[la] == '(');
                wf_cp_check_raw_macro_ro(eng, src + s, nlen, flp,
                                         &fn->raw_active_obj_macs, &fn->raw_active_fn_macs_call,
                                         &fn->raw_active_fn_macs_nocall, &fn->raw_has_counter);
                continue;
            }
            if (c >= '0' && c <= '9')
            {
                fn->raw_tok_cnt += 1u;
                p += 1u;
                while (p <= re && (wf_cp_is_id_cont(src[p]) || src[p] == '.'))
                {
                    p += 1u;
                }
                continue;
            }
            fn->raw_tok_cnt += 1u;
            p += 1u;
        }
    }
    (void)f_start;
}

static uint32_t wf_cp_record_fn_def(WfEngine* eng, uint32_t name_id, uint32_t decl_flags,
                                    bool is_weak, bool is_keep, bool has_alias,
                                    uint32_t body_start, uint32_t body_end)
{
    WfCensusProbe* const cp = eng->cp;
    if (cp == NULL || !cp->dump_enabled)
    {
        return UINT32_MAX;
    }
    if (cp->fn_count >= cp->fn_cap)
    {
        const uint32_t nc = cp->fn_cap * 2u;
        WfCpFn* const nf = (WfCpFn*)realloc(cp->fns, (size_t)nc * sizeof(WfCpFn));
        if (nf == NULL)
        {
            return UINT32_MAX;
        }
        cp->fns = nf;
        cp->fn_cap = nc;
    }
    const uint32_t idx = cp->fn_count++;
    WfCpFn* const fn = &cp->fns[idx];
    memset(fn, 0, sizeof(*fn));
    fn->fn_idx = idx;
    fn->name_id = name_id;
    {
        const uint32_t aoff = eng->ident_asm_off[name_id];
        if (aoff != 0u && (aoff < eng->str_pool_used || aoff >= eng->asm_str_top))
        {
            snprintf(fn->name, sizeof(fn->name), "%s", (const char*)(eng->str_pool + aoff));
        }
        else if (name_id != 0u && name_id <= eng->ident_count)
        {
            const uint8_t* const nm = wf_ident_ptr(eng, name_id);
            const uint32_t nl = (uint32_t)eng->ident_str_len[name_id];
            const size_t cpy = nl < sizeof(fn->name) - 1u ? nl : (sizeof(fn->name) - 1u);
            memcpy(fn->name, nm, cpy);
            fn->name[cpy] = '\0';
        }
    }
    fn->is_static = (decl_flags & 1u) != 0u ? 1u : 0u;
    fn->is_inline = ((decl_flags & 4u) != 0u || (decl_flags & 8u) != 0u || eng->decl_is_gnu_inline) ? 1u : 0u;
    fn->is_weak = is_weak ? 1u : 0u;
    fn->is_keep_decl = is_keep ? 1u : 0u;
    fn->has_alias = has_alias ? 1u : 0u;
    fn->body_exp_toks = body_end >= body_start ? ((body_end - body_start) + 1u) : 0u;
    fn->def_mac_gen = eng->pp_macro_gen;

    const WfTile* const tile = eng->tile;
    const uint32_t d_start = tile->data[body_start];
    const uint32_t d_end = body_end < tile->count ? tile->data[body_end] : 0x80000000u;
    fn->brace_from_macro = ((d_start & 0x80000000u) != 0u || (d_end & 0x80000000u) != 0u) ? 1u : 0u;
    if (!fn->brace_from_macro)
    {
        fn->raw_start = d_start;
        fn->raw_end = d_end;
        uint32_t fs1 = 0u, fe1 = 0u, fs2 = 0u, fe2 = 0u;
        uint8_t in1 = 0u, hdr1 = 0u, in2 = 0u, hdr2 = 0u;
        char p1[256], p2[256];
        wf_cp_resolve_file(eng, d_start, &fs1, &fe1, &in1, &hdr1, p1, sizeof(p1));
        wf_cp_resolve_file(eng, d_end, &fs2, &fe2, &in2, &hdr2, p2, sizeof(p2));
        if (fe1 > fs1 && fs1 == fs2 && fe1 == fe2 && d_start < d_end &&
            eng->src[d_start] == '{' && eng->src[d_end] == '}')
        {
            fn->same_file = 1u;
            fn->in_include = in1;
            fn->file_is_hdr = hdr1;
            fn->raw_bytes = (d_end - d_start) + 1u;
            fn->file_rel_start = d_start - fs1;
            fn->file_rel_end = d_end - fs1;
            snprintf(fn->file_path, sizeof(fn->file_path), "%s", p1);
            wf_cp_analyze_raw_span(eng, fn, fs1, fe1);
        }
        else
        {
            fn->in_include = in1;
            fn->file_is_hdr = hdr1;
            snprintf(fn->file_path, sizeof(fn->file_path), "%s", p1);
        }
    }
    cp->cur_def_fn_idx = idx;
    return idx;
}

static void wf_cp_sym_name(const WfEngine* eng, uint32_t sym_idx, char* out, size_t sz)
{
    out[0] = '\0';
    if ((sym_idx & UINT32_C(0x80000000)) != 0u)
    {
        const uint32_t sec = sym_idx & UINT32_C(0x7fffffff);
        const char* sn = sec == 1u ? ".text" : (sec == 2u ? ".rodata" : (sec == 3u ? ".data" : (sec == 4u ? ".bss" : ".sec")));
        snprintf(out, sz, "%s", sn);
        return;
    }
    if (sym_idx == 0u || sym_idx >= eng->sym_count)
    {
        snprintf(out, sz, "<none>");
        return;
    }
    const uint32_t noff = eng->syms[sym_idx].name_off;
    if (noff == 0u)
    {
        snprintf(out, sz, "<anon_%u>", sym_idx);
        return;
    }
    if ((noff & BUSTER_WF_IDENT_SRC_BIT) != 0u)
    {
        const uint32_t id = noff & ~BUSTER_WF_IDENT_SRC_BIT;
        const uint8_t* const nm = wf_ident_ptr(eng, id);
        const uint32_t sl = (uint32_t)eng->ident_str_len[id];
        const size_t n = sl < sz - 1u ? sl : (sz - 1u);
        memcpy(out, nm, n);
        out[n] = '\0';
    }
    else if (noff < eng->str_pool_used || noff >= eng->asm_str_top)
    {
        snprintf(out, sz, "%s", (const char*)(eng->str_pool + noff));
    }
}

static void wf_cp_dump_unit(const WfEngine* eng)
{
    WfCensusProbe* const cp = eng->cp;
    if (cp == NULL || !cp->dump_enabled || cp->out_fp == NULL)
    {
        return;
    }
    FILE* const fp = cp->out_fp;

    // Finalize per-function symbol offsets/sizes and keep flags
    for (uint32_t i = 0u; i < cp->fn_count; i += 1u)
    {
        WfCpFn* const fn = &cp->fns[i];
        fn->is_keep_final = fn->is_keep_decl;
        if (eng->keep_fn_count > 32u)
        {
            fn->is_keep_final = 1u;
        }
        else
        {
            for (uint32_t ki = 0u; ki < eng->keep_fn_count; ki += 1u)
            {
                if (eng->keep_fn_ids[ki] == fn->name_id)
                {
                    fn->is_keep_final = 1u;
                    break;
                }
            }
        }
        for (uint32_t ai = 0u; ai < eng->sym_alias_count; ai += 1u)
        {
            if (eng->sym_aliases[ai].target_id == fn->name_id)
            {
                fn->is_keep_final = 1u;
                fn->has_alias = 1u;
                break;
            }
        }
        if (fn->was_lowered && fn->sym_idx != 0u && fn->sym_idx < eng->sym_count)
        {
            const WfObjSym* const s = &eng->syms[fn->sym_idx];
            fn->text_off = s->value;
            fn->text_size = s->size;
            fn->elf_bind = s->bind;
        }
        // Optional binary dump of raw static / static inline body bytes for warp_bench.c
        if (cp->body_fp != NULL && fn->is_static && fn->same_file && fn->raw_bytes >= 2u && fn->raw_bytes < (16u << 20))
        {
            uint32_t hdr[2];
            hdr[0] = fn->raw_bytes;
            hdr[1] = (uint32_t)fn->is_static | ((uint32_t)fn->is_inline << 1) | ((uint32_t)fn->file_is_hdr << 2) |
                     ((uint32_t)(fn->was_lowered == 0u ? 1u : 0u) << 3) | ((uint32_t)fn->warp_ok << 4) |
                     ((uint32_t)((fn->n_dir_define + fn->n_dir_undef + fn->n_dir_include + fn->n_dir_if + fn->n_dir_other) == 0u ? 1u : 0u) << 5);
            (void)fwrite(hdr, sizeof(hdr), 1u, cp->body_fp);
            (void)fwrite(eng->src + fn->raw_start, 1u, fn->raw_bytes, cp->body_fp);
        }
    }

    // TU summary line
    fprintf(fp,
            "TU\t%u\t%s\t%u\t%u\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%u\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\n",
            cp->tu_seq, cp->cur_tu_path, eng->lazy_static_fns ? 1u : 0u, cp->preamble_restored ? 1u : 0u,
            (unsigned long long)eng->src_len,
            (unsigned long long)cp->total_lexed_bytes,
            (unsigned long long)cp->total_skipped_if_bytes,
            (unsigned long long)cp->total_raw_toks,
            (unsigned long long)cp->total_intern_toks,
            (unsigned long long)cp->total_intern_idents,
            (unsigned long long)cp->total_exp_toks,
            (unsigned long long)cp->total_mac_exps,
            (unsigned long long)eng->stats.total_mops,
            eng->text_used,
            (unsigned long long)cp->inl_store_tsc_total,
            (unsigned long long)cp->defer_cold_tsc_total,
            (unsigned long long)cp->tsc_lex,
            (unsigned long long)cp->tsc_intern,
            (unsigned long long)cp->tsc_pp,
            (unsigned long long)cp->tsc_struct,
            (unsigned long long)cp->tsc_file_scope,
            (unsigned long long)cp->tsc_func_body,
            (unsigned long long)cp->tsc_encode);

    // Function definitions
    for (uint32_t i = 0u; i < cp->fn_count; i += 1u)
    {
        const WfCpFn* const fn = &cp->fns[i];
        fprintf(fp,
                "FN\t%u\t%u\t%s"
                "\t%u\t%u\t%u\t%u\t%u"
                "\t%u\t%u\t%u"
                "\t%u\t%u\t%u\t%u"
                "\t%u\t%u\t%u\t%u"
                "\t%u\t%u\t%u\t%u\t%u"
                "\t%u\t%u\t%u\t%u"
                "\t%u\t%u\t%u\t%u"
                "\t%u\t%u"
                "\t%u\t%u\t%u"
                "\t%u"
                "\t%u\t%u\t%u\t%u"
                "\t%llu\t%llu\t%llu\t%llu\t%s\n",
                cp->tu_seq, fn->fn_idx, fn->name[0] ? fn->name : "<noname>",
                (unsigned)fn->is_static, (unsigned)fn->is_inline, (unsigned)fn->is_weak, (unsigned)fn->is_keep_final, (unsigned)fn->has_alias,
                (unsigned)fn->was_deferred, (unsigned)fn->was_lowered, (unsigned)fn->mac_gen_changed,
                fn->body_exp_toks, fn->raw_bytes, (unsigned)fn->brace_from_macro, (unsigned)fn->same_file,
                (unsigned)fn->in_include, (unsigned)fn->file_is_hdr, fn->file_rel_start, fn->file_rel_end,
                fn->n_dir_define, fn->n_dir_undef, fn->n_dir_include, fn->n_dir_if, fn->n_dir_other,
                (unsigned)fn->warp_ok, (unsigned)fn->raw_has_hash, (unsigned)fn->raw_has_line_hash, (unsigned)fn->raw_has_unbal_mac,
                (unsigned)fn->raw_has_counter, (unsigned)fn->raw_has_pragma_op, (unsigned)fn->raw_has_digraph, (unsigned)fn->raw_has_splice,
                fn->raw_tok_cnt, fn->raw_ident_cnt,
                fn->raw_active_obj_macs, fn->raw_active_fn_macs_call, fn->raw_active_fn_macs_nocall,
                fn->actual_mac_exps,
                fn->sym_idx, fn->text_off, fn->text_size, (unsigned)fn->elf_bind,
                (unsigned long long)fn->defer_tsc, (unsigned long long)fn->inl_store_tsc,
                (unsigned long long)fn->lower_tsc, (unsigned long long)fn->fn_mops,
                fn->file_path[0] ? fn->file_path : "-");
    }

    // Symbols
    for (uint32_t si = 1u; si < eng->sym_count; si += 1u)
    {
        const WfObjSym* const s = &eng->syms[si];
        char nm[192];
        wf_cp_sym_name(eng, si, nm, sizeof(nm));
        fprintf(fp, "SYM\t%u\t%u\t%s\t%u\t%u\t%u\t%u\t%u\n",
                cp->tu_seq, si, nm, (unsigned)s->bind, (unsigned)s->type, (unsigned)s->shndx, s->value, s->size);
    }

    // Aliases
    for (uint32_t ai = 0u; ai < eng->sym_alias_count; ai += 1u)
    {
        const WfSymAlias al = eng->sym_aliases[ai];
        const uint32_t asym = eng->ident_sym_idx[al.alias_id];
        const uint32_t tsym = eng->ident_sym_idx[al.target_id];
        char anm[192], tnm[192];
        wf_cp_sym_name(eng, asym, anm, sizeof(anm));
        wf_cp_sym_name(eng, tsym, tnm, sizeof(tnm));
        fprintf(fp, "ALIAS\t%u\t%u\t%s\t%u\t%s\t%u\n",
                cp->tu_seq, asym, anm, tsym, tnm, (unsigned)al.bind);
    }

    // .rela.text relocations -> owning function
    for (uint32_t ri = 0u; ri < eng->reloc_count; ri += 1u)
    {
        const WfObjReloc* const r = &eng->relocs[ri];
        char tnm[192];
        wf_cp_sym_name(eng, r->sym_idx, tnm, sizeof(tnm));
        fprintf(fp, "RT\t%u\t%u\t%u\t%s\t%d\t%u\n",
                cp->tu_seq, r->offset, r->sym_idx, tnm, r->addend, r->type);
    }

    // .rela.data relocations (with optional owning function for static-local inits!)
    for (uint32_t ri = 0u; ri < eng->data_reloc_count; ri += 1u)
    {
        const WfObjReloc* const r = &eng->data_relocs[ri];
        char tnm[192];
        wf_cp_sym_name(eng, r->sym_idx, tnm, sizeof(tnm));
        uint32_t owner_fn = UINT32_MAX;
        for (uint32_t oi = 0u; oi < cp->drel_owner_count; oi += 1u)
        {
            if (cp->drel_owners[oi].drel_idx == ri)
            {
                owner_fn = cp->drel_owners[oi].fn_idx;
                break;
            }
        }
        fprintf(fp, "RD\t%u\t%u\t%u\t%s\t%d\t%u\t%d\n",
                cp->tu_seq, r->offset, r->sym_idx, tnm, r->addend, r->type,
                owner_fn == UINT32_MAX ? -1 : (int)owner_fn);
    }
    fflush(fp);
    if (cp->body_fp != NULL)
    {
        fflush(cp->body_fp);
    }
}

#endif
#endif

