// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// buster#5689's census: what the call sites of an internal function know together about its parameters and results.
//
//   wf_call_facts [--keep FILE] [--list] [--emitted FILE] NAME=DUMP...
//
// Reads WFIRBIN1 dumps (wf_opt_b1_test --dump-bin). For each unit:
//   1. which functions have code: what isn't static, what tables name, --keep's names, and what these call or name;
//   2. which of them have all their calls in the unit: static, no use of the address but as a call's callee, not variadic;
//   3. what the calls pass for each parameter, by two bounds: VIS, what the argument's own rows show, and FIX, an optimistic
//      fixed point over the unit (each function's entry has the meet of what its reached calls pass, results flow back);
//   4. what a fact is worth: the function is evaluated twice (sparse conditional propagation of constants, small sets, ranges
//      and non-null addresses), without the facts and with them. Rows that only the first one needs are gone.
// Weights: 10^min(loop depth, 4) with B2's exact depth, as the other censuses. Static counts, no run time. Scalar, offline.
#include <buster/compiler/c_wavefront_opt_b2.h>
#include <buster/compiler/c_wavefront_opt_b2_soa.c>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NONE UINT32_MAX

// ---------------------------------------------------------------------------
// Facts
// ---------------------------------------------------------------------------

enum
{
    F_TOP = 0, // nothing seen yet
    F_SET,     // one of n integers (or null), zero-extended, ascending
    F_SYMS,    // one of n places: a symbol in the high half, an offset in the low one
    F_RANGE,   // v[0]..v[1] unsigned and v[2]..v[3] signed
    F_NONNULL,
    F_ANY,
};

typedef struct Fact Fact;
struct Fact
{
    uint8_t k;
    uint8_t n;
    uint64_t v[4];
};

enum
{
    C_CONST = 1u,   // the same integer, or null
    C_FUNC = 2u,    // the same function
    C_DATA = 4u,    // the same address of data
    C_RANGE = 8u,   // at most four values, or a range
    C_NONNULL = 16u,
    C_RET = 32u,    // what the called functions of the unit return
    C_PIECES = 64u, // the fields of structures that are passed by value (#6315)
    C_ALLNN = 128u, // a ceiling: no pointer parameter is null
};

static const WfOptModule* M;
static uint32_t weight_cap = 4u;
static bool field_ceiling;

static const Fact any = { .k = F_ANY };
static const Fact top = { .k = F_TOP };
static const Fact nonnull = { .k = F_NONNULL };

static uint32_t bits_of(uint8_t ty)
{
    return ty == WF_IR_TY_I1 ? 1u : ty == WF_IR_TY_I8 ? 8u : ty == WF_IR_TY_I16 ? 16u : ty == WF_IR_TY_I32 ? 32u : ty == WF_IR_TY_I64 || ty == WF_IR_TY_PTR ? 64u : 0u;
}

static uint64_t umax(uint32_t bits)
{
    return bits >= 64u ? UINT64_MAX : (UINT64_C(1) << bits) - 1u;
}

static int64_t sx(uint64_t v, uint32_t bits)
{
    return (int64_t)(v << (64u - bits)) >> (64u - bits);
}

static int64_t smax(uint32_t bits)
{
    return (int64_t)(umax(bits) >> 1);
}

static int64_t smin(uint32_t bits)
{
    return -smax(bits) - 1;
}

static bool same(const Fact* a, const Fact* b)
{
    bool r = a->k == b->k && a->n == b->n;
    const uint32_t c = a->k == F_RANGE ? 4u : a->k == F_SET || a->k == F_SYMS ? a->n : 0u;
    for (uint32_t i = 0u; i < c && r; i += 1u)
    {
        r = a->v[i] == b->v[i];
    }
    return r;
}

static Fact set1(uint64_t v, uint32_t bits)
{
    Fact f = { .k = F_SET, .n = 1u };
    f.v[0] = v & umax(bits);
    return f;
}

static bool one(const Fact* f)
{
    return (f->k == F_SET || f->k == F_SYMS) && f->n == 1u;
}

// The range that F's values lie in.
static void hull(const Fact* f, uint32_t bits, uint64_t* ulo, uint64_t* uhi, int64_t* slo, int64_t* shi)
{
    *ulo = 0u;
    *uhi = umax(bits);
    *slo = smin(bits);
    *shi = smax(bits);
    if (f->k == F_SET)
    {
        *ulo = f->v[0];
        *uhi = f->v[f->n - 1u];
        *slo = INT64_MAX;
        *shi = INT64_MIN;
        for (uint32_t i = 0u; i < f->n; i += 1u)
        {
            const int64_t s = sx(f->v[i], bits);
            *slo = s < *slo ? s : *slo;
            *shi = s > *shi ? s : *shi;
        }
    }
    else if (f->k == F_RANGE)
    {
        *ulo = f->v[0];
        *uhi = f->v[1];
        *slo = (int64_t)f->v[2];
        *shi = (int64_t)f->v[3];
    }
}

static Fact range(uint64_t ulo, uint64_t uhi, int64_t slo, int64_t shi, uint32_t bits)
{
    // Each of the two says something about the other where no value has the sign bit.
    if (uhi <= (uint64_t)smax(bits))
    {
        slo = slo > (int64_t)ulo ? slo : (int64_t)ulo;
        shi = shi < (int64_t)uhi ? shi : (int64_t)uhi;
    }
    if (slo >= 0)
    {
        ulo = ulo > (uint64_t)slo ? ulo : (uint64_t)slo;
        uhi = uhi < (uint64_t)shi ? uhi : (uint64_t)shi;
    }
    Fact f = any;
    if (ulo == uhi)
    {
        f = set1(ulo, bits);
    }
    else if (slo == shi)
    {
        f = set1((uint64_t)slo, bits);
    }
    else if (bits != 0u && ulo <= uhi && slo <= shi && !(ulo == 0u && uhi == umax(bits) && slo == smin(bits) && shi == smax(bits)))
    {
        f.k = F_RANGE;
        f.v[0] = ulo;
        f.v[1] = uhi;
        f.v[2] = (uint64_t)slo;
        f.v[3] = (uint64_t)shi;
    }
    return f;
}

static bool insert(Fact* f, uint64_t v)
{
    uint32_t i = 0u;
    while (i < f->n && f->v[i] < v)
    {
        i += 1u;
    }
    const bool has = i < f->n && f->v[i] == v;
    const bool ok = has || f->n < 4u;
    if (!has && ok)
    {
        for (uint32_t j = f->n; j > i; j -= 1u)
        {
            f->v[j] = f->v[j - 1u];
        }
        f->v[i] = v;
        f->n += 1u;
    }
    return ok;
}

static bool sym_defined(uint32_t s)
{
    return s < M->sym_count && M->syms[s].kind != WF_IR_SYM_FUNC_EXTERN && M->syms[s].kind != WF_IR_SYM_GLOBAL_EXTERN;
}

static bool sym_is_func(uint32_t s)
{
    return s < M->sym_count && (M->syms[s].kind == WF_IR_SYM_FUNC_DEF || M->syms[s].kind == WF_IR_SYM_FUNC_EXTERN);
}

// Whether a value with fact F can't be null. An undefined symbol may be a weak one, whose address is null.
static bool is_nonnull(const Fact* f)
{
    bool r = f->k == F_NONNULL || (f->k == F_SET && f->v[0] != 0u) || (f->k == F_RANGE && (f->v[0] != 0u));
    if (f->k == F_SYMS)
    {
        r = true;
        for (uint32_t i = 0u; i < f->n; i += 1u)
        {
            r = r && sym_defined((uint32_t)(f->v[i] >> 32));
        }
    }
    return r;
}

static Fact meet(const Fact* a, const Fact* b, uint8_t ty)
{
    const uint32_t bits = bits_of(ty);
    Fact r = any;
    if (a->k == F_TOP || b->k == F_TOP)
    {
        r = a->k == F_TOP ? *b : *a;
    }
    else if (a->k == F_ANY || b->k == F_ANY)
    {
        r = any;
    }
    else
    {
        bool done = false;
        if (a->k == b->k && (a->k == F_SET || a->k == F_SYMS))
        {
            r = *a;
            done = true;
            for (uint32_t i = 0u; i < b->n; i += 1u)
            {
                done = insert(&r, b->v[i]) && done;
            }
        }
        if (!done && ty == WF_IR_TY_PTR)
        {
            r = is_nonnull(a) && is_nonnull(b) ? nonnull : any;
        }
        else if (!done && bits != 0u && (a->k == F_SET || a->k == F_RANGE) && (b->k == F_SET || b->k == F_RANGE))
        {
            uint64_t al, ah, bl, bh;
            int64_t sal, sah, sbl, sbh;
            hull(a, bits, &al, &ah, &sal, &sah);
            hull(b, bits, &bl, &bh, &sbl, &sbh);
            r = range(al < bl ? al : bl, ah > bh ? ah : bh, sal < sbl ? sal : sbl, sah > sbh ? sah : sbh, bits);
        }
        else if (!done)
        {
            r = any;
        }
    }
    return r;
}

static uint32_t category(const Fact* f)
{
    uint32_t c = 0u;
    if (f->k == F_SET)
    {
        c = f->n == 1u ? C_CONST : C_RANGE;
    }
    else if (f->k == F_SYMS)
    {
        c = f->n != 1u ? C_NONNULL : sym_is_func((uint32_t)(f->v[0] >> 32)) ? C_FUNC : C_DATA;
    }
    else if (f->k == F_RANGE)
    {
        c = C_RANGE;
    }
    else if (f->k == F_NONNULL)
    {
        c = C_NONNULL;
    }
    return c;
}

// ---------------------------------------------------------------------------
// Operations on facts
// ---------------------------------------------------------------------------

static bool fold(uint8_t op, uint32_t bits, uint32_t from, uint64_t a, uint64_t b, uint64_t* out)
{
    const int64_t sa = sx(a, from);
    const int64_t sb = sx(b, from);
    bool ok = true;
    uint64_t v = 0u;
    switch (op)
    {
        case WF_IR_OP_ADD: v = a + b; break;
        case WF_IR_OP_SUB: v = a - b; break;
        case WF_IR_OP_MUL: v = a * b; break;
        case WF_IR_OP_AND: v = a & b; break;
        case WF_IR_OP_OR: v = a | b; break;
        case WF_IR_OP_XOR: v = a ^ b; break;
        case WF_IR_OP_SHL: ok = b < bits; v = ok ? a << b : 0u; break;
        case WF_IR_OP_LSHR: ok = b < bits; v = ok ? a >> b : 0u; break;
        case WF_IR_OP_ASHR: ok = b < bits; v = ok ? (uint64_t)(sa >> b) : 0u; break;
        case WF_IR_OP_SDIV: ok = sb != 0 && !(sb == -1 && sa == smin(from)); v = ok ? (uint64_t)(sa / sb) : 0u; break;
        case WF_IR_OP_SREM: ok = sb != 0 && !(sb == -1 && sa == smin(from)); v = ok ? (uint64_t)(sa % sb) : 0u; break;
        case WF_IR_OP_UDIV: ok = b != 0u; v = ok ? a / b : 0u; break;
        case WF_IR_OP_UREM: ok = b != 0u; v = ok ? a % b : 0u; break;
        case WF_IR_OP_NEG: v = 0u - a; break;
        case WF_IR_OP_NOT: v = ~a; break;
        case WF_IR_OP_ZEXT:
        case WF_IR_OP_TRUNC: v = a; break;
        case WF_IR_OP_SEXT: v = (uint64_t)sa; break;
        default: ok = false; break;
    }
    *out = v & umax(bits);
    return ok;
}

static bool compare(uint8_t p, uint64_t a, uint64_t b, uint32_t bits)
{
    const int64_t sa = sx(a, bits);
    const int64_t sb = sx(b, bits);
    bool r = false;
    switch (p)
    {
        case WF_IR_ICMP_EQ: r = a == b; break;
        case WF_IR_ICMP_NE: r = a != b; break;
        case WF_IR_ICMP_SLT: r = sa < sb; break;
        case WF_IR_ICMP_SLE: r = sa <= sb; break;
        case WF_IR_ICMP_SGT: r = sa > sb; break;
        case WF_IR_ICMP_SGE: r = sa >= sb; break;
        case WF_IR_ICMP_ULT: r = a < b; break;
        case WF_IR_ICMP_ULE: r = a <= b; break;
        case WF_IR_ICMP_UGT: r = a > b; break;
        default: r = a >= b; break;
    }
    return r;
}

static Fact do_icmp(uint8_t p, const Fact* a, const Fact* b, uint8_t ty)
{
    const uint32_t bits = bits_of(ty);
    Fact r = any;
    int known = -1;
    if (bits != 0u && a->k == F_SET && b->k == F_SET)
    {
        uint32_t seen = 0u;
        for (uint32_t i = 0u; i < a->n; i += 1u)
        {
            for (uint32_t j = 0u; j < b->n; j += 1u)
            {
                seen |= compare(p, a->v[i], b->v[j], bits) ? 2u : 1u;
            }
        }
        known = seen == 1u ? 0 : seen == 2u ? 1 : -1;
    }
    else if (a->k == F_SYMS && b->k == F_SYMS && a->n == 1u && b->n == 1u && (p == WF_IR_ICMP_EQ || p == WF_IR_ICMP_NE))
    {
        const bool eq = a->v[0] == b->v[0];
        const bool apart = (a->v[0] >> 32) != (b->v[0] >> 32) && sym_defined((uint32_t)(a->v[0] >> 32)) && sym_defined((uint32_t)(b->v[0] >> 32)) &&
                           (uint32_t)a->v[0] == 0u && (uint32_t)b->v[0] == 0u;
        known = eq || apart ? (eq == (p == WF_IR_ICMP_EQ) ? 1 : 0) : -1;
    }
    else if ((p == WF_IR_ICMP_EQ || p == WF_IR_ICMP_NE) && ty == WF_IR_TY_PTR &&
             ((b->k == F_SET && b->n == 1u && b->v[0] == 0u && is_nonnull(a)) || (a->k == F_SET && a->n == 1u && a->v[0] == 0u && is_nonnull(b))))
    {
        known = p == WF_IR_ICMP_NE ? 1 : 0;
    }
    else if (bits != 0u && (a->k == F_SET || a->k == F_RANGE || a->k == F_ANY) && (b->k == F_SET || b->k == F_RANGE || b->k == F_ANY))
    {
        uint64_t al, ah, bl, bh;
        int64_t sal, sah, sbl, sbh;
        hull(a, bits, &al, &ah, &sal, &sah);
        hull(b, bits, &bl, &bh, &sbl, &sbh);
        const bool apart = ah < bl || bh < al || sah < sbl || sbh < sal;
        switch (p)
        {
            case WF_IR_ICMP_EQ: known = apart ? 0 : -1; break;
            case WF_IR_ICMP_NE: known = apart ? 1 : -1; break;
            case WF_IR_ICMP_SLT: known = sah < sbl ? 1 : sal >= sbh ? 0 : -1; break;
            case WF_IR_ICMP_SLE: known = sah <= sbl ? 1 : sal > sbh ? 0 : -1; break;
            case WF_IR_ICMP_SGT: known = sal > sbh ? 1 : sah <= sbl ? 0 : -1; break;
            case WF_IR_ICMP_SGE: known = sal >= sbh ? 1 : sah < sbl ? 0 : -1; break;
            case WF_IR_ICMP_ULT: known = ah < bl ? 1 : al >= bh ? 0 : -1; break;
            case WF_IR_ICMP_ULE: known = ah <= bl ? 1 : al > bh ? 0 : -1; break;
            case WF_IR_ICMP_UGT: known = al > bh ? 1 : ah <= bl ? 0 : -1; break;
            default: known = al >= bh ? 1 : ah < bl ? 0 : -1; break;
        }
    }
    return known >= 0 ? set1((uint64_t)known, 1u) : r;
}

static uint64_t fill(uint64_t v)
{
    return v == 0u ? 0u : UINT64_MAX >> __builtin_clzll(v);
}

static Fact do_int(const WfOptInst* in, const Fact* a, const Fact* b, uint32_t bits, uint32_t from)
{
    const uint8_t op = in->op;
    const bool two = b != NULL;
    Fact r = any;
    if (a->k == F_TOP || (two && b->k == F_TOP))
    {
        r = top;
    }
    else if (a->k == F_SET && (!two || b->k == F_SET))
    {
        r = (Fact){ .k = F_SET };
        uint64_t lo = UINT64_MAX, hi = 0u;
        int64_t slo = INT64_MAX, shi = INT64_MIN;
        bool fits = true, ok = true;
        for (uint32_t i = 0u; i < a->n; i += 1u)
        {
            for (uint32_t j = 0u; j < (two ? b->n : 1u); j += 1u)
            {
                uint64_t v = 0u;
                ok = fold(op, bits, from, a->v[i], two ? b->v[j] : 0u, &v) && ok;
                fits = insert(&r, v) && fits;
                lo = v < lo ? v : lo;
                hi = v > hi ? v : hi;
                slo = sx(v, bits) < slo ? sx(v, bits) : slo;
                shi = sx(v, bits) > shi ? sx(v, bits) : shi;
            }
        }
        r = !ok ? any : fits ? r : range(lo, hi, slo, shi, bits);
    }
    else if (bits != 0u && from != 0u && (a->k == F_SET || a->k == F_RANGE || a->k == F_ANY) && (!two || b->k == F_SET || b->k == F_RANGE || b->k == F_ANY))
    {
        uint64_t al, ah, bl = 0u, bh = 0u;
        int64_t sal, sah, sbl = 0, sbh = 0;
        hull(a, from, &al, &ah, &sal, &sah);
        if (two)
        {
            hull(b, from, &bl, &bh, &sbl, &sbh);
        }
        uint64_t ul = 0u, uh = umax(bits);
        int64_t sl = smin(bits), sh = smax(bits);
        const bool nsw = (in->flags & BUSTER_WF_IR_F_NSW) != 0u;
        __int128 x, y;
        switch (op)
        {
            case WF_IR_OP_ADD:
            case WF_IR_OP_SUB:
                x = op == WF_IR_OP_ADD ? (__int128)al + bl : (__int128)al - bh;
                y = op == WF_IR_OP_ADD ? (__int128)ah + bh : (__int128)ah - bl;
                if (x >= 0 && y <= (__int128)umax(bits))
                {
                    ul = (uint64_t)x;
                    uh = (uint64_t)y;
                }
                x = op == WF_IR_OP_ADD ? (__int128)sal + sbl : (__int128)sal - sbh;
                y = op == WF_IR_OP_ADD ? (__int128)sah + sbh : (__int128)sah - sbl;
                if (nsw || (x >= smin(bits) && y <= smax(bits)))
                {
                    sl = x < smin(bits) ? smin(bits) : x > smax(bits) ? smax(bits) : (int64_t)x;
                    sh = y > smax(bits) ? smax(bits) : y < smin(bits) ? smin(bits) : (int64_t)y;
                }
                break;
            case WF_IR_OP_MUL:
                if ((unsigned __int128)ah * bh <= umax(bits))
                {
                    ul = al * bl;
                    uh = ah * bh;
                }
                break;
            case WF_IR_OP_AND: uh = ah < bh ? ah : bh; break;
            case WF_IR_OP_OR:
                ul = al > bl ? al : bl;
                uh = fill(ah | bh);
                break;
            case WF_IR_OP_XOR: uh = fill(ah | bh); break;
            case WF_IR_OP_SHL:
                if (bh < bits && (unsigned __int128)ah << bh <= umax(bits))
                {
                    ul = al << bl;
                    uh = ah << bh;
                }
                break;
            case WF_IR_OP_LSHR:
                if (bh < bits)
                {
                    ul = al >> bh;
                    uh = ah >> bl;
                }
                break;
            case WF_IR_OP_ASHR:
                if (bh < bits && bl == bh)
                {
                    sl = sal >> bl;
                    sh = sah >> bl;
                }
                break;
            case WF_IR_OP_UDIV:
                if (bl != 0u)
                {
                    ul = al / bh;
                    uh = ah / bl;
                }
                break;
            case WF_IR_OP_SDIV:
                if (sal >= 0 && sbl > 0)
                {
                    sl = sal / sbh;
                    sh = sah / sbl;
                }
                break;
            case WF_IR_OP_UREM:
                if (bl != 0u)
                {
                    uh = ah < bh - 1u ? ah : bh - 1u;
                }
                break;
            case WF_IR_OP_SREM:
                if (sbl > 0)
                {
                    sl = sal >= 0 ? 0 : -(sbh - 1);
                    sh = sbh - 1;
                }
                break;
            case WF_IR_OP_ZEXT:
                ul = al;
                uh = ah;
                break;
            case WF_IR_OP_SEXT:
                sl = sal;
                sh = sah;
                break;
            case WF_IR_OP_TRUNC:
                if (ah <= umax(bits))
                {
                    ul = al;
                    uh = ah;
                }
                if (sal >= smin(bits) && sah <= smax(bits))
                {
                    sl = sal;
                    sh = sah;
                }
                break;
            default: break;
        }
        r = range(ul, uh, sl, sh, bits);
    }
    return r;
}

// ---------------------------------------------------------------------------
// Functions
// ---------------------------------------------------------------------------

typedef struct Func Func;
struct Func
{
    WfOptFunc s;        // in SSA form, without homes
    uint32_t src_rows;
    uint8_t* added;     // rows that the SSA form has and the IR hasn't
    uint32_t* rpo;
    uint32_t rpo_count;
    uint64_t* weight;   // of each block
    uint32_t* bb_of;
    uint32_t* object;   // the ALLOCA that a value is an address in, or NONE
    int64_t* at;        // where in it, INT64_MIN if that isn't known
    uint8_t* small;     // for an ALLOCA: what #6315 takes apart
    uint8_t* used;      // rows that have an effect or are needed for one, whatever runs: the back end drops the others
    uint32_t* copied;   // for an ALLOCA: 1 + the parameter that its only write copies into it
    bool live;          // it has code
    bool taken;         // something but a call has its address
    bool kept;
    bool inner;         // every call of it is in the unit
    bool reached;       // by FIX
    uint32_t sites;
    uint32_t p0;        // its parameters' place in the tables
    Fact ret[2];        // by bound
    Fact retp[2];
};

enum
{
    VIS = 0,
    FIX = 1,
};

static Func* F;
static uint32_t fcount;
static uint32_t* fn_of_sym;
static Fact* P[2];           // by bound: what a parameter is
static uint32_t pcount;
typedef struct Pieces Pieces;
struct Pieces
{
    Fact w8[8];
    Fact w4[16];
};
static Pieces* PP[2];
static uint32_t* fc_same;    // whether a parameter is the same floating constant everywhere: 0 unseen, 1 yes, 2 no
static uint64_t* fc_val;

static void* grab(size_t n, size_t e)
{
    void* const p = calloc(n + 1u, e);
    if (p == NULL)
    {
        fprintf(stderr, "out of memory\n");
        exit(2);
    }
    return p;
}

static void* copy_of(const void* from, size_t n, size_t e)
{
    void* const p = grab(n, e);
    if (n != 0u)
    {
        memcpy(p, from, n * e);
    }
    return p;
}

static const char* sym_name(uint32_t s)
{
    return wf_opt_mod_sym_name(M, s);
}

static bool is_call(uint8_t op)
{
    return op == WF_IR_OP_CALL || op == WF_IR_OP_CALL_IND || op == WF_IR_OP_CALL_HELPER;
}

// The operands of row I that are values: up to three in OPS, or a list.
static uint32_t operands(const WfOptFunc* f, uint32_t i, uint32_t ops[3], const uint32_t** list, uint32_t* extra)
{
    const WfOptInst* const in = &f->insts[i];
    uint32_t n = 0u;
    *list = ops;
    *extra = NONE;
    if (is_call(in->op))
    {
        *list = f->call_args + wf_ir_aux_lo(f->aux[i].imm_u64);
        n = wf_ir_aux_hi(f->aux[i].imm_u64);
        *extra = in->op == WF_IR_OP_CALL_IND ? in->op0 : NONE;
    }
    else if (in->op == WF_IR_OP_PHI)
    {
        *list = f->phi_args + wf_ir_aux_lo(f->aux[i].imm_u64);
        n = wf_ir_aux_hi(f->aux[i].imm_u64);
    }
    else
    {
        n = in->op == WF_IR_OP_PHI2 ? 2u : in->op == WF_IR_OP_RET || in->op == WF_IR_OP_ALLOCA || in->op == WF_IR_OP_INDIRECT_BR ? 1u : wf_ir_op_operand_count_tbl[in->op];
        ops[0] = in->op0;
        ops[1] = in->op1;
        ops[2] = in->op2;
    }
    return n;
}

static bool const_row(const WfOptFunc* f, uint32_t v, int64_t* c)
{
    const bool r = v < f->inst_count && f->insts[v].op == WF_IR_OP_ICONST && bits_of(f->insts[v].ty) != 0u;
    *c = r ? sx(f->aux[v].imm_u64 & umax(bits_of(f->insts[v].ty)), bits_of(f->insts[v].ty)) : 0;
    return r;
}

static uint64_t access_bytes(const WfOptFunc* f, uint32_t i)
{
    const WfOptInst* const in = &f->insts[i];
    int64_t c = 0;
    uint64_t s = 0u;
    switch (in->op)
    {
        case WF_IR_OP_LOAD: s = wf_ir_type_bytes(in->ty); break;
        case WF_IR_OP_STORE: s = in->op1 < f->inst_count ? wf_ir_type_bytes(f->insts[in->op1].ty) : 0u; break;
        case WF_IR_OP_AGG_LOAD:
        case WF_IR_OP_AGG_STORE: s = wf_ir_aux_lo(f->aux[i].imm_u64); break;
        case WF_IR_OP_MEMCPY:
        case WF_IR_OP_MEMMOVE:
        case WF_IR_OP_MEMSET: s = const_row(f, in->op2, &c) && c > 0 ? (uint64_t)c : 0u; break;
        default: break;
    }
    return s;
}

static bool reads_at(uint8_t op)
{
    return op == WF_IR_OP_LOAD || op == WF_IR_OP_AGG_LOAD;
}

static bool writes_at(uint8_t op)
{
    return op == WF_IR_OP_STORE || op == WF_IR_OP_AGG_STORE || op == WF_IR_OP_MEMCPY || op == WF_IR_OP_MEMMOVE || op == WF_IR_OP_MEMSET;
}

// Which of FN's objects #6315 takes apart: at most 64 bytes, and every use of the address is a whole access at a known place.
static void find_objects(Func* fn)
{
    const WfOptFunc* const f = &fn->s;
    const uint32_t n = f->inst_count;
    fn->object = (uint32_t*)grab(n, sizeof(uint32_t));
    fn->at = (int64_t*)grab(n, sizeof(int64_t));
    fn->small = (uint8_t*)grab(n, 1u);
    fn->copied = (uint32_t*)grab(n, sizeof(uint32_t));
    uint8_t* const writes = (uint8_t*)grab(n, 1u);
    for (uint32_t i = 0u; i < n; i += 1u)
    {
        const WfOptInst* const in = &f->insts[i];
        int64_t c = 0;
        fn->object[i] = NONE;
        if (in->op == WF_IR_OP_ALLOCA)
        {
            fn->object[i] = i;
            fn->small[i] = in->op0 >= n && wf_ir_aux_lo(f->aux[i].imm_u64) <= 64u ? 1u : 0u;
        }
        else if (in->op == WF_IR_OP_PTRADD && in->op0 < i && fn->object[in->op0] != NONE)
        {
            fn->object[i] = fn->object[in->op0];
            fn->at[i] = const_row(f, in->op1, &c) && fn->at[in->op0] != INT64_MIN ? fn->at[in->op0] + c : INT64_MIN;
        }
    }
    for (uint32_t i = 0u; i < n; i += 1u)
    {
        const WfOptInst* const in = &f->insts[i];
        uint32_t ops[3];
        const uint32_t* list;
        uint32_t extra;
        const uint32_t cnt = operands(f, i, ops, &list, &extra);
        const bool plain = (in->flags & BUSTER_WF_IR_F_VOLATILE) == 0u;
        const uint64_t bytes = access_bytes(f, i);
        for (uint32_t k = 0u; k <= cnt; k += 1u)
        {
            const uint32_t v = k < cnt ? list[k] : extra;
            const uint32_t o = v < n ? fn->object[v] : NONE;
            if (o != NONE)
            {
                const bool address = (k == 0u && (reads_at(in->op) || writes_at(in->op))) || (k == 1u && (in->op == WF_IR_OP_MEMCPY || in->op == WF_IR_OP_MEMMOVE));
                const bool inside = plain && bytes != 0u && fn->at[v] >= 0 && (uint64_t)fn->at[v] + bytes <= wf_ir_aux_lo(f->aux[o].imm_u64);
                const bool fine = (address && inside) || (in->op == WF_IR_OP_PTRADD && k == 0u);
                fn->small[o] = fine ? fn->small[o] : 0u;
                if (k == 0u && writes_at(in->op))
                {
                    writes[o] = writes[o] < 2u ? writes[o] + 1u : 2u;
                    const uint32_t from = in->op1;
                    if (in->op == WF_IR_OP_AGG_STORE && fn->at[v] == 0 && from < n && f->insts[from].op == WF_IR_OP_PARAM && fn->bb_of[i] == 0u)
                    {
                        fn->copied[o] = 1u + wf_ir_aux_lo(f->aux[from].imm_u64);
                    }
                }
            }
        }
    }
    for (uint32_t i = 0u; i < n; i += 1u)
    {
        fn->copied[i] = fn->small[i] != 0u && writes[i] == 1u ? fn->copied[i] : 0u;
    }
    free(writes);
}

static void prepare(Func* fn, const WfOptFunc* src, WfOptIrArena* arena)
{
    WfOptFunc s;
    arena->used = 0u;
    if (!wf_opt_homes_to_ssa(arena, src, &s))
    {
        fprintf(stderr, "no SSA form for %s\n", sym_name(src->sym_id));
        exit(2);
    }
    fn->s = s;
    fn->src_rows = src->inst_count;
    fn->s.insts = (WfOptInst*)copy_of(s.insts, s.inst_count, sizeof(WfOptInst));
    fn->s.aux = (WfOptInstAux*)copy_of(s.aux, s.inst_count, sizeof(WfOptInstAux));
    fn->s.blocks = (WfOptBlock*)copy_of(s.blocks, s.block_count, sizeof(WfOptBlock));
    fn->s.phi_args = (uint32_t*)copy_of(s.phi_args, s.phi_arg_count, sizeof(uint32_t));
    fn->s.call_args = (uint32_t*)copy_of(s.call_args, s.call_arg_count, sizeof(uint32_t));
    const uint32_t nb = s.block_count;
    const uint32_t n = s.inst_count;
    fn->added = (uint8_t*)grab(n, 1u);
    fn->bb_of = (uint32_t*)grab(n, sizeof(uint32_t));
    for (uint32_t b = 0u; b < nb; b += 1u)
    {
        const WfOptBlock* const from = &src->blocks[b];
        const WfOptBlock* const to = &s.blocks[b];
        for (uint32_t k = 0u; k < to->inst_count; k += 1u)
        {
            fn->bb_of[to->inst_off + k] = b;
            fn->added[to->inst_off + k] = k >= from->phi_count && k < to->phi_count ? 1u : 0u;
        }
        uint32_t undefs = to->inst_count - from->inst_count - (to->phi_count - from->phi_count);
        for (uint32_t k = to->phi_count; k < to->inst_count && undefs != 0u; k += 1u)
        {
            if (s.insts[to->inst_off + k].op == WF_IR_OP_UNDEF)
            {
                fn->added[to->inst_off + k] = 1u;
                undefs -= 1u;
            }
        }
    }
    uint32_t* const num = (uint32_t*)grab(nb, sizeof(uint32_t));
    uint32_t* const depth = (uint32_t*)grab(nb, sizeof(uint32_t));
    uint32_t* const order = (uint32_t*)grab(nb, sizeof(uint32_t));
    fn->rpo = (uint32_t*)grab(nb, sizeof(uint32_t));
    fn->weight = (uint64_t*)grab(nb, sizeof(uint64_t));
    arena->used = 0u;
    for (uint32_t b = 0u; b < nb; b += 1u)
    {
        num[b] = UINT32_MAX;
    }
    bool ok = wf_b2_compute_rpo(arena, src, order, num, &fn->rpo_count);
    memcpy(fn->rpo, order, (size_t)nb * sizeof(uint32_t));
    if (ok && (src->flags & BUSTER_WF_IR_FN_ACYCLIC) == 0u)
    {
        ok = wf_b2_compute_exact_loop_depth(arena, src, order, num, fn->rpo_count, depth, NULL, NULL);
    }
    if (!ok)
    {
        fprintf(stderr, "no loop depth for %s\n", sym_name(src->sym_id));
        exit(2);
    }
    for (uint32_t b = 0u; b < nb; b += 1u)
    {
        // WEIGHT_CAP: the deepest loop that still counts ten times the one around it, to see how much the weights decide.
        fn->weight[b] = wf_b2_loop_weight(depth[b] < weight_cap ? depth[b] : weight_cap);
    }
    free(num);
    free(depth);
    free(order);
    find_objects(fn);
}

// ---------------------------------------------------------------------------
// The evaluation of one function
// ---------------------------------------------------------------------------

typedef struct Eval Eval;
struct Eval
{
    Fact* val;
    uint8_t* moves;
    uint8_t* runs;  // by block
    uint8_t* edge;  // by place in the function's table of predecessors
    uint8_t* needed;
    uint32_t* todo;
    uint32_t cap;
    uint32_t bcap;
    uint32_t ecap;
};

static void reserve(Eval* e, const WfOptFunc* f)
{
    if (f->inst_count + 1u > e->cap)
    {
        e->cap = f->inst_count * 2u + 64u;
        free(e->val);
        free(e->moves);
        free(e->needed);
        free(e->todo);
        e->val = (Fact*)grab(e->cap, sizeof(Fact));
        e->moves = (uint8_t*)grab(e->cap, 1u);
        e->needed = (uint8_t*)grab(e->cap, 1u);
        e->todo = (uint32_t*)grab(e->cap, sizeof(uint32_t));
    }
    if (f->block_count + 1u > e->bcap)
    {
        e->bcap = f->block_count * 2u + 64u;
        free(e->runs);
        e->runs = (uint8_t*)grab(e->bcap, 1u);
    }
    if (f->pred_count + 1u > e->ecap)
    {
        e->ecap = f->pred_count * 2u + 64u;
        free(e->edge);
        e->edge = (uint8_t*)grab(e->ecap, 1u);
    }
}

static Fact allowed(const Fact* f, uint32_t mask)
{
    return f->k == F_TOP || (category(f) & mask) != 0u ? *f : any;
}

static Fact value(const Eval* e, const WfOptFunc* f, uint32_t v)
{
    return v < f->inst_count ? e->val[v] : any;
}

// What the field of SIZE bytes at OFF of aggregate V is, as row LIMIT sees it: #6315 makes a value of it. NONE's fact is any.
static bool traced; // whether the last call of piece found where the field comes from
static Fact piece(const Func* fn, const Eval* e, uint32_t v, int64_t off, uint32_t size, const Pieces* mine, uint32_t mask)
{
    const WfOptFunc* const f = &fn->s;
    Fact r = any;
    traced = false;
    bool more = true;
    uint32_t steps = 0u;
    while (more && steps < 16u)
    {
        more = false;
        steps += 1u;
        const uint8_t op = v < f->inst_count ? f->insts[v].op : WF_IR_OP_INVALID;
        uint32_t o = NONE;
        int64_t at = 0;
        uint32_t row = v;
        uint32_t param = 0u;
        if (op == WF_IR_OP_PARAM)
        {
            param = 1u + wf_ir_aux_lo(f->aux[v].imm_u64);
            at = off;
        }
        else if (op == WF_IR_OP_AGG_LOAD && f->insts[v].op0 < f->inst_count && fn->object[f->insts[v].op0] != NONE)
        {
            o = fn->object[f->insts[v].op0];
            at = fn->at[f->insts[v].op0] == INT64_MIN ? INT64_MIN : fn->at[f->insts[v].op0] + off;
            param = fn->copied[o];
        }
        if (param != 0u && at >= 0 && at < 64)
        {
            const Fact p = mine == NULL ? any : size == 8u && at % 8 == 0 ? mine[param - 1u].w8[at / 8] : size == 4u && at % 4 == 0 ? mine[param - 1u].w4[at / 4] : any;
            r = p.k == F_TOP ? any : allowed(&p, mask);
            traced = r.k != F_ANY;
        }
        else if (o != NONE && fn->small[o] != 0u && at >= 0)
        {
            // Backwards in the block to the write that has the field.
            const uint32_t first = f->blocks[fn->bb_of[row]].inst_off;
            bool found = false;
            for (uint32_t i = row; i > first && !found; i -= 1u)
            {
                const WfOptInst* const in = &f->insts[i - 1u];
                if (writes_at(in->op) && in->op0 < f->inst_count && fn->object[in->op0] == o)
                {
                    const int64_t to = fn->at[in->op0];
                    const int64_t end = to + (int64_t)access_bytes(f, i - 1u);
                    const bool covers = to <= at && at + (int64_t)size <= end;
                    if (covers && in->op == WF_IR_OP_STORE && to == at && end == at + (int64_t)size)
                    {
                        r = value(e, f, in->op1);
                        found = true;
                        traced = true;
                    }
                    else if (covers && in->op == WF_IR_OP_AGG_STORE)
                    {
                        v = in->op1;
                        off = at - to;
                        more = true;
                        found = true;
                    }
                    else if (covers && in->op == WF_IR_OP_MEMSET)
                    {
                        const Fact with = value(e, f, in->op1);
                        r = with.k == F_SET && with.n == 1u && with.v[0] == 0u ? set1(0u, size * 8u) : any;
                        found = true;
                    }
                    else
                    {
                        found = to < at + (int64_t)size && at < end;
                    }
                }
            }
        }
    }
    return r;
}

// Evaluates FN with ARGS for its parameters, of which only what MASK has counts. RETS: what the unit's functions return.
static void evaluate(const Func* fn, Eval* e, const Fact* args, const Pieces* pieces, uint32_t mask, uint32_t bound, bool rets)
{
    const WfOptFunc* const f = &fn->s;
    reserve(e, f);
    memset(e->val, 0, (size_t)f->inst_count * sizeof(Fact));
    memset(e->moves, 0, f->inst_count);
    memset(e->runs, 0, f->block_count);
    memset(e->edge, 0, f->pred_count + 1u);
    e->runs[0] = 1u;
    bool changed = true;
    uint32_t rounds = 0u;
    while (changed)
    {
        changed = false;
        rounds += 1u;
        if (rounds > 1000u)
        {
            fprintf(stderr, "no end in %s\n", sym_name(f->sym_id));
            exit(2);
        }
        for (uint32_t o = 0u; o < fn->rpo_count; o += 1u)
        {
            const uint32_t b = fn->rpo[o];
            const WfOptBlock* const block = &f->blocks[b];
            const uint32_t end = block->inst_off + block->inst_count;
            for (uint32_t i = block->inst_off; i < end && e->runs[b] != 0u; i += 1u)
            {
                const WfOptInst* const in = &f->insts[i];
                const uint64_t imm = f->aux[i].imm_u64;
                const uint32_t bits = bits_of(in->ty);
                const Fact x = value(e, f, in->op0);
                const Fact y = value(e, f, in->op1);
                Fact r = any;
                switch (in->op)
                {
                    case WF_IR_OP_ICONST: r = bits != 0u ? set1(imm, bits) : any; break;
                    case WF_IR_OP_SYMADDR:
                        r = (Fact){ .k = F_SYMS, .n = 1u };
                        r.v[0] = (uint64_t)wf_ir_aux_lo(imm) << 32 | wf_ir_aux_hi(imm);
                        break;
                    case WF_IR_OP_ALLOCA:
                    case WF_IR_OP_BLOCKADDR: r = nonnull; break;
                    case WF_IR_OP_PARAM:
                    {
                        const uint32_t p = wf_ir_aux_lo(imm);
                        r = args != NULL && p < f->param_count ? allowed(&args[p], mask) : any;
                        r = r.k == F_ANY && (mask & C_ALLNN) != 0u && in->ty == WF_IR_TY_PTR ? nonnull : r;
                        break;
                    }
                    case WF_IR_OP_PHI2:
                    case WF_IR_OP_PHI:
                    {
                        const uint32_t cnt = in->op == WF_IR_OP_PHI2 ? 2u : wf_ir_aux_hi(imm);
                        r = top;
                        for (uint32_t k = 0u; k < cnt; k += 1u)
                        {
                            const Fact a = value(e, f, in->op == WF_IR_OP_PHI2 ? (k == 0u ? in->op0 : in->op1) : f->phi_args[wf_ir_aux_lo(imm) + k]);
                            r = e->edge[block->pred_off + k] != 0u ? meet(&r, &a, in->ty) : r;
                        }
                        break;
                    }
                    case WF_IR_OP_ADD:
                    case WF_IR_OP_SUB:
                    case WF_IR_OP_MUL:
                    case WF_IR_OP_SDIV:
                    case WF_IR_OP_UDIV:
                    case WF_IR_OP_SREM:
                    case WF_IR_OP_UREM:
                    case WF_IR_OP_AND:
                    case WF_IR_OP_OR:
                    case WF_IR_OP_XOR:
                    case WF_IR_OP_SHL:
                    case WF_IR_OP_LSHR:
                    case WF_IR_OP_ASHR: r = bits != 0u ? do_int(in, &x, &y, bits, bits) : any; break;
                    case WF_IR_OP_NEG:
                    case WF_IR_OP_NOT:
                    case WF_IR_OP_TRUNC:
                    case WF_IR_OP_ZEXT:
                    case WF_IR_OP_SEXT:
                        r = bits != 0u && in->op0 < f->inst_count && bits_of(f->insts[in->op0].ty) != 0u ? do_int(in, &x, NULL, bits, bits_of(f->insts[in->op0].ty)) : any;
                        break;
                    case WF_IR_OP_ICMP:
                        r = x.k == F_TOP || y.k == F_TOP ? top : in->op0 < f->inst_count ? do_icmp((uint8_t)imm, &x, &y, f->insts[in->op0].ty) : any;
                        break;
                    case WF_IR_OP_SELECT:
                    {
                        const Fact z = value(e, f, in->op2);
                        r = x.k == F_TOP ? top : x.k == F_SET && x.n == 1u ? (x.v[0] != 0u ? y : z) : meet(&y, &z, in->ty);
                        break;
                    }
                    case WF_IR_OP_BITCAST:
                    case WF_IR_OP_INTTOPTR:
                        r = bits != 0u && in->op0 < f->inst_count && bits_of(f->insts[in->op0].ty) == bits ? x : any;
                        r = r.k == F_RANGE && in->ty == WF_IR_TY_PTR ? (r.v[0] != 0u ? nonnull : any) : r;
                        break;
                    case WF_IR_OP_PTRTOINT: r = bits == 64u && (x.k == F_SET || x.k == F_TOP) ? x : any; break;
                    case WF_IR_OP_PTRADD:
                        if (x.k == F_TOP || y.k == F_TOP)
                        {
                            r = top;
                        }
                        else if (x.k == F_SET && y.k == F_SET && x.n == 1u && y.n == 1u)
                        {
                            r = set1(x.v[0] + y.v[0], 64u);
                        }
                        else if (x.k == F_SYMS && x.n == 1u && y.k == F_SET && y.n == 1u && (int64_t)(int32_t)y.v[0] == (int64_t)y.v[0])
                        {
                            r = x;
                            r.v[0] = (x.v[0] & ~(uint64_t)UINT32_MAX) | (uint32_t)((uint32_t)x.v[0] + (uint32_t)y.v[0]);
                        }
                        else
                        {
                            r = x.k != F_SET && is_nonnull(&x) ? nonnull : any;
                        }
                        break;
                    case WF_IR_OP_LOAD:
                    {
                        const uint32_t from = in->op0 < f->inst_count ? fn->object[in->op0] : NONE;
                        const int64_t at = from != NONE ? fn->at[in->op0] : INT64_MIN;
                        if ((mask & C_PIECES) != 0u && pieces != NULL && from != NONE && fn->copied[from] != 0u && at >= 0 && at < 64 && bits != 0u)
                        {
                            const Pieces* const p = &pieces[fn->copied[from] - 1u];
                            const Fact w = bits == 64u && at % 8 == 0 ? p->w8[at / 8] : bits == 32u && at % 4 == 0 ? p->w4[at / 4] : any;
                            r = w.k == F_TOP ? any : allowed(&w, mask); // a field that no call shows is unknown
                        }
                        break;
                    }
                    case WF_IR_OP_CALL:
                    {
                        const uint32_t s = f->aux[i].alias_id;
                        const uint32_t g = rets && s < M->sym_count ? fn_of_sym[s] : NONE;
                        r = g != NONE && in->ty == F[g].s.ret_ty && bits != 0u ? F[g].ret[bound] : any;
                        break;
                    }
                    default: break;
                }
                Fact* const was = &e->val[i];
                r = meet(was, &r, in->ty);
                if (!same(was, &r))
                {
                    if (r.k == F_RANGE && was->k == F_RANGE && e->moves[i] >= 4u)
                    {
                        // A bound that keeps moving goes to its end.
                        r = range(r.v[0] != was->v[0] ? 0u : r.v[0], r.v[1] != was->v[1] ? umax(bits) : r.v[1], r.v[2] != was->v[2] ? smin(bits) : (int64_t)r.v[2],
                                  r.v[3] != was->v[3] ? smax(bits) : (int64_t)r.v[3], bits);
                    }
                    e->moves[i] = e->moves[i] < 200u ? e->moves[i] + 1u : 200u;
                    r = e->moves[i] >= 100u ? any : r;
                    *was = r;
                    changed = true;
                }
            }
            if (e->runs[b] != 0u)
            {
                const WfOptInst* const in = &f->insts[end - 1u];
                const Fact c = in->op == WF_IR_OP_COND_BR || in->op == WF_IR_OP_BR_TABLE ? value(e, f, in->op0) : any;
                for (uint32_t s = 0u; s < block->succ_count; s += 1u)
                {
                    uint32_t ord = NONE;
                    const uint32_t to = wf_opt_term_succ_at(f, b, s, &ord);
                    bool goes = c.k != F_TOP;
                    if (goes && in->op == WF_IR_OP_COND_BR && c.k == F_SET && c.n == 1u)
                    {
                        goes = (c.v[0] != 0u) == (s == 0u);
                    }
                    else if (goes && in->op == WF_IR_OP_BR_TABLE && (c.k == F_SET || c.k == F_RANGE))
                    {
                        const uint32_t cb = bits_of(f->insts[in->op0].ty);
                        const WfOptSwitchCase* const cases = f->switch_cases + wf_ir_aux_lo(f->aux[end - 1u].imm_u64);
                        const uint32_t cnt = wf_ir_aux_hi(f->aux[end - 1u].imm_u64);
                        uint64_t ul, uh;
                        int64_t sl, sh;
                        hull(&c, cb, &ul, &uh, &sl, &sh);
                        if (s != 0u)
                        {
                            const uint64_t v = (uint64_t)cases[s - 1u].value & umax(cb);
                            goes = v >= ul && v <= uh && sx(v, cb) >= sl && sx(v, cb) <= sh;
                            bool in_set = c.k != F_SET;
                            for (uint32_t k = 0u; k < c.n && c.k == F_SET; k += 1u)
                            {
                                in_set = in_set || c.v[k] == v;
                            }
                            goes = goes && in_set;
                        }
                        else if (c.k == F_SET)
                        {
                            goes = false;
                            for (uint32_t k = 0u; k < c.n; k += 1u)
                            {
                                bool has = false;
                                for (uint32_t j = 0u; j < cnt; j += 1u)
                                {
                                    has = has || ((uint64_t)cases[j].value & umax(cb)) == c.v[k];
                                }
                                goes = goes || !has;
                            }
                        }
                    }
                    if (goes && to < f->block_count && ord != NONE && e->edge[f->blocks[to].pred_off + ord] == 0u)
                    {
                        e->edge[f->blocks[to].pred_off + ord] = 1u;
                        e->runs[to] = 1u;
                        changed = true;
                    }
                }
            }
        }
    }
}

// Whether the terminator of block B has one way: it is a jump then.
static bool decided(const Func* fn, const Eval* e, uint32_t b)
{
    const WfOptFunc* const f = &fn->s;
    const WfOptBlock* const block = &f->blocks[b];
    const WfOptInst* const in = &f->insts[block->inst_off + block->inst_count - 1u];
    const Fact c = in->op == WF_IR_OP_COND_BR || in->op == WF_IR_OP_BR_TABLE ? value(e, f, in->op0) : any;
    return c.k == F_SET && c.n == 1u;
}

// Marks the rows that are needed: what has an effect in a block that runs, and what that needs. A known value isn't needed.
static void need(const Func* fn, Eval* e)
{
    const WfOptFunc* const f = &fn->s;
    uint32_t top_of = 0u;
    memset(e->needed, 0, f->inst_count);
    for (uint32_t b = 0u; b < f->block_count; b += 1u)
    {
        const WfOptBlock* const block = &f->blocks[b];
        for (uint32_t i = block->inst_off; i < block->inst_off + block->inst_count && e->runs[b] != 0u; i += 1u)
        {
            const WfOptInst* const in = &f->insts[i];
            const uint32_t tr = wf_ir_op_traits[in->op];
            const bool effect = (tr & (WF_IR_TR_WRITES_MEMORY | WF_IR_TR_BARRIER | WF_IR_TR_TERMINATOR | WF_IR_TR_NONLEAF_CALL)) != 0u || (in->flags & BUSTER_WF_IR_F_VOLATILE) != 0u;
            if (effect && !((in->op == WF_IR_OP_COND_BR || in->op == WF_IR_OP_BR_TABLE) && decided(fn, e, b)))
            {
                e->needed[i] = 1u;
                e->todo[top_of] = i;
                top_of += 1u;
            }
        }
    }
    while (top_of != 0u)
    {
        top_of -= 1u;
        const uint32_t i = e->todo[top_of];
        uint32_t ops[3];
        const uint32_t* list;
        uint32_t extra;
        const uint32_t cnt = operands(f, i, ops, &list, &extra);
        const bool phi = f->insts[i].op == WF_IR_OP_PHI || f->insts[i].op == WF_IR_OP_PHI2;
        for (uint32_t k = 0u; k <= cnt; k += 1u)
        {
            const uint32_t v = k < cnt ? list[k] : extra;
            const bool comes = !phi || (k < cnt && e->edge[f->blocks[fn->bb_of[i]].pred_off + k] != 0u);
            if (v < f->inst_count && comes && e->needed[v] == 0u)
            {
                const uint8_t op = f->insts[v].op;
                const bool own = op == WF_IR_OP_ICONST || op == WF_IR_OP_SYMADDR;
                if (own || !one(&e->val[v]))
                {
                    e->needed[v] = 1u;
                    e->todo[top_of] = v;
                    top_of += 1u;
                }
            }
        }
    }
}

static Eval E, B;

// Notes which rows of FN are used if every block runs and no value is known.
static void note_used(Func* fn)
{
    const WfOptFunc* const f = &fn->s;
    reserve(&E, f);
    for (uint32_t i = 0u; i < f->inst_count; i += 1u)
    {
        E.val[i] = any;
    }
    memset(E.runs, 1, f->block_count);
    memset(E.edge, 1, f->pred_count + 1u);
    need(fn, &E);
    fn->used = (uint8_t*)copy_of(E.needed, f->inst_count, 1u);
}

// ---------------------------------------------------------------------------
// What the calls pass
// ---------------------------------------------------------------------------

// What the rows of value V show without looking at the function: a constant, an address, a conversion.
static Fact shown(const Func* fn, uint32_t v)
{
    const WfOptFunc* const f = &fn->s;
    Fact r = any;
    uint32_t chain[8];
    uint32_t len = 0u;
    while (v < f->inst_count && len < 8u &&
           (f->insts[v].op == WF_IR_OP_INTTOPTR || f->insts[v].op == WF_IR_OP_BITCAST || f->insts[v].op == WF_IR_OP_TRUNC || f->insts[v].op == WF_IR_OP_ZEXT ||
            f->insts[v].op == WF_IR_OP_SEXT || (f->insts[v].op == WF_IR_OP_PTRADD && f->insts[v].op1 < f->inst_count && f->insts[f->insts[v].op1].op == WF_IR_OP_ICONST)))
    {
        chain[len] = v;
        len += 1u;
        v = f->insts[v].op0;
    }
    if (v < f->inst_count)
    {
        const WfOptInst* const in = &f->insts[v];
        const uint32_t bits = bits_of(in->ty);
        if (in->op == WF_IR_OP_ICONST && bits != 0u)
        {
            r = set1(f->aux[v].imm_u64, bits);
        }
        else if (in->op == WF_IR_OP_SYMADDR)
        {
            r = (Fact){ .k = F_SYMS, .n = 1u };
            r.v[0] = (uint64_t)wf_ir_aux_lo(f->aux[v].imm_u64) << 32 | wf_ir_aux_hi(f->aux[v].imm_u64);
        }
        else if (in->op == WF_IR_OP_ALLOCA)
        {
            r = nonnull;
        }
        uint8_t ty = in->ty;
        while (len != 0u)
        {
            len -= 1u;
            const WfOptInst* const c = &f->insts[chain[len]];
            const uint32_t cb = bits_of(c->ty);
            if (c->op == WF_IR_OP_PTRADD)
            {
                const uint64_t by = f->aux[c->op1].imm_u64;
                if (r.k == F_SYMS && (int64_t)(int32_t)by == (int64_t)by)
                {
                    r.v[0] = (r.v[0] & ~(uint64_t)UINT32_MAX) | (uint32_t)((uint32_t)r.v[0] + (uint32_t)by);
                }
                else
                {
                    r = r.k == F_NONNULL || r.k == F_SYMS ? nonnull : any;
                }
            }
            else if (c->op == WF_IR_OP_INTTOPTR || c->op == WF_IR_OP_BITCAST)
            {
                r = r.k == F_SET && cb == bits_of(ty) ? r : r.k == F_NONNULL || r.k == F_SYMS ? r : any;
            }
            else
            {
                r = cb != 0u && bits_of(ty) != 0u && r.k != F_SYMS && r.k != F_NONNULL ? do_int(c, &r, NULL, cb, bits_of(ty)) : any;
            }
            ty = c->ty;
        }
    }
    return r;
}

static void enqueue(uint32_t* queue, uint8_t* in, uint32_t* n, uint32_t f)
{
    if (in[f] == 0u)
    {
        in[f] = 1u;
        queue[*n] = f;
        *n += 1u;
    }
}

// Meets what function G's call at row I passes into its parameters' facts of BOUND. Returns whether one fell.
static bool pass(const Func* fn, uint32_t i, uint32_t g, uint32_t bound, const Pieces* mine)
{
    const WfOptFunc* const f = &fn->s;
    const Func* const to = &F[g];
    const uint32_t off = wf_ir_aux_lo(f->aux[i].imm_u64);
    const uint32_t cnt = wf_ir_aux_hi(f->aux[i].imm_u64);
    bool fell = false;
    for (uint32_t p = 0u; p < to->s.param_count; p += 1u)
    {
        const uint8_t ty = M->param_tys[to->s.param_off + p];
        const uint32_t v = p < cnt ? f->call_args[off + p] : NONE;
        const bool fits = v < f->inst_count && f->insts[v].ty == ty && cnt == to->s.param_count;
        const Fact now = !fits ? any : bound == VIS ? shown(fn, v) : value(&E, f, v);
        Fact* const was = &P[bound][to->p0 + p];
        const Fact r = meet(was, &now, ty);
        if (!same(was, &r))
        {
            // A range that a recursion moves would go on for long.
            *was = was->k == F_RANGE && r.k == F_RANGE ? any : r;
            fell = true;
        }
        if (bound == VIS && fits)
        {
            const bool fc = f->insts[v].op == WF_IR_OP_FCONST && ty != WF_IR_TY_F80 && ty < WF_IR_TY_V128;
            const uint64_t bitsv = f->aux[v].imm_u64;
            uint32_t* const s = &fc_same[to->p0 + p];
            *s = !fc || *s == 2u || (*s == 1u && fc_val[to->p0 + p] != bitsv) ? 2u : 1u;
            fc_val[to->p0 + p] = bitsv;
        }
        const uint32_t bytes = M->param_agg_sizes[to->s.param_off + p];
        for (uint32_t w = 0u; w < 24u && ty == WF_IR_TY_AGG && bytes <= 64u; w += 1u)
        {
            const uint32_t size = w < 8u ? 8u : 4u;
            const uint32_t at = w < 8u ? w * 8u : (w - 8u) * 4u;
            if (at + size <= bytes)
            {
                Fact* const pw = w < 8u ? &PP[bound][to->p0 + p].w8[w] : &PP[bound][to->p0 + p].w4[w - 8u];
                const uint8_t wty = size == 8u ? WF_IR_TY_I64 : WF_IR_TY_I32;
                Fact field = fits ? piece(fn, &E, v, (int64_t)at, size, mine, UINT32_MAX) : any;
                // FIELDS=ceiling: a field that can't be traced is taken to agree with those that can.
                field = field_ceiling && fits && !traced ? top : field;
                // A field may be a pointer or an integer: only an address says which.
                const Fact rw = meet(pw, &field, field.k == F_SYMS || field.k == F_NONNULL || pw->k == F_SYMS || pw->k == F_NONNULL ? WF_IR_TY_PTR : wty);
                if (!same(pw, &rw))
                {
                    *pw = pw->k == F_RANGE && rw.k == F_RANGE ? any : rw;
                    fell = fell || bound == FIX;
                }
            }
        }
    }
    return fell;
}

// The facts of both bounds.
static void solve(void)
{
    uint32_t* const queue = (uint32_t*)grab(fcount * 2u, sizeof(uint32_t));
    uint8_t* const in = (uint8_t*)grab(fcount, 1u);
    // Who calls whom, for the results.
    uint32_t* const first = (uint32_t*)grab(fcount + 1u, sizeof(uint32_t));
    uint32_t total = 0u;
    for (uint32_t pass_no = 0u; pass_no < 1u; pass_no += 1u)
    {
        for (uint32_t c = 0u; c < fcount; c += 1u)
        {
            for (uint32_t i = 0u; i < F[c].s.inst_count && F[c].live; i += 1u)
            {
                const uint32_t g = F[c].s.insts[i].op == WF_IR_OP_CALL ? fn_of_sym[F[c].s.aux[i].alias_id] : NONE;
                if (g != NONE)
                {
                    first[g + 1u] += 1u;
                    total += 1u;
                }
            }
        }
    }
    for (uint32_t g = 0u; g < fcount; g += 1u)
    {
        first[g + 1u] += first[g];
    }
    uint32_t* const callers = (uint32_t*)grab(total, sizeof(uint32_t));
    uint32_t* const fillp = (uint32_t*)copy_of(first, fcount + 1u, sizeof(uint32_t));
    for (uint32_t c = 0u; c < fcount; c += 1u)
    {
        for (uint32_t i = 0u; i < F[c].s.inst_count && F[c].live; i += 1u)
        {
            const uint32_t g = F[c].s.insts[i].op == WF_IR_OP_CALL ? fn_of_sym[F[c].s.aux[i].alias_id] : NONE;
            if (g != NONE)
            {
                callers[fillp[g]] = c;
                fillp[g] += 1u;
            }
        }
    }
    // VIS: every call in a function with code, whatever runs.
    for (uint32_t c = 0u; c < fcount; c += 1u)
    {
        if (F[c].live)
        {
            evaluate(&F[c], &E, NULL, NULL, 0u, VIS, false);
            for (uint32_t i = 0u; i < F[c].s.inst_count; i += 1u)
            {
                const uint8_t op = F[c].s.insts[i].op;
                const uint32_t g = op == WF_IR_OP_CALL ? fn_of_sym[F[c].s.aux[i].alias_id] : NONE;
                if (g != NONE && F[g].inner)
                {
                    F[g].sites += 1u;
                    (void)pass(&F[c], i, g, VIS, NULL);
                }
                if (op == WF_IR_OP_RET && F[c].s.insts[i].op0 < F[c].s.inst_count)
                {
                    const Fact now = shown(&F[c], F[c].s.insts[i].op0);
                    F[c].ret[VIS] = meet(&F[c].ret[VIS], &now, F[c].s.ret_ty);
                }
            }
        }
        if (F[c].live && F[c].ret[VIS].k == F_TOP)
        {
            F[c].ret[VIS] = any; // it never returns, or returns nothing
        }
    }
    // FIX.
    uint32_t n = 0u;
    uint32_t rounds = 0u;
    for (uint32_t c = 0u; c < fcount; c += 1u)
    {
        F[c].reached = F[c].live && !F[c].inner;
        if (F[c].reached)
        {
            enqueue(queue, in, &n, c);
        }
    }
    uint32_t head = 0u;
    while (head != n)
    {
        const uint32_t c = queue[head % (fcount * 2u)];
        head += 1u;
        in[c] = 0u;
        rounds += 1u;
        Func* const fn = &F[c];
        const WfOptFunc* const f = &fn->s;
        const Fact* const args = fn->inner ? P[FIX] + fn->p0 : NULL;
        const Pieces* const mine = fn->inner ? PP[FIX] + fn->p0 : NULL;
        evaluate(fn, &E, args, mine, C_CONST | C_FUNC | C_DATA | C_RANGE | C_NONNULL | (getenv("FIX_PIECES") != NULL ? C_PIECES : 0u), FIX, true);
        Fact ret = fn->ret[FIX];
        for (uint32_t b = 0u; b < f->block_count; b += 1u)
        {
            for (uint32_t i = f->blocks[b].inst_off; i < f->blocks[b].inst_off + f->blocks[b].inst_count && E.runs[b] != 0u; i += 1u)
            {
                const uint8_t op = f->insts[i].op;
                const uint32_t g = op == WF_IR_OP_CALL ? fn_of_sym[f->aux[i].alias_id] : NONE;
                if (g != NONE && F[g].inner)
                {
                    const bool fresh = !F[g].reached;
                    F[g].reached = true;
                    if ((pass(fn, i, g, FIX, mine) || fresh) && in[g] == 0u)
                    {
                        in[g] = 1u;
                        queue[n % (fcount * 2u)] = g;
                        n += 1u;
                    }
                }
                if (op == WF_IR_OP_RET && f->insts[i].op0 < f->inst_count)
                {
                    const Fact now = value(&E, f, f->insts[i].op0);
                    ret = meet(&ret, &now, f->ret_ty);
                }
            }
        }
        if (!same(&ret, &fn->ret[FIX]))
        {
            fn->ret[FIX] = fn->ret[FIX].k == F_RANGE && ret.k == F_RANGE ? any : ret;
            for (uint32_t k = first[c]; k < first[c + 1u]; k += 1u)
            {
                const uint32_t w = callers[k];
                if (F[w].reached && in[w] == 0u)
                {
                    in[w] = 1u;
                    queue[n % (fcount * 2u)] = w;
                    n += 1u;
                }
            }
        }
    }
    fprintf(stderr, "  fixed point: %u evaluations of functions\n", rounds);
    free(queue);
    free(in);
    free(first);
    free(callers);
    free(fillp);
}

// ---------------------------------------------------------------------------
// Counts
// ---------------------------------------------------------------------------

typedef struct Pair Pair;
struct Pair
{
    uint64_t n;
    uint64_t w;
};

static void add(Pair* p, uint64_t w)
{
    p->n += 1u;
    p->w += w;
}

typedef struct Worth Worth;
struct Worth
{
    Pair gone;
    Pair dead;     // in blocks that nothing reaches then
    Pair known;    // folded: a value or a branch
    Pair unused;
    Pair branches;
    Pair memory;
    Pair calls;
    Pair structs;  // on objects that #6315 takes apart
    Pair direct;   // calls through a pointer that become direct
    Pair direct_small; // to a function of the unit with at most 56 rows
    Pair single;   // rows gone in functions with one call
    uint64_t functions;
};

typedef struct Part Part;
struct Part
{
    const char* name;
    uint32_t mask;
    bool rets;
    bool only_ret;
};

static const Part parts[] = {
    { "constants", C_CONST, false, false },
    { "callbacks", C_FUNC, false, false },
    { "addresses of data", C_DATA, false, false },
    { "small ranges", C_RANGE, false, false },
    { "non-null", C_NONNULL, false, false },
    { "returned facts", 0u, true, true },
    { "all together", C_CONST | C_FUNC | C_DATA | C_RANGE | C_NONNULL, true, false },
    { "all, and fields of structures passed", C_CONST | C_FUNC | C_DATA | C_RANGE | C_NONNULL | C_PIECES, true, false },
    { "ceiling: no pointer parameter is null", C_ALLNN, false, false },
};
#define PARTS (sizeof(parts) / sizeof(parts[0]))

static bool listing;

static const char* type_name(uint8_t ty)
{
    static const char* const names[] = { "void", "i1", "i8", "i16", "i32", "i64", "i128", "ptr", "f32", "f64", "f80", "v128", "v256", "v512", "k8", "k16", "k32", "k64", "agg" };
    return ty < WF_IR_TY_COUNT ? names[ty] : "?";
}

static const char* fact_text(const Fact* f, uint8_t ty, char* out, size_t cap)
{
    const uint32_t bits = bits_of(ty) != 0u ? bits_of(ty) : 64u;
    size_t at = 0u;
    out[0] = '\0';
    switch (f->k)
    {
        case F_TOP: snprintf(out, cap, "never"); break;
        case F_SET:
            for (uint32_t i = 0u; i < f->n && at < cap; i += 1u)
            {
                at += (size_t)snprintf(out + at, cap - at, "%s%lld", i != 0u ? "|" : "", (long long)sx(f->v[i], bits));
            }
            break;
        case F_SYMS:
            for (uint32_t i = 0u; i < f->n && at < cap; i += 1u)
            {
                at += (size_t)snprintf(out + at, cap - at, "%s&%s%+d", i != 0u ? "|" : "", sym_name((uint32_t)(f->v[i] >> 32)), (int)(int32_t)(uint32_t)f->v[i]);
            }
            break;
        case F_RANGE: snprintf(out, cap, "u%llu..%llu,s%lld..%lld", (unsigned long long)f->v[0], (unsigned long long)f->v[1], (long long)f->v[2], (long long)f->v[3]); break;
        case F_NONNULL: snprintf(out, cap, "nonnull"); break;
        default: snprintf(out, cap, "?"); break;
    }
    return out;
}

// What FN gains by PART with the facts of BOUND, over its evaluation without them, which is in B.
static void worth(const Func* fn, const Part* part, uint32_t bound, Worth* to)
{
    const WfOptFunc* const f = &fn->s;
    const Fact* const args = fn->inner ? P[bound] + fn->p0 : NULL;
    const Pieces* const pieces = fn->inner ? PP[bound] + fn->p0 : NULL;
    if (bound == VIS || fn->reached)
    {
        evaluate(fn, &E, args, pieces, part->mask, bound, part->rets);
        need(fn, &E);
    }
    // A function that no call reaches belongs to no part: only what they do together shows it.
    const bool never = bound == FIX && !fn->reached && part->rets && !part->only_ret;
    const bool skip = bound == FIX && !fn->reached && !never;
    const uint64_t before = to->gone.n;
    for (uint32_t b = 0u; b < f->block_count && !skip; b += 1u)
    {
        const uint64_t w = fn->weight[b];
        const uint32_t end = f->blocks[b].inst_off + f->blocks[b].inst_count;
        for (uint32_t i = f->blocks[b].inst_off; i < end && B.runs[b] != 0u; i += 1u)
        {
            const WfOptInst* const in = &f->insts[i];
            if (B.needed[i] != 0u && fn->added[i] == 0u && (never || E.needed[i] == 0u))
            {
                const bool off = never || E.runs[b] == 0u;
                const bool branch = in->op == WF_IR_OP_COND_BR || in->op == WF_IR_OP_BR_TABLE;
                add(&to->gone, w);
                add(off ? &to->dead : branch || one(&E.val[i]) ? &to->known : &to->unused, w);
                if (branch)
                {
                    add(&to->branches, w);
                }
                if (reads_at(in->op) || writes_at(in->op))
                {
                    add(&to->memory, w);
                }
                if (is_call(in->op))
                {
                    add(&to->calls, w);
                }
                const uint32_t o = fn->object[i] != NONE ? fn->object[i] : (reads_at(in->op) || writes_at(in->op)) && in->op0 < f->inst_count ? fn->object[in->op0] : NONE;
                if (o != NONE && fn->small[o] != 0u)
                {
                    add(&to->structs, w);
                }
                if (fn->inner && fn->sites == 1u)
                {
                    add(&to->single, w);
                }
            }
            else if (in->op == WF_IR_OP_CALL_IND && !never && E.runs[b] != 0u && in->op0 < f->inst_count && one(&E.val[in->op0]) && !one(&B.val[in->op0]))
            {
                const uint32_t g = E.val[in->op0].k == F_SYMS ? fn_of_sym[E.val[in->op0].v[0] >> 32] : NONE;
                add(&to->direct, w);
                if (g != NONE && F[g].src_rows <= 56u)
                {
                    add(&to->direct_small, w);
                }
            }
        }
    }
    to->functions += to->gone.n != before ? 1u : 0u;
}

static uint32_t find_fn(const char* name, size_t len)
{
    uint32_t r = NONE;
    for (uint32_t c = 0u; c < fcount && r == NONE; c += 1u)
    {
        const char* const n = sym_name(F[c].s.sym_id);
        r = strlen(n) == len && memcmp(n, name, len) == 0 ? c : r;
    }
    return r;
}

static void mark(uint32_t* stack, uint32_t* n, uint32_t s)
{
    const uint32_t g = s < M->sym_count ? fn_of_sym[s] : NONE;
    if (g != NONE && !F[g].live)
    {
        F[g].live = true;
        stack[*n] = g;
        *n += 1u;
    }
}

static void unit(const char* name, WfOptModule* mod, const char* keep, const char* emitted, WfOptIrArena* arena)
{
    M = mod;
    fcount = mod->func_count;
    F = (Func*)grab(fcount, sizeof(Func));
    fn_of_sym = (uint32_t*)grab(mod->sym_count, sizeof(uint32_t));
    memset(fn_of_sym, 0xFF, (size_t)mod->sym_count * sizeof(uint32_t));
    pcount = 0u;
    for (uint32_t c = 0u; c < fcount; c += 1u)
    {
        fn_of_sym[mod->funcs[c].sym_id] = c;
        prepare(&F[c], &mod->funcs[c], arena);
        note_used(&F[c]);
        F[c].p0 = pcount;
        pcount += mod->funcs[c].param_count;
    }
    if (keep != NULL)
    {
        FILE* const k = fopen(keep, "r");
        char line[512];
        while (k != NULL && fgets(line, sizeof(line), k) != NULL)
        {
            const uint32_t g = find_fn(line, strcspn(line, "\r\n"));
            if (g != NONE)
            {
                F[g].kept = true;
            }
        }
        if (k != NULL)
        {
            fclose(k);
        }
    }
    // Which functions have code.
    uint32_t* const stack = (uint32_t*)grab(fcount, sizeof(uint32_t));
    uint32_t n = 0u;
    for (uint32_t c = 0u; c < fcount; c += 1u)
    {
        if ((mod->funcs[c].flags & BUSTER_WF_IR_FN_STATIC) == 0u || F[c].kept)
        {
            mark(stack, &n, mod->funcs[c].sym_id);
        }
    }
    for (uint32_t r = 0u; r < mod->reloc_count; r += 1u)
    {
        const uint32_t g = mod->relocs[r].target_sym < mod->sym_count ? fn_of_sym[mod->relocs[r].target_sym] : NONE;
        if (g != NONE)
        {
            F[g].taken = true;
            mark(stack, &n, mod->relocs[r].target_sym);
        }
    }
    while (n != 0u)
    {
        n -= 1u;
        const uint32_t stack_at = stack[n];
        const WfOptFunc* const f = &F[stack_at].s;
        for (uint32_t i = 0u; i < f->inst_count; i += 1u)
        {
            const uint8_t op = f->insts[i].op;
            if (op == WF_IR_OP_CALL)
            {
                mark(stack, &n, f->aux[i].alias_id);
            }
            else if (op == WF_IR_OP_SYMADDR && F[stack_at].used[i] != 0u)
            {
                const uint32_t s = wf_ir_aux_lo(f->aux[i].imm_u64);
                if (s < mod->sym_count && fn_of_sym[s] != NONE)
                {
                    F[fn_of_sym[s]].taken = true;
                    mark(stack, &n, s);
                }
            }
        }
    }
    free(stack);
    for (uint32_t c = 0u; c < fcount; c += 1u)
    {
        F[c].inner = F[c].live && !F[c].taken && !F[c].kept && (F[c].s.flags & (BUSTER_WF_IR_FN_STATIC | BUSTER_WF_IR_FN_VARIADIC)) == BUSTER_WF_IR_FN_STATIC;
    }
    if (emitted != NULL)
    {
        FILE* const o = fopen(emitted, "w");
        for (uint32_t c = 0u; c < fcount && o != NULL; c += 1u)
        {
            if (F[c].live)
            {
                fprintf(o, "%s\n", sym_name(F[c].s.sym_id));
            }
        }
        if (o != NULL)
        {
            fclose(o);
        }
    }
    P[VIS] = (Fact*)grab(pcount, sizeof(Fact));
    P[FIX] = (Fact*)grab(pcount, sizeof(Fact));
    PP[VIS] = (Pieces*)grab(pcount, sizeof(Pieces));
    PP[FIX] = (Pieces*)grab(pcount, sizeof(Pieces));
    fc_same = (uint32_t*)grab(pcount, sizeof(uint32_t));
    fc_val = (uint64_t*)grab(pcount, sizeof(uint64_t));
    solve();

    // 1. Functions and calls.
    uint64_t live_fns = 0u, inner_fns = 0u, taken_fns = 0u, once_fns = 0u, statics = 0u, variadic = 0u;
    Pair all_calls = { 0 }, inner_calls = { 0 }, ind = { 0 }, unit_calls = { 0 }, rows = { 0 }, inner_rows = { 0 }, once_rows = { 0 }, structs = { 0 };
    Worth gains[2][PARTS];
    memset(gains, 0, sizeof(gains));
    Worth* const mine = (Worth*)grab((size_t)fcount * 2u, sizeof(Worth));
    for (uint32_t c = 0u; c < fcount; c += 1u)
    {
        const Func* const fn = &F[c];
        const WfOptFunc* const f = &fn->s;
        if (fn->live)
        {
            evaluate(fn, &B, NULL, NULL, 0u, VIS, false);
            need(fn, &B);
            live_fns += 1u;
            statics += (f->flags & BUSTER_WF_IR_FN_STATIC) != 0u ? 1u : 0u;
            taken_fns += (f->flags & BUSTER_WF_IR_FN_STATIC) != 0u && fn->taken ? 1u : 0u;
            variadic += (f->flags & BUSTER_WF_IR_FN_STATIC) != 0u && !fn->taken && (f->flags & BUSTER_WF_IR_FN_VARIADIC) != 0u ? 1u : 0u;
            inner_fns += fn->inner ? 1u : 0u;
            once_fns += fn->inner && fn->sites == 1u ? 1u : 0u;
            for (uint32_t i = 0u; i < f->inst_count; i += 1u)
            {
                const uint64_t w = fn->weight[fn->bb_of[i]];
                const WfOptInst* const in = &f->insts[i];
                if (B.runs[fn->bb_of[i]] != 0u && B.needed[i] != 0u && fn->added[i] == 0u)
                {
                    add(&rows, w);
                    if (fn->inner)
                    {
                        add(&inner_rows, w);
                    }
                    if (fn->inner && fn->sites == 1u)
                    {
                        add(&once_rows, w);
                    }
                    const uint32_t o = fn->object[i] != NONE ? fn->object[i] : (reads_at(in->op) || writes_at(in->op)) && in->op0 < f->inst_count ? fn->object[in->op0] : NONE;
                    if (o != NONE && fn->small[o] != 0u)
                    {
                        add(&structs, w);
                    }
                    if (is_call(in->op))
                    {
                        add(&all_calls, w);
                        const uint32_t g = in->op == WF_IR_OP_CALL ? fn_of_sym[f->aux[i].alias_id] : NONE;
                        if (g != NONE)
                        {
                            add(&unit_calls, w);
                        }
                        if (g != NONE && F[g].inner)
                        {
                            add(&inner_calls, w);
                        }
                        if (in->op == WF_IR_OP_CALL_IND)
                        {
                            add(&ind, w);
                        }
                    }
                }
            }
            for (uint32_t bound = 0u; bound < 2u; bound += 1u)
            {
                for (uint32_t k = 0u; k < PARTS; k += 1u)
                {
                    worth(fn, &parts[k], bound, &gains[bound][k]);
                    if (parts[k].mask == (C_CONST | C_FUNC | C_DATA | C_RANGE | C_NONNULL))
                    {
                        worth(fn, &parts[k], bound, &mine[c * 2u + bound]);
                    }
                }
            }
        }
    }
    printf("\n## %s\n\n", name);
    printf("| | count | weighted |\n| --- | ---: | ---: |\n");
    printf("| functions with code | %llu | |\n", (unsigned long long)live_fns);
    printf("| static | %llu | |\n", (unsigned long long)statics);
    printf("| address taken | %llu | |\n", (unsigned long long)taken_fns);
    printf("| variadic | %llu | |\n", (unsigned long long)variadic);
    printf("| **inner: all calls in the unit** | %llu | |\n", (unsigned long long)inner_fns);
    printf("| of these, with one call | %llu | |\n", (unsigned long long)once_fns);
#define ROW(label, p) printf("| %s | %llu | %llu |\n", (label), (unsigned long long)(p).n, (unsigned long long)(p).w)
    ROW("rows", rows);
    ROW("rows of inner functions", inner_rows);
    ROW("rows of those with one call", once_rows);
    ROW("rows on objects that #6315 takes apart", structs);
    ROW("calls", all_calls);
    ROW("calls of a function of the unit", unit_calls);
    ROW("calls of an inner function", inner_calls);
    ROW("calls through a pointer", ind);

    // 2. Parameters.
    enum
    {
        K_CONST,
        K_FLOAT,
        K_FUNC,
        K_DATA,
        K_FEW,
        K_RANGE,
        K_FUNCS,
        K_NONNULL,
        K_NOTHING,
        K_AGG,
        K_COUNT,
    };
    static const char* const knames[K_COUNT] = { "the same integer or null", "the same floating constant", "the same function", "the same address of data", "2 to 4 integers", "a range",
                                                 "2 to 4 symbols", "a non-null address", "nothing", "a structure" };
    uint64_t pk[2][2][K_COUNT];
    uint64_t pieces_n[2] = { 0u, 0u };
    uint64_t params = 0u, params_once = 0u;
    Pair unpassed[2] = { { 0 }, { 0 } };
    Pair passed = { 0 };
    memset(pk, 0, sizeof(pk));
    for (uint32_t c = 0u; c < fcount; c += 1u)
    {
        const Func* const fn = &F[c];
        for (uint32_t p = 0u; p < fn->s.param_count && fn->inner; p += 1u)
        {
            const uint8_t ty = M->param_tys[fn->s.param_off + p];
            params += 1u;
            params_once += fn->sites == 1u ? 1u : 0u;
            for (uint32_t bound = 0u; bound < 2u; bound += 1u)
            {
                const Fact* const x = &P[bound][fn->p0 + p];
                const uint32_t cat = category(x);
                const uint32_t kind = ty == WF_IR_TY_AGG              ? K_AGG
                                      : fc_same[fn->p0 + p] == 1u     ? K_FLOAT
                                      : cat == C_CONST                ? K_CONST
                                      : cat == C_FUNC                 ? K_FUNC
                                      : cat == C_DATA                 ? K_DATA
                                      : x->k == F_SET                 ? K_FEW
                                      : x->k == F_RANGE               ? K_RANGE
                                      : x->k == F_SYMS                ? K_FUNCS
                                      : x->k == F_NONNULL             ? K_NONNULL
                                                                      : K_NOTHING;
                pk[bound][fn->sites == 1u ? 1u : 0u][kind] += 1u;
                for (uint32_t w = 0u; w < 24u && ty == WF_IR_TY_AGG; w += 1u)
                {
                    const Fact* const pw = w < 8u ? &PP[bound][fn->p0 + p].w8[w] : &PP[bound][fn->p0 + p].w4[w - 8u];
                    pieces_n[bound] += one(pw) ? 1u : 0u;
                }
            }
        }
    }
    for (uint32_t c = 0u; c < fcount; c += 1u)
    {
        for (uint32_t i = 0u; i < F[c].s.inst_count && F[c].live; i += 1u)
        {
            const uint32_t g = F[c].s.insts[i].op == WF_IR_OP_CALL ? fn_of_sym[F[c].s.aux[i].alias_id] : NONE;
            const uint64_t w = F[c].weight[F[c].bb_of[i]];
            for (uint32_t p = 0u; g != NONE && F[g].inner && p < F[g].s.param_count; p += 1u)
            {
                add(&passed, w);
                for (uint32_t bound = 0u; bound < 2u; bound += 1u)
                {
                    if (one(&P[bound][F[g].p0 + p]))
                    {
                        add(&unpassed[bound], w);
                    }
                }
            }
        }
    }
    printf("\n| parameters of inner functions: %llu, of which %llu in functions with one call | shown, several calls | shown, one call | fixed point, several calls | fixed point, one call |\n| --- | ---: | ---: | ---: | ---: |\n",
           (unsigned long long)params, (unsigned long long)params_once);
    for (uint32_t k = 0u; k < K_COUNT; k += 1u)
    {
        printf("| %s | %llu | %llu | %llu | %llu |\n", knames[k], (unsigned long long)pk[0][0][k], (unsigned long long)pk[0][1][k], (unsigned long long)pk[1][0][k], (unsigned long long)pk[1][1][k]);
    }
    printf("\nFields of passed structures that are the same constant at every call: %llu shown, %llu fixed point.\n", (unsigned long long)pieces_n[0], (unsigned long long)pieces_n[1]);
    printf("Arguments of calls of inner functions: %llu (%llu weighted). Needn't be passed: %llu (%llu) shown, %llu (%llu) fixed point.\n", (unsigned long long)passed.n, (unsigned long long)passed.w,
           (unsigned long long)unpassed[0].n, (unsigned long long)unpassed[0].w, (unsigned long long)unpassed[1].n, (unsigned long long)unpassed[1].w);

    // 3. What the facts are worth.
    printf("\n| part | bound | rows gone | weighted | in dead blocks | folded | unused | branches | memory | calls | on #6315's objects | in functions with one call | functions | pointer calls direct (weighted) | to at most 56 rows |\n");
    printf("| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |\n");
    for (uint32_t k = 0u; k < PARTS; k += 1u)
    {
        for (uint32_t bound = 0u; bound < 2u; bound += 1u)
        {
            const Worth* const g = &gains[bound][k];
            printf("| %s | %s | %llu (%.2f%%) | %.2f%% | %llu | %llu | %llu | %llu | %llu | %llu | %llu (%.2f%% weighted) | %llu | %llu | %llu (%llu) | %llu (%llu) |\n", parts[k].name, bound == VIS ? "shown" : "fixed point",
                   (unsigned long long)g->gone.n, 100.0 * (double)g->gone.n / (double)rows.n, 100.0 * (double)g->gone.w / (double)rows.w, (unsigned long long)g->dead.n, (unsigned long long)g->known.n,
                   (unsigned long long)g->unused.n, (unsigned long long)g->branches.n, (unsigned long long)g->memory.n, (unsigned long long)g->calls.n, (unsigned long long)g->structs.n,
                   100.0 * (double)g->structs.w / (double)rows.w, (unsigned long long)g->single.n, (unsigned long long)g->functions, (unsigned long long)g->direct.n, (unsigned long long)g->direct.w,
                   (unsigned long long)g->direct_small.n, (unsigned long long)g->direct_small.w);
        }
    }
    uint64_t unreached = 0u, unreached_rows = 0u;
    for (uint32_t c = 0u; c < fcount; c += 1u)
    {
        unreached += F[c].live && !F[c].reached ? 1u : 0u;
        unreached_rows += F[c].live && !F[c].reached ? F[c].src_rows : 0u;
    }
    printf("\nFunctions that no call reaches at the fixed point: %llu, with %llu rows.\n", (unsigned long long)unreached, (unsigned long long)unreached_rows);

    // 4. Results.
    uint64_t rk[2][K_COUNT];
    Pair used = { 0 }, compared[2] = { { 0 }, { 0 } };
    memset(rk, 0, sizeof(rk));
    uint64_t returning = 0u;
    for (uint32_t c = 0u; c < fcount; c += 1u)
    {
        if (F[c].live && bits_of(F[c].s.ret_ty) != 0u)
        {
            returning += 1u;
            for (uint32_t bound = 0u; bound < 2u; bound += 1u)
            {
                const Fact* const x = &F[c].ret[bound];
                const uint32_t cat = category(x);
                rk[bound][cat == C_CONST ? K_CONST : cat == C_FUNC ? K_FUNC : cat == C_DATA ? K_DATA : x->k == F_SET ? K_FEW : x->k == F_RANGE ? K_RANGE : x->k == F_SYMS ? K_FUNCS : x->k == F_NONNULL ? K_NONNULL : K_NOTHING] += 1u;
            }
        }
        for (uint32_t i = 0u; i < F[c].s.inst_count && F[c].live; i += 1u)
        {
            const WfOptInst* const in = &F[c].s.insts[i];
            const uint64_t w = F[c].weight[F[c].bb_of[i]];
            if (in->op == WF_IR_OP_ICMP)
            {
                for (uint32_t k = 0u; k < 2u; k += 1u)
                {
                    const uint32_t v = k == 0u ? in->op0 : in->op1;
                    const uint32_t g = v < F[c].s.inst_count && F[c].s.insts[v].op == WF_IR_OP_CALL ? fn_of_sym[F[c].s.aux[v].alias_id] : NONE;
                    if (g != NONE)
                    {
                        add(&used, w);
                        for (uint32_t bound = 0u; bound < 2u; bound += 1u)
                        {
                            if (F[g].ret[bound].k != F_ANY && F[g].ret[bound].k != F_TOP)
                            {
                                add(&compared[bound], w);
                            }
                        }
                    }
                }
            }
        }
    }
    printf("\n| results of the unit's functions: %llu that return an integer or an address | shown | fixed point |\n| --- | ---: | ---: |\n", (unsigned long long)returning);
    for (uint32_t k = 0u; k < K_AGG; k += 1u)
    {
        if (k != K_FLOAT)
        {
            printf("| %s | %llu | %llu |\n", knames[k], (unsigned long long)rk[0][k], (unsigned long long)rk[1][k]);
        }
    }
    printf("\nComparisons of such a call's result: %llu (%llu weighted); something is known of it at %llu (%llu) shown, %llu (%llu) fixed point.\n", (unsigned long long)used.n, (unsigned long long)used.w,
           (unsigned long long)compared[0].n, (unsigned long long)compared[0].w, (unsigned long long)compared[1].n, (unsigned long long)compared[1].w);

    if (listing)
    {
        char a[256], b2[256];
        // For sums over units: PART BOUND rows rows-weighted gone gone-weighted dead folded unused direct direct-weighted single structs
        for (uint32_t k = 0u; k < PARTS * 2u; k += 1u)
        {
            const Worth* const g = &gains[k % 2u][k / 2u];
            fprintf(stderr, "SUM\t%s\t%s\t%s\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\n", name, parts[k / 2u].name, k % 2u == VIS ? "shown" : "fixed point", (unsigned long long)rows.n,
                    (unsigned long long)rows.w, (unsigned long long)g->gone.n, (unsigned long long)g->gone.w, (unsigned long long)g->dead.n, (unsigned long long)g->known.n, (unsigned long long)g->unused.n,
                    (unsigned long long)g->direct.n, (unsigned long long)g->direct.w, (unsigned long long)g->single.n, (unsigned long long)g->structs.n);
        }
        fprintf(stderr, "TOTAL\t%s\tfunctions=%llu\tinner=%llu\tonce=%llu\tparams=%llu\tinner_calls=%llu\tpointer_calls=%llu\tstructs=%llu\tstructsw=%llu\n", name, (unsigned long long)live_fns, (unsigned long long)inner_fns,
                (unsigned long long)once_fns, (unsigned long long)params, (unsigned long long)inner_calls.n, (unsigned long long)ind.n, (unsigned long long)structs.n, (unsigned long long)structs.w);
        for (uint32_t c = 0u; c < fcount; c += 1u)
        {
            const Func* const fn = &F[c];
            if (fn->live)
            {
                const Worth* const v = &mine[c * 2u + VIS];
                const Worth* const x = &mine[c * 2u + FIX];
                fprintf(stderr, "FN\t%s\t%s\t%s\tsites=%u\trows=%u\tgone=%llu/%llu\tweighted=%llu/%llu\tdirect=%llu/%llu\tret=%s/%s\n", name, sym_name(fn->s.sym_id),
                        fn->inner ? "inner" : (fn->s.flags & BUSTER_WF_IR_FN_STATIC) == 0u ? "global" : fn->taken ? "taken" : fn->kept ? "kept" : "variadic", fn->sites, fn->src_rows,
                        (unsigned long long)v->gone.n, (unsigned long long)x->gone.n, (unsigned long long)v->gone.w, (unsigned long long)x->gone.w, (unsigned long long)v->direct.w, (unsigned long long)x->direct.w,
                        fact_text(&fn->ret[VIS], fn->s.ret_ty, a, sizeof(a)), fact_text(&fn->ret[FIX], fn->s.ret_ty, b2, sizeof(b2)));
            }
            for (uint32_t p = 0u; p < fn->s.param_count && fn->inner; p += 1u)
            {
                const uint8_t ty = M->param_tys[fn->s.param_off + p];
                fprintf(stderr, "PARAM\t%s\t%s\t%u\t%s\t%s\t%s\n", name, sym_name(fn->s.sym_id), p, type_name(ty), fact_text(&P[VIS][fn->p0 + p], ty, a, sizeof(a)),
                        fact_text(&P[FIX][fn->p0 + p], ty, b2, sizeof(b2)));
                for (uint32_t w = 0u; w < 24u && ty == WF_IR_TY_AGG; w += 1u)
                {
                    const Fact* const v8 = w < 8u ? &PP[VIS][fn->p0 + p].w8[w] : &PP[VIS][fn->p0 + p].w4[w - 8u];
                    const Fact* const x8 = w < 8u ? &PP[FIX][fn->p0 + p].w8[w] : &PP[FIX][fn->p0 + p].w4[w - 8u];
                    if (one(v8) || one(x8))
                    {
                        fprintf(stderr, "FIELD\t%s\t%s\t%u\t+%u:%u\t%s\t%s\n", name, sym_name(fn->s.sym_id), p, w < 8u ? w * 8u : (w - 8u) * 4u, w < 8u ? 8u : 4u,
                                fact_text(v8, w < 8u ? WF_IR_TY_I64 : WF_IR_TY_I32, a, sizeof(a)), fact_text(x8, w < 8u ? WF_IR_TY_I64 : WF_IR_TY_I32, b2, sizeof(b2)));
                    }
                }
            }
        }
    }
}

int main(int argc, char** argv)
{
    const char* keep = NULL;
    const char* emitted = NULL;
    const char* const cap = getenv("WEIGHT_CAP");
    int rc = 0;
    field_ceiling = getenv("FIELDS") != NULL;
    weight_cap = cap != NULL ? (uint32_t)atoi(cap) : weight_cap;
    WfOptIrArena arena;
    if (!wf_opt_ir_arena_init(&arena, UINT64_C(4) << 30))
    {
        return 2;
    }
    for (int a = 1; a < argc && rc == 0; a += 1)
    {
        if (strcmp(argv[a], "--keep") == 0 && a + 1 < argc)
        {
            a += 1;
            keep = argv[a];
        }
        else if (strcmp(argv[a], "--emitted") == 0 && a + 1 < argc)
        {
            a += 1;
            emitted = argv[a];
        }
        else if (strcmp(argv[a], "--list") == 0)
        {
            listing = true;
        }
        else
        {
            char name[128];
            const char* const eq = strchr(argv[a], '=');
            snprintf(name, sizeof(name), "%.*s", eq != NULL ? (int)(eq - argv[a]) : 0, argv[a]);
            FILE* const f = fopen(eq != NULL ? eq + 1 : argv[a], "rb");
            WfOptModule mod;
            char why[160] = "can't read the file";
            uint8_t* buf = NULL;
            long size = 0;
            bool ok = f != NULL && fseek(f, 0, SEEK_END) == 0 && (size = ftell(f)) > 0 && fseek(f, 0, SEEK_SET) == 0;
            buf = ok ? (uint8_t*)malloc((size_t)size) : NULL;
            ok = buf != NULL && fread(buf, 1u, (size_t)size, f) == (size_t)size;
            ok = ok && wf_opt_mod_init_ex(&mod, UINT64_C(1) << 30, 65536u, 16384u, 262144u, 16u << 20, 64u << 20, 262144u) && wf_opt_load_bin(buf, (size_t)size, &mod, why, sizeof(why));
            if (!ok)
            {
                fprintf(stderr, "%s: %s\n", argv[a], why);
                rc = 1;
            }
            else
            {
                unit(name, &mod, keep, emitted, &arena);
            }
            if (f != NULL)
            {
                fclose(f);
            }
        }
    }
    return rc;
}
