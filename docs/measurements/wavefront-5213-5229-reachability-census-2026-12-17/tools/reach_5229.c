// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Exact #5229 closed-executable reachability graph solver (from main).
// Combines probe_census TSV dumps across all TUs of a closed executable PLUS any extra
// ELF64 .o objects (e.g. RAD's blake3_*.S), resolves cross-TU global/weak symbols & aliases,
// and computes exact reachability under:
//   Model 1: Exact symbol-level GC reachability (functions + .data objects from main/keep/ctor)
//   Model 2: Conservative reachability (all file-scope .rela.data targets treated as roots)

#include <elf.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>

typedef struct WNode WNode;
struct WNode
{
    uint32_t tu_id;
    uint32_t local_sym_idx;
    char name[192];
    uint8_t bind;  // 0=LOCAL, 1=GLOBAL, 2=WEAK
    uint8_t type;  // STT_FUNC=2, STT_OBJECT=1, STT_TLS=6
    uint16_t shndx; // 0=UNDEF, 1=.text, 2=.rodata, 3=.data, 4=.bss, ...
    uint32_t value, size;
    // Linked FN metadata (if STT_FUNC from wavefront TSV)
    bool has_fn;
    uint8_t is_static, is_inline, is_keep, was_lowered;
    uint32_t fn_idx;
    uint32_t body_exp_toks;
    uint64_t lower_tsc;
    uint64_t fn_mops;
    // Edges (adjacency list of global node indices)
    uint32_t* edges;
    uint32_t edge_cnt, edge_cap;
    // Reachability flags
    uint8_t live_m1;
    uint8_t live_m2;
};

typedef struct RawRel RawRel;
struct RawRel
{
    uint32_t tu_id;
    uint32_t offset;
    uint32_t target_sym;
    char target_name[192];
    int32_t addend;
    int32_t owner_fn;
    uint8_t is_data;
};

typedef struct RawAlias RawAlias;
struct RawAlias
{
    uint32_t tu_id;
    uint32_t asym, tsym;
};

typedef struct UnemitStat UnemitStat;
struct UnemitStat
{
    uint64_t cnt;
    uint64_t body_exp_toks;
};

static WNode* g_nodes = NULL;
static uint32_t g_ncnt = 0u, g_ncap = 0u;

static RawRel* g_rels = NULL;
static uint32_t g_rcnt = 0u, g_rcap = 0u;

static RawAlias* g_als = NULL;
static uint32_t g_acnt = 0u, g_acap = 0u;

static uint64_t g_tu_total_exp_toks = 0u;
static uint64_t g_tu_total_fb_tsc = 0u;
static uint64_t g_tu_total_enc_tsc = 0u;
static uint64_t g_tu_total_mops = 0u;
static uint64_t g_tu_total_text = 0u;
static UnemitStat g_unemit_static = { 0, 0 };

static uint32_t add_node(const WNode* n)
{
    if (g_ncnt >= g_ncap)
    {
        g_ncap = g_ncap ? g_ncap * 2u : 32768u;
        g_nodes = (WNode*)realloc(g_nodes, g_ncap * sizeof(WNode));
    }
    g_nodes[g_ncnt] = *n;
    return g_ncnt++;
}

static void add_edge(uint32_t u, uint32_t v)
{
    if (u == UINT32_MAX || v == UINT32_MAX || u == v)
    {
        return;
    }
    WNode* const n = &g_nodes[u];
    for (uint32_t i = 0u; i < n->edge_cnt; i += 1u)
    {
        if (n->edges[i] == v)
        {
            return;
        }
    }
    if (n->edge_cnt >= n->edge_cap)
    {
        n->edge_cap = n->edge_cap ? n->edge_cap * 2u : 8u;
        n->edges = (uint32_t*)realloc(n->edges, n->edge_cap * sizeof(uint32_t));
    }
    n->edges[n->edge_cnt++] = v;
}

static void load_tsv(const char* path, uint32_t* tu_base_io)
{
    FILE* const fp = fopen(path, "r");
    if (fp == NULL)
    {
        perror(path);
        exit(1);
    }
    const uint32_t tu_off = *tu_base_io;
    uint32_t max_tu_seen = 0u;

    // Temporary per-TU FN metadata table
    typedef struct FnMeta {
        uint32_t tu_id, fn_idx, sym_idx, body_exp_toks;
        uint8_t is_static, is_inline, is_keep, was_lowered;
        uint64_t lower_tsc, fn_mops;
    } FnMeta;
    FnMeta* fms = NULL;
    uint32_t fm_cnt = 0u, fm_cap = 0u;

    char line[4096];
    while (fgets(line, sizeof(line), fp) != NULL)
    {
        if (strncmp(line, "TU\t", 3u) == 0)
        {
            unsigned tu_id = 0u, is_u = 0u, pre_r = 0u, text_u = 0u;
            unsigned long long msb = 0, lb = 0, sib = 0, rtok = 0, itok = 0, iid = 0, etok = 0, me = 0, mops = 0;
            unsigned long long ist = 0, dct = 0, tl = 0, ti = 0, tp = 0, ts = 0, tfs = 0, tfb = 0, te = 0;
            char pbuf[512];
            if (sscanf(line, "TU\t%u\t%511[^\t]\t%u\t%u\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%u\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu",
                       &tu_id, pbuf, &is_u, &pre_r, &msb, &lb, &sib, &rtok, &itok, &iid, &etok, &me, &mops, &text_u,
                       &ist, &dct, &tl, &ti, &tp, &ts, &tfs, &tfb, &te) == 23)
            {
                if (tu_id > max_tu_seen) { max_tu_seen = tu_id; }
                g_tu_total_exp_toks += etok;
                g_tu_total_mops += mops;
                g_tu_total_text += text_u;
                g_tu_total_fb_tsc += tfb;
                g_tu_total_enc_tsc += te;
            }
        }
        else if (strncmp(line, "FN\t", 3u) == 0)
        {
            unsigned tu_id = 0, fidx = 0;
            char nm[160], fpath[256];
            unsigned ist = 0, iin = 0, iwk = 0, ikp = 0, hal = 0, wdf = 0, wlw = 0, mgc = 0;
            unsigned bexp = 0, rby = 0, bfm = 0, smf = 0, iinc = 0, fhdr = 0, frs = 0, fre = 0;
            unsigned d1 = 0, d2 = 0, d3 = 0, d4 = 0, d5 = 0;
            unsigned wok = 0, rhh = 0, rhlh = 0, rhum = 0, rhc = 0, rhp = 0, rhd = 0, rhs = 0;
            unsigned rtk = 0, rid = 0, rmo = 0, rmfc = 0, rmfn = 0, ame = 0;
            unsigned sidx = 0, toff = 0, tsz = 0, ebd = 0;
            unsigned long long dtsc = 0, istsc = 0, ltsc = 0, fmops = 0;
            if (sscanf(line,
                       "FN\t%u\t%u\t%159[^\t]"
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
                       "\t%llu\t%llu\t%llu\t%llu\t%255[^\n]",
                       &tu_id, &fidx, nm,
                       &ist, &iin, &iwk, &ikp, &hal,
                       &wdf, &wlw, &mgc,
                       &bexp, &rby, &bfm, &smf,
                       &iinc, &fhdr, &frs, &fre,
                       &d1, &d2, &d3, &d4, &d5,
                       &wok, &rhh, &rhlh, &rhum,
                       &rhc, &rhp, &rhd, &rhs,
                       &rtk, &rid, &rmo, &rmfc, &rmfn, &ame,
                       &sidx, &toff, &tsz, &ebd,
                       &dtsc, &istsc, &ltsc, &fmops, fpath) == 47)
            {
                if (!wlw)
                {
                    g_unemit_static.cnt += 1u;
                    g_unemit_static.body_exp_toks += bexp;
                }
                else
                {
                    if (fm_cnt >= fm_cap)
                    {
                        fm_cap = fm_cap ? fm_cap * 2u : 8192u;
                        fms = (FnMeta*)realloc(fms, fm_cap * sizeof(FnMeta));
                    }
                    fms[fm_cnt++] = (FnMeta){
                        .tu_id = tu_off + tu_id, .fn_idx = fidx, .sym_idx = sidx,
                        .body_exp_toks = bexp, .is_static = (uint8_t)ist, .is_inline = (uint8_t)iin,
                        .is_keep = (uint8_t)ikp, .was_lowered = 1u, .lower_tsc = ltsc, .fn_mops = fmops,
                    };
                }
            }
        }
        else if (strncmp(line, "SYM\t", 4u) == 0)
        {
            WNode n;
            memset(&n, 0, sizeof(n));
            unsigned tu_id = 0, b = 0, t = 0, sh = 0;
            if (sscanf(line, "SYM\t%u\t%u\t%191[^\t]\t%u\t%u\t%u\t%u\t%u",
                       &tu_id, &n.local_sym_idx, n.name, &b, &t, &sh, &n.value, &n.size) == 8)
            {
                n.tu_id = tu_off + tu_id;
                n.bind = (uint8_t)b; n.type = (uint8_t)t; n.shndx = (uint16_t)sh;
                (void)add_node(&n);
            }
        }
        else if (strncmp(line, "ALIAS\t", 6u) == 0)
        {
            unsigned tu_id = 0, as = 0, ts = 0, b = 0;
            char an[192], tn[192];
            if (sscanf(line, "ALIAS\t%u\t%u\t%191[^\t]\t%u\t%191[^\t]\t%u", &tu_id, &as, an, &ts, tn, &b) == 6)
            {
                if (g_acnt >= g_acap) { g_acap = g_acap ? g_acap * 2u : 1024u; g_als = (RawAlias*)realloc(g_als, g_acap * sizeof(RawAlias)); }
                g_als[g_acnt++] = (RawAlias){ .tu_id = tu_off + tu_id, .asym = as, .tsym = ts };
            }
        }
        else if (strncmp(line, "RT\t", 3u) == 0)
        {
            RawRel r;
            memset(&r, 0, sizeof(r));
            unsigned tu_id = 0, rt = 0;
            if (sscanf(line, "RT\t%u\t%u\t%u\t%191[^\t]\t%d\t%u", &tu_id, &r.offset, &r.target_sym, r.target_name, &r.addend, &rt) == 6)
            {
                r.tu_id = tu_off + tu_id; r.owner_fn = -1; r.is_data = 0u;
                if (g_rcnt >= g_rcap) { g_rcap = g_rcap ? g_rcap * 2u : 65536u; g_rels = (RawRel*)realloc(g_rels, g_rcap * sizeof(RawRel)); }
                g_rels[g_rcnt++] = r;
            }
        }
        else if (strncmp(line, "RD\t", 3u) == 0)
        {
            RawRel r;
            memset(&r, 0, sizeof(r));
            unsigned tu_id = 0, rt = 0;
            if (sscanf(line, "RD\t%u\t%u\t%u\t%191[^\t]\t%d\t%u\t%d", &tu_id, &r.offset, &r.target_sym, r.target_name, &r.addend, &rt, &r.owner_fn) == 7)
            {
                r.tu_id = tu_off + tu_id; r.is_data = 1u;
                if (g_rcnt >= g_rcap) { g_rcap = g_rcap ? g_rcap * 2u : 65536u; g_rels = (RawRel*)realloc(g_rels, g_rcap * sizeof(RawRel)); }
                g_rels[g_rcnt++] = r;
            }
        }
    }
    fclose(fp);

    // Attach FN metadata to corresponding WNodes
    for (uint32_t fi = 0u; fi < fm_cnt; fi += 1u)
    {
        const FnMeta* const fm = &fms[fi];
        // Scan backward (most recent nodes belong to this TSV)
        for (uint32_t ni = g_ncnt; ni > 0u; ni -= 1u)
        {
            WNode* const n = &g_nodes[ni - 1u];
            if (n->tu_id == fm->tu_id && n->local_sym_idx == fm->sym_idx)
            {
                n->has_fn = true;
                n->is_static = fm->is_static;
                n->is_inline = fm->is_inline;
                n->is_keep = fm->is_keep;
                n->was_lowered = fm->was_lowered;
                n->fn_idx = fm->fn_idx;
                n->body_exp_toks += fm->body_exp_toks;
                n->lower_tsc += fm->lower_tsc;
                n->fn_mops += fm->fn_mops;
                break;
            }
            if (n->tu_id < tu_off)
            {
                break;
            }
        }
    }
    free(fms);
    *tu_base_io = tu_off + max_tu_seen + 1u;
}

// Parse extra ELF64 .o objects (e.g. RAD blake3_*.S) to capture any definitions/references
static void load_elf_obj(const char* path, uint32_t* tu_base_io)
{
    FILE* const fp = fopen(path, "rb");
    if (fp == NULL) { perror(path); exit(1); }
    fseek(fp, 0, SEEK_END);
    const long sz = ftell(fp);
    fseek(fp, 0, SEEK_SET);
    uint8_t* const buf = (uint8_t*)malloc((size_t)sz);
    if (fread(buf, 1u, (size_t)sz, fp) != (size_t)sz) { fclose(fp); free(buf); exit(1); }
    fclose(fp);

    const uint32_t tu_id = (*tu_base_io)++;
    const Elf64_Ehdr* const eh = (const Elf64_Ehdr*)buf;
    const Elf64_Shdr* const sh = (const Elf64_Shdr*)(buf + eh->e_shoff);
    const char* const shstr = (const char*)(buf + sh[eh->e_shstrndx].sh_offset);

    const Elf64_Sym* syms = NULL;
    uint32_t nsyms = 0u;
    const char* strtab = NULL;
    for (uint16_t i = 0u; i < eh->e_shnum; i += 1u)
    {
        if (sh[i].sh_type == SHT_SYMTAB)
        {
            syms = (const Elf64_Sym*)(buf + sh[i].sh_offset);
            nsyms = (uint32_t)(sh[i].sh_size / sizeof(Elf64_Sym));
            strtab = (const char*)(buf + sh[sh[i].sh_link].sh_offset);
            break;
        }
    }
    if (syms != NULL)
    {
        for (uint32_t si = 1u; si < nsyms; si += 1u)
        {
            const Elf64_Sym* const s = &syms[si];
            WNode n;
            memset(&n, 0, sizeof(n));
            n.tu_id = tu_id;
            n.local_sym_idx = si;
            snprintf(n.name, sizeof(n.name), "%s", strtab + s->st_name);
            n.bind = ELF64_ST_BIND(s->st_info);
            n.type = ELF64_ST_TYPE(s->st_info);
            if (s->st_shndx != SHN_UNDEF && s->st_shndx < eh->e_shnum)
            {
                const char* const sname = shstr + sh[s->st_shndx].sh_name;
                if (strncmp(sname, ".text", 5u) == 0) { n.shndx = 1u; if (n.type == STT_NOTYPE) n.type = STT_FUNC; }
                else if (strncmp(sname, ".rodata", 7u) == 0) { n.shndx = 2u; }
                else if (strncmp(sname, ".data", 5u) == 0) { n.shndx = 3u; }
                else if (strncmp(sname, ".bss", 4u) == 0) { n.shndx = 4u; }
                else { n.shndx = 1u; }
            }
            n.value = (uint32_t)s->st_value;
            n.size = s->st_size > 0u ? (uint32_t)s->st_size : 1u;
            (void)add_node(&n);
        }
        for (uint16_t i = 0u; i < eh->e_shnum; i += 1u)
        {
            if (sh[i].sh_type == SHT_RELA)
            {
                const uint32_t tgt_sec = sh[i].sh_info;
                const char* const tsname = tgt_sec < eh->e_shnum ? (shstr + sh[tgt_sec].sh_name) : "";
                const uint8_t is_d = strncmp(tsname, ".text", 5u) == 0 ? 0u : 1u;
                const Elf64_Rela* const rels = (const Elf64_Rela*)(buf + sh[i].sh_offset);
                const uint32_t nr = (uint32_t)(sh[i].sh_size / sizeof(Elf64_Rela));
                for (uint32_t ri = 0u; ri < nr; ri += 1u)
                {
                    const uint32_t sidx = (uint32_t)ELF64_R_SYM(rels[ri].r_info);
                    if (sidx == 0u || sidx >= nsyms) { continue; }
                    RawRel r;
                    memset(&r, 0, sizeof(r));
                    r.tu_id = tu_id;
                    r.offset = (uint32_t)rels[ri].r_offset;
                    r.target_sym = sidx;
                    snprintf(r.target_name, sizeof(r.target_name), "%s", strtab + syms[sidx].st_name);
                    r.addend = (int32_t)rels[ri].r_addend;
                    r.owner_fn = -1;
                    r.is_data = is_d;
                    if (g_rcnt >= g_rcap) { g_rcap = g_rcap ? g_rcap * 2u : 65536u; g_rels = (RawRel*)realloc(g_rels, g_rcap * sizeof(RawRel)); }
                    g_rels[g_rcnt++] = r;
                }
            }
        }
    }
    free(buf);
}

// Hash table for fast global symbol resolution & (tu, local_sym) lookup
typedef struct StrMapEnt { const char* key; uint32_t val; } StrMapEnt;
static StrMapEnt* g_gmap = NULL;
static uint32_t g_gmask = 0u;

static uint64_t fnv1a(const char* s)
{
    uint64_t h = UINT64_C(14695981039346656037);
    while (*s) { h ^= (uint8_t)*s++; h *= UINT64_C(1099511628211); }
    return h;
}

static void gmap_put(const char* name, uint32_t node_idx)
{
    uint32_t slot = (uint32_t)(fnv1a(name) & g_gmask);
    while (g_gmap[slot].key != NULL)
    {
        if (strcmp(g_gmap[slot].key, name) == 0)
        {
            // Strong STB_GLOBAL overrides STB_WEAK
            const uint32_t cur = g_gmap[slot].val;
            if (g_nodes[cur].bind == 2u && g_nodes[node_idx].bind == 1u)
            {
                g_gmap[slot].val = node_idx;
            }
            return;
        }
        slot = (slot + 1u) & g_gmask;
    }
    g_gmap[slot].key = name;
    g_gmap[slot].val = node_idx;
}

static uint32_t gmap_get(const char* name)
{
    uint32_t slot = (uint32_t)(fnv1a(name) & g_gmask);
    while (g_gmap[slot].key != NULL)
    {
        if (strcmp(g_gmap[slot].key, name) == 0) { return g_gmap[slot].val; }
        slot = (slot + 1u) & g_gmask;
    }
    return UINT32_MAX;
}

typedef struct TuSymEnt { uint64_t key; uint32_t val; } TuSymEnt;
static TuSymEnt* g_tsmap = NULL;
static uint32_t g_tsmask = 0u;

static uint64_t ts_hash(uint64_t k)
{
    k ^= k >> 33; k *= UINT64_C(0xff51afd7ed558ccd); k ^= k >> 33;
    return k;
}

static void tsmap_put(uint32_t tu, uint32_t lsym, uint32_t nidx)
{
    const uint64_t k = ((uint64_t)tu << 32) | (uint64_t)lsym;
    uint32_t slot = (uint32_t)(ts_hash(k) & g_tsmask);
    while (g_tsmap[slot].key != 0u)
    {
        if (g_tsmap[slot].key == k) { g_tsmap[slot].val = nidx; return; }
        slot = (slot + 1u) & g_tsmask;
    }
    g_tsmap[slot].key = k;
    g_tsmap[slot].val = nidx;
}

static uint32_t tsmap_get(uint32_t tu, uint32_t lsym)
{
    const uint64_t k = ((uint64_t)tu << 32) | (uint64_t)lsym;
    uint32_t slot = (uint32_t)(ts_hash(k) & g_tsmask);
    while (g_tsmap[slot].key != 0u)
    {
        if (g_tsmap[slot].key == k) { return g_tsmap[slot].val; }
        slot = (slot + 1u) & g_tsmask;
    }
    return UINT32_MAX;
}

// Per-TU sorted list of defined .text and .data nodes for fast owner lookup
typedef struct TuRange { uint32_t start, count; } TuRange;

static uint32_t find_owner_in_tu(uint32_t tu_start, uint32_t tu_end, uint16_t shndx, uint32_t off)
{
    for (uint32_t i = tu_start; i < tu_end; i += 1u)
    {
        const WNode* const n = &g_nodes[i];
        if (n->shndx == shndx && n->size > 0u && off >= n->value && off < n->value + n->size)
        {
            return i;
        }
    }
    return UINT32_MAX;
}

static uint32_t find_fn_in_tu_by_idx(uint32_t tu_start, uint32_t tu_end, uint32_t fn_idx)
{
    for (uint32_t i = tu_start; i < tu_end; i += 1u)
    {
        if (g_nodes[i].has_fn && g_nodes[i].fn_idx == fn_idx) { return i; }
    }
    return UINT32_MAX;
}

static int cmp_node_desc_text(const void* a, const void* b)
{
    const uint32_t ia = *(const uint32_t*)a;
    const uint32_t ib = *(const uint32_t*)b;
    if (g_nodes[ib].lower_tsc != g_nodes[ia].lower_tsc)
    {
        return g_nodes[ib].lower_tsc > g_nodes[ia].lower_tsc ? 1 : -1;
    }
    return g_nodes[ib].size > g_nodes[ia].size ? 1 : (g_nodes[ib].size < g_nodes[ia].size ? -1 : 0);
}

static void run_bfs(uint32_t* q, uint32_t qh, uint32_t qt, bool model2)
{
    while (qh < qt)
    {
        const uint32_t u = q[qh++];
        const WNode* const n = &g_nodes[u];
        for (uint32_t ei = 0u; ei < n->edge_cnt; ei += 1u)
        {
            const uint32_t v = n->edges[ei];
            if (model2)
            {
                if (!g_nodes[v].live_m2) { g_nodes[v].live_m2 = 1u; q[qt++] = v; }
            }
            else
            {
                if (!g_nodes[v].live_m1) { g_nodes[v].live_m1 = 1u; q[qt++] = v; }
            }
        }
    }
}

int main(int argc, char** argv)
{
    if (argc < 3)
    {
        fprintf(stderr, "usage: %s <label> <file1.tsv|file.o> [file2...]\n", argv[0]);
        return 1;
    }
    const char* const label = argv[1];
    uint32_t tu_base = 1u;
    for (int i = 2; i < argc; i += 1)
    {
        const size_t l = strlen(argv[i]);
        if (l >= 2u && strcmp(argv[i] + l - 2u, ".o") == 0)
        {
            load_elf_obj(argv[i], &tu_base);
        }
        else
        {
            load_tsv(argv[i], &tu_base);
        }
    }

    // Build lookup tables
    uint32_t cap = 1024u;
    while (cap < g_ncnt * 4u) { cap *= 2u; }
    g_gmask = cap - 1u;
    g_gmap = (StrMapEnt*)calloc(cap, sizeof(StrMapEnt));
    g_tsmask = cap - 1u;
    g_tsmap = (TuSymEnt*)calloc(cap, sizeof(TuSymEnt));

    TuRange* const tur = (TuRange*)calloc(tu_base + 4u, sizeof(TuRange));
    for (uint32_t i = 0u; i < g_ncnt; i += 1u)
    {
        const WNode* const n = &g_nodes[i];
        tsmap_put(n->tu_id, n->local_sym_idx, i);
        if (n->shndx != 0u && n->bind != 0u && n->name[0] != '\0')
        {
            gmap_put(n->name, i);
        }
        if (tur[n->tu_id].count == 0u) { tur[n->tu_id].start = i; }
        tur[n->tu_id].count = (i - tur[n->tu_id].start) + 1u;
    }

    // Resolve aliases
    for (uint32_t i = 0u; i < g_acnt; i += 1u)
    {
        const uint32_t a = tsmap_get(g_als[i].tu_id, g_als[i].asym);
        const uint32_t t = tsmap_get(g_als[i].tu_id, g_als[i].tsym);
        add_edge(a, t);
        add_edge(t, a);
    }

    // Build BFS root queues for Model 1 (exact symbol GC) and Model 2 (conservative all-data-reloc roots)
    uint32_t* const q1 = (uint32_t*)malloc((g_ncnt + 16u) * sizeof(uint32_t));
    uint32_t* const q2 = (uint32_t*)malloc((g_ncnt + 16u) * sizeof(uint32_t));
    uint32_t qt1 = 0u, qt2 = 0u;

    const uint32_t main_node = gmap_get("main");
    if (main_node == UINT32_MAX)
    {
        fprintf(stderr, "ERROR [%s]: main symbol not found!\n", label);
        return 1;
    }
    g_nodes[main_node].live_m1 = 1u; q1[qt1++] = main_node;
    g_nodes[main_node].live_m2 = 1u; q2[qt2++] = main_node;

    for (uint32_t i = 0u; i < g_ncnt; i += 1u)
    {
        if (g_nodes[i].has_fn && g_nodes[i].is_keep)
        {
            if (!g_nodes[i].live_m1) { g_nodes[i].live_m1 = 1u; q1[qt1++] = i; }
            if (!g_nodes[i].live_m2) { g_nodes[i].live_m2 = 1u; q2[qt2++] = i; }
        }
    }

    // Resolve relocations into edges
    for (uint32_t i = 0u; i < g_rcnt; i += 1u)
    {
        const RawRel* const r = &g_rels[i];
        const uint32_t ts = tur[r->tu_id].start;
        const uint32_t te = ts + tur[r->tu_id].count;

        // Resolve target node
        uint32_t tgt = UINT32_MAX;
        if ((r->target_sym & UINT32_C(0x80000000)) != 0u)
        {
            const uint32_t sec = r->target_sym & UINT32_C(0x7fffffff);
            if (sec == 1u) { tgt = find_owner_in_tu(ts, te, 1u, (uint32_t)r->addend); }
            else if (sec == 3u) { tgt = find_owner_in_tu(ts, te, 3u, (uint32_t)r->addend); }
        }
        else
        {
            const uint32_t ln = tsmap_get(r->tu_id, r->target_sym);
            if (ln != UINT32_MAX)
            {
                if (g_nodes[ln].shndx != 0u && g_nodes[ln].bind == 0u)
                {
                    tgt = ln; // local definition in same TU
                }
                else
                {
                    const uint32_t gn = gmap_get(g_nodes[ln].name);
                    tgt = (gn != UINT32_MAX) ? gn : ln;
                }
            }
            else if (r->target_name[0] != '\0')
            {
                tgt = gmap_get(r->target_name);
            }
        }
        if (tgt == UINT32_MAX)
        {
            continue;
        }

        if (!r->is_data)
        {
            const uint32_t src = find_owner_in_tu(ts, te, 1u, r->offset);
            if (src != UINT32_MAX)
            {
                add_edge(src, tgt);
            }
        }
        else
        {
            if (r->owner_fn >= 0)
            {
                const uint32_t fsrc = find_fn_in_tu_by_idx(ts, te, (uint32_t)r->owner_fn);
                if (fsrc != UINT32_MAX)
                {
                    add_edge(fsrc, tgt);
                    continue;
                }
            }
            // File-scope .rela.data: Model 2 treats ALL file-scope .rela.data targets as roots
            if (!g_nodes[tgt].live_m2) { g_nodes[tgt].live_m2 = 1u; q2[qt2++] = tgt; }
            const uint32_t dsrc = find_owner_in_tu(ts, te, 3u, r->offset);
            if (dsrc != UINT32_MAX)
            {
                add_edge(dsrc, tgt);
            }
            else
            {
                // Anonymous unowned .rela.data: conservative root in Model 1 too!
                if (!g_nodes[tgt].live_m1) { g_nodes[tgt].live_m1 = 1u; q1[qt1++] = tgt; }
            }
        }
    }

    run_bfs(q1, 0u, qt1, false);
    run_bfs(q2, 0u, qt2, true);

    // Collect stats over all wavefront-lowered STT_FUNC definitions
    for (int model = 1; model <= 2; model += 1)
    {
        uint64_t tot_fn = 0, tot_tok = 0, tot_text = 0, tot_ltsc = 0, tot_mops = 0;
        uint64_t live_fn = 0, live_tok = 0, live_text = 0, live_ltsc = 0, live_mops = 0;
        uint64_t dead_ext_fn = 0, dead_ext_tok = 0, dead_ext_text = 0, dead_ext_ltsc = 0, dead_ext_mops = 0;
        uint64_t dead_st_fn = 0, dead_st_tok = 0, dead_st_text = 0, dead_st_ltsc = 0, dead_st_mops = 0;
        uint32_t* dead_ext_list = (uint32_t*)malloc((g_ncnt + 1u) * sizeof(uint32_t));
        uint32_t dead_ext_n = 0u;

        for (uint32_t i = 0u; i < g_ncnt; i += 1u)
        {
            const WNode* const n = &g_nodes[i];
            if (!n->has_fn || !n->was_lowered || n->shndx != 1u) { continue; }
            tot_fn += 1u; tot_tok += n->body_exp_toks; tot_text += n->size;
            tot_ltsc += n->lower_tsc; tot_mops += n->fn_mops;

            const bool live = (model == 1) ? (n->live_m1 != 0u) : (n->live_m2 != 0u);
            if (live)
            {
                live_fn += 1u; live_tok += n->body_exp_toks; live_text += n->size;
                live_ltsc += n->lower_tsc; live_mops += n->fn_mops;
            }
            else if (n->is_static)
            {
                dead_st_fn += 1u; dead_st_tok += n->body_exp_toks; dead_st_text += n->size;
                dead_st_ltsc += n->lower_tsc; dead_st_mops += n->fn_mops;
            }
            else
            {
                dead_ext_fn += 1u; dead_ext_tok += n->body_exp_toks; dead_ext_text += n->size;
                dead_ext_ltsc += n->lower_tsc; dead_ext_mops += n->fn_mops;
                dead_ext_list[dead_ext_n++] = i;
            }
        }
        const uint64_t dead_all_fn = dead_ext_fn + dead_st_fn;
        const uint64_t dead_all_tok = dead_ext_tok + dead_st_tok;
        const uint64_t dead_all_text = dead_ext_text + dead_st_text;
        const uint64_t dead_all_ltsc = dead_ext_ltsc + dead_st_ltsc;
        const uint64_t dead_all_mops = dead_ext_mops + dead_st_mops;

        // Weighted FUNC_BODY + ENCODE share (ENCODE attributed proportionally to fn_mops)
        const double enc_tot = (double)g_tu_total_enc_tsc;
        const double fb_tot = (double)tot_ltsc;
        const double fbe_tot = fb_tot + enc_tot;
        const double dead_ext_fbe = (double)dead_ext_ltsc + (tot_mops > 0u ? enc_tot * ((double)dead_ext_mops / (double)tot_mops) : 0.0);
        const double dead_all_fbe = (double)dead_all_ltsc + (tot_mops > 0u ? enc_tot * ((double)dead_all_mops / (double)tot_mops) : 0.0);

        printf("=== #5229 REACHABILITY [%s] Model %d (%s) ===\n",
               label, model, model == 1 ? "Exact Symbol+Data GC" : "Conservative All-.rela.data-Roots");
        printf("  stock_lowered: funcs=%llu body_toks=%llu (of %llu TU exp_toks) text_B=%llu (TU=%llu) fb_tsc=%.3fM (TU=%.3fM) enc_tsc=%.3fM mops=%llu (TU=%llu) | stock_already_unemit_statics=%llu (%llu toks)\n",
               (unsigned long long)tot_fn, (unsigned long long)tot_tok, (unsigned long long)g_tu_total_exp_toks,
               (unsigned long long)tot_text, (unsigned long long)g_tu_total_text,
               fb_tot / 1e6, (double)g_tu_total_fb_tsc / 1e6, enc_tot / 1e6,
               (unsigned long long)tot_mops, (unsigned long long)g_tu_total_mops,
               (unsigned long long)g_unemit_static.cnt, (unsigned long long)g_unemit_static.body_exp_toks);
        printf("  REACHABLE:     funcs=%llu (%.2f%%) toks=%llu (%.2f%%) text_B=%llu (%.2f%%) fb_tsc=%.3fM (%.2f%%) mops=%llu (%.2f%%)\n",
               (unsigned long long)live_fn, tot_fn ? 100.0 * live_fn / tot_fn : 0.0,
               (unsigned long long)live_tok, tot_tok ? 100.0 * live_tok / tot_tok : 0.0,
               (unsigned long long)live_text, tot_text ? 100.0 * live_text / tot_text : 0.0,
               (double)live_ltsc / 1e6, fb_tot > 0.0 ? 100.0 * live_ltsc / fb_tot : 0.0,
               (unsigned long long)live_mops, tot_mops ? 100.0 * live_mops / tot_mops : 0.0);
        printf("  UNREACH_EXT:   funcs=%llu (%.2f%%) toks=%llu (%.2f%% body / %.2f%% TU) text_B=%llu (%.2f%%) FB=%.2f%% ENC(mops)=%.2f%% FB+ENC=%.2f%%\n",
               (unsigned long long)dead_ext_fn, tot_fn ? 100.0 * dead_ext_fn / tot_fn : 0.0,
               (unsigned long long)dead_ext_tok, tot_tok ? 100.0 * dead_ext_tok / tot_tok : 0.0,
               g_tu_total_exp_toks ? 100.0 * dead_ext_tok / g_tu_total_exp_toks : 0.0,
               (unsigned long long)dead_ext_text, tot_text ? 100.0 * dead_ext_text / tot_text : 0.0,
               fb_tot > 0.0 ? 100.0 * dead_ext_ltsc / fb_tot : 0.0,
               tot_mops ? 100.0 * dead_ext_mops / tot_mops : 0.0,
               fbe_tot > 0.0 ? 100.0 * dead_ext_fbe / fbe_tot : 0.0);
        printf("  UNREACH_STAT:  funcs=%llu (%.2f%%) toks=%llu (%.2f%% body) text_B=%llu (%.2f%%) FB=%.2f%% ENC(mops)=%.2f%%\n",
               (unsigned long long)dead_st_fn, tot_fn ? 100.0 * dead_st_fn / tot_fn : 0.0,
               (unsigned long long)dead_st_tok, tot_tok ? 100.0 * dead_st_tok / tot_tok : 0.0,
               (unsigned long long)dead_st_text, tot_text ? 100.0 * dead_st_text / tot_text : 0.0,
               fb_tot > 0.0 ? 100.0 * dead_st_ltsc / fb_tot : 0.0,
               tot_mops ? 100.0 * dead_st_mops / tot_mops : 0.0);
        printf("  UNREACH_ALL:   funcs=%llu (%.2f%%) toks=%llu (%.2f%% body / %.2f%% TU) text_B=%llu (%.2f%%) FB=%.2f%% ENC(mops)=%.2f%% FB+ENC=%.2f%%\n",
               (unsigned long long)dead_all_fn, tot_fn ? 100.0 * dead_all_fn / tot_fn : 0.0,
               (unsigned long long)dead_all_tok, tot_tok ? 100.0 * dead_all_tok / tot_tok : 0.0,
               g_tu_total_exp_toks ? 100.0 * dead_all_tok / g_tu_total_exp_toks : 0.0,
               (unsigned long long)dead_all_text, tot_text ? 100.0 * dead_all_text / tot_text : 0.0,
               fb_tot > 0.0 ? 100.0 * dead_all_ltsc / fb_tot : 0.0,
               tot_mops ? 100.0 * dead_all_mops / tot_mops : 0.0,
               fbe_tot > 0.0 ? 100.0 * dead_all_fbe / fbe_tot : 0.0);

        if (model == 1 && dead_ext_n > 0u)
        {
            qsort(dead_ext_list, dead_ext_n, sizeof(uint32_t), cmp_node_desc_text);
            printf("  Top unreachable non-static functions (Model 1):\n");
            for (uint32_t k = 0u; k < dead_ext_n && k < 15u; k += 1u)
            {
                const WNode* const d = &g_nodes[dead_ext_list[k]];
                printf("    %2u. %-44s text=%6u B  toks=%5u  mops=%5llu  fb_tsc=%.4fM\n",
                       k + 1u, d->name, d->size, d->body_exp_toks,
                       (unsigned long long)d->fn_mops, (double)d->lower_tsc / 1e6);
            }
        }
        free(dead_ext_list);
    }

    free(q1); free(q2); free(tur); free(g_gmap); free(g_tsmap);
    for (uint32_t i = 0u; i < g_ncnt; i += 1u) { free(g_nodes[i].edges); }
    free(g_nodes); free(g_rels); free(g_als);
    return 0;
}
