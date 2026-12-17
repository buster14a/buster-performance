// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Exact prefix-tree, leading-#define pooling (#5216), and common-prefix sharing (#5225)
// simulator & analyzer driven by 9700X measured per-unit cycles.
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_UNITS 2048
#define MAX_DIRS 64
#define MAX_STR 128
#define MAX_NODES 8192

typedef struct UnitRec UnitRec;
struct UnitRec
{
    uint32_t idx;
    char path[256];
    char dir_path[256];
    char action[32];
    int32_t ent_id;
    int32_t prev_ent_id;
    uint32_t same_ent;
    uint32_t pre_mac_clean;
    uint32_t cap_live;
    uint32_t did_restore;
    uint32_t did_capture;
    uint32_t did_cap_refused;
    char refusal_reason[128];
    uint32_t did_chain;
    uint32_t scan_blen;
    uint32_t scan_lines;
    uint32_t matched_lines;
    uint32_t trailing_lines;
    uint32_t quoted;
    uint32_t hoist_cnt;
    uint32_t hoist_ok;
    char scan_stop[32];
    uint32_t raw_n_dirs;
    uint32_t raw_n_inc;
    uint32_t lead_def_empty;
    uint32_t lead_def_val;
    uint32_t lead_def_complex;
    uint32_t lead_other_pp;
    uint32_t cp_lines;
    uint32_t cp_bytes;
    int32_t lca_ready_id;

    uint64_t cyc_reset;
    uint64_t cyc_scan;
    uint64_t cyc_cap_chain_rest;
    uint64_t cyc_cap_compile;
    uint64_t cyc_cap_pack;
    uint64_t cyc_restore;
    uint64_t cyc_compile;
    uint64_t cyc_write_elf;
    uint64_t stg_read;
    uint64_t stg_lex;
    uint64_t stg_intern;
    uint64_t stg_pp;
    uint64_t stg_struct;
    uint64_t stg_file_scope;
    uint64_t stg_func_body;
    uint64_t stg_encode;
    uint64_t stg_elf_write;
    uint64_t hdr_fe_cyc;

    // From nopool run (same unit idx)
    uint64_t nopool_fe_cyc;
    uint64_t nopool_hdr_fe_cyc;
    uint64_t nopool_compile_cyc;

    // Parsed leading directives from leading_dirs.tsv
    uint32_t n_raw;
    char raw_tok[MAX_DIRS][MAX_STR];
    char hoisted_names[256];
    char hoist_fail[128];
};

static UnitRec g_u[MAX_UNITS];
static uint32_t g_nu = 0u;

static char* next_tab(char** p)
{
    char* const s = *p;
    if (s == NULL) return "";
    char* const tab = strchr(s, '\t');
    if (tab != NULL)
    {
        *tab = '\0';
        *p = tab + 1;
    }
    else
    {
        char* const nl = strpbrk(s, "\r\n");
        if (nl != NULL) *nl = '\0';
        *p = NULL;
    }
    return s;
}

static bool load_units_tsv(const char* path, bool is_nopool)
{
    FILE* const f = fopen(path, "rb");
    if (f == NULL) return false;
    char line[16384];
    if (fgets(line, sizeof(line), f) == NULL) { fclose(f); return false; }
    while (fgets(line, sizeof(line), f) != NULL)
    {
        char* p = line;
        const uint32_t idx = (uint32_t)strtoul(next_tab(&p), NULL, 10);
        if (idx >= MAX_UNITS) continue;
        UnitRec* const u = &g_u[idx];
        const char* upath = next_tab(&p);
        (void)next_tab(&p); // src_bytes
        const char* action = next_tab(&p);
        const int32_t ent_id = (int32_t)strtol(next_tab(&p), NULL, 10);
        const int32_t prev_ent_id = (int32_t)strtol(next_tab(&p), NULL, 10);
        const uint32_t same_ent = (uint32_t)strtoul(next_tab(&p), NULL, 10);
        const uint32_t pre_mac_clean = (uint32_t)strtoul(next_tab(&p), NULL, 10);
        (void)next_tab(&p); // pre_mut_mask
        const uint32_t cap_live = (uint32_t)strtoul(next_tab(&p), NULL, 10);
        const uint32_t did_restore = (uint32_t)strtoul(next_tab(&p), NULL, 10);
        const uint32_t did_capture = (uint32_t)strtoul(next_tab(&p), NULL, 10);
        const uint32_t did_cap_ref = (uint32_t)strtoul(next_tab(&p), NULL, 10);
        const char* ref_why = next_tab(&p);
        const uint32_t did_chain = (uint32_t)strtoul(next_tab(&p), NULL, 10);
        (void)next_tab(&p); // chain_parent_id
        const uint32_t scan_blen = (uint32_t)strtoul(next_tab(&p), NULL, 10);
        const uint32_t scan_lines = (uint32_t)strtoul(next_tab(&p), NULL, 10);
        const uint32_t matched_lines = (uint32_t)strtoul(next_tab(&p), NULL, 10);
        const uint32_t trailing_lines = (uint32_t)strtoul(next_tab(&p), NULL, 10);
        const uint32_t quoted = (uint32_t)strtoul(next_tab(&p), NULL, 10);
        const uint32_t hoist_cnt = (uint32_t)strtoul(next_tab(&p), NULL, 10);
        const uint32_t hoist_ok = (uint32_t)strtoul(next_tab(&p), NULL, 10);
        const char* scan_stop = next_tab(&p);
        const uint32_t raw_n_dirs = (uint32_t)strtoul(next_tab(&p), NULL, 10);
        const uint32_t raw_n_inc = (uint32_t)strtoul(next_tab(&p), NULL, 10);
        const uint32_t lde = (uint32_t)strtoul(next_tab(&p), NULL, 10);
        const uint32_t ldv = (uint32_t)strtoul(next_tab(&p), NULL, 10);
        const uint32_t ldc = (uint32_t)strtoul(next_tab(&p), NULL, 10);
        const uint32_t lop = (uint32_t)strtoul(next_tab(&p), NULL, 10);
        (void)next_tab(&p); // full_hdr_end
        (void)next_tab(&p); // prev_lines
        (void)next_tab(&p); // cur_lines
        const uint32_t cp_lines = (uint32_t)strtoul(next_tab(&p), NULL, 10);
        const uint32_t cp_bytes = (uint32_t)strtoul(next_tab(&p), NULL, 10);
        const int32_t lca_ready = (int32_t)strtol(next_tab(&p), NULL, 10);
        const uint64_t cyc_reset = strtoull(next_tab(&p), NULL, 10);
        for (int k = 0; k < 7; k += 1) (void)next_tab(&p); // reset sub-phases
        const uint64_t cyc_scan = strtoull(next_tab(&p), NULL, 10);
        const uint64_t cyc_ccr = strtoull(next_tab(&p), NULL, 10);
        const uint64_t cyc_cc = strtoull(next_tab(&p), NULL, 10);
        const uint64_t cyc_cp = strtoull(next_tab(&p), NULL, 10);
        const uint64_t cyc_rest = strtoull(next_tab(&p), NULL, 10);
        const uint64_t cyc_comp = strtoull(next_tab(&p), NULL, 10);
        const uint64_t cyc_welf = strtoull(next_tab(&p), NULL, 10);
        const uint64_t s_read = strtoull(next_tab(&p), NULL, 10);
        const uint64_t s_lex = strtoull(next_tab(&p), NULL, 10);
        const uint64_t s_int = strtoull(next_tab(&p), NULL, 10);
        const uint64_t s_pp = strtoull(next_tab(&p), NULL, 10);
        const uint64_t s_str = strtoull(next_tab(&p), NULL, 10);
        const uint64_t s_fs = strtoull(next_tab(&p), NULL, 10);
        const uint64_t s_fb = strtoull(next_tab(&p), NULL, 10);
        const uint64_t s_enc = strtoull(next_tab(&p), NULL, 10);
        const uint64_t s_ew = strtoull(next_tab(&p), NULL, 10);
        const uint64_t hdr_fe = strtoull(next_tab(&p), NULL, 10);

        if (!is_nopool)
        {
            u->idx = idx;
            snprintf(u->path, sizeof(u->path), "%s", upath);
            snprintf(u->action, sizeof(u->action), "%s", action);
            u->ent_id = ent_id;
            u->prev_ent_id = prev_ent_id;
            u->same_ent = same_ent;
            u->pre_mac_clean = pre_mac_clean;
            u->cap_live = cap_live;
            u->did_restore = did_restore;
            u->did_capture = did_capture;
            u->did_cap_refused = did_cap_ref;
            snprintf(u->refusal_reason, sizeof(u->refusal_reason), "%s", ref_why);
            u->did_chain = did_chain;
            u->scan_blen = scan_blen;
            u->scan_lines = scan_lines;
            u->matched_lines = matched_lines;
            u->trailing_lines = trailing_lines;
            u->quoted = quoted;
            u->hoist_cnt = hoist_cnt;
            u->hoist_ok = hoist_ok;
            snprintf(u->scan_stop, sizeof(u->scan_stop), "%s", scan_stop);
            u->raw_n_dirs = raw_n_dirs;
            u->raw_n_inc = raw_n_inc;
            u->lead_def_empty = lde;
            u->lead_def_val = ldv;
            u->lead_def_complex = ldc;
            u->lead_other_pp = lop;
            u->cp_lines = cp_lines;
            u->cp_bytes = cp_bytes;
            u->lca_ready_id = lca_ready;
            u->cyc_reset = cyc_reset;
            u->cyc_scan = cyc_scan;
            u->cyc_cap_chain_rest = cyc_ccr;
            u->cyc_cap_compile = cyc_cc;
            u->cyc_cap_pack = cyc_cp;
            u->cyc_restore = cyc_rest;
            u->cyc_compile = cyc_comp;
            u->cyc_write_elf = cyc_welf;
            u->stg_read = s_read;
            u->stg_lex = s_lex;
            u->stg_intern = s_int;
            u->stg_pp = s_pp;
            u->stg_struct = s_str;
            u->stg_file_scope = s_fs;
            u->stg_func_body = s_fb;
            u->stg_encode = s_enc;
            u->stg_elf_write = s_ew;
            u->hdr_fe_cyc = hdr_fe;
            if (idx + 1u > g_nu) g_nu = idx + 1u;
        }
        else
        {
            u->nopool_fe_cyc = s_lex + s_int + s_pp + s_fs;
            u->nopool_hdr_fe_cyc = hdr_fe;
            u->nopool_compile_cyc = cyc_comp;
        }
    }
    fclose(f);
    return true;
}

static bool load_leading_dirs(const char* path)
{
    FILE* const f = fopen(path, "rb");
    if (f == NULL) return false;
    char line[16384];
    if (fgets(line, sizeof(line), f) == NULL) { fclose(f); return false; }
    while (fgets(line, sizeof(line), f) != NULL)
    {
        char* p = line;
        const uint32_t idx = (uint32_t)strtoul(next_tab(&p), NULL, 10);
        if (idx >= MAX_UNITS) continue;
        UnitRec* const u = &g_u[idx];
        (void)next_tab(&p); // unit_path
        const char* dirp = next_tab(&p);
        snprintf(u->dir_path, sizeof(u->dir_path), "%s", dirp);
        for (int k = 0; k < 6; k += 1) (void)next_tab(&p);
        const char* hnames = next_tab(&p);
        const char* hfail = next_tab(&p);
        const char* rdirs = next_tab(&p);
        snprintf(u->hoisted_names, sizeof(u->hoisted_names), "%s", hnames);
        snprintf(u->hoist_fail, sizeof(u->hoist_fail), "%s", hfail);
        u->n_raw = 0u;
        if (rdirs[0] != '\0' && strcmp(rdirs, "-") != 0)
        {
            char copy[8192];
            snprintf(copy, sizeof(copy), "%s", rdirs);
            char* s = copy;
            while (s != NULL && *s != '\0' && u->n_raw < MAX_DIRS)
            {
                char* semi = strchr(s, ';');
                if (semi != NULL) *semi = '\0';
                const size_t slen = strlen(s);
                const size_t cp = slen < (MAX_STR - 1u) ? slen : (MAX_STR - 1u);
                memcpy(u->raw_tok[u->n_raw], s, cp);
                u->raw_tok[u->n_raw][cp] = '\0';
                u->n_raw += 1u;
                s = (semi != NULL) ? (semi + 1) : NULL;
            }
        }
    }
    fclose(f);
    return true;
}

// Build a canonical sequence of include-bounded prefix keys for unit u under a given policy:
//   policy 0 = stock (stop at complex define / other_pp; hoist empty defines before first #include except tested ones)
//   policy 1 = #5216 leading-#define pooling (hoist ALL unreferenced empty+valued+complex leading #defines before first #include,
//              keeping only known header-tested defines like LUA_CORE / _GNU_SOURCE / _BSD_SOURCE / _POSIX_C_SOURCE / __NEED_* / etc.)
static bool is_known_header_tested_define(const char* name)
{
    static const char* const tested[] = {
        "LUA_CORE", "LUA_LIB", "_GNU_SOURCE", "_BSD_SOURCE", "_DEFAULT_SOURCE",
        "_POSIX_C_SOURCE", "_XOPEN_SOURCE", "_ALL_SOURCE", "_FILE_OFFSET_BITS",
        "__SYSCALL_LL_E", "SYSCALL_NO_TLS", "USE_REAL_PTHREAD",
    };
    for (size_t i = 0u; i < sizeof(tested) / sizeof(tested[0]); i += 1u)
    {
        if (strcmp(name, tested[i]) == 0) return true;
    }
    if (strncmp(name, "__NEED_", 7u) == 0 || strncmp(name, "_POSIX_", 7u) == 0 ||
        strncmp(name, "LUA_USE_", 8u) == 0 || strncmp(name, "FEATURE_", 8u) == 0)
    {
        return true;
    }
    return false;
}

typedef struct PrefixKey PrefixKey;
struct PrefixKey
{
    char key[1024];
    uint32_t depth; // number of #includes covered
};

static uint32_t build_unit_prefixes(const UnitRec* u, bool hoist_all_untested_defines, PrefixKey* out, uint32_t max_out)
{
    char acc[1024];
    uint32_t apos = 0u;
    acc[0] = '\0';
    bool has_quoted = false;
    uint32_t n_inc = 0u;
    uint32_t out_n = 0u;
    for (uint32_t i = 0u; i < u->n_raw; i += 1u)
    {
        const char* const tok = u->raw_tok[i];
        if (strncmp(tok, "IA:", 3u) == 0 || strncmp(tok, "IQ:", 3u) == 0)
        {
            if (strncmp(tok, "IQ:", 3u) == 0) has_quoted = true;
            if (apos + strlen(tok) + 2u >= sizeof(acc)) break;
            if (apos > 0u) acc[apos++] = ';';
            apos += (uint32_t)snprintf(acc + apos, sizeof(acc) - apos, "%s", tok);
            n_inc += 1u;
            if (out_n < max_out)
            {
                if (has_quoted)
                {
                    snprintf(out[out_n].key, sizeof(out[out_n].key), "%s|DIR=%s", acc, u->dir_path);
                }
                else
                {
                    snprintf(out[out_n].key, sizeof(out[out_n].key), "%s", acc);
                }
                out[out_n].depth = n_inc;
                out_n += 1u;
            }
        }
        else if (strncmp(tok, "DE:", 3u) == 0 || strncmp(tok, "DV:", 3u) == 0 || strncmp(tok, "DC:", 3u) == 0)
        {
            char nm[128];
            const char* const body = tok + 3;
            const char* const eq = strchr(body, '=');
            const size_t nlen = (eq != NULL) ? (size_t)(eq - body) : strlen(body);
            const size_t cp = nlen < sizeof(nm) - 1u ? nlen : sizeof(nm) - 1u;
            memcpy(nm, body, cp);
            nm[cp] = '\0';

            const bool is_empty = (tok[1] == 'E');
            const bool is_complex = (tok[1] == 'C');
            const bool tested = is_known_header_tested_define(nm) ||
                                (strcmp(u->hoist_fail, nm) == 0);
            if (hoist_all_untested_defines)
            {
                if (n_inc == 0u && !tested)
                {
                    continue; // hoisted out of preamble key!
                }
                if (is_complex)
                {
                    break;
                }
            }
            else
            {
                if (is_complex) break;
                if (n_inc == 0u && is_empty && !tested) continue;
            }
            if (apos + strlen(tok) + 2u >= sizeof(acc)) break;
            if (apos > 0u) acc[apos++] = ';';
            apos += (uint32_t)snprintf(acc + apos, sizeof(acc) - apos, "%s", tok);
        }
        else
        {
            // Other preprocessor directive (#if/#ifdef/#undef/#pragma): stops preamble block
            break;
        }
    }
    return out_n;
}

typedef struct SimNode SimNode;
struct SimNode
{
    char key[1024];
    uint32_t depth;
    uint32_t seen_cnt;
    bool ready;
    uint32_t hits;
};

static SimNode g_nodes[MAX_NODES];
static uint32_t g_nnodes = 0u;

static int32_t find_or_add_node(const char* key, uint32_t depth, bool add)
{
    for (uint32_t i = 0u; i < g_nnodes; i += 1u)
    {
        if (strcmp(g_nodes[i].key, key) == 0) return (int32_t)i;
    }
    if (!add || g_nnodes >= MAX_NODES) return -1;
    const uint32_t id = g_nnodes++;
    snprintf(g_nodes[id].key, sizeof(g_nodes[id].key), "%s", key);
    g_nodes[id].depth = depth;
    g_nodes[id].seen_cnt = 0u;
    g_nodes[id].ready = false;
    g_nodes[id].hits = 0u;
    return (int32_t)id;
}

static void run_simulation(const char* label, bool hoist_all_defines, uint32_t max_depth, uint32_t prefix_cap_thresh,
                           double avg_cap_cost, double avg_rest_cost)
{
    g_nnodes = 0u;
    uint32_t full_hits = 0u, partial_hits = 0u, misses = 0u, no_block = 0u, captures = 0u;
    uint64_t total_inc_lines = 0u, covered_inc_lines = 0u;
    double gross_fe_saved = 0.0;
    double net_saved = 0.0;

    for (uint32_t ui = 0u; ui < g_nu; ui += 1u)
    {
        const UnitRec* const u = &g_u[ui];
        PrefixKey pks[MAX_DIRS];
        const uint32_t npk = build_unit_prefixes(u, hoist_all_defines, pks, MAX_DIRS);
        total_inc_lines += u->raw_n_inc;
        if (npk == 0u)
        {
            no_block += 1u;
            continue;
        }
        const uint32_t eff_lim = (max_depth == 0u || npk < max_depth) ? npk : max_depth;
        int32_t best_ready = -1;
        uint32_t best_ready_depth = 0u;
        int32_t best_cap = -1;
        uint32_t best_cap_depth = 0u;

        for (int32_t i = (int32_t)eff_lim - 1; i >= 0; i -= 1)
        {
            const int32_t nid = find_or_add_node(pks[i].key, pks[i].depth, false);
            if (nid < 0) continue;
            if (g_nodes[nid].ready)
            {
                if (best_ready < 0) { best_ready = nid; best_ready_depth = pks[i].depth; }
            }
            else if (best_ready < 0 && best_cap < 0)
            {
                const uint32_t thresh = ((uint32_t)i == npk - 1u) ? 1u : (prefix_cap_thresh - 1u);
                if (g_nodes[nid].seen_cnt >= thresh)
                {
                    best_cap = nid;
                    best_cap_depth = pks[i].depth;
                }
            }
        }
        // Register seen counts for all prefixes <= eff_lim
        for (uint32_t i = 0u; i < eff_lim; i += 1u)
        {
            const int32_t nid = find_or_add_node(pks[i].key, pks[i].depth, true);
            if (nid >= 0) g_nodes[nid].seen_cnt += 1u;
        }
        bool did_cap = false;
        uint32_t chain_parent_depth = 0u;
        if (best_cap >= 0 && best_cap_depth > best_ready_depth)
        {
            chain_parent_depth = best_ready_depth;
            g_nodes[best_cap].ready = true;
            captures += 1u;
            did_cap = true;
            best_ready = best_cap;
            best_ready_depth = best_cap_depth;
        }
        const double unit_full_hdr_cyc = (u->nopool_fe_cyc > (u->stg_lex + u->stg_intern + u->stg_pp + u->stg_file_scope) &&
                                          strcmp(u->action, "restored") == 0)
                                             ? (double)(u->nopool_fe_cyc - (u->stg_lex + u->stg_intern + u->stg_pp + u->stg_file_scope))
                                             : (double)u->nopool_hdr_fe_cyc;
        if (best_ready >= 0)
        {
            g_nodes[best_ready].hits += 1u;
            covered_inc_lines += best_ready_depth;
            const double frac = (u->raw_n_inc > 0u) ? ((double)best_ready_depth / (double)u->raw_n_inc) : 1.0;
            const double saved = unit_full_hdr_cyc * (frac > 1.0 ? 1.0 : frac);
            if (did_cap)
            {
                const double cfrac = (u->raw_n_inc > 0u) ? ((double)chain_parent_depth / (double)u->raw_n_inc) : 0.0;
                const double csaved = unit_full_hdr_cyc * (cfrac > 1.0 ? 1.0 : cfrac);
                gross_fe_saved += csaved;
                net_saved += csaved - avg_cap_cost - (chain_parent_depth > 0u ? avg_rest_cost : 0.0);
            }
            else
            {
                gross_fe_saved += saved;
                net_saved += saved - avg_rest_cost;
            }
            if (best_ready_depth == u->raw_n_inc) full_hits += 1u;
            else partial_hits += 1u;
        }
        else
        {
            misses += 1u;
        }
    }
    printf("SIM\t%s\t%u\t%u\t%u\t%u\t%u\t%u\t%llu\t%llu\t%.0f\t%.0f\n",
           label, max_depth, prefix_cap_thresh, full_hits, partial_hits, misses, no_block,
           (unsigned long long)captures, (unsigned long long)covered_inc_lines,
           gross_fe_saved, net_saved);
}

int main(int argc, char** argv)
{
    if (argc != 5)
    {
        fprintf(stderr, "usage: prefix_tree_sim <corpus_name> <units_pooled.tsv> <units_nopool.tsv> <leading_dirs.tsv>\n");
        return 1;
    }
    const char* const cname = argv[1];
    if (!load_units_tsv(argv[2], false) || !load_units_tsv(argv[3], true) || !load_leading_dirs(argv[4]))
    {
        fprintf(stderr, "failed loading inputs\n");
        return 1;
    }

    // Build global corpus frequency table of every stock prefix (to classify first-sight with shared prefix vs unique)
    g_nnodes = 0u;
    for (uint32_t ui = 0u; ui < g_nu; ui += 1u)
    {
        PrefixKey pks[MAX_DIRS];
        const uint32_t npk = build_unit_prefixes(&g_u[ui], false, pks, MAX_DIRS);
        for (uint32_t i = 0u; i < npk; i += 1u)
        {
            const int32_t nid = find_or_add_node(pks[i].key, pks[i].depth, true);
            if (nid >= 0) g_nodes[nid].seen_cnt += 1u;
        }
    }

    // Mutually-exclusive stock breakdown + exact FE cycles
    enum {
        B_FULL_REST = 0, B_FULL_CAPLIVE, B_PARTIAL_PREFIX,
        B_MISS_FIRST_SHARED_PFX, B_MISS_FIRST_UNIQUE,
        B_MISS_NOBLK_LEAD_DEF, B_MISS_NOBLK_OTHER_PP, B_MISS_NOBLK_NO_INC,
        B_MISS_HOIST_TOUCHED, B_MISS_REFUSED, B_MISS_OTHER, B_COUNT
    };
    const char* bnames[B_COUNT] = {
        "full_hit_restore", "full_hit_cap_live", "partial_prefix_hit",
        "miss_first_sight_shared_prefix", "miss_first_sight_zero_shared_prefix",
        "miss_noblock_leading_define", "miss_noblock_leading_other_pp", "miss_noblock_no_include_or_ccode",
        "miss_hoist_touched", "miss_refused", "miss_other"
    };
    uint64_t bcnt[B_COUNT] = { 0 }, b_fe[B_COUNT] = { 0 }, b_hdr_fe[B_COUNT] = { 0 };
    uint64_t b_nopool_fe[B_COUNT] = { 0 }, b_comp[B_COUNT] = { 0 };

    double sum_cap_pack = 0.0, sum_rest_cyc = 0.0;
    uint64_t n_caps = 0u, n_rests = 0u;
    uint64_t full_hit_nopool_fe = 0u, full_hit_pooled_fe = 0u, full_hit_nopool_hdr = 0u;

    for (uint32_t ui = 0u; ui < g_nu; ui += 1u)
    {
        const UnitRec* const u = &g_u[ui];
        const uint64_t fe = u->stg_lex + u->stg_intern + u->stg_pp + u->stg_file_scope;
        if (u->did_capture) { sum_cap_pack += (double)u->cyc_cap_pack; n_caps += 1u; }
        if (u->did_restore && !u->cap_live) { sum_rest_cyc += (double)u->cyc_restore; n_rests += 1u; }

        int b = B_MISS_OTHER;
        if (strcmp(u->action, "restored") == 0)
        {
            b = u->cap_live ? B_FULL_CAPLIVE : B_FULL_REST;
            if (!u->cap_live)
            {
                full_hit_nopool_fe += u->nopool_fe_cyc;
                full_hit_pooled_fe += fe;
                full_hit_nopool_hdr += u->nopool_hdr_fe_cyc;
            }
        }
        else if (strcmp(u->action, "prefix") == 0)
        {
            b = B_PARTIAL_PREFIX;
        }
        else if (strcmp(u->action, "hoist-touched") == 0)
        {
            b = B_MISS_HOIST_TOUCHED;
        }
        else if (u->did_cap_refused)
        {
            b = B_MISS_REFUSED;
        }
        else if (strcmp(u->action, "no-block") == 0)
        {
            if (u->raw_n_inc == 0u) b = B_MISS_NOBLK_NO_INC;
            else if (u->lead_def_empty + u->lead_def_val + u->lead_def_complex > 0u && u->lead_other_pp == 0u)
                b = B_MISS_NOBLK_LEAD_DEF;
            else if (u->lead_other_pp > 0u) b = B_MISS_NOBLK_OTHER_PP;
            else b = B_MISS_NOBLK_NO_INC;
        }
        else if (strcmp(u->action, "first-or-full") == 0 || strcmp(u->action, "plain") == 0)
        {
            PrefixKey pks[MAX_DIRS];
            const uint32_t npk = build_unit_prefixes(u, false, pks, MAX_DIRS);
            bool any_shared = false;
            for (uint32_t i = 0u; i < npk; i += 1u)
            {
                const int32_t nid = find_or_add_node(pks[i].key, pks[i].depth, false);
                if (nid >= 0 && g_nodes[nid].seen_cnt >= 2u) { any_shared = true; break; }
            }
            b = any_shared ? B_MISS_FIRST_SHARED_PFX : B_MISS_FIRST_UNIQUE;
        }
        bcnt[b] += 1u;
        b_fe[b] += fe;
        b_hdr_fe[b] += u->hdr_fe_cyc;
        b_nopool_fe[b] += u->nopool_fe_cyc;
        b_comp[b] += u->cyc_compile;
    }

    const double avg_cap = n_caps > 0u ? (sum_cap_pack / (double)n_caps) : 20000.0;
    const double avg_rest = n_rests > 0u ? (sum_rest_cyc / (double)n_rests) : 5000.0;

    printf("# CORPUS %s units=%u avg_cap_pack_cyc=%.1f avg_restore_cyc=%.1f\n", cname, g_nu, avg_cap, avg_rest);
    printf("# FULL_HIT_CALIBRATION nopool_fe=%llu pooled_fe=%llu exact_saved_fe=%lld nopool_hdr_fe=%llu\n",
           (unsigned long long)full_hit_nopool_fe, (unsigned long long)full_hit_pooled_fe,
           (long long)(full_hit_nopool_fe - full_hit_pooled_fe), (unsigned long long)full_hit_nopool_hdr);
    printf("KIND\tbucket\tunits\tpooled_fe_cyc\tpooled_hdr_fe_cyc\tnopool_fe_cyc\tcompile_cyc\n");
    for (int b = 0; b < B_COUNT; b += 1)
    {
        printf("BREAKDOWN\t%s\t%llu\t%llu\t%llu\t%llu\t%llu\n",
               bnames[b], (unsigned long long)bcnt[b], (unsigned long long)b_fe[b],
               (unsigned long long)b_hdr_fe[b], (unsigned long long)b_nopool_fe[b], (unsigned long long)b_comp[b]);
    }

    printf("KIND\tmode\tmax_depth\tcap_thresh\tfull_hits\tpartial_hits\tmisses\tno_block\tcaptures\tcovered_inc_lines\tgross_fe_saved\tnet_saved\n");
    run_simulation("stock_exact", false, 0u, 3u, avg_cap, avg_rest);
    run_simulation("5216_lead_define_stock_thresh", true, 0u, 3u, avg_cap, avg_rest);
    run_simulation("5225_pfx_tree_d1_t2", false, 1u, 2u, avg_cap, avg_rest);
    run_simulation("5225_pfx_tree_d2_t2", false, 2u, 2u, avg_cap, avg_rest);
    run_simulation("5225_pfx_tree_d3_t2", false, 3u, 2u, avg_cap, avg_rest);
    run_simulation("5225_pfx_tree_dN_t2", false, 0u, 2u, avg_cap, avg_rest);
    run_simulation("combined_5216_5225_d1_t2", true, 1u, 2u, avg_cap, avg_rest);
    run_simulation("combined_5216_5225_d2_t2", true, 2u, 2u, avg_cap, avg_rest);
    run_simulation("combined_5216_5225_dN_t2", true, 0u, 2u, avg_cap, avg_rest);
    return 0;
}
