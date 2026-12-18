// Exact online statement-class entropy & dispatch-cascade simulator in C (#5276).
// Reads 1-byte-per-statement traces written by census_probe.h and computes:
//   1. Exact statement-class distribution
//   2. Online Markov order-k (k=0..6) & TAGE-like multi-length class predictor miss rates
//      (irreducible statement-class entropy floor vs 1-table indirect switch!)
//   3. Stock 9-branch cascade simulation (with per-branch 2-bit / local / global-history TAGE)
//      to decompose total dispatch mispredicts into irreducible class entropy vs cascade penalty.
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Map raw token kind (+ 0x80 for typedef IDENT) into compact 10-way statement class:
//   0: IDENT (non-typedef)
//   1: RBRACE
//   2: IF / WHILE
//   3: LPAREN
//   4: RETURN
//   5: DECL (DECL_KW or typedef IDENT)
//   6: SEMI
//   7: LBRACE
//   8: UNARY
//   9: CTRL_WARM (for/switch/case/break/continue/do/goto/default/other)
static uint8_t map_stmt_class(uint8_t raw)
{
    if ((raw & 0x80u) != 0u) return 5u; // typedef IDENT -> DECL
    switch (raw)
    {
        case 1u:  return 0u; // WF_TOK_IDENT
        case 19u: return 1u; // WF_TOK_RBRACE
        case 83u: case 85u: return 2u; // WF_TOK_KW_IF, WF_TOK_KW_WHILE
        case 16u: return 3u; // WF_TOK_LPAREN
        case 82u: return 4u; // WF_TOK_KW_RETURN
        case 22u: return 6u; // WF_TOK_SEMI
        case 18u: return 7u; // WF_TOK_LBRACE
        // UNARY: *, &, +, -, ~, !, ++, --
        case 58u: case 47u: case 56u: case 57u: case 28u: case 61u: case 62u: case 63u:
            return 8u;
        // DECL_KW: void(65)..restrict(81), bool(95)..register(99), int128(106)..noreturn(108), static_assert(102)
        case 65u: case 66u: case 67u: case 68u: case 69u: case 70u: case 71u:
        case 72u: case 73u: case 74u: case 75u: case 76u: case 77u: case 78u:
        case 79u: case 80u: case 81u: case 95u: case 96u: case 97u: case 98u:
        case 99u: case 102u: case 106u: case 107u: case 108u:
            return 5u;
        default:
            return 9u; // CTRL_WARM
    }
}

static const char* cls_names[10] = {
    "IDENT", "RBRACE", "IF_WHILE", "LPAREN", "RETURN",
    "DECL", "SEMI", "LBRACE", "UNARY", "CTRL_WARM"
};

// Simple hash table for exact online order-k class predictor (tracks counts of all 10 classes per history)
#define HT_BITS 18u
#define HT_SIZE (1u << HT_BITS)
#define HT_MASK (HT_SIZE - 1u)

typedef struct HistEntry
{
    uint64_t key;
    uint32_t cnt[10];
    uint8_t used;
    uint8_t best;
} HistEntry;

static HistEntry g_ht[HT_SIZE];

static uint64_t hash64(uint64_t x)
{
    x ^= x >> 33;
    x *= UINT64_C(0xff51afd7ed558ccd);
    x ^= x >> 33;
    x *= UINT64_C(0xc4ceb9fe1a85ec53);
    x ^= x >> 33;
    return x;
}

static uint64_t sim_order_k(const uint8_t* seq, size_t n, uint32_t k, uint8_t filter_non_ident)
{
    memset(g_ht, 0, sizeof(g_ht));
    uint64_t misses = 0u;
    uint64_t hist = 0u;
    const uint64_t mask = (k == 0u) ? 0u : ((k >= 16u) ? ~UINT64_C(0) : ((UINT64_C(1) << (k * 4u)) - 1u));
    for (size_t i = 0u; i < n; i += 1u)
    {
        const uint8_t c = seq[i];
        const uint64_t key = (hist & mask) | (UINT64_C(1) << 63);
        uint32_t idx = (uint32_t)(hash64(key) & HT_MASK);
        HistEntry* e = NULL;
        for (uint32_t probe = 0u; probe < 16u; probe += 1u)
        {
            HistEntry* const cand = &g_ht[(idx + probe) & HT_MASK];
            if (!cand->used || cand->key == key)
            {
                e = cand;
                break;
            }
        }
        if (e == NULL) e = &g_ht[idx];
        const uint8_t pred = e->used ? e->best : 0u;
        if (!filter_non_ident || c != 0u)
        {
            if (pred != c) misses += 1u;
            if (!e->used || e->key != key)
            {
                memset(e, 0, sizeof(*e));
                e->used = 1u;
                e->key = key;
            }
            e->cnt[c] += 1u;
            uint8_t best = 0u;
            uint32_t bcnt = e->cnt[0];
            for (uint8_t j = 1u; j < 10u; j += 1u)
            {
                if (e->cnt[j] > bcnt) { bcnt = e->cnt[j]; best = j; }
            }
            e->best = best;
        }
        hist = (hist << 4) | (uint64_t)c;
    }
    return misses;
}

// Multi-history TAGE-like class predictor (lengths 0, 1, 2, 3, 5, 8; longest matching tag with >=2 hits wins)
typedef struct TageSlot
{
    uint32_t tag;
    uint8_t pred;
    uint8_t conf; // 0..7
} TageSlot;

#define TAGE_TBLS 6u
#define TAGE_SIZE 16384u
#define TAGE_MASK (TAGE_SIZE - 1u)
static TageSlot g_tage[TAGE_TBLS][TAGE_SIZE];

static uint64_t sim_tage_class(const uint8_t* seq, size_t n, uint8_t skip_ident)
{
    static const uint32_t lens[TAGE_TBLS] = { 0u, 1u, 2u, 3u, 5u, 8u };
    memset(g_tage, 0, sizeof(g_tage));
    uint64_t misses = 0u;
    uint64_t hist = 0u;
    for (size_t i = 0u; i < n; i += 1u)
    {
        const uint8_t c = seq[i];
        if (!skip_ident || c != 0u)
        {
            uint32_t idxs[TAGE_TBLS];
            uint32_t tags[TAGE_TBLS];
            int best_t = 0;
            uint8_t pred = 0u;
            for (uint32_t t = 0u; t < TAGE_TBLS; t += 1u)
            {
                const uint32_t L = lens[t];
                const uint64_t h = (L == 0u) ? 0u : (hist & ((UINT64_C(1) << (L * 4u)) - 1u));
                const uint64_t hh = hash64(h ^ ((uint64_t)t * UINT64_C(0x9e3779b97f4a7c15)));
                idxs[t] = (uint32_t)(hh & TAGE_MASK);
                tags[t] = (uint32_t)((hh >> 16) & 0xffffu) | 1u;
                const TageSlot* const s = &g_tage[t][idxs[t]];
                if (t == 0u || (s->tag == tags[t] && s->conf >= 1u))
                {
                    best_t = (int)t;
                    pred = s->pred;
                }
            }
            if (pred != c) misses += 1u;
            // Update provider & allocate higher on miss
            TageSlot* const prov = &g_tage[best_t][idxs[best_t]];
            if (prov->pred == c)
            {
                if (prov->conf < 7u) prov->conf += 1u;
            }
            else
            {
                if (prov->conf > 0u) prov->conf -= 1u;
                if (prov->conf == 0u) { prov->pred = c; prov->conf = 1u; }
                for (uint32_t t = (uint32_t)best_t + 1u; t < TAGE_TBLS; t += 1u)
                {
                    TageSlot* const ns = &g_tage[t][idxs[t]];
                    if (ns->tag == 0u || ns->conf <= 1u)
                    {
                        ns->tag = tags[t];
                        ns->pred = c;
                        ns->conf = 1u;
                        break;
                    }
                }
            }
        }
        hist = (hist << 4) | (uint64_t)c;
    }
    return misses;
}

// Simulate stock 9-branch conditional cascade with a gshare-like 14-bit global branch-history predictor
// to compare conditional cascade mispredicts vs single multi-way TAGE table on the EXACT same stream!
static uint64_t sim_stock_cascade_gshare(const uint8_t* seq, size_t n, uint64_t br_misp[9])
{
    static uint8_t pht[16384];
    memset(pht, 1, sizeof(pht)); // weakly not-taken
    uint32_t ghr = 0u;
    uint64_t total_misp = 0u;
    memset(br_misp, 0, 9u * sizeof(uint64_t));

    // Order in wf_lower_function_body_impl:
    // 0: IDENT(0) (note: typedef IDENT enters IDENT arm, then fails typedef check -> DECL)
    // Wait: in seq, typedef IDENT was mapped to class 5 (DECL) — let's handle exact chain!
    // Exact chain on class c:
    // b0: c==0 (IDENT)
    // b1: c==1 (RBRACE)
    // b2: c==2 (IF/WHILE)
    // b3: c==3 (LPAREN)
    // b4: c==4 (RETURN)
    // b5: c==5 (DECL)
    // b6: c==6 (SEMI)
    // b7: c==7 (LBRACE)
    // b8: c==8 (UNARY)
    // fallthrough: c==9 (CTRL_WARM)
    for (size_t i = 0u; i < n; i += 1u)
    {
        const uint8_t c = seq[i];
        for (uint32_t b = 0u; b < 9u; b += 1u)
        {
            const uint8_t taken = (c == b) ? 1u : 0u;
            const uint32_t idx = ((ghr ^ (b * 977u)) & 16383u);
            const uint8_t pred = (pht[idx] >= 2u) ? 1u : 0u;
            if (pred != taken)
            {
                br_misp[b] += 1u;
                total_misp += 1u;
            }
            if (taken) { if (pht[idx] < 3u) pht[idx] += 1u; }
            else       { if (pht[idx] > 0u) pht[idx] -= 1u; }
            ghr = ((ghr << 1) | taken) & 16383u;
            if (taken) break;
        }
    }
    return total_misp;
}

int main(int argc, char** argv)
{
    if (argc < 3)
    {
        fprintf(stderr, "usage: %s <corpus_name> <stmt_seq.bin>\n", argv[0]);
        return 2;
    }
    const char* const name = argv[1];
    FILE* const f = fopen(argv[2], "rb");
    if (f == NULL) { perror("fopen"); return 1; }
    fseek(f, 0, SEEK_END);
    const long sz = ftell(f);
    fseek(f, 0, SEEK_SET);
    uint8_t* const raw = (uint8_t*)malloc((size_t)sz);
    uint8_t* const cls = (uint8_t*)malloc((size_t)sz);
    if (raw == NULL || cls == NULL) return 1;
    const size_t n = fread(raw, 1u, (size_t)sz, f);
    fclose(f);

    uint64_t counts[10] = {0};
    uint64_t non_ident = 0u;
    for (size_t i = 0u; i < n; i += 1u)
    {
        cls[i] = map_stmt_class(raw[i]);
        counts[cls[i]] += 1u;
        if (cls[i] != 0u) non_ident += 1u;
    }

    const uint64_t m0 = sim_order_k(cls, n, 0u, 0u);
    const uint64_t m1 = sim_order_k(cls, n, 1u, 0u);
    const uint64_t m2 = sim_order_k(cls, n, 2u, 0u);
    const uint64_t m3 = sim_order_k(cls, n, 3u, 0u);
    const uint64_t m4 = sim_order_k(cls, n, 4u, 0u);
    const uint64_t m_tage = sim_tage_class(cls, n, 0u);

    // Hybrid: test IDENT first (1 conditional branch) + indirect table for the 9 non-IDENT classes
    const uint64_t m_ni_k2 = sim_order_k(cls, n, 2u, 1u);
    const uint64_t m_ni_k3 = sim_order_k(cls, n, 3u, 1u);
    const uint64_t m_ni_tage = sim_tage_class(cls, n, 1u);
    // IDENT branch alone under 14-bit gshare
    uint64_t br_misp[9];
    const uint64_t m_casc = sim_stock_cascade_gshare(cls, n, br_misp);

    printf("CORPUS\t%s\tN_STMTS\t%zu\tNON_IDENT\t%llu\n", name, n, (unsigned long long)non_ident);
    printf("DIST");
    for (int i = 0; i < 10; i++) printf("\t%s=%llu(%.2f%%)", cls_names[i], (unsigned long long)counts[i], n ? 100.0 * (double)counts[i] / (double)n : 0.0);
    printf("\n");
    printf("ONLINE_FULL\tk0=%llu(%.4f)\tk1=%llu(%.4f)\tk2=%llu(%.4f)\tk3=%llu(%.4f)\tk4=%llu(%.4f)\ttage=%llu(%.4f)\n",
           (unsigned long long)m0, n ? (double)m0 / n : 0.0,
           (unsigned long long)m1, n ? (double)m1 / n : 0.0,
           (unsigned long long)m2, n ? (double)m2 / n : 0.0,
           (unsigned long long)m3, n ? (double)m3 / n : 0.0,
           (unsigned long long)m4, n ? (double)m4 / n : 0.0,
           (unsigned long long)m_tage, n ? (double)m_tage / n : 0.0);
    printf("HYBRID_NON_IDENT\tk2=%llu\tk3=%llu\ttage=%llu\tident_br=%llu\thybrid_total=%llu\n",
           (unsigned long long)m_ni_k2, (unsigned long long)m_ni_k3, (unsigned long long)m_ni_tage,
           (unsigned long long)br_misp[0], (unsigned long long)(br_misp[0] + m_ni_tage));
    printf("STOCK_CASCADE_GSHARE\ttotal=%llu\tper_br=", (unsigned long long)m_casc);
    for (int b = 0; b < 9; b++) printf("%s:%llu%s", cls_names[b], (unsigned long long)br_misp[b], b == 8 ? "\n" : ",");
    free(raw);
    free(cls);
    return 0;
}
