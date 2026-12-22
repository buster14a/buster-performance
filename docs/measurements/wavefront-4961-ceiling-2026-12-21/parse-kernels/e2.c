// E1: the data-parallel parse on real function bodies. Checks every node against the scalar reference, then times it.
// usage: e1 TRACE.wfr [batch tokens] [reps]
#include "wfb2.h"
#include "refparse2.h"
#include "pmc.h"

#define NP(i) (b.rec[i] & 0xffffu)
#define NK(i) ((b.rec[i] >> 16) & 255u)

typedef struct Fn
{
    uint32_t start; // token index of the opening brace in its batch
    uint32_t end;   // one past the closing brace
} Fn;

typedef struct Job
{
    uint8_t* kind;
    uint8_t* pdep;
    uint32_t* data;
    uint32_t n;
    uint32_t unit;
    Fn* fns;
    uint32_t nfns;
} Job;

static void* xalloc(size_t bytes)
{
    void* p = NULL;
    if (posix_memalign(&p, 64, (bytes + 4095u) & ~(size_t)4095u) != 0)
    {
        exit(3);
    }
    memset(p, 0, (bytes + 4095u) & ~(size_t)4095u);
    return p;
}

static WfbBatch batch_new(void)
{
    WfbBatch b;
    memset(&b, 0, sizeof(b));
    const size_t n = WFB_MAX_TOK + 256u;
    b.pl = xalloc((n / 64u + 2u) * sizeof(WfbPlanes));
    b.tdm = xalloc(n / 8u + 64u);
    b.begin = xalloc(n / 8u + 64u);
    b.depth = xalloc(n);
    b.lbp = xalloc(n);
    b.rbp = xalloc(n);
    b.ocls = xalloc(n);
    b.rcls = xalloc(n);
    b.off = xalloc(n);
    b.mins[0] = b.lbp;
    for (uint32_t l = 1u; l < 6u; l += 1u)
    {
        b.mins[l] = xalloc(n);
    }
    b.base = xalloc(n * 2u);
    b.lt = xalloc(n * 2u);
    b.cidx = xalloc(n * 2u);
    b.rd = xalloc(n * 2u + 256u);
    b.re = xalloc(n * 2u + 256u);
    b.ow = xalloc(n * 2u + 256u);
    b.lf = xalloc(n * 2u + 256u);
    b.cal = xalloc(n * 2u + 256u);
    b.cma = xalloc(n * 2u + 256u);
    b.ixo = xalloc(n * 2u + 256u);
    b.ixe = xalloc(n * 2u + 256u);
    b.cand = xalloc(n * 2u + 256u);
    b.szt = xalloc(n * 2u + 256u);
    b.copen = xalloc(n * 2u);
    b.cclose = xalloc(n * 2u);
    b.psep = xalloc(n * 2u);
    b.cnarg = xalloc(n);
    b.cend = xalloc(n * 2u * WFB_CALL_ARGS);
    b.rec = xalloc(n * 4u);
    b.nh = (uint8_t*)xalloc(n + 128u) + 64u;
    b.key = xalloc(n + 128u);
    b.ops = xalloc(n * 2u + 256u);
    b.order = xalloc(n * 2u + 256u);
    return b;
}

static void print_total(const char* name, const uint64_t c[6], uint64_t toks, uint32_t reps)
{
    const double t = (double)toks * reps;
    printf("  %-10s cycles/tok %6.3f  insns/tok %6.3f  IPC %.2f  branches/tok %.4f  mispredicts/Ktok %.3f\n", name, (double)c[0] / t, (double)c[1] / t, (double)c[1] / (double)(c[0] != 0u ? c[0] : 1u), (double)c[3] / t, 1000.0 * (double)c[2] / t);
}

int main(int argc, char** argv)
{
    if (argc < 2)
    {
        return 2;
    }
    const Rec r = rec_load(argv[1]);
    const uint32_t target = argc > 2 ? (uint32_t)atoi(argv[2]) : 16384u;
    const uint32_t reps = argc > 3 ? (uint32_t)atoi(argv[3]) : 5u;
    const uint32_t nid = r.h->n_idents + 1024u;
    uint64_t* const binds = xalloc((size_t)nid * 8u);
    uint8_t* const ltd = calloc(nid, 1u);

    // Batches of whole functions, each body wrapped in its braces.
    Job* const jobs = calloc(r.h->n_funcs + 1u, sizeof(Job));
    uint32_t njobs = 0u;
    uint64_t total = 0u;
    for (uint32_t f = 0u; f < r.h->n_funcs;)
    {
        const uint32_t unit = rec_func(&r, f)->unit_id;
        uint32_t g = f;
        uint32_t t = 0u;
        while (g < r.h->n_funcs && rec_func(&r, g)->unit_id == unit)
        {
            const uint32_t len = rec_func(&r, g)->tok_count + 2u;
            if (t != 0u && t + len > target)
            {
                break;
            }
            t += len;
            g += 1u;
        }
        if (t > WFB_MAX_TOK - 256u)
        {
            printf("skipping a function of %u tokens\n", t);
            f = g;
            continue;
        }
        Job* const j = &jobs[njobs++];
        j->unit = unit;
        j->n = (t + 63u) & ~63u;
        uint8_t* const kk = xalloc((size_t)j->n + 512u);
        j->kind = kk + 128u;
        j->pdep = (uint8_t*)xalloc((size_t)j->n + 512u) + 128u;
        j->data = (uint32_t*)xalloc(((size_t)j->n + 256u) * 4u);
        j->fns = calloc(g - f, sizeof(Fn));
        uint32_t p = 0u;
        for (uint32_t q = f; q < g; q += 1u)
        {
            const RecFunc* const fn = rec_func(&r, q);
            j->fns[j->nfns].start = p;
            j->kind[p++] = T_LB;
            for (uint32_t i = 0u; i < fn->tok_count; i += 1u)
            {
                j->kind[p] = r.toks[fn->tok_start + i].kind;
                j->data[p] = r.toks[fn->tok_start + i].data;
                p += 1u;
            }
            j->kind[p++] = T_RB;
            j->fns[j->nfns++].end = p;
        }
        while (p < j->n)
        {
            j->kind[p++] = T_RB;
        }
        uint32_t pd = 0u;
        for (uint32_t i = 0u; i < j->n; i += 1u)
        {
            pd += j->kind[i] == T_LP;
            pd -= j->kind[i] == T_RP;
            j->pdep[i] = (uint8_t)pd;
        }
        total += t;
        f = g;
    }

    WfbBatch b = batch_new();
    b.binds = binds;
    const Pmc pm = pmc_open(0u, 0u);
    uint64_t sum[9][6];
    memset(sum, 0, sizeof(sum));
    uint64_t nodes = 0u;
    uint64_t ops = 0u;
    uint64_t checked = 0u;
    uint64_t checked_toks = 0u;
    uint64_t rare_fns = 0u;
    uint64_t bad = 0u;
    uint64_t desync = 0u;
    uint64_t hsum[16] = {0};
    RefNode* const ref = calloc(WFB_MAX_TOK * 2u, sizeof(RefNode));
    for (uint32_t rep = 0u; rep < reps; rep += 1u)
    {
        uint32_t sym = 0u;
        uint32_t sym0 = 0u;
        uint32_t cur = UINT32_MAX;
        for (uint32_t ji = 0u; ji < njobs; ji += 1u)
        {
            const Job* const j = &jobs[ji];
            if (j->unit != cur)
            {
                for (uint32_t s = sym0; s < sym; s += 1u)
                {
                    binds[r.syms[s].ident_id] = 0u;
                }
                cur = j->unit;
                while (sym < r.h->n_syms && r.syms[sym].unit_id < cur)
                {
                    sym += 1u;
                }
                sym0 = sym;
                while (sym < r.h->n_syms && r.syms[sym].unit_id == cur)
                {
                    binds[r.syms[sym].ident_id] = (uint64_t)r.syms[sym].kind | ((uint64_t)r.syms[sym].ty << 8);
                    sym += 1u;
                }
            }
            b.kind = j->kind;
            b.data = j->data;
            b.pdep = j->pdep;
            b.n = j->n;
            uint64_t c[6];
#define PHASE(i, call)                              \
    pmc_begin(&pm);                                 \
    call;                                           \
    pmc_end(&pm, c);                                \
    for (uint32_t q = 0u; q < 6u; q += 1u)          \
    {                                               \
        sum[i][q] += c[q];                          \
    }
            PHASE(0, wfb_planes(&b))
            PHASE(1, wfb_typedefs(&b))
            PHASE(2, wfb_grammar(&b))
            PHASE(3, wfb_extents(&b))
            PHASE(4, wfb_calls(&b))
            PHASE(5, wfb_ranks(&b))
            PHASE(6, wfb_heights(&b))
            PHASE(7, wfb_sort(&b))
            PHASE(8, wfb_parse(&b))
            wfb_leaf_records(&b);
            if (rep == 0u)
            {
                nodes += b.nn;
                ops += b.nop;
                for (uint32_t i = 0u; i < b.nop; i += 1u)
                {
                    hsum[b.nh[b.ops[i]] < 16u ? b.nh[b.ops[i]] : 15u] += 1u;
                }
                uint32_t at = 0u;
                for (uint32_t fi = 0u; fi < j->nfns; fi += 1u)
                {
                    const Fn fn = j->fns[fi];
                    Ref c2;
                    memset(&c2, 0, sizeof(c2));
                    c2.k = j->kind;
                    c2.d = j->data;
                    c2.n = fn.end;
                    c2.p = fn.start;
                    c2.binds = binds;
                    c2.ltd = ltd;
                    c2.out = ref;
                    if (setjmp(c2.fail) == 0)
                    {
                        ref_block(&c2);
                    }
                    const bool rare = c2.why != NULL || c2.rare;
                    while (at < b.nn && NP(at) < fn.start)
                    {
                        at += 1u;
                    }
                    desync += b.depth[fn.end - 1u] != 0u;
                    if (rare)
                    {
                        rare_fns += 1u;
                    }
                    else
                    {
                        checked += 1u;
                        checked_toks += fn.end - fn.start;
                        bool same = true;
                        uint32_t i = 0u;
                        for (; i < c2.count && same; i += 1u)
                        {
                            same = at + i < b.nn && NK(at + i) == ref[i].cls && NP(at + i) == ref[i].tok;
                        }
                        const bool over = at + c2.count < b.nn && NP(at + c2.count) < fn.end;
                        if (!same || over)
                        {
                            if (bad < 12u)
                            {
                                const uint32_t w = same ? c2.count : i - 1u;
                                printf("MISMATCH job %u fn %u [%u,%u) node %u of %u: got class %u tok %u, want class %u tok %u; kinds", ji, fi, fn.start, fn.end, w, c2.count, NK(at + w), NP(at + w), w < c2.count ? ref[w].cls : 0u, w < c2.count ? ref[w].tok : 0u);
                                const uint32_t tk = w < c2.count ? ref[w].tok : NP(at + w);
                                for (uint32_t q = tk >= fn.start + 8u ? tk - 8u : fn.start; q < tk + 9u && q < fn.end; q += 1u)
                                {
                                    printf(" %s%u", q == tk ? "*" : "", j->kind[q]);
                                }
                                printf("\n");
                                for (uint32_t q = tk >= fn.start + 8u ? tk - 8u : fn.start; q < tk + 6u && q < fn.end; q += 1u)
                                {
                                    printf("      tok %u kind %u depth %u lbp %02x rbp %02x own %u red %u off %u\n", q, j->kind[q], b.depth[q], b.lbp[q], b.rbp[q], b.ocls[q], b.rcls[q], b.off[q]);
                                }
                            }
                            bad += 1u;
                        }
                    }
                    while (at < b.nn && NP(at) < fn.end)
                    {
                        at += 1u;
                    }
                }
            }
        }
    }
    printf("%s: %u batches (target %u), %lu tokens, %lu nodes (%.3f/tok), %lu ops (%.3f/tok)\n", argv[1], njobs, target, total, nodes, (double)nodes / (double)total, ops, (double)ops / (double)total);
    printf("reference: %lu functions checked (%.1f%% of tokens), %lu with constructs handed over, %lu mismatched, %lu end off depth\n", checked, 100.0 * (double)checked_toks / (double)total, rare_fns, bad, desync);
    printf("heights:");
    for (uint32_t h = 1u; h < 16u; h += 1u)
    {
        printf(" %lu", hsum[h]);
    }
    printf("\n");
    static const char* const names[9] = {"planes", "typedefs", "grammar", "extents", "calls", "ranks", "heights", "sort", "whole"};
    for (uint32_t i = 0u; i < 9u; i += 1u)
    {
        print_total(names[i], sum[i], total, reps);
    }
    return bad != 0u;
}
