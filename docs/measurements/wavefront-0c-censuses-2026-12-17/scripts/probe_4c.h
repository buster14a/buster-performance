// Disposable Sub-Census 4C (#5270) read-only complex-template probe header.
// Zero production changes; produces 100% byte-identical .o outputs.
#ifndef BUSTER_WF_PROBE_4C_H
#define BUSTER_WF_PROBE_4C_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <x86intrin.h>

enum Wf4cRejectReason
{
    WF4C_REJ_NONE = 0,
    WF4C_REJ_HAS_PASTE = 1,
    WF4C_REJ_OUTER_SINGLE = 2,
    WF4C_REJ_NESTED_OBJ_UNCACHED = 3,
    WF4C_REJ_NESTED_OBJ_SIZE_DEP = 4,
    WF4C_REJ_NESTED_OBJ_SUBMAC = 5,
    WF4C_REJ_NESTED_FUNC = 6,
    WF4C_REJ_NESTED_DYNAMIC = 7,
    WF4C_REJ_NESTED_SINGLE_NONPLAIN = 8,
    WF4C_REJ_NESTED_EMPTY_LIMIT = 9,
    WF4C_REJ_STACK_LIMIT_128 = 10,
    WF4C_REJ_SPECIAL_TOK = 11,
    WF4C_REJ_CLEAN_CAP_OR_OTHER = 12,
    WF4C_REJ_COUNT = 13
};

static const char* const g_wf4c_rej_names[WF4C_REJ_COUNT] = {
    "NONE",
    "HAS_PASTE",
    "OUTER_MAC_SINGLE",
    "NESTED_OBJ_UNCACHED",
    "NESTED_OBJ_SIZE_OR_DEP",
    "NESTED_OBJ_SUBMAC",
    "NESTED_FUNC",
    "NESTED_DYNAMIC",
    "NESTED_SINGLE_NONPLAIN",
    "NESTED_EMPTY_LIMIT",
    "STACK_LIMIT_128",
    "SPECIAL_TOK",
    "CLEAN_CAP_OR_OTHER",
};

typedef struct Wf4cEntry Wf4cEntry;
struct Wf4cEntry
{
    uint64_t name_h;
    uint64_t def_hash;
    uint64_t uses_total;
    uint64_t uses_top_soa;
    uint64_t uses_fast_tag;
    uint64_t uses_xlist;
    uint64_t compile_tsc;
    uint64_t first_exec_tsc;
    uint64_t stream_tsc;
    uint64_t nested_param_scans;
    uint64_t nested_scan_zmm_iters;
    uint64_t nested_scan_param_hits;
    uint64_t nested_scan_tsc;
    uint32_t complex_compiles;
    uint32_t complex_compiles_top;
    uint32_t clean_compiles;
    uint32_t batch_cache_hits;
    uint32_t stream_count;
    uint32_t units_seen;
    uint32_t last_unit_id;
    uint32_t max_uses_one_unit;
    uint32_t cur_unit_uses;
    uint16_t tok_count;
    uint8_t mac_kind;
    uint8_t param_count;
    uint8_t reject_reason;
    uint8_t outcome_cm;
    uint8_t outcome_ft;
    uint8_t used;
    char name[64];
};

#define WF4C_HT_CAP 65536u
static Wf4cEntry g_wf4c_ht[WF4C_HT_CAP];
static uint32_t g_wf4c_unit_id = 1u;
static uint32_t g_wf4c_active_top_level = 0u;
static Wf4cEntry* g_wf4c_cur_complex_entry = NULL;
static Wf4cEntry* g_wf4c_timing_first_exec = NULL;
static Wf4cEntry* g_wf4c_timing_stream = NULL;
static uint64_t g_wf4c_rej_counts[WF4C_REJ_COUNT];
static uint64_t g_wf4c_total_compile_tmpl_calls = 0u;
static uint64_t g_wf4c_total_batch_hits = 0u;
static uint64_t g_wf4c_total_clean_compiles = 0u;
static uint64_t g_wf4c_total_xlist_cm8 = 0u;
static uint64_t g_wf4c_total_limit_cm8 = 0u;
static uint64_t g_wf4c_total_complex_calls = 0u;
static uint64_t g_wf4c_total_forced_stream = 0u;

// Optional Pass-2 forced-stream key set (loaded from BUSTER_4C_FORCE_STREAM_FILE)
typedef struct Wf4cForceKey Wf4cForceKey;
struct Wf4cForceKey
{
    uint64_t name_h;
    uint64_t def_hash;
    uint8_t used;
};
#define WF4C_FORCE_CAP 16384u
static Wf4cForceKey g_wf4c_force_ht[WF4C_FORCE_CAP];
static bool g_wf4c_force_inited = false;
static bool g_wf4c_force_enabled = false;

static void wf4c_init_force_list(void)
{
    if (!g_wf4c_force_inited)
    {
        g_wf4c_force_inited = true;
        const char* const p = getenv("BUSTER_4C_FORCE_STREAM_FILE");
        if (p != NULL && p[0] != '\0')
        {
            FILE* const f = fopen(p, "r");
            if (f != NULL)
            {
                unsigned long long nh = 0u;
                unsigned long long dh = 0u;
                while (fscanf(f, "%llx %llx", &nh, &dh) == 2)
                {
                    uint32_t s = (uint32_t)((nh ^ (dh * UINT64_C(0x9e3779b97f4a7c15))) & (WF4C_FORCE_CAP - 1u));
                    while (g_wf4c_force_ht[s].used != 0u) s = (s + 1u) & (WF4C_FORCE_CAP - 1u);
                    g_wf4c_force_ht[s].name_h = (uint64_t)nh;
                    g_wf4c_force_ht[s].def_hash = (uint64_t)dh;
                    g_wf4c_force_ht[s].used = 1u;
                    g_wf4c_force_enabled = true;
                }
                fclose(f);
            }
        }
    }
}

static bool wf4c_should_force_stream(uint64_t name_h, uint64_t def_hash)
{
    wf4c_init_force_list();
    bool hit = false;
    if (g_wf4c_force_enabled)
    {
        uint32_t s = (uint32_t)((name_h ^ (def_hash * UINT64_C(0x9e3779b97f4a7c15))) & (WF4C_FORCE_CAP - 1u));
        for (uint32_t pr = 0u; pr < WF4C_FORCE_CAP; pr += 1u)
        {
            if (g_wf4c_force_ht[s].used == 0u) break;
            if (g_wf4c_force_ht[s].name_h == name_h && g_wf4c_force_ht[s].def_hash == def_hash)
            {
                hit = true;
                break;
            }
            s = (s + 1u) & (WF4C_FORCE_CAP - 1u);
        }
    }
    return hit;
}

static inline uint64_t wf4c_rdtsc_fence(void)
{
    _mm_lfence();
    const uint64_t t = __rdtsc();
    _mm_lfence();
    return t;
}

static Wf4cEntry* wf4c_get_entry(WfEngine* eng, uint32_t mid, const WfMacro* mac)
{
    Wf4cEntry* out = NULL;
    if (mid != 0u && mac != NULL && mac->ident_id != 0u && mac->ident_id < eng->ident_cap)
    {
        const uint32_t id = mac->ident_id;
        const uint8_t* const nm = wf_ident_ptr(eng, id);
        const uint32_t nlen = eng->ident_str_len[id];
        const uint64_t nh = wf_hash_bytes64(nm, nlen);
        uint64_t dh = (mid < BUSTER_WF_MAX_MACROS) ? eng->macro_def_hash[mid] : 0u;
        if (dh == 0u)
        {
            dh = ((uint64_t)mac->mac_kind << 56) | ((uint64_t)mac->param_count << 48) |
                 ((uint64_t)mac->tok_count << 16) | ((uint64_t)mac->flags << 8) | UINT64_C(0x5a);
        }
        uint32_t s = (uint32_t)((nh ^ (dh * UINT64_C(0x9e3779b97f4a7c15))) & (WF4C_HT_CAP - 1u));
        for (uint32_t pr = 0u; pr < WF4C_HT_CAP; pr += 1u)
        {
            Wf4cEntry* const e = &g_wf4c_ht[s];
            if (e->used == 0u)
            {
                e->used = 1u;
                e->name_h = nh;
                e->def_hash = dh;
                e->mac_kind = mac->mac_kind;
                e->param_count = mac->param_count;
                e->tok_count = (uint16_t)(mac->tok_count < 65535u ? mac->tok_count : 65535u);
                const uint32_t cl = nlen < 63u ? nlen : 63u;
                memcpy(e->name, nm, cl);
                e->name[cl] = '\0';
                out = e;
                break;
            }
            if (e->name_h == nh && e->def_hash == dh)
            {
                out = e;
                break;
            }
            s = (s + 1u) & (WF4C_HT_CAP - 1u);
        }
    }
    return out;
}

static void wf4c_note_use(WfEngine* eng, uint32_t mid, const WfMacro* mac, uint64_t delta, uint32_t src_kind)
{
    Wf4cEntry* const e = wf4c_get_entry(eng, mid, mac);
    if (e != NULL)
    {
        e->uses_total += delta;
        if (src_kind == 0u) e->uses_top_soa += delta;
        else if (src_kind == 1u) e->uses_fast_tag += delta;
        else e->uses_xlist += delta;
        if (e->last_unit_id != g_wf4c_unit_id)
        {
            e->last_unit_id = g_wf4c_unit_id;
            e->units_seen += 1u;
            e->cur_unit_uses = (uint32_t)delta;
        }
        else
        {
            e->cur_unit_uses += (uint32_t)delta;
        }
        if (e->cur_unit_uses > e->max_uses_one_unit)
        {
            e->max_uses_one_unit = e->cur_unit_uses;
        }
    }
}

static void wf4c_note_use_id(WfEngine* eng, uint32_t ident_id, uint64_t delta, uint32_t src_kind)
{
    if (ident_id != 0u && ident_id < eng->ident_cap)
    {
        const uint32_t mid = eng->macro_of_ident[ident_id];
        if (mid != 0u)
        {
            wf4c_note_use(eng, mid, &eng->macros[mid], delta, src_kind);
        }
    }
}

static void wf4c_dump_report(void)
{
    const char* const out_path = getenv("BUSTER_4C_OUT");
    FILE* f = stderr;
    bool close_f = false;
    if (out_path != NULL && out_path[0] != '\0')
    {
        FILE* const fp = fopen(out_path, "w");
        if (fp != NULL) { f = fp; close_f = true; }
    }
    fprintf(f, "# SUMMARY\n");
    fprintf(f, "total_compile_tmpl_calls\t%llu\n", (unsigned long long)g_wf4c_total_compile_tmpl_calls);
    fprintf(f, "total_batch_hits\t%llu\n", (unsigned long long)g_wf4c_total_batch_hits);
    fprintf(f, "total_clean_compiles\t%llu\n", (unsigned long long)g_wf4c_total_clean_compiles);
    fprintf(f, "total_xlist_cm8\t%llu\n", (unsigned long long)g_wf4c_total_xlist_cm8);
    fprintf(f, "total_limit_cm8\t%llu\n", (unsigned long long)g_wf4c_total_limit_cm8);
    fprintf(f, "total_complex_calls\t%llu\n", (unsigned long long)g_wf4c_total_complex_calls);
    fprintf(f, "total_forced_stream\t%llu\n", (unsigned long long)g_wf4c_total_forced_stream);
    fprintf(f, "units_compiled\t%u\n", g_wf4c_unit_id);
    fprintf(f, "# REJECT_REASONS\n");
    for (uint32_t r = 0u; r < WF4C_REJ_COUNT; r += 1u)
    {
        fprintf(f, "rej\t%s\t%llu\n", g_wf4c_rej_names[r], (unsigned long long)g_wf4c_rej_counts[r]);
    }
    fprintf(f, "# COMPLEX_ENTRIES\n");
    fprintf(f, "name_h\tdef_hash\tname\tmac_kind\tparam_count\ttok_count\treject_reason\toutcome_cm\toutcome_ft\t"
               "complex_compiles\tcomplex_compiles_top\tbatch_hits\tunits_seen\tuses_total\tmax_uses_one_unit\t"
               "uses_soa\tuses_fast_tag\tuses_xlist\tcompile_tsc\tfirst_exec_tsc\tstream_count\tstream_tsc\t"
               "nested_scans\tnested_zmm_iters\tnested_param_hits\tnested_scan_tsc\n");
    for (uint32_t i = 0u; i < WF4C_HT_CAP; i += 1u)
    {
        const Wf4cEntry* const e = &g_wf4c_ht[i];
        if (e->used != 0u && (e->complex_compiles != 0u || e->stream_count != 0u))
        {
            fprintf(f, "%016llx\t%016llx\t%s\t%u\t%u\t%u\t%s\t%u\t%u\t%u\t%u\t%u\t%u\t%llu\t%u\t%llu\t%llu\t%llu\t%llu\t%llu\t%u\t%llu\t%llu\t%llu\t%llu\t%llu\n",
                    (unsigned long long)e->name_h,
                    (unsigned long long)e->def_hash,
                    e->name,
                    (unsigned)e->mac_kind,
                    (unsigned)e->param_count,
                    (unsigned)e->tok_count,
                    g_wf4c_rej_names[e->reject_reason < WF4C_REJ_COUNT ? e->reject_reason : 0u],
                    (unsigned)e->outcome_cm,
                    (unsigned)e->outcome_ft,
                    e->complex_compiles,
                    e->complex_compiles_top,
                    e->batch_cache_hits,
                    e->units_seen,
                    (unsigned long long)e->uses_total,
                    e->max_uses_one_unit,
                    (unsigned long long)e->uses_top_soa,
                    (unsigned long long)e->uses_fast_tag,
                    (unsigned long long)e->uses_xlist,
                    (unsigned long long)e->compile_tsc,
                    (unsigned long long)e->first_exec_tsc,
                    e->stream_count,
                    (unsigned long long)e->stream_tsc,
                    (unsigned long long)e->nested_param_scans,
                    (unsigned long long)e->nested_scan_zmm_iters,
                    (unsigned long long)e->nested_scan_param_hits,
                    (unsigned long long)e->nested_scan_tsc);
        }
    }
    fflush(f);
    if (close_f) fclose(f);
}

#endif
