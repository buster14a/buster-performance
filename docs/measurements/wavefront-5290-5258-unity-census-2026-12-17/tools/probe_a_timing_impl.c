#include "probe_a_timing.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <x86intrin.h>

extern uint32_t wf_pt_get_inc_depth(const WfEngine* eng);
extern uint16_t wf_pt_get_inc_shard(const WfEngine* eng, uint32_t depth);

#define PT_MAX_SHARDS 1024u

typedef struct PtShard
{
    uint16_t shard_id;
    uint8_t  is_c;
    uint8_t  is_tail;
    uint32_t file_count;
    uint32_t raw_bytes;
    uint64_t raw_toks;
    uint64_t exp_toks;
    uint64_t open_read_tsc;
    uint64_t lex_pure_tsc;
    uint64_t intern_tsc;
    uint64_t pp_tsc;
    uint64_t struct_tsc;
    uint64_t file_scope_tsc;
    uint64_t func_body_immed_tsc;
    uint64_t func_body_defer_tsc;
    uint64_t encode_immed_tsc;
    uint64_t encode_defer_tsc;
    uint64_t mops_immed;
    uint64_t mops_defer;
    uint32_t fns_immed;
    uint32_t fns_defer;
    char     path[256];
} PtShard;

static PtShard  g_shards[PT_MAX_SHARDS];
static uint32_t g_shard_cnt;
static bool     g_leaf_mode;
static bool     g_skip_first;
static bool     g_has_rep_env;
static uint32_t g_rep_env;
static char     g_out_path[512];
static uint64_t g_proc_t0;
static bool     g_seen_top_c;
static uint16_t g_tail_shard;
static uint64_t g_elf_write_tsc;
static uint64_t g_init_tsc;
static uint64_t g_total_tsc;
static uint64_t g_unity_pop_tsc;
static uint64_t g_defer_ovh_tsc;
static uint64_t g_io_open_calls;
static uint64_t g_io_read_files;
static uint64_t g_io_read_bytes;
static uint64_t g_io_mmap_files;
static uint64_t g_io_mmap_bytes;
static uint64_t g_io_vfs_hits;
static uint64_t g_io_hdr_hits;

static size_t pt_strlen(const char* s)
{
    size_t n = 0u;
    if (s) { while (s[n] != '\0') n += 1u; }
    return n;
}

static void pt_copy(char* dst, size_t cap, const char* src)
{
    if (!dst || cap == 0u) return;
    size_t i = 0u;
    if (src)
    {
        while (i + 1u < cap && src[i] != '\0') { dst[i] = src[i]; i += 1u; }
    }
    dst[i] = '\0';
}

static bool pt_starts_with(const char* s, const char* pfx)
{
    size_t i = 0u;
    while (pfx[i] != '\0')
    {
        if (s[i] != pfx[i]) return false;
        i += 1u;
    }
    return true;
}

static uint32_t pt_parse_u32(const char* s)
{
    uint32_t v = 0u;
    while (*s >= '0' && *s <= '9') { v = v * 10u + (uint32_t)(*s - '0'); s += 1; }
    return v;
}

void wf_pt_mark_proc_start(const char* const* envp)
{
    g_proc_t0 = __rdtsc();
    g_leaf_mode = false;
    g_skip_first = false;
    g_has_rep_env = false;
    g_rep_env = 0u;
    g_out_path[0] = '\0';
    if (!envp) return;
    for (size_t i = 0u; envp[i] != NULL; i += 1u)
    {
        const char* e = envp[i];
        if (pt_starts_with(e, "WF_SHARD_MODE="))
        {
            const char* v = e + 14;
            g_leaf_mode = (v[0] == 'l' && v[1] == 'e' && v[2] == 'a' && v[3] == 'f' && v[4] == '\0');
        }
        else if (pt_starts_with(e, "WF_SHARD_TIME_OUT="))
        {
            pt_copy(g_out_path, sizeof(g_out_path), e + 18);
        }
        else if (pt_starts_with(e, "WF_SHARD_SKIP_FIRST="))
        {
            g_skip_first = (e[20] == '1');
        }
        else if (pt_starts_with(e, "WF_SHARD_REP="))
        {
            g_has_rep_env = true;
            g_rep_env = pt_parse_u32(e + 13);
        }
    }
}

uint64_t wf_pt_get_proc_start(void) { return g_proc_t0; }
bool wf_pt_has_out(void) { return g_out_path[0] != '\0'; }

static bool is_c_path(const char* p)
{
    size_t n = pt_strlen(p);
    if (n >= 2u && p[n - 2u] == '.' && (p[n - 1u] == 'c' || p[n - 1u] == 'C')) return true;
    if (n >= 4u && p[n - 4u] == '.' && p[n - 3u] == 'i' && p[n - 2u] == 'n' && p[n - 1u] == 'c') return true;
    return false;
}

void wf_pt_init(const char* root_path, uint32_t root_bytes)
{
    for (uint32_t i = 0u; i < PT_MAX_SHARDS; i += 1u) { g_shards[i] = (PtShard){0}; }
    g_shard_cnt = 1u;
    g_seen_top_c = false;
    g_tail_shard = 0xFFFFu;
    g_elf_write_tsc = 0u;
    g_total_tsc = 0u;
    g_unity_pop_tsc = 0u;
    g_defer_ovh_tsc = 0u;
    g_io_open_calls = 0u;
    g_io_read_files = 0u;
    g_io_read_bytes = 0u;
    g_io_mmap_files = 0u;
    g_io_mmap_bytes = 0u;
    g_io_vfs_hits = 0u;
    g_io_hdr_hits = 0u;
    g_shards[0].shard_id = 0u;
    g_shards[0].is_c = 0u;
    g_shards[0].raw_bytes = root_bytes;
    g_shards[0].file_count = 1u;
    pt_copy(g_shards[0].path, sizeof(g_shards[0].path), root_path ? root_path : "<root>");
}

static uint16_t ensure_tail(void)
{
    if (g_tail_shard == 0xFFFFu && g_shard_cnt < PT_MAX_SHARDS)
    {
        uint16_t id = (uint16_t)g_shard_cnt++;
        g_shards[id].shard_id = id;
        g_shards[id].is_c = 1u;
        g_shards[id].is_tail = 1u;
        g_shards[id].file_count = 1u;
        pt_copy(g_shards[id].path, sizeof(g_shards[id].path), "<root_tail>");
        g_tail_shard = id;
    }
    return g_tail_shard;
}

uint16_t wf_pt_active_shard(const WfEngine* eng, bool is_code)
{
    uint32_t d = wf_pt_get_inc_depth(eng);
    if (d == 0u)
    {
        if (g_seen_top_c && is_code) return ensure_tail();
        return 0u;
    }
    return wf_pt_get_inc_shard(eng, d);
}

bool wf_pt_needs_brace_depth(uint16_t parent_shard, uint32_t depth, const char* resolved_path)
{
    return g_leaf_mode && depth >= 2u && parent_shard < g_shard_cnt && g_shards[parent_shard].is_c && is_c_path(resolved_path);
}

uint16_t wf_pt_on_include_enter(uint16_t parent_shard, uint32_t depth,
                                const char* resolved_path, uint32_t raw_bytes,
                                uint32_t brace_depth)
{
    const bool c_ext = is_c_path(resolved_path);
    if (depth == 1u)
    {
        if (c_ext)
        {
            g_seen_top_c = true;
            if (g_shard_cnt < PT_MAX_SHARDS)
            {
                uint16_t id = (uint16_t)g_shard_cnt++;
                g_shards[id].shard_id = id;
                g_shards[id].is_c = 1u;
                g_shards[id].raw_bytes = raw_bytes;
                g_shards[id].file_count = 1u;
                pt_copy(g_shards[id].path, sizeof(g_shards[id].path), resolved_path ? resolved_path : "");
                return id;
            }
        }
        g_shards[0].raw_bytes += raw_bytes;
        g_shards[0].file_count += 1u;
        return 0u;
    }
    if (g_leaf_mode && parent_shard < g_shard_cnt && g_shards[parent_shard].is_c && c_ext && brace_depth == 0u)
    {
        if (g_shard_cnt < PT_MAX_SHARDS)
        {
            uint16_t id = (uint16_t)g_shard_cnt++;
            g_shards[id].shard_id = id;
            g_shards[id].is_c = 1u;
            g_shards[id].raw_bytes = raw_bytes;
            g_shards[id].file_count = 1u;
            pt_copy(g_shards[id].path, sizeof(g_shards[id].path), resolved_path ? resolved_path : "");
            return id;
        }
    }
    if (parent_shard < g_shard_cnt)
    {
        g_shards[parent_shard].raw_bytes += raw_bytes;
        g_shards[parent_shard].file_count += 1u;
    }
    return parent_shard;
}

void wf_pt_add_open_read(uint16_t s, uint64_t tsc) { if (s < g_shard_cnt) g_shards[s].open_read_tsc += tsc; }
void wf_pt_add_lex_pure(uint16_t s, uint64_t tsc, uint32_t rt) { if (s < g_shard_cnt) { g_shards[s].lex_pure_tsc += tsc; g_shards[s].raw_toks += rt; } }
void wf_pt_add_intern(uint16_t s, uint64_t tsc) { if (s < g_shard_cnt) g_shards[s].intern_tsc += tsc; }
void wf_pt_add_pp(uint16_t s, uint64_t tsc, uint32_t et) { if (s < g_shard_cnt) { g_shards[s].pp_tsc += tsc; g_shards[s].exp_toks += et; } }
void wf_pt_add_struct(uint16_t s, uint64_t tsc) { if (s < g_shard_cnt) g_shards[s].struct_tsc += tsc; }
void wf_pt_add_file_scope(uint16_t s, uint64_t tsc) { if (s < g_shard_cnt) g_shards[s].file_scope_tsc += tsc; }
void wf_pt_add_func_body(uint16_t s, uint64_t tsc, bool deferred, uint32_t mops)
{
    if (s < g_shard_cnt)
    {
        if (deferred) { g_shards[s].func_body_defer_tsc += tsc; g_shards[s].mops_defer += mops; g_shards[s].fns_defer += 1u; }
        else          { g_shards[s].func_body_immed_tsc += tsc; g_shards[s].mops_immed += mops; g_shards[s].fns_immed += 1u; }
    }
}
void wf_pt_add_encode(uint16_t s, uint64_t tsc, bool deferred)
{
    if (s < g_shard_cnt)
    {
        if (deferred) g_shards[s].encode_defer_tsc += tsc;
        else          g_shards[s].encode_immed_tsc += tsc;
    }
}
void wf_pt_add_unity_pop(uint64_t tsc) { g_unity_pop_tsc += tsc; }
void wf_pt_set_defer_ovh(uint64_t tsc) { g_defer_ovh_tsc = tsc; }
void wf_pt_set_elf_write(uint64_t tsc) { g_elf_write_tsc = tsc; }
void wf_pt_set_init_tsc(uint64_t tsc) { g_init_tsc = tsc; }
void wf_pt_set_total_tsc(uint64_t tsc) { g_total_tsc = tsc; }

void wf_pt_note_open(void) { g_io_open_calls += 1u; }
void wf_pt_note_read(uint32_t bytes) { g_io_read_files += 1u; g_io_read_bytes += bytes; }
void wf_pt_note_mmap(uint32_t bytes) { g_io_mmap_files += 1u; g_io_mmap_bytes += bytes; }
void wf_pt_note_vfs_hit(void) { g_io_vfs_hits += 1u; }
void wf_pt_note_hdr_hit(void) { g_io_hdr_hits += 1u; }

void wf_pt_dump_fd(uint32_t rep_counter)
{
    if (g_out_path[0] == '\0') return;
    if (g_skip_first && rep_counter == 0u) return;
    const uint32_t rep_idx = g_has_rep_env ? g_rep_env : (g_skip_first ? (rep_counter - 1u) : rep_counter);
    FILE* f = fopen(g_out_path, rep_idx == 0u ? "w" : "a");
    if (!f) return;
    if (rep_idx == 0u)
    {
        fprintf(f, "rep\tshard_id\tis_c\tfiles\traw_bytes\traw_toks\texp_toks\tfns_immed\tfns_defer\tmops_immed\tmops_defer\t"
                   "open_read_tsc\tlex_pure_tsc\tintern_tsc\tpp_tsc\tstruct_tsc\tfile_scope_tsc\t"
                   "func_immed_tsc\tfunc_defer_tsc\tenc_immed_tsc\tenc_defer_tsc\ttotal_shard_tsc\tpath\n");
    }
    uint64_t tot_enc_def = 0u, tot_mops_def = 0u;
    for (uint32_t i = 0u; i < g_shard_cnt; i += 1u)
    {
        tot_enc_def += g_shards[i].encode_defer_tsc;
        tot_mops_def += g_shards[i].mops_defer;
    }
    for (uint32_t i = 0u; i < g_shard_cnt; i += 1u)
    {
        const PtShard* s = &g_shards[i];
        const uint64_t enc_def_attr = (tot_mops_def > 0u) ? (uint64_t)(((__uint128_t)tot_enc_def * s->mops_defer) / tot_mops_def) : s->encode_defer_tsc;
        const uint64_t tot = s->open_read_tsc + s->lex_pure_tsc + s->intern_tsc + s->pp_tsc + s->struct_tsc +
                             s->file_scope_tsc + s->func_body_immed_tsc + s->func_body_defer_tsc +
                             s->encode_immed_tsc + enc_def_attr;
        fprintf(f, "%u\t%u\t%u\t%u\t%u\t%llu\t%llu\t%u\t%u\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%s\n",
                rep_idx, s->shard_id, s->is_c, s->file_count, s->raw_bytes,
                (unsigned long long)s->raw_toks, (unsigned long long)s->exp_toks,
                s->fns_immed, s->fns_defer, (unsigned long long)s->mops_immed, (unsigned long long)s->mops_defer,
                (unsigned long long)s->open_read_tsc, (unsigned long long)s->lex_pure_tsc,
                (unsigned long long)s->intern_tsc, (unsigned long long)s->pp_tsc,
                (unsigned long long)s->struct_tsc, (unsigned long long)s->file_scope_tsc,
                (unsigned long long)s->func_body_immed_tsc, (unsigned long long)s->func_body_defer_tsc,
                (unsigned long long)s->encode_immed_tsc, (unsigned long long)enc_def_attr,
                (unsigned long long)tot, s->path);
    }
    fprintf(f, "%u\t65534\t0\t0\t0\t0\t0\t0\t0\t0\t0\t0\t0\t0\t0\t0\t0\t0\t0\t0\t0\t%llu\t<ELF_WRITE>\n",
            rep_idx, (unsigned long long)g_elf_write_tsc);
    fprintf(f, "%u\t65535\t0\t0\t0\t0\t0\t0\t0\t0\t0\t0\t0\t0\t0\t0\t0\t0\t0\t0\t0\t%llu\t<INIT_OVERHEAD>\n",
            rep_idx, (unsigned long long)g_init_tsc);
    fprintf(f, "%u\t65533\t0\t0\t0\t0\t0\t0\t0\t0\t0\t0\t0\t0\t0\t0\t0\t0\t0\t0\t0\t%llu\t<TOTAL_COMPILE>\n",
            rep_idx, (unsigned long long)g_total_tsc);
    fprintf(f, "%u\t65532\t0\t0\t0\t0\t0\t0\t0\t0\t0\t0\t0\t0\t0\t0\t0\t0\t0\t0\t0\t%llu\t<UNITY_THP_POP>\n",
            rep_idx, (unsigned long long)g_unity_pop_tsc);
    fprintf(f, "%u\t65531\t0\t0\t0\t0\t0\t0\t0\t0\t0\t0\t0\t0\t0\t0\t0\t0\t0\t0\t0\t%llu\t<DEFER_LOOP_OVH>\n",
            rep_idx, (unsigned long long)g_defer_ovh_tsc);
    fprintf(f, "%u\t65530\t0\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t0\t0\t0\t0\t0\t0\t0\t0\t0\t0\t0\t0\t<IO_STATS:open=%llu,read_n=%llu,read_b=%llu,mmap_n=%llu,mmap_b=%llu,vfs=%llu,hdr=%llu>\n",
            rep_idx,
            (unsigned long long)g_io_open_calls, (unsigned long long)g_io_read_bytes,
            (unsigned long long)g_io_read_files, (unsigned long long)g_io_mmap_files,
            (unsigned long long)g_io_vfs_hits, (unsigned long long)g_io_hdr_hits,
            (unsigned long long)g_io_mmap_bytes,
            (unsigned long long)g_io_open_calls, (unsigned long long)g_io_read_files,
            (unsigned long long)g_io_read_bytes, (unsigned long long)g_io_mmap_files,
            (unsigned long long)g_io_mmap_bytes, (unsigned long long)g_io_vfs_hits,
            (unsigned long long)g_io_hdr_hits);
    fclose(f);
}
