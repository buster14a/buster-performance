// Standalone 9700X (-O3 -march=znver5) trace-replay microbenchmark for buster14a/buster#5484 Census V4-A.
// Replays exact FUNC_BODY identifier lookup + scope push/pop traces of sqlite3.c & raddbg_main.c.
// Compares:
//   - stock_4step: Stock T1S/T1M/T1L -> ident_id -> is_macro_bits[id] -> binds[id] + WfUndo
//   - stock_baked: Stock single-TU T1S/T1M/T1L (macro flag baked into T1) -> binds[id] + WfUndo
//   - stock_binds: Post-INTERN binds[id] + WfUndo only (already have ident_id)
//   - v4_zmm16 / v4_zmm32: Branchless 2-ZMM/4-ZMM vpcmpeqq local probe, branch-to-skip direct-payload T1 on hit
//   - v4_zmm16_bl / v4_zmm32_bl: Zen 5 steelman — branchless parallel ZMM + speculative T1S home-line CMOV (zero local/nonlocal branch!)
//   - v4_zmm16_kw / v4_zmm32_kw: Adds 2-ZMM Top-16 C keyword match before T1S

#include <immintrin.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

enum
{
    V4A_CAT_LOCAL = 1,
    V4A_CAT_PARAM = 2,
    V4A_CAT_KW = 3,
    V4A_CAT_MEMBER = 4,
    V4A_CAT_GLOBAL = 5,
    V4A_CAT_FUNC = 6,
    V4A_CAT_ENUM = 7,
    V4A_CAT_TYPEDEF = 8,
    V4A_CAT_MACRO = 9,
    V4A_CAT_TAG = 10,
    V4A_CAT_LABEL = 11,
    V4A_CAT_OTHER = 12,
};

#define CAT_MASK_NONVAL ((UINT32_C(1) << V4A_CAT_KW) | (UINT32_C(1) << V4A_CAT_MEMBER) | \
                         (UINT32_C(1) << V4A_CAT_TAG) | (UINT32_C(1) << V4A_CAT_LABEL))
#define CAT_MASK_NOLOCAL ((UINT32_C(1) << V4A_CAT_MEMBER) | (UINT32_C(1) << V4A_CAT_TAG) | \
                          (UINT32_C(1) << V4A_CAT_LABEL))

enum
{
    V4A_REC_FN_BEGIN = 1,
    V4A_REC_PARAM = 2,
    V4A_REC_SCOPE_PUSH = 3,
    V4A_REC_SCOPE_POP = 4,
    V4A_REC_LOOKUP = 5,
    V4A_REC_FN_END = 6,
    V4A_REC_SYMTAB = 7,
};

typedef struct V4aTraceRec
{
    uint8_t rec_type;
    uint8_t cat;
    uint8_t len;
    uint8_t flags;
    uint32_t ident_id;
    uint64_t bind_val;
    uint64_t k0;
    uint64_t k1;
    uint64_t k2;
} V4aTraceRec;

// ---- Stock Wavefront T1S (4-way 64B SoA), T1M (2-way 64B AoS), T1L (direct-mapped 64B) ----
typedef struct StockT1Set8
{
    uint64_t k[4];
    uint64_t dk[4]; // low 32 = id, bits 32..39 = kind/flags
} __attribute__((aligned(64))) StockT1Set8;
_Static_assert(sizeof(StockT1Set8) == 64u, "StockT1Set8");

typedef struct StockT1MEntry
{
    uint64_t k0;
    uint64_t k1;
    uint64_t k2;
    uint32_t id;
    uint8_t kind;
    uint8_t len;
    uint16_t gen;
} __attribute__((aligned(32))) StockT1MEntry;
_Static_assert(sizeof(StockT1MEntry) == 32u, "StockT1MEntry");

typedef struct StockT1MSet
{
    StockT1MEntry w[2];
} __attribute__((aligned(64))) StockT1MSet;
_Static_assert(sizeof(StockT1MSet) == 64u, "StockT1MSet");

typedef struct StockT1LEntry
{
    uint64_t k0, k1, k2;
    uint32_t id;
    uint8_t kind;
    uint8_t len;
    uint16_t occ;
    uint64_t pad[4];
} __attribute__((aligned(64))) StockT1LEntry;
_Static_assert(sizeof(StockT1LEntry) == 64u, "StockT1LEntry");

typedef struct StockUndo
{
    uint32_t ident_id;
    uint32_t pad;
    uint64_t prev;
} StockUndo;

// ---- Direct-Payload v4 T1S (2-way 64B cache line) & T1M (1-way 64B cache line) ----
typedef struct DirT1Set8
{
    uint64_t k[2];
    uint64_t bind[2];
    uint64_t meta[2]; // low 32 = id, bit 32 = macro_flag, bits 40..47 = cat/kind
    uint64_t pad[2];
} __attribute__((aligned(64))) DirT1Set8;
_Static_assert(sizeof(DirT1Set8) == 64u, "DirT1Set8");

typedef struct DirT1MEntry
{
    uint64_t k0;
    uint64_t k1;
    uint64_t k2;
    uint64_t bind;
    uint64_t meta; // low 32 = id, bit 32 = macro_flag, bits 40..47 = kind, bits 48..63 = gen
    uint64_t pad[3];
} __attribute__((aligned(64))) DirT1MEntry;
_Static_assert(sizeof(DirT1MEntry) == 64u, "DirT1MEntry");

static inline __attribute__((always_inline)) uint32_t hash24_vaes(uint64_t k0, uint64_t k1, uint64_t k2)
{
    const __m128i lo = _mm_set_epi64x((long long)k1, (long long)k0);
    const __m128i hi = _mm_set_epi64x(0LL, (long long)k2);
    const __m128i seed = _mm_set_epi64x((long long)UINT64_C(0x94d049bb133111eb), (long long)UINT64_C(0x9e3779b97f4a7c15));
    const __m128i h1 = _mm_aesenc_si128(_mm_add_epi64(lo, hi), hi);
    const __m128i h2 = _mm_aesenc_si128(h1, seed);
    return (uint32_t)_mm_cvtsi128_si32(h2);
}

static inline __attribute__((always_inline)) uint32_t hash8_mul(uint64_t k, uint32_t rsh)
{
    return (uint32_t)((k * UINT64_C(0x9e3779b97f4a7c15)) >> rsh);
}

typedef struct BenchState
{
    uint32_t max_id;
    uint32_t is_unity;

    // Stock tables
    uint32_t s_t1s_shift, s_t1s_mask;
    StockT1Set8* s_t1s;
    uint32_t s_t1m_shift, s_t1m_mask;
    StockT1MSet* s_t1m;
    uint32_t s_t1l_mask;
    StockT1LEntry* s_t1l;
    uint64_t* s_binds_init;
    uint64_t* s_binds;
    uint64_t* s_is_macro_bits;
    StockUndo* s_undo;

    // Direct-payload v4 tables (read-only for locals!)
    uint32_t d_t1s_shift, d_t1s_mask;
    DirT1Set8* d_t1s;
    uint32_t d_t1m_shift, d_t1m_mask;
    DirT1MEntry* d_t1m;
    DirT1MEntry* d_t1l;
    uint32_t d_t1l_mask;

    // Top-16 keywords for ZMM-KW variant
    uint64_t top16_kw_keys[16] __attribute__((aligned(64)));
    uint64_t top16_kw_ids[16] __attribute__((aligned(64)));

    // Compact event stream (pre-filtered when val-only!)
    V4aTraceRec* events;
    size_t n_events;
    uint64_t n_lookups_all;
    uint64_t n_lookups_val;
    uint64_t n_pushes;
    uint64_t n_funcs;
} BenchState;

static void* alloc_aligned64(size_t bytes)
{
    size_t sz = (bytes + 63u) & ~((size_t)63u);
    void* p = aligned_alloc(64u, sz);
    if (!p) { fprintf(stderr, "OOM %zu\n", sz); exit(2); }
    memset(p, 0, sz);
    return p;
}

static void stock_t1s_insert(BenchState* bs, uint64_t k, uint32_t id, uint8_t kind_flag)
{
    if (k == 0u) return;
    uint32_t rsh = 64u - bs->s_t1s_shift;
    uint32_t idx = hash8_mul(k, rsh);
    for (uint32_t pr = 0u; pr <= bs->s_t1s_mask; pr += 1u)
    {
        StockT1Set8* st = &bs->s_t1s[idx];
        for (uint32_t w = 0u; w < 4u; w += 1u)
        {
            if (st->k[w] == k) return;
            if (st->k[w] == 0u)
            {
                st->k[w] = k;
                st->dk[w] = (uint64_t)id | ((uint64_t)kind_flag << 32);
                return;
            }
        }
        idx = (idx + 1u) & bs->s_t1s_mask;
    }
    fprintf(stderr, "Stock T1S overflow!\n");
    exit(2);
}

static void stock_t1m_insert(BenchState* bs, uint64_t k0, uint64_t k1, uint64_t k2, uint32_t id, uint8_t kind_flag, uint8_t len)
{
    uint32_t idx = hash24_vaes(k0, k1, k2) & bs->s_t1m_mask;
    for (uint32_t pr = 0u; pr <= bs->s_t1m_mask; pr += 1u)
    {
        StockT1MSet* st = &bs->s_t1m[idx];
        for (uint32_t w = 0u; w < 2u; w += 1u)
        {
            if (st->w[w].gen == 1u && st->w[w].k0 == k0 && st->w[w].k1 == k1 && st->w[w].k2 == k2) return;
            if (st->w[w].gen == 0u)
            {
                st->w[w].k0 = k0; st->w[w].k1 = k1; st->w[w].k2 = k2;
                st->w[w].id = id; st->w[w].kind = kind_flag; st->w[w].len = len; st->w[w].gen = 1u;
                return;
            }
        }
        idx = (idx + 1u) & bs->s_t1m_mask;
    }
    fprintf(stderr, "Stock T1M overflow!\n");
    exit(2);
}

static void stock_t1l_insert(BenchState* bs, uint64_t k0, uint64_t k1, uint64_t k2, uint32_t id, uint8_t kind_flag, uint8_t len)
{
    uint32_t idx = hash24_vaes(k0, k1, k2) & bs->s_t1l_mask;
    for (uint32_t pr = 0u; pr <= bs->s_t1l_mask; pr += 1u)
    {
        StockT1LEntry* e = &bs->s_t1l[idx];
        if (e->occ && e->id == id) return;
        if (!e->occ)
        {
            e->k0 = k0; e->k1 = k1; e->k2 = k2;
            e->id = id; e->kind = kind_flag; e->len = len; e->occ = 1u;
            return;
        }
        idx = (idx + 1u) & bs->s_t1l_mask;
    }
    fprintf(stderr, "Stock T1L overflow!\n");
    exit(2);
}

static void dir_t1s_insert(BenchState* bs, uint64_t k, uint64_t bind, uint64_t meta)
{
    if (k == 0u) return;
    uint32_t rsh = 64u - bs->d_t1s_shift;
    uint32_t idx = hash8_mul(k, rsh);
    for (uint32_t pr = 0u; pr <= bs->d_t1s_mask; pr += 1u)
    {
        DirT1Set8* st = &bs->d_t1s[idx];
        for (uint32_t w = 0u; w < 2u; w += 1u)
        {
            if (st->k[w] == k)
            {
                if (st->bind[w] == 0u && bind != 0u) st->bind[w] = bind;
                return;
            }
            if (st->k[w] == 0u)
            {
                st->k[w] = k;
                st->bind[w] = bind;
                st->meta[w] = meta;
                return;
            }
        }
        idx = (idx + 1u) & bs->d_t1s_mask;
    }
    fprintf(stderr, "Dir T1S overflow!\n");
    exit(2);
}

static void dir_t1m_insert(BenchState* bs, uint64_t k0, uint64_t k1, uint64_t k2, uint64_t bind, uint64_t meta)
{
    uint32_t idx = hash24_vaes(k0, k1, k2) & bs->d_t1m_mask;
    for (uint32_t pr = 0u; pr <= bs->d_t1m_mask; pr += 1u)
    {
        DirT1MEntry* e = &bs->d_t1m[idx];
        if ((e->meta >> 48) == 1u && e->k0 == k0 && e->k1 == k1 && e->k2 == k2)
        {
            if (e->bind == 0u && bind != 0u) e->bind = bind;
            return;
        }
        if ((e->meta >> 48) == 0u)
        {
            e->k0 = k0; e->k1 = k1; e->k2 = k2;
            e->bind = bind;
            e->meta = (meta & UINT64_C(0x0000ffffffffffff)) | (UINT64_C(1) << 48);
            return;
        }
        idx = (idx + 1u) & bs->d_t1m_mask;
    }
    fprintf(stderr, "Dir T1M overflow!\n");
    exit(2);
}

static void dir_t1l_insert(BenchState* bs, uint64_t k0, uint64_t k1, uint64_t k2, uint32_t id, uint64_t bind, uint64_t meta)
{
    uint32_t idx = hash24_vaes(k0, k1, k2) & bs->d_t1l_mask;
    for (uint32_t pr = 0u; pr <= bs->d_t1l_mask; pr += 1u)
    {
        DirT1MEntry* e = &bs->d_t1l[idx];
        if ((e->meta >> 48) == 1u && (uint32_t)e->meta == id)
        {
            if (e->bind == 0u && bind != 0u) e->bind = bind;
            return;
        }
        if ((e->meta >> 48) == 0u)
        {
            e->k0 = k0; e->k1 = k1; e->k2 = k2;
            e->bind = bind;
            e->meta = (meta & UINT64_C(0x0000ffffffffffff)) | (UINT64_C(1) << 48);
            return;
        }
        idx = (idx + 1u) & bs->d_t1l_mask;
    }
    fprintf(stderr, "Dir T1L overflow!\n");
    exit(2);
}

static void load_trace(BenchState* bs, const char* path, uint32_t is_unity, bool include_nonval)
{
    memset(bs, 0, sizeof(*bs));
    bs->is_unity = is_unity;

    FILE* fp = fopen(path, "rb");
    if (!fp) { perror(path); exit(2); }
    fseek(fp, 0, SEEK_END);
    long fsz = ftell(fp);
    fseek(fp, 0, SEEK_SET);
    size_t nrec = (size_t)fsz / sizeof(V4aTraceRec);
    V4aTraceRec* all = (V4aTraceRec*)malloc(nrec * sizeof(V4aTraceRec));
    if (!all) { fprintf(stderr, "OOM trace\n"); exit(2); }
    if (fread(all, sizeof(V4aTraceRec), nrec, fp) != nrec) { fprintf(stderr, "short read\n"); exit(2); }
    fclose(fp);

    size_t n_ev = 0u;
    uint32_t max_id = 1024u;
    for (size_t i = 0u; i < nrec; i += 1u)
    {
        if (all[i].rec_type != V4A_REC_SYMTAB)
        {
            n_ev += 1u;
            if (all[i].rec_type == V4A_REC_LOOKUP || all[i].rec_type == V4A_REC_PARAM || all[i].rec_type == V4A_REC_SCOPE_PUSH)
            {
                if (all[i].ident_id > max_id) max_id = all[i].ident_id;
            }
        }
        else if (all[i].ident_id > max_id)
        {
            max_id = all[i].ident_id;
        }
    }
    bs->max_id = max_id;
    uint32_t bind_cap = 131072u;
    while (bind_cap <= max_id) bind_cap <<= 1;

    // Exact stock table sizes: sqlite3 (default) = T1S sh12 (256KB), T1M sh14 (1MB)
    //                          raddbg  (unity)   = T1S sh13 (512KB), T1M sh16 (4MB)
    bs->s_t1s_shift = is_unity ? 13u : 12u;
    bs->s_t1s_mask = (1u << bs->s_t1s_shift) - 1u;
    bs->s_t1m_shift = is_unity ? 16u : 14u;
    bs->s_t1m_mask = (1u << bs->s_t1m_shift) - 1u;
    bs->s_t1l_mask = (is_unity ? 32768u : 4096u) - 1u;

    // Direct-payload v4 table sizes (1-line 2-way T1S, 1-line 1-way T1M):
    // sqlite3: T1S 2-way sh13 (512KB = 16K slots), T1M 1-way sh15 (2MB = 32K slots)
    // raddbg:  T1S 2-way sh14 (1MB   = 32K slots), T1M 1-way sh17 (8MB = 128K slots)
    bs->d_t1s_shift = is_unity ? 14u : 13u;
    bs->d_t1s_mask = (1u << bs->d_t1s_shift) - 1u;
    bs->d_t1m_shift = is_unity ? 17u : 15u;
    bs->d_t1m_mask = (1u << bs->d_t1m_shift) - 1u;
    bs->d_t1l_mask = (is_unity ? 32768u : 4096u) - 1u;

    bs->s_t1s = (StockT1Set8*)alloc_aligned64((size_t)(1u << bs->s_t1s_shift) * sizeof(StockT1Set8));
    bs->s_t1m = (StockT1MSet*)alloc_aligned64((size_t)(1u << bs->s_t1m_shift) * sizeof(StockT1MSet));
    bs->s_t1l = (StockT1LEntry*)alloc_aligned64((size_t)(bs->s_t1l_mask + 1u) * sizeof(StockT1LEntry));
    bs->s_binds_init = (uint64_t*)alloc_aligned64((size_t)bind_cap * sizeof(uint64_t));
    bs->s_binds = (uint64_t*)alloc_aligned64((size_t)bind_cap * sizeof(uint64_t));
    bs->s_is_macro_bits = (uint64_t*)alloc_aligned64((size_t)(bind_cap / 64u) * sizeof(uint64_t));
    bs->s_undo = (StockUndo*)alloc_aligned64(4096u * sizeof(StockUndo));

    bs->d_t1s = (DirT1Set8*)alloc_aligned64((size_t)(1u << bs->d_t1s_shift) * sizeof(DirT1Set8));
    bs->d_t1m = (DirT1MEntry*)alloc_aligned64((size_t)(1u << bs->d_t1m_shift) * sizeof(DirT1MEntry));
    bs->d_t1l = (DirT1MEntry*)alloc_aligned64((size_t)(bs->d_t1l_mask + 1u) * sizeof(DirT1MEntry));

    for (size_t i = 0u; i < nrec; i += 1u)
    {
        const V4aTraceRec* r = &all[i];
        if (r->rec_type != V4A_REC_SYMTAB) continue;
        uint32_t id = r->ident_id;
        if (id >= bind_cap) continue;
        bs->s_binds_init[id] = r->bind_val;
        uint8_t is_mac = (r->flags & 1u);
        uint8_t is_kw = (r->flags & 4u) ? 1u : 0u;
        if (is_mac) bs->s_is_macro_bits[id >> 6] |= UINT64_C(1) << (id & 63u);
        uint8_t kflag = (uint8_t)((is_mac ? 1u : 0u) | (is_kw ? 2u : 0u));
        uint64_t dmeta = (uint64_t)id | ((uint64_t)kflag << 32);
        if (r->len <= 8u)
        {
            stock_t1s_insert(bs, r->k0, id, kflag);
            dir_t1s_insert(bs, r->k0, r->bind_val, dmeta);
        }
        else if (r->len <= 24u)
        {
            stock_t1m_insert(bs, r->k0, r->k1, r->k2, id, kflag, r->len);
            dir_t1m_insert(bs, r->k0, r->k1, r->k2, r->bind_val, dmeta);
        }
        else
        {
            stock_t1l_insert(bs, r->k0, r->k1, r->k2, id, kflag, r->len);
            dir_t1l_insert(bs, r->k0, r->k1, r->k2, id, r->bind_val, dmeta);
        }
    }

    typedef struct { uint64_t k0; uint64_t val; uint64_t cnt; } KwFreq;
    KwFreq kwf[256];
    memset(kwf, 0, sizeof(kwf));
    uint32_t nkwf = 0u;

    bs->events = (V4aTraceRec*)alloc_aligned64(n_ev * sizeof(V4aTraceRec));
    size_t w = 0u;
    for (size_t i = 0u; i < nrec; i += 1u)
    {
        const V4aTraceRec* r = &all[i];
        if (r->rec_type == V4A_REC_SYMTAB) continue;
        V4aTraceRec evr = *r;
        uint8_t sym_mac = (r->ident_id < bind_cap) ? (uint8_t)((bs->s_is_macro_bits[r->ident_id >> 6] >> (r->ident_id & 63u)) & 1u) : 0u;
        bool emit = true;

        if (r->rec_type == V4A_REC_FN_BEGIN)
        {
            bs->n_funcs += 1u;
            emit = false; // FN_END resets scope cleanly; FN_BEGIN is metadata-only!
        }
        else if (r->rec_type == V4A_REC_PARAM || r->rec_type == V4A_REC_SCOPE_PUSH)
        {
            bs->n_pushes += 1u;
            evr.flags = (uint8_t)((evr.flags & ~1u) | sym_mac);
            if (r->len <= 8u) stock_t1s_insert(bs, r->k0, r->ident_id, sym_mac);
            else if (r->len <= 24u) stock_t1m_insert(bs, r->k0, r->k1, r->k2, r->ident_id, sym_mac, r->len);
            else stock_t1l_insert(bs, r->k0, r->k1, r->k2, r->ident_id, sym_mac, r->len);
        }
        else if (r->rec_type == V4A_REC_LOOKUP)
        {
            bs->n_lookups_all += 1u;
            bool is_val = (r->cat == V4A_CAT_LOCAL || r->cat == V4A_CAT_PARAM ||
                           r->cat == V4A_CAT_GLOBAL || r->cat == V4A_CAT_FUNC ||
                           r->cat == V4A_CAT_ENUM || r->cat == V4A_CAT_TYPEDEF);
            if (is_val) bs->n_lookups_val += 1u;
            if (!include_nonval && !is_val) emit = false;

            uint8_t is_kw = (r->cat == V4A_CAT_KW) ? 1u : 0u;
            uint8_t kflag = (uint8_t)(sym_mac | (is_kw ? 2u : 0u));
            uint64_t bind_for_dir = 0u;
            if (r->cat == V4A_CAT_GLOBAL || r->cat == V4A_CAT_FUNC || r->cat == V4A_CAT_ENUM || r->cat == V4A_CAT_TYPEDEF)
            {
                if (r->ident_id < bind_cap && bs->s_binds_init[r->ident_id] == 0u && r->bind_val != 0u)
                {
                    bs->s_binds_init[r->ident_id] = r->bind_val;
                }
                bind_for_dir = (r->ident_id < bind_cap) ? bs->s_binds_init[r->ident_id] : r->bind_val;
            }
            uint64_t dmeta = (uint64_t)r->ident_id | ((uint64_t)kflag << 32);

            if (r->len <= 8u && r->k0 != 0u)
            {
                stock_t1s_insert(bs, r->k0, r->ident_id, kflag);
                if (r->cat != V4A_CAT_LOCAL && r->cat != V4A_CAT_PARAM)
                {
                    dir_t1s_insert(bs, r->k0, bind_for_dir, dmeta);
                }
                if (is_kw)
                {
                    bool found = false;
                    for (uint32_t j = 0u; j < nkwf; j += 1u)
                    {
                        if (kwf[j].k0 == r->k0) { kwf[j].cnt += 1u; found = true; break; }
                    }
                    if (!found && nkwf < 256u) { kwf[nkwf].k0 = r->k0; kwf[nkwf].val = (uint64_t)r->ident_id; kwf[nkwf].cnt = 1u; nkwf += 1u; }
                }
            }
            else if (r->len > 8u && r->len <= 24u)
            {
                stock_t1m_insert(bs, r->k0, r->k1, r->k2, r->ident_id, kflag, r->len);
                if (r->cat != V4A_CAT_LOCAL && r->cat != V4A_CAT_PARAM)
                {
                    dir_t1m_insert(bs, r->k0, r->k1, r->k2, bind_for_dir, dmeta);
                }
            }
            else if (r->len > 24u)
            {
                stock_t1l_insert(bs, r->k0, r->k1, r->k2, r->ident_id, kflag, r->len);
                if (r->cat != V4A_CAT_LOCAL && r->cat != V4A_CAT_PARAM)
                {
                    dir_t1l_insert(bs, r->k0, r->k1, r->k2, r->ident_id, bind_for_dir, dmeta);
                }
            }
        }
        if (emit) bs->events[w++] = evr;
    }
    bs->n_events = w;
    memcpy(bs->s_binds, bs->s_binds_init, (size_t)bind_cap * sizeof(uint64_t));

    for (uint32_t i = 0u; i < nkwf; i += 1u)
    {
        for (uint32_t j = i + 1u; j < nkwf; j += 1u)
        {
            if (kwf[j].cnt > kwf[i].cnt) { KwFreq t = kwf[i]; kwf[i] = kwf[j]; kwf[j] = t; }
        }
    }
    for (uint32_t i = 0u; i < 16u && i < nkwf; i += 1u)
    {
        bs->top16_kw_keys[i] = kwf[i].k0;
        bs->top16_kw_ids[i] = kwf[i].val;
    }
    free(all);
}

static inline __attribute__((always_inline)) uint64_t stock_lookup_t1s(const StockT1Set8* restrict sets, uint32_t rsh, uint32_t mask, uint64_t k)
{
    uint32_t sidx = hash8_mul(k, rsh);
    const StockT1Set8* st = sets + sidx;
    const __m256i vk = _mm256_set1_epi64x((long long)k);
    __mmask8 m = _mm256_cmpeq_epi64_mask(_mm256_load_si256((const __m256i*)st->k), vk);
    if (__builtin_expect(m != 0u, 1))
    {
        const __m256i vdk = _mm256_maskz_compress_epi64(m, _mm256_load_si256((const __m256i*)st->dk));
        return (uint64_t)_mm_cvtsi128_si64(_mm256_castsi256_si128(vdk));
    }
    for (uint32_t pr = 1u; pr <= mask; pr += 1u)
    {
        sidx = (sidx + 1u) & mask;
        st = sets + sidx;
        m = _mm256_cmpeq_epi64_mask(_mm256_load_si256((const __m256i*)st->k), vk);
        if (m != 0u)
        {
            const __m256i vdk = _mm256_maskz_compress_epi64(m, _mm256_load_si256((const __m256i*)st->dk));
            return (uint64_t)_mm_cvtsi128_si64(_mm256_castsi256_si128(vdk));
        }
    }
    return 0u;
}

static inline __attribute__((always_inline)) uint64_t stock_lookup_t1m(const StockT1MSet* restrict sets, uint32_t mask, uint64_t k0, uint64_t k1, uint64_t k2)
{
    const __m512i vmask24_gen = _mm512_setr_epi64(
        -1LL, -1LL, -1LL, (long long)UINT64_C(0xffff000000000000),
        -1LL, -1LL, -1LL, (long long)UINT64_C(0xffff000000000000));
    const __m256i vk_g = _mm256_setr_epi64x((long long)k0, (long long)k1, (long long)k2, (long long)(UINT64_C(1) << 48));
    const __m512i vk2 = _mm512_broadcast_i64x4(vk_g);
    uint32_t sidx = hash24_vaes(k0, k1, k2) & mask;
    for (uint32_t pr = 0u; pr <= mask; pr += 1u)
    {
        const StockT1MSet* st = sets + sidx;
        const __m512i vset = _mm512_load_si512((const void*)st);
        const uint32_t d = (uint32_t)_mm512_test_epi64_mask(_mm512_xor_si512(vset, vk2), vmask24_gen);
        if (__builtin_expect((d & 0x0fu) == 0u, 1))
        {
            return (uint64_t)st->w[0].id | ((uint64_t)st->w[0].kind << 32);
        }
        if ((d & 0xf0u) == 0u)
        {
            return (uint64_t)st->w[1].id | ((uint64_t)st->w[1].kind << 32);
        }
        sidx = (sidx + 1u) & mask;
    }
    return 0u;
}

static inline __attribute__((always_inline)) uint64_t stock_lookup_t1l(const StockT1LEntry* restrict tbl, uint32_t mask, uint64_t k0, uint64_t k1, uint64_t k2, uint32_t hint_id)
{
    uint32_t sidx = hash24_vaes(k0, k1, k2) & mask;
    for (uint32_t pr = 0u; pr <= mask; pr += 1u)
    {
        const StockT1LEntry* e = tbl + sidx;
        if (e->occ && e->id == hint_id) return (uint64_t)e->id | ((uint64_t)e->kind << 32);
        sidx = (sidx + 1u) & mask;
    }
    return 0u;
}

static inline __attribute__((always_inline)) uint64_t dir_lookup_t1s(const DirT1Set8* restrict sets, uint32_t rsh, uint32_t mask, uint64_t k, uint64_t* out_meta)
{
    uint32_t sidx = hash8_mul(k, rsh);
    const __m128i vk = _mm_set1_epi64x((long long)k);
    for (uint32_t pr = 0u; pr <= mask; pr += 1u)
    {
        const DirT1Set8* st = sets + sidx;
        const __mmask8 m = _mm_cmpeq_epi64_mask(_mm_load_si128((const __m128i*)st->k), vk);
        if (__builtin_expect(m != 0u, 1))
        {
            const uint32_t w = (uint32_t)(m >> 1);
            *out_meta = st->meta[w];
            return st->bind[w];
        }
        sidx = (sidx + 1u) & mask;
    }
    *out_meta = 0u;
    return 0u;
}

static inline __attribute__((always_inline)) uint64_t dir_lookup_t1m(const DirT1MEntry* restrict tbl, uint32_t mask, uint64_t k0, uint64_t k1, uint64_t k2, uint64_t* out_meta)
{
    const __m256i vk = _mm256_setr_epi64x((long long)k0, (long long)k1, (long long)k2, 0LL);
    const __m256i vmask24 = _mm256_setr_epi64x(-1LL, -1LL, -1LL, 0LL);
    uint32_t sidx = hash24_vaes(k0, k1, k2) & mask;
    for (uint32_t pr = 0u; pr <= mask; pr += 1u)
    {
        const DirT1MEntry* e = tbl + sidx;
        const __m256i ve = _mm256_load_si256((const __m256i*)e);
        if (__builtin_expect(_mm256_testz_si256(_mm256_xor_si256(ve, vk), vmask24) != 0, 1))
        {
            *out_meta = e->meta;
            return e->bind;
        }
        sidx = (sidx + 1u) & mask;
    }
    *out_meta = 0u;
    return 0u;
}

static inline __attribute__((always_inline)) uint64_t dir_lookup_t1l(const DirT1MEntry* restrict tbl, uint32_t mask, uint64_t k0, uint64_t k1, uint64_t k2, uint32_t hint_id, uint64_t* out_meta)
{
    uint32_t sidx = hash24_vaes(k0, k1, k2) & mask;
    for (uint32_t pr = 0u; pr <= mask; pr += 1u)
    {
        const DirT1MEntry* e = tbl + sidx;
        if ((uint32_t)e->meta == hint_id)
        {
            *out_meta = e->meta;
            return e->bind;
        }
        sidx = (sidx + 1u) & mask;
    }
    *out_meta = 0u;
    return 0u;
}

// =========================================================================
// ARM 1a/1b: Stock 4-step / baked (specialized on compile-time include_nonval!)
// =========================================================================
static inline __attribute__((always_inline)) uint64_t run_arm_stock_impl(BenchState* bs, bool check_macro_bits, bool include_nonval)
{
    const StockT1Set8* const restrict s_t1s = bs->s_t1s;
    const uint32_t rsh = 64u - bs->s_t1s_shift;
    const uint32_t smask = bs->s_t1s_mask;
    const StockT1MSet* const restrict s_t1m = bs->s_t1m;
    const uint32_t mmask = bs->s_t1m_mask;
    const StockT1LEntry* const restrict s_t1l = bs->s_t1l;
    const uint32_t lmask = bs->s_t1l_mask;
    uint64_t* const restrict binds = bs->s_binds;
    const uint64_t* const restrict mac_bits = bs->s_is_macro_bits;
    StockUndo* const restrict undo = bs->s_undo;
    const V4aTraceRec* const restrict ev = bs->events;
    const size_t nev = bs->n_events;

    uint32_t uc = 0u;
    uint64_t acc = 0u;

    for (size_t i = 0u; i < nev; i += 1u)
    {
        const V4aTraceRec* r = &ev[i];
        const uint8_t rt = r->rec_type;
        if (__builtin_expect(rt == V4A_REC_LOOKUP, 1))
        {
            uint64_t dk;
            if (__builtin_expect(r->len <= 8u, 1))
            {
                dk = stock_lookup_t1s(s_t1s, rsh, smask, r->k0);
            }
            else if (__builtin_expect(r->len <= 24u, 1))
            {
                dk = stock_lookup_t1m(s_t1m, mmask, r->k0, r->k1, r->k2);
            }
            else
            {
                dk = stock_lookup_t1l(s_t1l, lmask, r->k0, r->k1, r->k2, r->ident_id);
            }
            const uint32_t id = (uint32_t)dk;
            const uint64_t mflag = check_macro_bits
                                       ? ((mac_bits[id >> 6] >> (id & 63u)) & 1u)
                                       : ((dk >> 32) & 1u);
            uint64_t val;
            if (include_nonval)
            {
                const bool is_nonval = (((UINT32_C(1) << r->cat) & CAT_MASK_NONVAL) != 0u);
                val = is_nonval ? (uint64_t)id : binds[id];
            }
            else
            {
                val = binds[id];
            }
            acc = (acc * UINT64_C(0x100000001b3)) ^ (val + (mflag << 63));
        }
        else if (rt == V4A_REC_PARAM || rt == V4A_REC_SCOPE_PUSH)
        {
            const uint32_t id = r->ident_id;
            undo[uc].ident_id = id;
            undo[uc].prev = binds[id];
            uc += 1u;
            binds[id] = r->bind_val;
        }
        else if (rt == V4A_REC_SCOPE_POP)
        {
            uint32_t popn = r->ident_id;
            while (popn > 0u && uc > 0u)
            {
                uc -= 1u;
                binds[undo[uc].ident_id] = undo[uc].prev;
                popn -= 1u;
            }
        }
        else
        {
            while (uc > 0u)
            {
                uc -= 1u;
                binds[undo[uc].ident_id] = undo[uc].prev;
            }
        }
    }
    return acc;
}

__attribute__((noinline)) static uint64_t run_stock_4step_all(BenchState* bs) { return run_arm_stock_impl(bs, true, true); }
__attribute__((noinline)) static uint64_t run_stock_4step_val(BenchState* bs) { return run_arm_stock_impl(bs, true, false); }
__attribute__((noinline)) static uint64_t run_stock_baked_all(BenchState* bs) { return run_arm_stock_impl(bs, false, true); }
__attribute__((noinline)) static uint64_t run_stock_baked_val(BenchState* bs) { return run_arm_stock_impl(bs, false, false); }

static inline __attribute__((always_inline)) uint64_t run_arm_binds_impl(BenchState* bs, bool include_nonval)
{
    uint64_t* const restrict binds = bs->s_binds;
    StockUndo* const restrict undo = bs->s_undo;
    const V4aTraceRec* const restrict ev = bs->events;
    const size_t nev = bs->n_events;
    uint32_t uc = 0u;
    uint64_t acc = 0u;

    for (size_t i = 0u; i < nev; i += 1u)
    {
        const V4aTraceRec* r = &ev[i];
        const uint8_t rt = r->rec_type;
        if (__builtin_expect(rt == V4A_REC_LOOKUP, 1))
        {
            const uint32_t id = r->ident_id;
            uint64_t val;
            if (include_nonval)
            {
                const bool is_nonval = (((UINT32_C(1) << r->cat) & CAT_MASK_NONVAL) != 0u);
                val = is_nonval ? (uint64_t)id : binds[id];
            }
            else
            {
                val = binds[id];
            }
            acc = (acc * UINT64_C(0x100000001b3)) ^ val;
        }
        else if (rt == V4A_REC_PARAM || rt == V4A_REC_SCOPE_PUSH)
        {
            const uint32_t id = r->ident_id;
            undo[uc].ident_id = id;
            undo[uc].prev = binds[id];
            uc += 1u;
            binds[id] = r->bind_val;
        }
        else if (rt == V4A_REC_SCOPE_POP)
        {
            uint32_t popn = r->ident_id;
            while (popn > 0u && uc > 0u)
            {
                uc -= 1u;
                binds[undo[uc].ident_id] = undo[uc].prev;
                popn -= 1u;
            }
        }
        else
        {
            while (uc > 0u)
            {
                uc -= 1u;
                binds[undo[uc].ident_id] = undo[uc].prev;
            }
        }
    }
    return acc;
}

__attribute__((noinline)) static uint64_t run_stock_binds_all(BenchState* bs) { return run_arm_binds_impl(bs, true); }
__attribute__((noinline)) static uint64_t run_stock_binds_val(BenchState* bs) { return run_arm_binds_impl(bs, false); }

// =========================================================================
// ARM 2: Steelmanned v4 ZMM raw-ASCII u64 local table (vpcmpeqq) + 1-load direct-payload T1S/T1M
//   - Unconditional branchless 2-ZMM (16) or 4-ZMM (32) vpcmpeqq masked by precomputed act_mask
//   - branchless_t1s=false: branches on hit_mask != 0 to skip T1S load on local hits
//   - branchless_t1s=true:  Zen 5 steelman — probes ZMM + T1S home line in parallel, CMOV selects! (ZERO local/nonlocal branch!)
//   - ZERO writes to binds[] and ZERO WfUndo push/pop on binds[]!
// =========================================================================
typedef struct LongLocal
{
    uint64_t k0, k1, k2;
    uint64_t bind;
    uint32_t id;
    uint8_t len;
    uint8_t is_mac;
} LongLocal;

static inline __attribute__((always_inline)) uint64_t run_arm_v4_impl(
    BenchState* bs, uint32_t max_zmm_slots, bool use_kw_zmm, bool branchless_t1s, bool include_nonval)
{
    const DirT1Set8* const restrict d_t1s = bs->d_t1s;
    const uint32_t rsh = 64u - bs->d_t1s_shift;
    const uint32_t smask = bs->d_t1s_mask;
    const DirT1MEntry* const restrict d_t1m = bs->d_t1m;
    const uint32_t mmask = bs->d_t1m_mask;
    const DirT1MEntry* const restrict d_t1l = bs->d_t1l;
    const uint32_t lmask = bs->d_t1l_mask;
    const V4aTraceRec* const restrict ev = bs->events;
    const size_t nev = bs->n_events;
    const uint64_t* const restrict top16_kw_ids = bs->top16_kw_ids;

    const __m512i vkw0 = _mm512_load_si512((const void*)(bs->top16_kw_keys + 0));
    const __m512i vkw1 = _mm512_load_si512((const void*)(bs->top16_kw_keys + 8));

    __m512i z0 = _mm512_setzero_si512();
    __m512i z1 = _mm512_setzero_si512();
    __m512i z2 = _mm512_setzero_si512();
    __m512i z3 = _mm512_setzero_si512();
    uint64_t lvals[32] __attribute__((aligned(64)));
    uint8_t lmac[32] __attribute__((aligned(32)));
    memset(lvals, 0, sizeof(lvals));
    memset(lmac, 0, sizeof(lmac));

    LongLocal ovf[512];
    uint8_t sc_in_zmm[1024];
    uint32_t sc_sp = 0u;
    uint32_t z_cnt = 0u;
    uint32_t act_mask = 0u;
    uint32_t ovf_cnt = 0u;
    uint32_t ovf_le8_cnt = 0u;
    uint32_t ovf_gt8_cnt = 0u;
    uint64_t acc = 0u;

    for (size_t i = 0u; i < nev; i += 1u)
    {
        const V4aTraceRec* r = &ev[i];
        const uint8_t rt = r->rec_type;
        if (__builtin_expect(rt == V4A_REC_LOOKUP, 1))
        {
            const uint8_t cat = r->cat;
            const uint8_t len = r->len;
            uint64_t val = 0u;
            uint64_t mflag = 0u;

            if (__builtin_expect(len <= 8u, 1))
            {
                const uint64_t k = r->k0;
                const bool skip_local = include_nonval && (((UINT32_C(1) << cat) & CAT_MASK_NOLOCAL) != 0u);
                const bool is_nonval = include_nonval && (((UINT32_C(1) << cat) & CAT_MASK_NONVAL) != 0u);

                // Cold guard for spilled <=8B locals (C17 inner-block shadowing soundness; not-taken >99%)
                if (__builtin_expect(ovf_le8_cnt != 0u && !skip_local, 0))
                {
                    bool found_ovf = false;
                    for (int oi = (int)ovf_cnt - 1; oi >= 0; oi -= 1)
                    {
                        if (ovf[oi].len <= 8u && ovf[oi].k0 == k)
                        {
                            val = ovf[oi].bind;
                            mflag = ovf[oi].is_mac;
                            found_ovf = true;
                            break;
                        }
                    }
                    if (found_ovf)
                    {
                        acc = (acc * UINT64_C(0x100000001b3)) ^ (val + (mflag << 63));
                        continue;
                    }
                }

                // Unconditional branchless 2-ZMM or 4-ZMM vpcmpeqq (ZERO z_cnt branches!)
                const __m512i vk = _mm512_set1_epi64((long long)k);
                uint32_t hit_mask = (uint32_t)_mm512_cmpeq_epi64_mask(z0, vk) |
                                    (((uint32_t)_mm512_cmpeq_epi64_mask(z1, vk)) << 8);
                if (max_zmm_slots >= 32u)
                {
                    hit_mask |= (((uint32_t)_mm512_cmpeq_epi64_mask(z2, vk)) << 16) |
                                (((uint32_t)_mm512_cmpeq_epi64_mask(z3, vk)) << 24);
                }
                hit_mask &= skip_local ? 0u : act_mask;

                if (branchless_t1s)
                {
                    // Zen 5 steelman: probe home-line direct-payload T1S IN PARALLEL with ZMM!
                    // Eliminates the unpredictable 50/50 local-vs-nonlocal branch completely!
                    const uint32_t sidx = hash8_mul(k, rsh);
                    const DirT1Set8* st = d_t1s + sidx;
                    const __mmask8 dm = _mm_cmpeq_epi64_mask(_mm_load_si128((const __m128i*)st->k), _mm_set1_epi64x((long long)k));
                    if (__builtin_expect((hit_mask | (uint32_t)dm) != 0u, 1))
                    {
                        const uint32_t zslot = 31u - (uint32_t)__builtin_clz(hit_mask | 1u);
                        const uint64_t zval = lvals[zslot];
                        const uint64_t zmac = lmac[zslot];
                        const uint32_t w = (uint32_t)(dm >> 1);
                        const uint64_t dmeta = st->meta[w];
                        const uint64_t dval = is_nonval ? (uint64_t)(uint32_t)dmeta : st->bind[w];
                        const uint64_t dmac = (dmeta >> 32) & 1u;
                        // Pure branchless CMOV!
                        val = (hit_mask != 0u) ? zval : dval;
                        mflag = (hit_mask != 0u) ? zmac : dmac;
                    }
                    else
                    {
                        // Cold <3% linear-probe overflow in d_t1s
                        uint64_t meta = 0u;
                        uint64_t b = dir_lookup_t1s(d_t1s, rsh, smask, k, &meta);
                        mflag = (meta >> 32) & 1u;
                        val = is_nonval ? (uint64_t)(uint32_t)meta : b;
                    }
                }
                else
                {
                    // Classic V4-A: branch on hit_mask != 0 to skip T1S load on local hits
                    if (__builtin_expect(hit_mask != 0u, 1))
                    {
                        const uint32_t slot = 31u - (uint32_t)__builtin_clz(hit_mask);
                        val = lvals[slot];
                        mflag = lmac[slot];
                    }
                    else
                    {
                        bool kw_hit = false;
                        if (use_kw_zmm && include_nonval && !skip_local)
                        {
                            uint32_t km = (uint32_t)_mm512_cmpeq_epi64_mask(vkw0, vk) |
                                          (((uint32_t)_mm512_cmpeq_epi64_mask(vkw1, vk)) << 8);
                            if (km != 0u)
                            {
                                val = top16_kw_ids[(uint32_t)__builtin_ctz(km)];
                                mflag = 0u;
                                kw_hit = true;
                            }
                        }
                        if (!kw_hit)
                        {
                            uint64_t meta = 0u;
                            uint64_t b = dir_lookup_t1s(d_t1s, rsh, smask, k, &meta);
                            mflag = (meta >> 32) & 1u;
                            val = is_nonval ? (uint64_t)(uint32_t)meta : b;
                        }
                    }
                }
            }
            else
            {
                const bool skip_local = include_nonval && (((UINT32_C(1) << cat) & CAT_MASK_NONVAL) != 0u);
                const bool is_nonval = skip_local;
                bool found_ovf = false;
                if (__builtin_expect(ovf_gt8_cnt != 0u && !skip_local, 0))
                {
                    for (int oi = (int)ovf_cnt - 1; oi >= 0; oi -= 1)
                    {
                        if (ovf[oi].len == len && ovf[oi].k0 == r->k0 && ovf[oi].k1 == r->k1 && ovf[oi].k2 == r->k2 &&
                            (len <= 24u || ovf[oi].id == r->ident_id))
                        {
                            val = ovf[oi].bind;
                            mflag = ovf[oi].is_mac;
                            found_ovf = true;
                            break;
                        }
                    }
                }
                if (!found_ovf)
                {
                    uint64_t meta = 0u;
                    uint64_t b = (len <= 24u)
                                     ? dir_lookup_t1m(d_t1m, mmask, r->k0, r->k1, r->k2, &meta)
                                     : dir_lookup_t1l(d_t1l, lmask, r->k0, r->k1, r->k2, r->ident_id, &meta);
                    mflag = (meta >> 32) & 1u;
                    val = is_nonval ? (uint64_t)(uint32_t)meta : b;
                }
            }
            acc = (acc * UINT64_C(0x100000001b3)) ^ (val + (mflag << 63));
        }
        else if (rt == V4A_REC_PARAM || rt == V4A_REC_SCOPE_PUSH)
        {
            if (__builtin_expect(r->len <= 8u && z_cnt < max_zmm_slots, 1))
            {
                const __m512i vk = _mm512_set1_epi64((long long)r->k0);
                const uint32_t lane = z_cnt & 7u;
                const __mmask8 lm = (__mmask8)(1u << lane);
                if (z_cnt < 8u) z0 = _mm512_mask_mov_epi64(z0, lm, vk);
                else if (z_cnt < 16u) z1 = _mm512_mask_mov_epi64(z1, lm, vk);
                else if (max_zmm_slots >= 32u && z_cnt < 24u) z2 = _mm512_mask_mov_epi64(z2, lm, vk);
                else if (max_zmm_slots >= 32u) z3 = _mm512_mask_mov_epi64(z3, lm, vk);
                lvals[z_cnt] = r->bind_val;
                lmac[z_cnt] = (r->flags & 1u);
                z_cnt += 1u;
                act_mask = (z_cnt >= 32u) ? UINT32_MAX : ((UINT32_C(1) << z_cnt) - 1u);
                if (sc_sp < 1024u) sc_in_zmm[sc_sp++] = 1u;
            }
            else
            {
                if (ovf_cnt < 512u)
                {
                    ovf[ovf_cnt].k0 = r->k0;
                    ovf[ovf_cnt].k1 = r->k1;
                    ovf[ovf_cnt].k2 = r->k2;
                    ovf[ovf_cnt].bind = r->bind_val;
                    ovf[ovf_cnt].id = r->ident_id;
                    ovf[ovf_cnt].len = r->len;
                    ovf[ovf_cnt].is_mac = (r->flags & 1u);
                    ovf_cnt += 1u;
                    if (r->len <= 8u) ovf_le8_cnt += 1u;
                    else ovf_gt8_cnt += 1u;
                }
                if (sc_sp < 1024u) sc_in_zmm[sc_sp++] = 0u;
            }
        }
        else if (rt == V4A_REC_SCOPE_POP)
        {
            uint32_t popn = r->ident_id;
            while (popn > 0u && sc_sp > 0u)
            {
                sc_sp -= 1u;
                if (sc_in_zmm[sc_sp])
                {
                    z_cnt -= 1u;
                }
                else if (ovf_cnt > 0u)
                {
                    ovf_cnt -= 1u;
                    if (ovf[ovf_cnt].len <= 8u) { if (ovf_le8_cnt > 0u) ovf_le8_cnt -= 1u; }
                    else { if (ovf_gt8_cnt > 0u) ovf_gt8_cnt -= 1u; }
                }
                popn -= 1u;
            }
            act_mask = (z_cnt >= 32u) ? UINT32_MAX : ((UINT32_C(1) << z_cnt) - 1u);
        }
        else
        {
            sc_sp = 0u;
            z_cnt = 0u;
            act_mask = 0u;
            ovf_cnt = 0u;
            ovf_le8_cnt = 0u;
            ovf_gt8_cnt = 0u;
        }
    }
    return acc;
}

__attribute__((noinline)) static uint64_t run_v4_zmm16_all(BenchState* bs)    { return run_arm_v4_impl(bs, 16u, false, false, true); }
__attribute__((noinline)) static uint64_t run_v4_zmm16_val(BenchState* bs)    { return run_arm_v4_impl(bs, 16u, false, false, false); }
__attribute__((noinline)) static uint64_t run_v4_zmm32_all(BenchState* bs)    { return run_arm_v4_impl(bs, 32u, false, false, true); }
__attribute__((noinline)) static uint64_t run_v4_zmm32_val(BenchState* bs)    { return run_arm_v4_impl(bs, 32u, false, false, false); }
__attribute__((noinline)) static uint64_t run_v4_zmm16_bl_all(BenchState* bs) { return run_arm_v4_impl(bs, 16u, false, true, true); }
__attribute__((noinline)) static uint64_t run_v4_zmm16_bl_val(BenchState* bs) { return run_arm_v4_impl(bs, 16u, false, true, false); }
__attribute__((noinline)) static uint64_t run_v4_zmm32_bl_all(BenchState* bs) { return run_arm_v4_impl(bs, 32u, false, true, true); }
__attribute__((noinline)) static uint64_t run_v4_zmm32_bl_val(BenchState* bs) { return run_arm_v4_impl(bs, 32u, false, true, false); }
__attribute__((noinline)) static uint64_t run_v4_zmm16_kw_all(BenchState* bs) { return run_arm_v4_impl(bs, 16u, true,  false, true); }
__attribute__((noinline)) static uint64_t run_v4_zmm32_kw_all(BenchState* bs) { return run_arm_v4_impl(bs, 32u, true,  false, true); }

static uint64_t now_ns(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * UINT64_C(1000000000) + (uint64_t)ts.tv_nsec;
}

int main(int argc, char** argv)
{
    const char* arm = "verify";
    const char* trace = NULL;
    uint32_t iters = 20u;
    uint32_t is_unity = 0u;
    bool include_nonval = true;

    for (int i = 1; i < argc; i++)
    {
        if (strcmp(argv[i], "--arm") == 0 && i + 1 < argc) arm = argv[++i];
        else if (strcmp(argv[i], "--iters") == 0 && i + 1 < argc) iters = (uint32_t)atoi(argv[++i]);
        else if (strcmp(argv[i], "--unity") == 0) is_unity = 1u;
        else if (strcmp(argv[i], "--val-only") == 0) include_nonval = false;
        else trace = argv[i];
    }
    if (!trace)
    {
        fprintf(stderr, "Usage: %s [--arm verify|load_only|stock_4step|stock_baked|stock_binds|v4_zmm16|v4_zmm32|v4_zmm16_bl|v4_zmm32_bl|v4_zmm16_kw|v4_zmm32_kw] [--iters N] [--unity] [--val-only] TRACE.bin\n", argv[0]);
        return 2;
    }

    BenchState bs;
    load_trace(&bs, trace, is_unity, include_nonval);

    if (strcmp(arm, "load_only") == 0)
    {
        uint64_t nlook = include_nonval ? bs.n_lookups_all : bs.n_lookups_val;
        printf("arm=load_only iters=%u include_nonval=%d lookups_per_iter=%llu wall_ms_per_iter=0.0000 ns_per_lookup=0.000 checksum=0000000000000000\n",
               iters, (int)include_nonval, (unsigned long long)nlook);
        return 0;
    }

    if (strcmp(arm, "verify") == 0)
    {
        uint64_t a_s4  = include_nonval ? run_stock_4step_all(&bs)  : run_stock_4step_val(&bs);
        uint64_t a_sb  = include_nonval ? run_stock_baked_all(&bs)  : run_stock_baked_val(&bs);
        uint64_t a_16  = include_nonval ? run_v4_zmm16_all(&bs)     : run_v4_zmm16_val(&bs);
        uint64_t a_32  = include_nonval ? run_v4_zmm32_all(&bs)     : run_v4_zmm32_val(&bs);
        uint64_t a_16b = include_nonval ? run_v4_zmm16_bl_all(&bs)  : run_v4_zmm16_bl_val(&bs);
        uint64_t a_32b = include_nonval ? run_v4_zmm32_bl_all(&bs)  : run_v4_zmm32_bl_val(&bs);
        uint64_t a_16k = include_nonval ? run_v4_zmm16_kw_all(&bs)  : a_16;
        uint64_t a_32k = include_nonval ? run_v4_zmm32_kw_all(&bs)  : a_32;
        printf("trace=%s unity=%u include_nonval=%d funcs=%llu lookups_all=%llu lookups_val=%llu pushes=%llu events=%zu\n",
               trace, is_unity, (int)include_nonval,
               (unsigned long long)bs.n_funcs, (unsigned long long)bs.n_lookups_all,
               (unsigned long long)bs.n_lookups_val, (unsigned long long)bs.n_pushes, bs.n_events);
        printf("checksums: s4=%016llx sb=%016llx z16=%016llx z32=%016llx z16bl=%016llx z32bl=%016llx z16kw=%016llx z32kw=%016llx\n",
               (unsigned long long)a_s4, (unsigned long long)a_sb, (unsigned long long)a_16,
               (unsigned long long)a_32, (unsigned long long)a_16b, (unsigned long long)a_32b,
               (unsigned long long)a_16k, (unsigned long long)a_32k);
        if (a_s4 != a_sb || a_s4 != a_16 || a_s4 != a_32 || a_s4 != a_16b || a_s4 != a_32b || a_s4 != a_16k || a_s4 != a_32k)
        {
            fprintf(stderr, "CHECKSUM MISMATCH!\n");
            return 1;
        }
        printf("VERIFY_OK=1\n");
        return 0;
    }

    uint64_t t0 = now_ns();
    volatile uint64_t sink = 0u;
    for (uint32_t it = 0u; it < iters; it += 1u)
    {
        uint64_t h = 0u;
        if (strcmp(arm, "stock_4step") == 0)      h = include_nonval ? run_stock_4step_all(&bs)  : run_stock_4step_val(&bs);
        else if (strcmp(arm, "stock_baked") == 0) h = include_nonval ? run_stock_baked_all(&bs)  : run_stock_baked_val(&bs);
        else if (strcmp(arm, "stock_binds") == 0) h = include_nonval ? run_stock_binds_all(&bs)  : run_stock_binds_val(&bs);
        else if (strcmp(arm, "v4_zmm16") == 0)    h = include_nonval ? run_v4_zmm16_all(&bs)     : run_v4_zmm16_val(&bs);
        else if (strcmp(arm, "v4_zmm32") == 0)    h = include_nonval ? run_v4_zmm32_all(&bs)     : run_v4_zmm32_val(&bs);
        else if (strcmp(arm, "v4_zmm16_bl") == 0) h = include_nonval ? run_v4_zmm16_bl_all(&bs)  : run_v4_zmm16_bl_val(&bs);
        else if (strcmp(arm, "v4_zmm32_bl") == 0) h = include_nonval ? run_v4_zmm32_bl_all(&bs)  : run_v4_zmm32_bl_val(&bs);
        else if (strcmp(arm, "v4_zmm16_kw") == 0) h = run_v4_zmm16_kw_all(&bs);
        else if (strcmp(arm, "v4_zmm32_kw") == 0) h = run_v4_zmm32_kw_all(&bs);
        else { fprintf(stderr, "unknown arm %s\n", arm); return 2; }
        sink ^= h;
    }
    uint64_t dt = now_ns() - t0;
    uint64_t nlook = include_nonval ? bs.n_lookups_all : bs.n_lookups_val;
    printf("arm=%s iters=%u include_nonval=%d lookups_per_iter=%llu wall_ms_per_iter=%.4f ns_per_lookup=%.3f checksum=%016llx\n",
           arm, iters, (int)include_nonval, (unsigned long long)nlook,
           (double)dt / ((double)iters * 1e6), (double)dt / ((double)iters * (double)nlook),
           (unsigned long long)sink);
    return 0;
}
