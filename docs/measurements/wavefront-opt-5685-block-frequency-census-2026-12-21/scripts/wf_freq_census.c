// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// buster#5685 census: static block-frequency rules against counted execution, on WfOptIr (B1) blocks with B2's
// WFMOP1 op counts. A measurement harness for one record; it changes no engine code.
//
//   wf_freq_census fn WFIR WFMOP CENSUS TOKDUMP COVJSON COVFILE NORETURN FNNAME OUTPREFIX
//   wf_freq_census touch WFIR NORETURN LABEL
//
// CENSUS is wf_opt_b1_test's --census-out (the record's patch): per function, each block's first body token and the
// body's token kinds. TOKDUMP is `clang -Xclang -dump-tokens` of the `clang -E -P` output the counted program was
// built from, COVJSON `llvm-cov export -format=text` of that program, COVFILE the preprocessed file's name as
// llvm-cov reports it. NORETURN lists the unit's noreturn functions, one name per line.
#define _GNU_SOURCE 1
#include <buster/compiler/c_wavefront_base.h>
#include <buster/compiler/c_wavefront_opt_b2.h>
#include <math.h>
#include <stdlib.h>

#define FC_RULES 6u
static const char* const fc_rule_names[FC_RULES] = { "D", "D+F", "D+X", "D+P+X", "D+F+P+X", "Cuik" };
// 1 = F (fan-out), 2 = P (0.5), 4 = X (exits), 8 = Cuik's literal rule (8^depth, absolute 0.1 / 1e-4)
static const uint32_t fc_rule_bits[FC_RULES] = { 0u, 1u, 4u, 6u, 7u, 8u };

static uint8_t* fc_read_file(const char* path, size_t* out_len)
{
    uint8_t* buf = NULL;
    *out_len = 0u;
    FILE* const fp = fopen(path, "rb");
    if (fp != NULL)
    {
        fseek(fp, 0, SEEK_END);
        const long n = ftell(fp);
        fseek(fp, 0, SEEK_SET);
        buf = (uint8_t*)malloc((size_t)n + 1u);
        if (buf != NULL && fread(buf, 1u, (size_t)n, fp) == (size_t)n)
        {
            buf[n] = 0u;
            *out_len = (size_t)n;
        }
        else
        {
            free(buf);
            buf = NULL;
        }
        fclose(fp);
    }
    return buf;
}

// ---------------------------------------------------------------------------
// Noreturn names
// ---------------------------------------------------------------------------
typedef struct FcNames FcNames;
struct FcNames
{
    char** names;
    uint32_t count;
};

static FcNames fc_load_names(const char* path)
{
    FcNames nm = { 0 };
    size_t len = 0u;
    char* const buf = (char*)fc_read_file(path, &len);
    if (buf != NULL)
    {
        nm.names = (char**)calloc(len + 1u, sizeof(char*));
        char* save = NULL;
        for (char* t = strtok_r(buf, "\n", &save); t != NULL; t = strtok_r(NULL, "\n", &save))
        {
            if (t[0] != 0)
            {
                nm.names[nm.count++] = t;
            }
        }
    }
    return nm;
}

static bool fc_names_has(const FcNames* nm, const char* s, uint32_t len)
{
    bool hit = false;
    for (uint32_t i = 0u; i < nm->count && !hit; i += 1u)
    {
        hit = strlen(nm->names[i]) == len && memcmp(nm->names[i], s, len) == 0;
    }
    return hit;
}

// ---------------------------------------------------------------------------
// Per-function CFG analysis and rule weights
// ---------------------------------------------------------------------------
typedef struct FcFn FcFn;
struct FcFn
{
    const WfOptModule* mod;
    const WfOptFunc* fn;
    uint32_t nb;
    uint32_t* rpo;       // block -> rpo index, UINT32_MAX unreachable
    uint32_t* order;     // rpo index -> block
    uint32_t nreach;
    uint32_t* idom;
    uint32_t* depth;
    uint32_t* inner;     // innermost loop header, UINT32_MAX none
    uint32_t* lsize;     // loop size per header (0 if not a header)
    uint32_t* lparent;   // enclosing header of a header
    uint8_t* term;
    uint32_t* nsucc;     // distinct successors
    uint32_t* npred;     // distinct reachable predecessors
    uint8_t* retb;       // every path reaches RET without a back edge
    uint8_t* trapb;      // every path reaches UNREACHABLE or a noreturn call
    uint8_t* has_nr;     // block calls a noreturn function
    uint32_t irreducible_edges;
    uint32_t loop_count;
    double* w[FC_RULES];
};

static uint32_t fc_succ(const FcFn* f, uint32_t b, uint32_t k)
{
    return f->fn->succs[f->fn->blocks[b].succ_off + k];
}

static uint32_t fc_pred(const FcFn* f, uint32_t b, uint32_t k)
{
    return f->fn->preds[f->fn->blocks[b].pred_off + k];
}

static bool fc_dominates(const FcFn* f, uint32_t a, uint32_t b)
{
    uint32_t x = b;
    bool hit = false;
    while (x != UINT32_MAX && !hit)
    {
        hit = x == a;
        x = (x == 0u) ? UINT32_MAX : f->idom[x];
    }
    return hit;
}

static bool fc_in_loop(const FcFn* f, uint32_t h, uint32_t b)
{
    uint32_t x = f->inner[b];
    bool hit = false;
    while (x != UINT32_MAX && !hit)
    {
        hit = x == h;
        x = f->lparent[x];
    }
    return hit;
}

static bool fc_is_back(const FcFn* f, uint32_t u, uint32_t v)
{
    return fc_dominates(f, v, u);
}

// Edge probability under a rule set (bits: 1 F, 2 P, 4 X).
static double fc_prob(const FcFn* f, uint32_t u, uint32_t v, uint32_t bits)
{
    double p = 1.0;
    const uint32_t ns = f->nsucc[u];
    if (ns >= 2u)
    {
        const uint8_t t = f->term[u];
        if (t == WF_IR_OP_COND_BR && ns == 2u)
        {
            uint32_t other = UINT32_MAX;
            for (uint32_t k = 0u; k < f->fn->blocks[u].succ_count; k += 1u)
            {
                const uint32_t s = fc_succ(f, u, k);
                if (s != v)
                {
                    other = s;
                }
            }
            const uint32_t h = f->inner[u];
            const bool v_exit = h != UINT32_MAX && !fc_in_loop(f, h, v);
            const bool o_exit = h != UINT32_MAX && other != UINT32_MAX && !fc_in_loop(f, h, other);
            if ((bits & 4u) != 0u && v_exit != o_exit)
            {
                p = v_exit ? 0.1 : 0.9;
            }
            else if ((bits & 2u) != 0u)
            {
                p = 0.5;
            }
        }
        else if ((bits & 1u) != 0u)
        {
            p = 1.0 / (double)ns;
        }
        else if ((bits & 2u) != 0u && t == WF_IR_OP_COND_BR)
        {
            p = 0.5;
        }
    }
    return p;
}

static void fc_analyze(FcFn* f, const WfOptModule* mod, uint32_t fi, const FcNames* nr)
{
    memset(f, 0, sizeof(*f));
    f->mod = mod;
    f->fn = &mod->funcs[fi];
    const uint32_t nb = f->fn->block_count;
    f->nb = nb;
    f->rpo = (uint32_t*)malloc(nb * sizeof(uint32_t));
    f->order = (uint32_t*)malloc(nb * sizeof(uint32_t));
    f->idom = (uint32_t*)malloc(nb * sizeof(uint32_t));
    f->depth = (uint32_t*)calloc(nb, sizeof(uint32_t));
    f->inner = (uint32_t*)malloc(nb * sizeof(uint32_t));
    f->lsize = (uint32_t*)calloc(nb, sizeof(uint32_t));
    f->lparent = (uint32_t*)malloc(nb * sizeof(uint32_t));
    f->term = (uint8_t*)calloc(nb, 1u);
    f->nsucc = (uint32_t*)calloc(nb, sizeof(uint32_t));
    f->npred = (uint32_t*)calloc(nb, sizeof(uint32_t));
    f->retb = (uint8_t*)calloc(nb, 1u);
    f->trapb = (uint8_t*)calloc(nb, 1u);
    f->has_nr = (uint8_t*)calloc(nb, 1u);
    for (uint32_t r = 0u; r < FC_RULES; r += 1u)
    {
        f->w[r] = (double*)calloc(nb, sizeof(double));
    }
    uint32_t* const stack = (uint32_t*)malloc((nb + 1u) * sizeof(uint32_t));
    uint32_t* const it = (uint32_t*)calloc(nb, sizeof(uint32_t));
    uint32_t* const post = (uint32_t*)malloc(nb * sizeof(uint32_t));
    for (uint32_t b = 0u; b < nb; b += 1u)
    {
        f->rpo[b] = UINT32_MAX;
        f->idom[b] = UINT32_MAX;
        f->inner[b] = UINT32_MAX;
        f->lparent[b] = UINT32_MAX;
        const WfOptBlock* const bk = &f->fn->blocks[b];
        f->term[b] = bk->inst_count != 0u ? f->fn->insts[bk->inst_off + bk->inst_count - 1u].op : 0u;
        for (uint32_t k = 0u; k < bk->succ_count; k += 1u)
        {
            bool dup = false;
            for (uint32_t j = 0u; j < k; j += 1u)
            {
                dup = dup || fc_succ(f, b, j) == fc_succ(f, b, k);
            }
            f->nsucc[b] += dup ? 0u : 1u;
        }
        for (uint32_t i = 0u; i < bk->inst_count; i += 1u)
        {
            const uint32_t ii = bk->inst_off + i;
            if (f->fn->insts[ii].op == WF_IR_OP_CALL)
            {
                const uint32_t sid = f->fn->aux[ii].alias_id;
                if (sid < mod->sym_count &&
                    fc_names_has(nr, mod->str_pool + mod->syms[sid].name_off, mod->syms[sid].name_len))
                {
                    f->has_nr[b] = 1u;
                }
            }
        }
    }
    // Post-order DFS from the entry.
    uint32_t sp = 0u;
    uint32_t npost = 0u;
    if (nb != 0u)
    {
        stack[sp++] = 0u;
        f->rpo[0] = 0u;
    }
    while (sp != 0u)
    {
        const uint32_t b = stack[sp - 1u];
        if (it[b] < f->fn->blocks[b].succ_count)
        {
            const uint32_t s = fc_succ(f, b, it[b]);
            it[b] += 1u;
            if (f->rpo[s] == UINT32_MAX)
            {
                f->rpo[s] = 0u;
                stack[sp++] = s;
            }
        }
        else
        {
            post[npost++] = b;
            sp -= 1u;
        }
    }
    f->nreach = npost;
    for (uint32_t i = 0u; i < npost; i += 1u)
    {
        const uint32_t b = post[npost - 1u - i];
        f->rpo[b] = i;
        f->order[i] = b;
    }
    // Cooper-Harvey-Kennedy dominators over the reachable blocks.
    if (nb != 0u)
    {
        f->idom[0] = 0u;
    }
    bool changed = true;
    while (changed)
    {
        changed = false;
        for (uint32_t i = 1u; i < npost; i += 1u)
        {
            const uint32_t b = f->order[i];
            uint32_t nd = UINT32_MAX;
            for (uint32_t k = 0u; k < f->fn->blocks[b].pred_count; k += 1u)
            {
                const uint32_t p = fc_pred(f, b, k);
                if (f->rpo[p] != UINT32_MAX && f->idom[p] != UINT32_MAX)
                {
                    if (nd == UINT32_MAX)
                    {
                        nd = p;
                    }
                    else
                    {
                        uint32_t a = p;
                        uint32_t c = nd;
                        while (a != c)
                        {
                            while (f->rpo[a] > f->rpo[c])
                            {
                                a = f->idom[a];
                            }
                            while (f->rpo[c] > f->rpo[a])
                            {
                                c = f->idom[c];
                            }
                        }
                        nd = a;
                    }
                }
            }
            if (nd != f->idom[b])
            {
                f->idom[b] = nd;
                changed = true;
            }
        }
    }
    // Distinct reachable predecessors.
    for (uint32_t b = 0u; b < nb; b += 1u)
    {
        const WfOptBlock* const bk = &f->fn->blocks[b];
        for (uint32_t k = 0u; k < bk->pred_count; k += 1u)
        {
            const uint32_t p = fc_pred(f, b, k);
            bool dup = false;
            for (uint32_t j = 0u; j < k; j += 1u)
            {
                dup = dup || fc_pred(f, b, j) == p;
            }
            f->npred[b] += (!dup && f->rpo[p] != UINT32_MAX) ? 1u : 0u;
        }
    }
    // Natural loops: per header, the union of its back edges' bodies.
    uint8_t* const mark = (uint8_t*)calloc(nb, 1u);
    uint32_t* const lbody = (uint32_t*)malloc((nb + 1u) * sizeof(uint32_t));
    uint32_t* const hdrs = (uint32_t*)malloc((nb + 1u) * sizeof(uint32_t));
    uint32_t nh = 0u;
    for (uint32_t i = 0u; i < npost; i += 1u)
    {
        const uint32_t h = f->order[i];
        bool is_h = false;
        for (uint32_t k = 0u; k < f->fn->blocks[h].pred_count; k += 1u)
        {
            const uint32_t p = fc_pred(f, h, k);
            if (f->rpo[p] != UINT32_MAX && fc_dominates(f, h, p))
            {
                is_h = true;
            }
            else if (f->rpo[p] != UINT32_MAX && f->rpo[p] >= f->rpo[h])
            {
                f->irreducible_edges += 1u;
            }
        }
        if (is_h)
        {
            hdrs[nh++] = h;
        }
    }
    f->loop_count = nh;
    uint32_t** const bodies = (uint32_t**)calloc(nh + 1u, sizeof(uint32_t*));
    for (uint32_t hi = 0u; hi < nh; hi += 1u)
    {
        const uint32_t h = hdrs[hi];
        uint32_t n = 0u;
        uint32_t wsp = 0u;
        memset(mark, 0, nb);
        mark[h] = 1u;
        lbody[n++] = h;
        for (uint32_t k = 0u; k < f->fn->blocks[h].pred_count; k += 1u)
        {
            const uint32_t p = fc_pred(f, h, k);
            if (f->rpo[p] != UINT32_MAX && fc_dominates(f, h, p) && !mark[p])
            {
                mark[p] = 1u;
                lbody[n++] = p;
                stack[wsp++] = p;
            }
        }
        while (wsp != 0u)
        {
            const uint32_t x = stack[--wsp];
            for (uint32_t k = 0u; k < f->fn->blocks[x].pred_count; k += 1u)
            {
                const uint32_t p = fc_pred(f, x, k);
                if (f->rpo[p] != UINT32_MAX && !mark[p])
                {
                    mark[p] = 1u;
                    lbody[n++] = p;
                    stack[wsp++] = p;
                }
            }
        }
        f->lsize[h] = n;
        bodies[hi] = (uint32_t*)malloc(n * sizeof(uint32_t));
        memcpy(bodies[hi], lbody, n * sizeof(uint32_t));
    }
    for (uint32_t hi = 0u; hi < nh; hi += 1u)
    {
        const uint32_t h = hdrs[hi];
        for (uint32_t j = 0u; j < f->lsize[h]; j += 1u)
        {
            const uint32_t b = bodies[hi][j];
            f->depth[b] += 1u;
            if (f->inner[b] == UINT32_MAX || f->lsize[f->inner[b]] > f->lsize[h])
            {
                f->inner[b] = h;
            }
        }
    }
    for (uint32_t hi = 0u; hi < nh; hi += 1u)
    {
        const uint32_t h = hdrs[hi];
        for (uint32_t hj = 0u; hj < nh; hj += 1u)
        {
            const uint32_t g = hdrs[hj];
            if (g != h && f->lsize[g] > f->lsize[h])
            {
                bool contains = false;
                for (uint32_t j = 0u; j < f->lsize[g] && !contains; j += 1u)
                {
                    contains = bodies[hj][j] == h;
                }
                if (contains && (f->lparent[h] == UINT32_MAX || f->lsize[f->lparent[h]] > f->lsize[g]))
                {
                    f->lparent[h] = g;
                }
            }
        }
        free(bodies[hi]);
    }
    free(bodies);
    // Ret-bound and trap-bound sets, in post-order (back edges break them).
    for (uint32_t i = 0u; i < npost; i += 1u)
    {
        const uint32_t b = post[i];
        const uint32_t sc = f->fn->blocks[b].succ_count;
        bool all_r = sc != 0u;
        bool all_t = sc != 0u;
        for (uint32_t k = 0u; k < sc; k += 1u)
        {
            const uint32_t s = fc_succ(f, b, k);
            const bool back = fc_is_back(f, b, s) || f->rpo[s] <= f->rpo[b];
            all_r = all_r && !back && f->retb[s];
            all_t = all_t && !back && f->trapb[s];
        }
        f->retb[b] = (uint8_t)(f->term[b] == WF_IR_OP_RET || all_r);
        f->trapb[b] = (uint8_t)(f->term[b] == WF_IR_OP_UNREACHABLE || f->has_nr[b] || all_t);
    }
    // Weights in RPO.
    for (uint32_t r = 0u; r < FC_RULES; r += 1u)
    {
        const uint32_t bits = fc_rule_bits[r];
        double* const w = f->w[r];
        if (bits == 8u)
        {
            // tb_compute_synthetic_loop_freq: 8^depth; a single-predecessor block inherits pred x edge (0.5 for a
            // two-way branch); a block ending in a return 0.1, in a trap or unreachable 1e-4, absolute.
            for (uint32_t i = 0u; i < npost; i += 1u)
            {
                const uint32_t b = f->order[i];
                double v = (double)(UINT64_C(1) << (3u * (f->depth[b] < 20u ? f->depth[b] : 20u)));
                if (b != 0u && f->npred[b] == 1u)
                {
                    for (uint32_t k = 0u; k < f->fn->blocks[b].pred_count; k += 1u)
                    {
                        const uint32_t p = fc_pred(f, b, k);
                        if (f->rpo[p] != UINT32_MAX && f->rpo[p] < f->rpo[b])
                        {
                            v = w[p] * fc_prob(f, p, b, 2u);
                        }
                    }
                }
                if (f->term[b] == WF_IR_OP_RET)
                {
                    v = 1e-1;
                }
                else if (f->term[b] == WF_IR_OP_UNREACHABLE || f->has_nr[b])
                {
                    v = 1e-4;
                }
                w[b] = v;
            }
            continue;
        }
        for (uint32_t i = 0u; i < npost; i += 1u)
        {
            const uint32_t b = f->order[i];
            const double base = pow(10.0, (double)(f->depth[b] < 4u ? f->depth[b] : 4u));
            double v = base;
            uint32_t sp1 = UINT32_MAX;
            if (bits != 0u && b != 0u && f->npred[b] == 1u)
            {
                for (uint32_t k = 0u; k < f->fn->blocks[b].pred_count; k += 1u)
                {
                    const uint32_t p = fc_pred(f, b, k);
                    if (f->rpo[p] != UINT32_MAX)
                    {
                        sp1 = p;
                    }
                }
                if (sp1 != UINT32_MAX && f->rpo[sp1] < f->rpo[b])
                {
                    v = w[sp1] * fc_prob(f, sp1, b, bits);
                }
                else
                {
                    sp1 = UINT32_MAX;
                }
            }
            if ((bits & 4u) != 0u)
            {
                const bool rb = f->retb[b] && f->depth[b] >= 1u;
                const bool rb_p = sp1 != UINT32_MAX && f->retb[sp1] && f->depth[sp1] >= 1u;
                if (rb && !rb_p)
                {
                    v *= 0.1;
                }
                const bool tb_p = sp1 != UINT32_MAX && f->trapb[sp1];
                if (f->trapb[b] && !tb_p)
                {
                    v *= 1e-4;
                }
            }
            w[b] = v;
        }
    }
    free(mark);
    free(lbody);
    free(hdrs);
    free(stack);
    free(it);
    free(post);
}

// ---------------------------------------------------------------------------
// Trace placement (Cuik's bb_placement_trace rule, buster#5685 cites it)
// ---------------------------------------------------------------------------
typedef struct FcEdge FcEdge;
struct FcEdge
{
    double freq;
    uint32_t u;
    uint32_t v;
};

static int fc_edge_cmp(const void* a, const void* b)
{
    const FcEdge* x = (const FcEdge*)a;
    const FcEdge* y = (const FcEdge*)b;
    int r = 0;
    if (x->freq != y->freq)
    {
        r = x->freq > y->freq ? -1 : 1;
    }
    else if (x->u != y->u)
    {
        r = x->u > y->u ? -1 : 1;
    }
    else
    {
        r = (int)x->v - (int)y->v;
    }
    return r;
}

static const FcFn* fc_sort_fn;
static const double* fc_sort_freq;
static int fc_trace_cmp(const void* a, const void* b)
{
    const uint32_t x = *(const uint32_t*)a;
    const uint32_t y = *(const uint32_t*)b;
    int r = 0;
    const uint32_t rx = fc_sort_fn->rpo[x];
    const uint32_t ry = fc_sort_fn->rpo[y];
    if (rx != 0u && ry != 0u)
    {
        const double fx = fc_sort_freq[x];
        const double fy = fc_sort_freq[y];
        const double tol = 1e-6 * (fabs(fx) > fabs(fy) ? fabs(fx) : fabs(fy));
        if (fabs(fx - fy) > tol)
        {
            r = fx > fy ? -1 : 1;
        }
    }
    if (r == 0)
    {
        r = rx < ry ? -1 : (rx > ry ? 1 : 0);
    }
    return r;
}

// Places the reachable blocks; edge frequencies come from efreq(u, v). Writes the order, returns its length.
static uint32_t fc_place(const FcFn* f, const double* bfreq, const double* efreq_by_edge, uint32_t* out)
{
    const uint32_t nb = f->nb;
    uint32_t ne = 0u;
    FcEdge* const edges = (FcEdge*)malloc((f->fn->succ_count + 1u) * sizeof(FcEdge));
    for (uint32_t b = 0u; b < nb; b += 1u)
    {
        if (f->rpo[b] != UINT32_MAX)
        {
            for (uint32_t k = 0u; k < f->fn->blocks[b].succ_count; k += 1u)
            {
                const uint32_t s = fc_succ(f, b, k);
                bool dup = false;
                for (uint32_t j = 0u; j < k; j += 1u)
                {
                    dup = dup || fc_succ(f, b, j) == s;
                }
                if (!dup)
                {
                    edges[ne++] = (FcEdge){ efreq_by_edge[f->fn->blocks[b].succ_off + k], f->rpo[b], f->rpo[s] };
                }
            }
        }
    }
    qsort(edges, ne, sizeof(FcEdge), fc_edge_cmp);
    // Traces over rpo indices.
    const uint32_t n = f->nreach;
    uint32_t* const first = (uint32_t*)malloc(n * sizeof(uint32_t));
    uint32_t* const last = (uint32_t*)malloc(n * sizeof(uint32_t));
    uint32_t* const head_of = (uint32_t*)malloc(n * sizeof(uint32_t));
    int32_t* const next = (int32_t*)malloc(n * sizeof(int32_t));
    for (uint32_t i = 0u; i < n; i += 1u)
    {
        first[i] = i;
        last[i] = i;
        head_of[i] = i;
        next[i] = -1;
    }
    for (uint32_t e = 0u; e < ne; e += 1u)
    {
        const uint32_t u = edges[e].u;
        const uint32_t v = edges[e].v;
        if (u < v)
        {
            const uint32_t tu = head_of[u];
            const uint32_t tv = head_of[v];
            if (tu != tv && last[tu] == u && first[tv] == v)
            {
                next[u] = (int32_t)v;
                last[tu] = last[tv];
                for (int32_t x = (int32_t)v; x >= 0; x = next[x])
                {
                    head_of[x] = tu;
                }
            }
        }
    }
    uint32_t* const heads = (uint32_t*)malloc(n * sizeof(uint32_t));
    uint32_t nt = 0u;
    for (uint32_t i = 0u; i < n; i += 1u)
    {
        if (head_of[i] == i)
        {
            heads[nt++] = f->order[i];
        }
    }
    fc_sort_fn = f;
    fc_sort_freq = bfreq;
    qsort(heads, nt, sizeof(uint32_t), fc_trace_cmp);
    uint32_t j = 0u;
    for (uint32_t t = 0u; t < nt; t += 1u)
    {
        for (int32_t x = (int32_t)f->rpo[heads[t]]; x >= 0; x = next[x])
        {
            out[j++] = f->order[x];
        }
    }
    free(edges);
    free(first);
    free(last);
    free(head_of);
    free(next);
    free(heads);
    return j;
}

static uint32_t fc_lines(const uint32_t* order, uint32_t n, const uint32_t* bytes, const double* cnt, double thr)
{
    uint64_t off = 0u;
    uint64_t last_line = UINT64_MAX;
    uint32_t lines = 0u;
    for (uint32_t i = 0u; i < n; i += 1u)
    {
        const uint32_t b = order[i];
        if (bytes[b] != 0u)
        {
            if (cnt[b] >= thr)
            {
                const uint64_t l0 = off / 64u;
                const uint64_t l1 = (off + bytes[b] - 1u) / 64u;
                const uint64_t from = (last_line != UINT64_MAX && last_line >= l0) ? last_line + 1u : l0;
                if (l1 >= from)
                {
                    lines += (uint32_t)(l1 - from + 1u);
                }
                last_line = l1;
            }
            off += bytes[b];
        }
    }
    return lines;
}

// ---------------------------------------------------------------------------
// Spearman rank correlation (average ranks for ties)
// ---------------------------------------------------------------------------
static const double* fc_rank_key;
static int fc_rank_cmp(const void* a, const void* b)
{
    const double x = fc_rank_key[*(const uint32_t*)a];
    const double y = fc_rank_key[*(const uint32_t*)b];
    return x < y ? -1 : (x > y ? 1 : 0);
}

static void fc_ranks(const double* key, uint32_t n, double* rank)
{
    uint32_t* const idx = (uint32_t*)malloc(n * sizeof(uint32_t));
    for (uint32_t i = 0u; i < n; i += 1u)
    {
        idx[i] = i;
    }
    fc_rank_key = key;
    qsort(idx, n, sizeof(uint32_t), fc_rank_cmp);
    uint32_t i = 0u;
    while (i < n)
    {
        uint32_t j = i;
        while (j + 1u < n && key[idx[j + 1u]] == key[idx[i]])
        {
            j += 1u;
        }
        const double r = 0.5 * (double)(i + j) + 1.0;
        for (uint32_t k = i; k <= j; k += 1u)
        {
            rank[idx[k]] = r;
        }
        i = j + 1u;
    }
    free(idx);
}

static double fc_spearman(const double* a, const double* b, uint32_t n)
{
    double* const ra = (double*)malloc(n * sizeof(double));
    double* const rb = (double*)malloc(n * sizeof(double));
    fc_ranks(a, n, ra);
    fc_ranks(b, n, rb);
    double ma = 0.0;
    double mb = 0.0;
    for (uint32_t i = 0u; i < n; i += 1u)
    {
        ma += ra[i];
        mb += rb[i];
    }
    ma /= (double)n;
    mb /= (double)n;
    double sab = 0.0;
    double saa = 0.0;
    double sbb = 0.0;
    for (uint32_t i = 0u; i < n; i += 1u)
    {
        sab += (ra[i] - ma) * (rb[i] - mb);
        saa += (ra[i] - ma) * (ra[i] - ma);
        sbb += (rb[i] - mb) * (rb[i] - mb);
    }
    free(ra);
    free(rb);
    return (saa > 0.0 && sbb > 0.0) ? sab / sqrt(saa * sbb) : 0.0;
}

// ---------------------------------------------------------------------------
// Token canonicalisation and alignment
// ---------------------------------------------------------------------------
static uint32_t fc_canon_wf(uint32_t k)
{
    uint32_t c = k;
    if (k == WF_TOK_INT64 || k == WF_TOK_FLOAT || k == WF_TOK_CHAR)
    {
        c = WF_TOK_INT;
    }
    else if (k == WF_TOK_KW_BUILTIN_VA_START || k == WF_TOK_KW_BUILTIN_VA_END || k == WF_TOK_KW_BUILTIN_VA_COPY ||
             (k >= WF_TOK_KW_BUILTIN_CLZLL && k <= WF_TOK_KW_LAST))
    {
        c = WF_TOK_IDENT;
    }
    return c;
}

typedef struct FcClangKind FcClangKind;
struct FcClangKind
{
    const char* name;
    uint32_t code;
};

static const FcClangKind fc_clang_kinds[] = {
    { "identifier", WF_TOK_IDENT }, { "numeric_constant", WF_TOK_INT }, { "char_constant", WF_TOK_INT },
    { "wide_char_constant", WF_TOK_INT }, { "string_literal", WF_TOK_STR }, { "wide_string_literal", WF_TOK_STR },
    { "utf8_string_literal", WF_TOK_STR }, { "l_paren", WF_TOK_LPAREN }, { "r_paren", WF_TOK_RPAREN },
    { "l_brace", WF_TOK_LBRACE }, { "r_brace", WF_TOK_RBRACE }, { "l_square", WF_TOK_LBRACKET },
    { "r_square", WF_TOK_RBRACKET }, { "semi", WF_TOK_SEMI }, { "comma", WF_TOK_COMMA }, { "colon", WF_TOK_COLON },
    { "question", WF_TOK_QUESTION }, { "period", WF_TOK_DOT }, { "arrow", WF_TOK_ARROW }, { "tilde", WF_TOK_BITNOT },
    { "equal", WF_TOK_ASSIGN }, { "plusequal", WF_TOK_ADD_ASSIGN }, { "minusequal", WF_TOK_SUB_ASSIGN },
    { "starequal", WF_TOK_MUL_ASSIGN }, { "slashequal", WF_TOK_DIV_ASSIGN }, { "percentequal", WF_TOK_MOD_ASSIGN },
    { "ampequal", WF_TOK_AND_ASSIGN }, { "pipeequal", WF_TOK_OR_ASSIGN }, { "caretequal", WF_TOK_XOR_ASSIGN },
    { "lesslessequal", WF_TOK_SHL_ASSIGN }, { "greatergreaterequal", WF_TOK_SHR_ASSIGN }, { "pipepipe", WF_TOK_LOR },
    { "ampamp", WF_TOK_LAND }, { "pipe", WF_TOK_BITOR }, { "caret", WF_TOK_BITXOR }, { "amp", WF_TOK_AMP },
    { "equalequal", WF_TOK_EQ }, { "exclaimequal", WF_TOK_NE }, { "less", WF_TOK_LT }, { "lessequal", WF_TOK_LE },
    { "greater", WF_TOK_GT }, { "greaterequal", WF_TOK_GE }, { "lessless", WF_TOK_SHL },
    { "greatergreater", WF_TOK_SHR }, { "plus", WF_TOK_PLUS }, { "minus", WF_TOK_MINUS }, { "star", WF_TOK_STAR },
    { "slash", WF_TOK_SLASH }, { "percent", WF_TOK_PERCENT }, { "exclaim", WF_TOK_LNOT },
    { "minusminus", WF_TOK_DEC }, { "plusplus", WF_TOK_INC }, { "void", WF_TOK_KW_VOID }, { "char", WF_TOK_KW_CHAR },
    { "short", WF_TOK_KW_SHORT }, { "int", WF_TOK_KW_INT }, { "long", WF_TOK_KW_LONG },
    { "unsigned", WF_TOK_KW_UNSIGNED }, { "signed", WF_TOK_KW_SIGNED }, { "struct", WF_TOK_KW_STRUCT },
    { "union", WF_TOK_KW_UNION }, { "enum", WF_TOK_KW_ENUM }, { "typedef", WF_TOK_KW_TYPEDEF },
    { "static", WF_TOK_KW_STATIC }, { "extern", WF_TOK_KW_EXTERN }, { "const", WF_TOK_KW_CONST },
    { "volatile", WF_TOK_KW_VOLATILE }, { "inline", WF_TOK_KW_INLINE }, { "restrict", WF_TOK_KW_RESTRICT },
    { "return", WF_TOK_KW_RETURN }, { "if", WF_TOK_KW_IF }, { "else", WF_TOK_KW_ELSE }, { "while", WF_TOK_KW_WHILE },
    { "for", WF_TOK_KW_FOR }, { "do", WF_TOK_KW_DO }, { "break", WF_TOK_KW_BREAK },
    { "continue", WF_TOK_KW_CONTINUE }, { "switch", WF_TOK_KW_SWITCH }, { "case", WF_TOK_KW_CASE },
    { "default", WF_TOK_KW_DEFAULT }, { "sizeof", WF_TOK_KW_SIZEOF }, { "goto", WF_TOK_KW_GOTO },
    { "_Bool", WF_TOK_KW_BOOL }, { "float", WF_TOK_KW_FLOAT }, { "double", WF_TOK_KW_DOUBLE },
    { "auto", WF_TOK_KW_AUTO }, { "register", WF_TOK_KW_REGISTER }, { "_Alignof", WF_TOK_KW_ALIGNOF },
    { "__alignof", WF_TOK_KW_ALIGNOF }, { "_Generic", WF_TOK_KW_GENERIC },
    { "_Static_assert", WF_TOK_KW_STATIC_ASSERT }, { "__attribute", WF_TOK_KW_ATTRIBUTE },
    { "__extension__", WF_TOK_KW_EXTENSION }, { "asm", WF_TOK_KW_ASM }, { "__int128", WF_TOK_KW_INT128 },
    { "_Complex", WF_TOK_KW_COMPLEX }, { "_Noreturn", WF_TOK_KW_NORETURN },
    { "_Thread_local", WF_TOK_KW_THREAD_LOCAL }, { "_Alignas", WF_TOK_KW_ALIGNAS }, { "typeof", WF_TOK_KW_TYPEOF },
    { "__builtin_va_arg", WF_TOK_KW_BUILTIN_VA_ARG }, { "__builtin_offsetof", WF_TOK_KW_BUILTIN_OFFSETOF },
    { "__float128", WF_TOK_KW_FLOAT128 },
};

static uint32_t fc_canon_clang(const char* name, size_t len)
{
    uint32_t c = 250u;
    for (size_t i = 0u; i < sizeof(fc_clang_kinds) / sizeof(fc_clang_kinds[0]) && c == 250u; i += 1u)
    {
        if (strlen(fc_clang_kinds[i].name) == len && memcmp(fc_clang_kinds[i].name, name, len) == 0)
        {
            c = fc_clang_kinds[i].code;
        }
    }
    return c;
}

typedef struct FcClangTok FcClangTok;
struct FcClangTok
{
    uint32_t code;
    uint32_t line;
    uint32_t col;
    const char* spell; // points into the dump, quoted spelling start
    uint32_t spell_len;
};

static FcClangTok* fc_load_clang(char* buf, size_t len, uint32_t* out_n)
{
    uint32_t cap = 1u << 20;
    uint32_t n = 0u;
    FcClangTok* toks = (FcClangTok*)malloc(cap * sizeof(FcClangTok));
    char* p = buf;
    char* const end = buf + len;
    while (p < end)
    {
        char* const eol0 = memchr(p, '\n', (size_t)(end - p));
        char* const eol = eol0 != NULL ? eol0 : end;
        size_t kl = 0u;
        while (p + kl < eol && p[kl] != ' ')
        {
            kl += 1u;
        }
        char* q1 = memchr(p, '\'', (size_t)(eol - p));
        char* const loc = q1 != NULL ? strstr(q1, "Loc=<") : NULL;
        if (q1 != NULL && loc != NULL && loc < eol)
        {
            char* q2 = loc;
            while (q2 > q1 && *q2 != '\'')
            {
                q2 -= 1;
            }
            char* gt = memchr(loc, '>', (size_t)(eol - loc));
            char* c2 = gt;
            while (c2 > loc && *c2 != ':')
            {
                c2 -= 1;
            }
            char* c1 = c2 - 1;
            while (c1 > loc && *c1 != ':')
            {
                c1 -= 1;
            }
            if (n == cap)
            {
                cap *= 2u;
                toks = (FcClangTok*)realloc(toks, cap * sizeof(FcClangTok));
            }
            toks[n].code = fc_canon_clang(p, kl);
            toks[n].line = (uint32_t)strtoul(c1 + 1, NULL, 10);
            toks[n].col = (uint32_t)strtoul(c2 + 1, NULL, 10);
            toks[n].spell = q1 + 1;
            toks[n].spell_len = (uint32_t)(q2 - q1 - 1);
            n += 1u;
        }
        p = eol + 1;
    }
    *out_n = n;
    return toks;
}

// Body token range [*b0, *b1] (braces included) of NAME's definition at file scope.
static bool fc_find_body(const FcClangTok* t, uint32_t n, const char* name, uint32_t* b0, uint32_t* b1)
{
    bool found = false;
    int32_t depth = 0;
    const uint32_t nl = (uint32_t)strlen(name);
    for (uint32_t i = 0u; i < n && !found; i += 1u)
    {
        if (t[i].code == WF_TOK_LBRACE)
        {
            depth += 1;
        }
        else if (t[i].code == WF_TOK_RBRACE)
        {
            depth -= 1;
        }
        else if (depth == 0 && t[i].code == WF_TOK_IDENT && t[i].spell_len == nl && memcmp(t[i].spell, name, nl) == 0 &&
                 i + 1u < n && t[i + 1u].code == WF_TOK_LPAREN)
        {
            int32_t pd = 0;
            uint32_t j = i + 1u;
            bool stop = false;
            while (j < n && !stop)
            {
                if (t[j].code == WF_TOK_LPAREN)
                {
                    pd += 1;
                }
                else if (t[j].code == WF_TOK_RPAREN)
                {
                    pd -= 1;
                }
                else if (pd == 0 && t[j].code == WF_TOK_SEMI)
                {
                    stop = true;
                }
                else if (pd == 0 && t[j].code == WF_TOK_LBRACE)
                {
                    stop = true;
                    found = true;
                }
                if (!stop)
                {
                    j += 1u;
                }
            }
            if (found)
            {
                *b0 = j;
                int32_t bd = 0;
                uint32_t k = j;
                do
                {
                    bd += t[k].code == WF_TOK_LBRACE ? 1 : (t[k].code == WF_TOK_RBRACE ? -1 : 0);
                    k += 1u;
                } while (k < n && bd != 0);
                *b1 = k - 1u;
            }
        }
    }
    return found;
}

// Collapses adjacent string literals; returns new length, map[new] = original index.
static uint32_t fc_collapse(uint32_t* codes, uint32_t n, uint32_t* map)
{
    uint32_t w = 0u;
    for (uint32_t i = 0u; i < n; i += 1u)
    {
        if (!(codes[i] == WF_TOK_STR && w != 0u && codes[w - 1u] == WF_TOK_STR))
        {
            codes[w] = codes[i];
            map[w] = i;
            w += 1u;
        }
    }
    return w;
}

// Greedy alignment with resynchronisation: amap[i] = j or UINT32_MAX.
static uint32_t fc_align(const uint32_t* a, uint32_t na, const uint32_t* b, uint32_t nb, uint32_t* amap)
{
    uint32_t i = 0u;
    uint32_t j = 0u;
    uint32_t matched = 0u;
    for (uint32_t k = 0u; k < na; k += 1u)
    {
        amap[k] = UINT32_MAX;
    }
    while (i < na && j < nb)
    {
        if (a[i] == b[j])
        {
            amap[i] = j;
            matched += 1u;
            i += 1u;
            j += 1u;
        }
        else
        {
            bool sync = false;
            for (uint32_t d = 1u; d <= 400u && !sync; d += 1u)
            {
                for (uint32_t di = 0u; di <= d && !sync; di += 1u)
                {
                    const uint32_t dj = d - di;
                    if (i + di < na && j + dj < nb)
                    {
                        uint32_t run = 0u;
                        while (run < 8u && i + di + run < na && j + dj + run < nb && a[i + di + run] == b[j + dj + run])
                        {
                            run += 1u;
                        }
                        if (run == 8u || (i + di + run == na && j + dj + run == nb))
                        {
                            i += di;
                            j += dj;
                            sync = true;
                        }
                    }
                }
            }
            if (!sync)
            {
                i += 1u;
                j += 1u;
            }
        }
    }
    return matched;
}

// ---------------------------------------------------------------------------
// Coverage segments
// ---------------------------------------------------------------------------
typedef struct FcSeg FcSeg;
struct FcSeg
{
    uint32_t line;
    uint32_t col;
    double count;
    uint8_t has;
    uint8_t gap;
};

static FcSeg* fc_load_segments(char* js, const char* file_suffix, uint32_t* out_n)
{
    FcSeg* segs = NULL;
    uint32_t n = 0u;
    const size_t sl = strlen(file_suffix);
    char* p = js;
    char* hit = NULL;
    while ((p = strstr(p, "\"filename\":\"")) != NULL && hit == NULL)
    {
        char* const s = p + 12;
        char* const e = strchr(s, '"');
        if (e != NULL && (size_t)(e - s) >= sl && memcmp(e - sl, file_suffix, sl) == 0)
        {
            hit = e;
        }
        p = s;
    }
    char* sg = hit != NULL ? strstr(hit, "\"segments\":[") : NULL;
    if (sg != NULL)
    {
        uint32_t cap = 1u << 16;
        segs = (FcSeg*)malloc(cap * sizeof(FcSeg));
        p = sg + 12;
        while (*p == '[')
        {
            p += 1;
            double v[6];
            for (int k = 0; k < 6; k += 1)
            {
                if (*p == 't')
                {
                    v[k] = 1.0;
                    p += 4;
                }
                else if (*p == 'f')
                {
                    v[k] = 0.0;
                    p += 5;
                }
                else
                {
                    v[k] = strtod(p, &p);
                }
                if (*p == ',')
                {
                    p += 1;
                }
            }
            p += 1; // ']'
            if (n == cap)
            {
                cap *= 2u;
                segs = (FcSeg*)realloc(segs, cap * sizeof(FcSeg));
            }
            segs[n++] = (FcSeg){ (uint32_t)v[0], (uint32_t)v[1], v[2], (uint8_t)v[3], (uint8_t)v[5] };
            if (*p == ',')
            {
                p += 1;
            }
        }
    }
    *out_n = n;
    return segs;
}

static double fc_count_at(const FcSeg* s, uint32_t n, uint32_t line, uint32_t col)
{
    uint32_t lo = 0u;
    uint32_t hi = n;
    while (lo < hi)
    {
        const uint32_t mid = (lo + hi) / 2u;
        if (s[mid].line < line || (s[mid].line == line && s[mid].col <= col))
        {
            lo = mid + 1u;
        }
        else
        {
            hi = mid;
        }
    }
    double c = -1.0;
    if (lo != 0u)
    {
        const FcSeg* const g = &s[lo - 1u];
        c = g->has ? g->count : 0.0;
    }
    return c;
}

// ---------------------------------------------------------------------------
// Modes
// ---------------------------------------------------------------------------
static bool fc_load_module(const char* path, WfOptModule* mod)
{
    size_t len = 0u;
    uint8_t* const buf = fc_read_file(path, &len);
    bool ok = buf != NULL &&
              wf_opt_mod_init_ex(mod, UINT64_C(1024) << 20, 262144u, 65536u, 524288u, 16u << 20, 64u << 20, 262144u) &&
              wf_opt_load_bin(buf, len, mod);
    free(buf);
    return ok;
}

static uint32_t fc_find_fn(const WfOptModule* mod, const char* name)
{
    uint32_t fi = UINT32_MAX;
    const size_t nl = strlen(name);
    for (uint32_t i = 0u; i < mod->func_count && fi == UINT32_MAX; i += 1u)
    {
        const WfOptSymbol* const s = &mod->syms[mod->funcs[i].sym_id];
        if (s->name_len == nl && memcmp(mod->str_pool + s->name_off, name, nl) == 0)
        {
            fi = i;
        }
    }
    return fi;
}

// WFMOP1: per-block op counts (pmops of the block plus the edge moves on its out-edges) of function FI.
static bool fc_mop_sizes(const char* path, const WfOptModule* mod, uint32_t fi, uint32_t* mops)
{
    size_t len = 0u;
    uint8_t* const buf = fc_read_file(path, &len);
    bool ok = false;
    if (buf != NULL && len >= sizeof(WfOptMopBinHdr))
    {
        WfOptMopBinHdr h;
        memcpy(&h, buf, sizeof(h));
        size_t pos = sizeof(h) + (size_t)h.sym_count * sizeof(WfOptSymbol) + h.str_used;
        const uint32_t want_sym = mod->funcs[fi].sym_id;
        for (uint32_t f = 0u; f < h.func_count && !ok && pos + sizeof(WfOptMopBinFuncHdr) <= len; f += 1u)
        {
            WfOptMopBinFuncHdr fh;
            memcpy(&fh, buf + pos, sizeof(fh));
            pos += sizeof(fh);
            const uint32_t* const bb_off = (const uint32_t*)(buf + pos);
            (void)bb_off;
            const uint32_t* const bb_cnt = (const uint32_t*)(buf + pos + fh.block_count * 4u);
            const uint32_t* const succs = (const uint32_t*)(buf + pos + fh.block_count * 8u);
            (void)succs;
            const uint32_t* const ecnt = (const uint32_t*)(buf + pos + fh.block_count * 8u + fh.succ_count * 8u);
            if (fh.sym_id == want_sym && fh.block_count == mod->funcs[fi].block_count)
            {
                const WfOptFunc* const fn = &mod->funcs[fi];
                for (uint32_t b = 0u; b < fh.block_count; b += 1u)
                {
                    uint32_t m = bb_cnt[b];
                    for (uint32_t k = 0u; k < fn->blocks[b].succ_count; k += 1u)
                    {
                        m += ecnt[fn->blocks[b].succ_off + k];
                    }
                    mops[b] = m;
                }
                ok = true;
            }
            pos += (size_t)fh.block_count * 8u + (size_t)fh.succ_count * 12u + (size_t)fh.pmop_count * 16u +
                   (size_t)fh.edge_mop_count * 16u;
        }
    }
    free(buf);
    return ok;
}

static int fc_mode_fn(char** av)
{
    const char* const wfir = av[2];
    const char* const wfmop = av[3];
    const char* const census = av[4];
    const char* const tokdump = av[5];
    const char* const covjson = av[6];
    const char* const covfile = av[7];
    const char* const nrpath = av[8];
    const char* const name = av[9];
    const char* const outp = av[10];
    int rc = 1;
    WfOptModule mod;
    FcNames nr = fc_load_names(nrpath);
    if (!fc_load_module(wfir, &mod))
    {
        fprintf(stderr, "cannot load %s\n", wfir);
    }
    else
    {
        const uint32_t fi = fc_find_fn(&mod, name);
        FcFn f;
        fc_analyze(&f, &mod, fi, &nr);
        const uint32_t nb = f.nb;
        uint32_t* const mops = (uint32_t*)calloc(nb, sizeof(uint32_t));
        const bool mop_ok = fc_mop_sizes(wfmop, &mod, fi, mops);
        // Census: block tokens and body kinds.
        size_t clen = 0u;
        char* const cbuf = (char*)fc_read_file(census, &clen);
        char key[512];
        snprintf(key, sizeof(key), " %s ", name);
        uint32_t* const btok = (uint32_t*)malloc(nb * sizeof(uint32_t));
        uint32_t* wk = NULL;
        uint32_t nwk = 0u;
        char* p = cbuf;
        char* fl = NULL;
        while (p != NULL && (p = strstr(p, "\nF ")) != NULL && fl == NULL)
        {
            char* const sp1 = strchr(p + 3, ' ');
            if (sp1 != NULL && strncmp(sp1, key, strlen(key)) == 0)
            {
                fl = p + 1;
            }
            p += 3;
        }
        if (fl == NULL && cbuf != NULL && strncmp(cbuf, "F ", 2) == 0)
        {
            char* const sp1 = strchr(cbuf + 2, ' ');
            fl = (sp1 != NULL && strncmp(sp1, key, strlen(key)) == 0) ? cbuf : NULL;
        }
        uint32_t ntok = 0u;
        if (fl != NULL)
        {
            char* q = strchr(fl, '\n') + 1;
            {
                char* tmp = fl + 2;
                (void)strtoul(tmp, &tmp, 10);
                tmp = strchr(tmp + 1, ' ');
                (void)strtoul(tmp, &tmp, 10);
                (void)strtoul(tmp, &tmp, 10);
                ntok = (uint32_t)strtoul(tmp, &tmp, 10);
            }
            for (uint32_t b = 0u; b < nb; b += 1u)
            {
                char* tmp = q + 2;
                (void)strtoul(tmp, &tmp, 10);
                const long t = strtol(tmp, &tmp, 10);
                btok[b] = t < 0 ? UINT32_MAX : (uint32_t)t;
                q = strchr(q, '\n') + 1;
            }
            wk = (uint32_t*)malloc((ntok + 1u) * sizeof(uint32_t));
            char* tmp = q + 1;
            for (uint32_t t = 0u; t < ntok; t += 1u)
            {
                wk[t] = fc_canon_wf((uint32_t)strtoul(tmp, &tmp, 10));
            }
            nwk = ntok;
        }
        // `)` closing an if/while/switch condition: a block tagged with the token after it was emitted by the
        // condition's last reduction, which runs on that token; llvm-cov counts that token in the branch.
        uint8_t* const cond_close = (uint8_t*)calloc(nwk + 1u, 1u);
        {
            uint32_t* const pst = (uint32_t*)malloc((nwk + 1u) * sizeof(uint32_t));
            uint32_t pd = 0u;
            for (uint32_t t = 0u; t < nwk; t += 1u)
            {
                if (wk[t] == WF_TOK_LPAREN)
                {
                    const bool c = t > 0u && (wk[t - 1u] == WF_TOK_KW_IF || wk[t - 1u] == WF_TOK_KW_WHILE ||
                                              wk[t - 1u] == WF_TOK_KW_SWITCH);
                    pst[pd++] = c ? 1u : 0u;
                }
                else if (wk[t] == WF_TOK_RPAREN && pd != 0u)
                {
                    pd -= 1u;
                    cond_close[t] = (uint8_t)pst[pd];
                }
            }
            free(pst);
        }
        uint32_t moved = 0u;
        for (uint32_t b = 0u; b < nb; b += 1u)
        {
            if (btok[b] != UINT32_MAX && btok[b] > 0u && btok[b] < nwk && cond_close[btok[b] - 1u])
            {
                btok[b] -= 1u;
                moved += 1u;
            }
        }
        // Clang tokens.
        size_t tlen = 0u;
        char* const tbuf = (char*)fc_read_file(tokdump, &tlen);
        uint32_t nct = 0u;
        FcClangTok* const ct = fc_load_clang(tbuf, tlen, &nct);
        uint32_t b0 = 0u;
        uint32_t b1 = 0u;
        const bool body_ok = fc_find_body(ct, nct, name, &b0, &b1);
        const uint32_t ncb = body_ok ? b1 - b0 + 1u : 0u;
        uint32_t* const cc = (uint32_t*)malloc((ncb + 1u) * sizeof(uint32_t));
        uint32_t* const cmap = (uint32_t*)malloc((ncb + 1u) * sizeof(uint32_t));
        for (uint32_t i = 0u; i < ncb; i += 1u)
        {
            cc[i] = ct[b0 + i].code;
        }
        uint32_t* const wmap = (uint32_t*)malloc((nwk + 1u) * sizeof(uint32_t));
        uint32_t* const wcodes = (uint32_t*)malloc((nwk + 1u) * sizeof(uint32_t));
        memcpy(wcodes, wk, nwk * sizeof(uint32_t));
        const uint32_t nwc = fc_collapse(wcodes, nwk, wmap);
        const uint32_t ncc = fc_collapse(cc, ncb, cmap);
        uint32_t* const amap = (uint32_t*)malloc((nwc + 1u) * sizeof(uint32_t));
        const uint32_t matched = fc_align(wcodes, nwc, cc, ncc, amap);
        // wf token index -> collapsed index
        uint32_t* const winv = (uint32_t*)malloc((nwk + 1u) * sizeof(uint32_t));
        for (uint32_t i = 0u, c = 0u; i < nwk; i += 1u)
        {
            while (c + 1u < nwc && wmap[c + 1u] <= i)
            {
                c += 1u;
            }
            winv[i] = c;
        }
        // Coverage.
        size_t jlen = 0u;
        char* const jbuf = (char*)fc_read_file(covjson, &jlen);
        uint32_t nseg = 0u;
        FcSeg* const segs = jbuf != NULL ? fc_load_segments(jbuf, covfile, &nseg) : NULL;
        double* const cnt = (double*)malloc(nb * sizeof(double));
        uint32_t known = 0u;
        uint32_t unmapped_tok = 0u;
        uint32_t unaligned = 0u;
        for (uint32_t b = 0u; b < nb; b += 1u)
        {
            cnt[b] = -1.0;
            if (f.rpo[b] == UINT32_MAX)
            {
                continue;
            }
            if (btok[b] == UINT32_MAX || btok[b] >= nwk)
            {
                unmapped_tok += 1u;
            }
            else
            {
                // Nearest aligned token at or after the block's token.
                uint32_t c = winv[btok[b]];
                while (c < nwc && amap[c] == UINT32_MAX)
                {
                    c += 1u;
                }
                if (c >= nwc)
                {
                    unaligned += 1u;
                }
                else
                {
                    const FcClangTok* const tk = &ct[b0 + cmap[amap[c]]];
                    cnt[b] = fc_count_at(segs, nseg, tk->line, tk->col);
                    known += cnt[b] >= 0.0 ? 1u : 0u;
                }
            }
        }
        // A glue block (phis and one `br`) tagged with a label or case token is the fall-through into that label:
        // the label's count includes every goto, so take the fall-through from the predecessors instead.
        uint32_t inferred = 0u;
        for (uint32_t pass = 0u; pass < 2u; pass += 1u)
        for (uint32_t i = 0u; i < f.nreach; i += 1u)
        {
            const uint32_t b = f.order[i];
            const WfOptBlock* const bk = &f.fn->blocks[b];
            const bool glue = f.term[b] == WF_IR_OP_BR && bk->inst_count == bk->phi_count + 1u;
            const uint32_t t = btok[b];
            const bool label = t != UINT32_MAX && t + 1u < nwk &&
                               ((wk[t] == WF_TOK_IDENT && wk[t + 1u] == WF_TOK_COLON) || wk[t] == WF_TOK_KW_CASE ||
                                wk[t] == WF_TOK_KW_DEFAULT);
            bool multi_pred = false;
            for (uint32_t k = 0u; k < bk->pred_count; k += 1u)
            {
                const uint32_t pp = fc_pred(&f, b, k);
                multi_pred = multi_pred || (f.nsucc[pp] >= 2u && f.term[pp] != WF_IR_OP_COND_BR);
            }
            (void)label;
            // Tagged within the body's trailing closing braces: a block B1 synthesises at the end (the shared
            // computed-goto dispatch, the final return).
            bool at_end = t != UINT32_MAX && t < nwk;
            for (uint32_t q = t; at_end && q < nwk; q += 1u)
            {
                at_end = wk[q] == WF_TOK_RBRACE || wk[q] == WF_TOK_SEMI;
            }
            if ((glue || at_end) && !multi_pred && b != 0u)
            {
                double s = 0.0;
                for (uint32_t k = 0u; k < bk->pred_count; k += 1u)
                {
                    const uint32_t pp = fc_pred(&f, b, k);
                    bool dup = false;
                    for (uint32_t j = 0u; j < k; j += 1u)
                    {
                        dup = dup || fc_pred(&f, b, j) == pp;
                    }
                    if (dup || f.rpo[pp] == UINT32_MAX || cnt[pp] < 0.0)
                    {
                        continue;
                    }
                    if (f.nsucc[pp] == 1u)
                    {
                        s += cnt[pp];
                    }
                    else if (f.term[pp] == WF_IR_OP_COND_BR && f.nsucc[pp] == 2u)
                    {
                        for (uint32_t q = 0u; q < f.fn->blocks[pp].succ_count; q += 1u)
                        {
                            const uint32_t o = fc_succ(&f, pp, q);
                            if (o != b)
                            {
                                s += (cnt[o] >= 0.0 && cnt[pp] > cnt[o]) ? cnt[pp] - cnt[o] : 0.0;
                                break;
                            }
                        }
                    }
                }
                cnt[b] = s;
                inferred += pass == 0u ? 1u : 0u;
            }
        }
        if (getenv("FC_LIST") != NULL)
        {
            for (uint32_t b = 0u; b < nb; b += 1u)
            {
                uint32_t line = 0u;
                uint32_t col = 0u;
                const char* sp = "";
                uint32_t sl = 0u;
                if (btok[b] < nwk)
                {
                    uint32_t c = winv[btok[b]];
                    while (c < nwc && amap[c] == UINT32_MAX)
                    {
                        c += 1u;
                    }
                    if (c < nwc)
                    {
                        const FcClangTok* const tk = &ct[b0 + cmap[amap[c]]];
                        line = tk->line;
                        col = tk->col;
                        sp = tk->spell;
                        sl = tk->spell_len;
                    }
                }
                fprintf(stderr, "bb%u tok=%d %u:%u '%.*s' cnt=%.0f term=%u preds:", b, (int)btok[b], line, col, (int)sl, sp,
                        cnt[b], f.term[b]);
                for (uint32_t k = 0u; k < f.fn->blocks[b].pred_count; k += 1u)
                {
                    fprintf(stderr, " %u", fc_pred(&f, b, k));
                }
                fprintf(stderr, " succs:");
                for (uint32_t k = 0u; k < f.fn->blocks[b].succ_count && k < 6u; k += 1u)
                {
                    fprintf(stderr, " %u", fc_succ(&f, b, k));
                }
                fprintf(stderr, "\n");
            }
        }
        // Flow sanity: a block cannot run more often than all its predecessors together.
        uint32_t viol = 0u;
        uint32_t checked = 0u;
        for (uint32_t b = 1u; b < nb; b += 1u)
        {
            if (cnt[b] >= 0.0 && f.rpo[b] != UINT32_MAX)
            {
                double s = 0.0;
                bool all = true;
                for (uint32_t k = 0u; k < f.fn->blocks[b].pred_count; k += 1u)
                {
                    const uint32_t pp = fc_pred(&f, b, k);
                    all = all && cnt[pp] >= 0.0;
                    s += cnt[pp] > 0.0 ? cnt[pp] : 0.0;
                }
                if (all)
                {
                    checked += 1u;
                    const bool bad = cnt[b] > s * 1.0000001 + 0.5;
                    viol += bad ? 1u : 0u;
                    if (bad && getenv("FC_DEBUG") != NULL)
                    {
                        uint32_t c = winv[btok[b]];
                        while (c < nwc && amap[c] == UINT32_MAX)
                        {
                            c += 1u;
                        }
                        const FcClangTok* const tk = &ct[b0 + cmap[amap[c]]];
                        fprintf(stderr, "viol bb=%u cnt=%.0f predsum=%.0f tok=%u at %u:%u '%.*s' preds:", b, cnt[b], s,
                                btok[b], tk->line, tk->col, (int)tk->spell_len, tk->spell);
                        for (uint32_t k = 0u; k < f.fn->blocks[b].pred_count; k += 1u)
                        {
                            fprintf(stderr, " %u(%.0f)", fc_pred(&f, b, k), cnt[fc_pred(&f, b, k)]);
                        }
                        fprintf(stderr, "\n");
                    }
                }
            }
        }
        char path[4096];
        snprintf(path, sizeof(path), "%s.blocks.tsv", outp);
        FILE* const bt = fopen(path, "w");
        fprintf(bt, "bb\trpo\tdepth\tterm\tnsucc\tnpred\tretb\ttrapb\tnoret_call\tmops\ttok\tcount");
        for (uint32_t r = 0u; r < FC_RULES; r += 1u)
        {
            fprintf(bt, "\tw_%s", fc_rule_names[r]);
        }
        fprintf(bt, "\n");
        for (uint32_t b = 0u; b < nb; b += 1u)
        {
            fprintf(bt, "%u\t%d\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%d\t%.0f", b, f.rpo[b] == UINT32_MAX ? -1 : (int)f.rpo[b],
                    f.depth[b], f.term[b], f.nsucc[b], f.npred[b], f.retb[b], f.trapb[b], f.has_nr[b], mops[b],
                    btok[b] == UINT32_MAX ? -1 : (int)btok[b], cnt[b]);
            for (uint32_t r = 0u; r < FC_RULES; r += 1u)
            {
                fprintf(bt, "\t%.6g", f.w[r][b]);
            }
            fprintf(bt, "\n");
        }
        fclose(bt);
        // Summary.
        snprintf(path, sizeof(path), "%s.summary.txt", outp);
        FILE* const so = fopen(path, "w");
        uint32_t exec1 = 0u;
        uint32_t exec1k = 0u;
        uint32_t reach = 0u;
        for (uint32_t b = 0u; b < nb; b += 1u)
        {
            reach += f.rpo[b] != UINT32_MAX ? 1u : 0u;
            exec1 += cnt[b] >= 1.0 ? 1u : 0u;
            exec1k += cnt[b] >= 1000.0 ? 1u : 0u;
        }
        fprintf(so, "function %s: blocks %u (reachable %u), loops %u, irreducible retreating edges %u, wfmop %s\n",
                name, nb, reach, f.loop_count, f.irreducible_edges, mop_ok ? "ok" : "MISSING");
        fprintf(so, "tokens: wavefront %u (collapsed %u), clang body %u (collapsed %u), aligned %u (%.2f%%)\n", nwk,
                nwc, ncb, ncc, matched, nwc != 0u ? 100.0 * matched / nwc : 0.0);
        fprintf(so, "blocks with a count: %u of %u reachable (no token %u, unaligned %u); entry count %.0f\n", known,
                reach, unmapped_tok, unaligned, cnt[0]);
        fprintf(so, "flow check: %u of %u blocks counted above the sum of their predecessors\n", viol, checked);
        fprintf(so, "blocks tagged with the token after a condition's `)`, counted at the `)`: %u\n", moved);
        fprintf(so, "glue blocks (phis and one br) and end-of-body blocks counted from their predecessor edges: %u\n", inferred);
        fprintf(so, "executed blocks: >=1 %u, >=1000 %u\n", exec1, exec1k);
        uint32_t depth_hist[8] = { 0 };
        for (uint32_t b = 0u; b < nb; b += 1u)
        {
            if (f.rpo[b] != UINT32_MAX)
            {
                depth_hist[f.depth[b] < 7u ? f.depth[b] : 7u] += 1u;
            }
        }
        fprintf(so, "depth histogram:");
        for (uint32_t d = 0u; d < 8u; d += 1u)
        {
            fprintf(so, " %u:%u", d, depth_hist[d]);
        }
        fprintf(so, "\n");
        double* const cnt2 = (double*)malloc(nb * sizeof(double));
        memcpy(cnt2, cnt, nb * sizeof(double));
        uint32_t clamped = 0u;
        for (uint32_t i = 1u; i < f.nreach; i += 1u)
        {
            const uint32_t b = f.order[i];
            double s = 0.0;
            bool all = cnt2[b] >= 0.0;
            for (uint32_t k = 0u; k < f.fn->blocks[b].pred_count; k += 1u)
            {
                const uint32_t pp = fc_pred(&f, b, k);
                all = all && (f.rpo[pp] == UINT32_MAX || cnt2[pp] >= 0.0);
                s += (f.rpo[pp] != UINT32_MAX && cnt2[pp] > 0.0) ? cnt2[pp] : 0.0;
            }
            if (all && cnt2[b] > s)
            {
                cnt2[b] = s;
                clamped += 1u;
            }
        }
        for (uint32_t variant = 0u; variant < 2u; variant += 1u)
        {
        const double* const cv = variant == 0u ? cnt : cnt2;
        fprintf(so, "\n===== counts: %s =====\n", variant == 0u ? "raw" : "clamped to the predecessors' sum (one RPO pass)");
        if (variant == 1u)
        {
            fprintf(so, "clamped blocks: %u\n", clamped);
        }
        // Spearman over reachable blocks with a count.
        double* const xa = (double*)malloc(nb * sizeof(double));
        double* const xb = (double*)malloc(nb * sizeof(double));
        fprintf(so, "\nspearman(rule weight, count), all counted blocks / executed blocks only:\n");
        for (uint32_t r = 0u; r < FC_RULES; r += 1u)
        {
            uint32_t n = 0u;
            uint32_t ne = 0u;
            for (uint32_t b = 0u; b < nb; b += 1u)
            {
                if (cv[b] >= 0.0)
                {
                    xa[n] = f.w[r][b];
                    xb[n] = cv[b];
                    n += 1u;
                }
            }
            const double s_all = fc_spearman(xa, xb, n);
            for (uint32_t b = 0u; b < nb; b += 1u)
            {
                if (cv[b] >= 1.0)
                {
                    xa[ne] = f.w[r][b];
                    xb[ne] = cv[b];
                    ne += 1u;
                }
            }
            const double s_ex = fc_spearman(xa, xb, ne);
            fprintf(so, "  %-8s %.3f (n=%u)  %.3f (n=%u)\n", fc_rule_names[r], s_all, n, s_ex, ne);
        }
        // Layouts.
        uint32_t* const ord = (uint32_t*)malloc(nb * sizeof(uint32_t));
        double* const ef = (double*)malloc((f.fn->succ_count + 1u) * sizeof(double));
        double* const cntz = (double*)malloc(nb * sizeof(double));
        for (uint32_t b = 0u; b < nb; b += 1u)
        {
            cntz[b] = cv[b] > 0.0 ? cv[b] : 0.0;
        }
        static const uint32_t bpm_list[3] = { 3u, 4u, 5u };
        static const double thr_list[2] = { 1.0, 1000.0 };
        uint32_t* const bytes = (uint32_t*)malloc(nb * sizeof(uint32_t));
        fprintf(so, "\n64-byte lines holding blocks counted >= T (bytes = ops x B)\n");
        fprintf(so, "%-22s", "layout");
        for (uint32_t ti = 0u; ti < 2u; ti += 1u)
        {
            for (uint32_t bi = 0u; bi < 3u; bi += 1u)
            {
                fprintf(so, "  T=%-4.0f B=%u", thr_list[ti], bpm_list[bi]);
            }
        }
        fprintf(so, "\n");
        const uint32_t nlayouts = 3u + FC_RULES;
        for (uint32_t li = 0u; li < nlayouts; li += 1u)
        {
            const char* lname = "";
            uint32_t n = 0u;
            if (li == 0u)
            {
                lname = "plain (block index)";
                n = 0u;
                for (uint32_t b = 0u; b < nb; b += 1u)
                {
                    if (f.rpo[b] != UINT32_MAX)
                    {
                        ord[n++] = b;
                    }
                }
            }
            else if (li == 1u)
            {
                lname = "counted trace";
                for (uint32_t b = 0u; b < nb; b += 1u)
                {
                    for (uint32_t k = 0u; k < f.fn->blocks[b].succ_count; k += 1u)
                    {
                        const uint32_t s = fc_succ(&f, b, k);
                        const double e = f.nsucc[b] == 1u ? cntz[b]
                                                          : (f.npred[s] == 1u ? cntz[s]
                                                                              : (cntz[b] < cntz[s] ? cntz[b] : cntz[s]));
                        ef[f.fn->blocks[b].succ_off + k] = e;
                    }
                }
                n = fc_place(&f, cntz, ef, ord);
            }
            else if (li == 2u)
            {
                lname = "counted hot-first";
            }
            else
            {
                const uint32_t r = li - 3u;
                static char nbuf[64];
                snprintf(nbuf, sizeof(nbuf), "static %s", fc_rule_names[r]);
                lname = nbuf;
                for (uint32_t b = 0u; b < nb; b += 1u)
                {
                    for (uint32_t k = 0u; k < f.fn->blocks[b].succ_count; k += 1u)
                    {
                        const uint32_t s = fc_succ(&f, b, k);
                        ef[f.fn->blocks[b].succ_off + k] =
                            f.w[r][b] * fc_prob(&f, b, s, fc_rule_bits[r] == 0u ? 1u : (fc_rule_bits[r] == 8u ? 2u : fc_rule_bits[r]));
                    }
                }
                n = fc_place(&f, f.w[r], ef, ord);
            }
            fprintf(so, "%-22s", lname);
            for (uint32_t ti = 0u; ti < 2u; ti += 1u)
            {
                if (li == 2u)
                {
                    // #3894's hot-first: blocks counted >= T first in block order, then the rest.
                    n = 0u;
                    for (uint32_t pass = 0u; pass < 2u; pass += 1u)
                    {
                        for (uint32_t b = 0u; b < nb; b += 1u)
                        {
                            if (f.rpo[b] != UINT32_MAX && ((cntz[b] >= thr_list[ti]) == (pass == 0u)))
                            {
                                ord[n++] = b;
                            }
                        }
                    }
                }
                for (uint32_t bi = 0u; bi < 3u; bi += 1u)
                {
                    for (uint32_t b = 0u; b < nb; b += 1u)
                    {
                        bytes[b] = mops[b] * bpm_list[bi];
                    }
                    fprintf(so, "  %11u", fc_lines(ord, n, bytes, cntz, thr_list[ti]));
                }
            }
            fprintf(so, "\n");
        }
        }
        fclose(so);
        rc = 0;
    }
    return rc;
}

static int fc_mode_touch(char** av)
{
    const char* const wfir = av[2];
    const char* const nrpath = av[3];
    const char* const label = av[4];
    int rc = 1;
    WfOptModule mod;
    FcNames nr = fc_load_names(nrpath);
    if (fc_load_module(wfir, &mod))
    {
        uint64_t blocks = 0u;
        uint64_t reach = 0u;
        uint64_t in_loop = 0u;
        uint64_t multiway_arm = 0u;
        uint64_t twoway_arm = 0u;
        uint64_t exit_edges = 0u;
        uint64_t exit_blocks = 0u;
        uint64_t ret_in_loop = 0u;
        uint64_t trap = 0u;
        uint64_t unreach_term = 0u;
        uint64_t noret_call = 0u;
        uint64_t changed[FC_RULES] = { 0 };
        uint64_t loops = 0u;
        uint64_t irr = 0u;
        uint64_t multiway_blocks = 0u;
        for (uint32_t fi = 0u; fi < mod.func_count; fi += 1u)
        {
            FcFn f;
            fc_analyze(&f, &mod, fi, &nr);
            loops += f.loop_count;
            irr += f.irreducible_edges;
            for (uint32_t b = 0u; b < f.nb; b += 1u)
            {
                blocks += 1u;
                if (f.rpo[b] == UINT32_MAX)
                {
                    continue;
                }
                reach += 1u;
                in_loop += f.depth[b] >= 1u ? 1u : 0u;
                unreach_term += f.term[b] == WF_IR_OP_UNREACHABLE ? 1u : 0u;
                noret_call += f.has_nr[b];
                trap += f.trapb[b];
                ret_in_loop += (f.retb[b] && f.depth[b] >= 1u) ? 1u : 0u;
                multiway_blocks += f.nsucc[b] >= 3u || (f.nsucc[b] >= 2u && f.term[b] != WF_IR_OP_COND_BR) ? 1u : 0u;
                bool is_exit_target = false;
                if (f.npred[b] == 1u && b != 0u)
                {
                    uint32_t p = UINT32_MAX;
                    for (uint32_t k = 0u; k < f.fn->blocks[b].pred_count; k += 1u)
                    {
                        const uint32_t q = fc_pred(&f, b, k);
                        p = f.rpo[q] != UINT32_MAX ? q : p;
                    }
                    if (p != UINT32_MAX && f.nsucc[p] >= 2u)
                    {
                        if (f.term[p] == WF_IR_OP_COND_BR && f.nsucc[p] == 2u)
                        {
                            twoway_arm += 1u;
                        }
                        else
                        {
                            multiway_arm += 1u;
                        }
                    }
                }
                for (uint32_t k = 0u; k < f.fn->blocks[b].succ_count; k += 1u)
                {
                    const uint32_t s = fc_succ(&f, b, k);
                    const uint32_t h = f.inner[b];
                    if (h != UINT32_MAX && !fc_in_loop(&f, h, s))
                    {
                        exit_edges += 1u;
                    }
                }
                for (uint32_t k = 0u; k < f.fn->blocks[b].pred_count; k += 1u)
                {
                    const uint32_t q = fc_pred(&f, b, k);
                    if (f.rpo[q] != UINT32_MAX && f.inner[q] != UINT32_MAX && !fc_in_loop(&f, f.inner[q], b))
                    {
                        is_exit_target = true;
                    }
                }
                exit_blocks += is_exit_target ? 1u : 0u;
                for (uint32_t r = 1u; r < FC_RULES; r += 1u)
                {
                    const double a = f.w[0][b];
                    const double c = f.w[r][b];
                    changed[r] += fabs(a - c) > 1e-9 * (a > c ? a : c) ? 1u : 0u;
                }
            }
        }
        printf("%s: functions %u, blocks %llu (reachable %llu), in a loop %llu, loops %llu, irreducible retreating edges %llu\n",
               label, mod.func_count, (unsigned long long)blocks, (unsigned long long)reach,
               (unsigned long long)in_loop, (unsigned long long)loops, (unsigned long long)irr);
        printf("  multiway branches (switch/indirect) %llu; single-pred arms of multiway %llu, of two-way %llu\n",
               (unsigned long long)multiway_blocks, (unsigned long long)multiway_arm, (unsigned long long)twoway_arm);
        printf("  loop-exit edges %llu, exit-target blocks %llu; ret-bound blocks in loops %llu\n",
               (unsigned long long)exit_edges, (unsigned long long)exit_blocks, (unsigned long long)ret_in_loop);
        printf("  trap-bound blocks %llu (UNREACHABLE terminators %llu, blocks calling a noreturn function %llu)\n",
               (unsigned long long)trap, (unsigned long long)unreach_term, (unsigned long long)noret_call);
        printf("  blocks whose weight differs from D:");
        for (uint32_t r = 1u; r < FC_RULES; r += 1u)
        {
            printf(" %s %llu", fc_rule_names[r], (unsigned long long)changed[r]);
        }
        printf("\n");
        rc = 0;
    }
    return rc;
}

int main(int argc, char** argv)
{
    int rc = 2;
    if (argc == 11 && strcmp(argv[1], "fn") == 0)
    {
        rc = fc_mode_fn(argv);
    }
    else if (argc == 5 && strcmp(argv[1], "touch") == 0)
    {
        rc = fc_mode_touch(argv);
    }
    else
    {
        fprintf(stderr, "usage: wf_freq_census fn WFIR WFMOP CENSUS TOKDUMP COVJSON COVFILE NORETURN FNNAME OUTPREFIX\n"
                        "       wf_freq_census touch WFIR NORETURN LABEL\n");
    }
    return rc;
}
