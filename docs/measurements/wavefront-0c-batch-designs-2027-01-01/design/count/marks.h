// The marks that the stream reads: what declarations, labels, cases and lists drop, and where they separate. 64 tokens at once: each region
// runs by a carry from its first token to its end. A statement with a rare token (see `rare`) goes through the plain walk, p0_walk.
#pragma once
enum { M_ID = 1, M_SEMI = 2, M_COMMA = 4, M_COLON = 8, M_LB = 16, M_RB = 32, M_ASG = 64, M_STAR = 128 };
enum { N_TY = 1, N_TAG = 2, N_GOTO = 4, N_CASE = 8, N_DFLT = 16, N_RARE = 32, N_SEP = 64, N_V = 128 };
enum { O_DA = 1, O_CTRL = 2, O_LP = 4, O_RP = 8, O_LBK = 16, O_STR = 32, O_FOR = 64, O_QUES = 128 };
enum { X_NOD = 1, X_END = 2, X_LB = 4, X_RB = 8, X_COLON = 16, X_STR = 32, X_SEMI = 64, X_CON = 128 }; // of the next token
static uint8_t tmM[128] T64, tmN[128] T64, tmO[128] T64, tmX[128] T64;
static uint64_t vdrop[MAXN / 64 + 4], vsep[MAXN / 64 + 4], vopen[MAXN / 64 + 4], vclose[MAXN / 64 + 4], vval[MAXN / 64 + 4], rngb[MAXN / 64 + 4], rareb[MAXN / 64 + 4], stb[MAXN / 64 + 4], vfree[MAXN / 64 + 4], listb[MAXN / 64 + 4], szb[MAXN / 64 + 4], conb[MAXN / 64 + 4];
static uint64_t n_rare, n_list;
#ifdef CAUSES
static Pc csec[5]; static Pc secp; static uint64_t n_ids, n_cast, n_tn;
#define SEC(i) { const Pc now_ = pc_now(); pc_add(&csec[i], secp, now_); secp = now_; }
#else
#define SEC(i)
#endif
#ifdef CAUSES
static uint32_t ccn[65536], cct[65536];
#endif
static void mtables(void)
{
    tmM[1] = M_ID; tmM[22] = M_SEMI; tmM[23] = M_COMMA; tmM[24] = M_COLON; tmM[18] = M_LB; tmM[19] = M_RB; tmM[32] = M_ASG; tmM[58] = M_STAR;
    for (int i = 0; i < 128; i += 1) { tmN[i] = (uint8_t)((ty_of_kind[i] ? N_TY : 0) | (i >= 72 && i <= 74 ? N_TAG : 0) | (i >= 112 ? N_V : 0)); tmX[i] = i == 26 || i == 27 || (i >= 32 && i <= 42) || i == 16 ? X_NOD : 0; }
    tmN[94] = N_GOTO; tmN[91] = N_CASE; tmN[92] = N_DFLT; tmN[22] = tmN[18] = tmN[19] = tmN[84] = tmN[87] = N_SEP;
    static const uint8_t r[] = { 75, 98, 103, 105, 109, 110, 111 }; for (uint32_t i = 0; i < sizeof r; i += 1) tmN[r[i]] = N_RARE;
    tmO[26] = tmO[27] = O_DA; tmO[83] = tmO[85] = tmO[90] = O_CTRL; tmO[86] = O_CTRL | O_FOR; tmO[16] = O_LP; tmO[17] = O_RP; tmO[20] = O_LBK; tmO[3] = O_STR; tmO[25] = O_QUES;
    tmX[22] |= X_END; tmX[23] |= X_END; tmX[32] |= X_END; tmX[20] |= X_END; tmX[18] = X_LB; tmX[19] = X_RB; tmX[24] = X_COLON; tmX[3] = X_STR; tmX[22] |= X_SEMI; tmX[101] = tmX[113] = tmX[116] = X_CON; tmN[101] = tmN[113] = tmN[116] = 0;
}
#define TT(v, x) ((uint64_t)_mm512_test_epi8_mask(v, _mm512_set1_epi8((char)(x))))
#define AFTER(x, c) (((x) << 1) | (c))
// A list in braces from its `{` at o: an initializer or a compound literal. Commas at its depth separate, a designator and its `=` are dropped, and so are inner
// braces, unless they belong to a compound literal. Returns the token behind it.
static inline uint32_t pm_list(const uint8_t* restrict k, const uint8_t* restrict pd, uint32_t o, uint32_t n)
{
#define KEQ(v, x) ((uint64_t)_mm512_cmpeq_epi8_mask(v, _mm512_set1_epi8(x)))
    const __m512i dv = _mm512_set1_epi8((char)pd[o]);
    const uint64_t o1 = 1ull << (o & 63); const bool empty = k[o + 1] == 19;
    uint64_t lit = empty ? 0 : 1, c_li = 0, c_rp = 0, first = o1, r = ~((o1 << 1) - 1); uint32_t depth = 1, end = 0, b = o & ~63u; unsigned char ad = 0;
    do
    {
        const uint32_t w = b >> 6; unsigned long long s;
        const __m512i kv = _mm512_loadu_si512(k + b), kn = _mm512_loadu_si512(k + b + 1);
        const uint64_t eq = _mm512_cmpeq_epi8_mask(_mm512_loadu_si512(pd + b), dv), lb = KEQ(kv, 18), rb = KEQ(kv, 19), rp = KEQ(kv, 17), al = AFTER(rp, c_rp), na = ~KEQ(kv, 32);
        uint64_t op = empty ? 0 : first, cl = 0, dr = empty ? first : 0;
        for (uint64_t br = (lb | rb) & r; br != 0; br &= br - 1)
        {
            const uint64_t x = br & (0 - br), isl = 0 - (uint64_t)((lb & x) != 0), l = 0 - (uint64_t)((isl != 0 ? (al & x) != 0 : lit & 1));
            op |= x & isl & l; cl |= x & ~isl & l; dr |= x & ~l;
            lit = isl != 0 ? lit << 1 | (l & 1) : lit >> 1; depth += isl != 0 ? 1 : ~0u;
            if (depth == 0) { end = b + (uint32_t)_tzcnt_u64(x) + 1; r &= x | (x - 1); break; }
        }
        const uint64_t com = KEQ(kv, 23) & eq & r, tr = com & KEQ(kn, 19), sep = com & ~tr, li = sep | (lb & r) | first;
        ad = _addcarry_u64(ad, na, (KEQ(kv, 26) | KEQ(kv, 20)) & AFTER(li, c_li) & r, &s);
        const uint64_t desr = ((na & ~s) | (~na & s)) & r, all = r | first;
        vdrop[w] = (vdrop[w] & ~all) | dr | tr | desr; vsep[w] = (vsep[w] & ~all) | (sep & ~desr); vopen[w] = (vopen[w] & ~all) | op; vclose[w] = (vclose[w] & ~all) | cl; stb[w] &= ~all;
        c_li = li >> 63; c_rp = rp >> 63; first = 0; r = ~0ull; b += 64;
    } while (end == 0 && b < n);
    return end != 0 ? end : n;
}
static __attribute__((noinline)) void pm_marks(const uint8_t* restrict k, const uint8_t* restrict td, const uint8_t* restrict pd, uint32_t n)
{
    const __m512i ma = _mm512_load_si512(tmM), mb = _mm512_load_si512(tmM + 64), na = _mm512_load_si512(tmN), nb = _mm512_load_si512(tmN + 64), oa = _mm512_load_si512(tmO), ob = _mm512_load_si512(tmO + 64), xa = _mm512_load_si512(tmX), xb = _mm512_load_si512(tmX + 64);
#ifdef CAUSES
    secp = pc_now();
#endif
    uint64_t c_da = 0, c_tag = 0, c_run = 0, c_lp = 0, c_ctrl = 0, c_for = 0, c_fl = 0, c_st = 1, c_lab = 0, c_pst = 0, c_gt = 0, c_df = 0, c_tg2 = 0, c_cl = 0, open0 = 0, openctl = 0, any = 0, anyl = 0, c_con = 0, anyc = 0;
    unsigned char ar = 0, af = 0, ab = 0, ap = 0, ac = 0, at_ = 0;
    for (uint32_t b = 0; b < n; b += 64)
    {
        const __m512i kraw = _mm512_loadu_si512(k + b), kn = _mm512_loadu_si512(k + b + 1), tdv = _mm512_loadu_si512(td + b), pdv = _mm512_loadu_si512(pd + b);
        const uint64_t hi = _mm512_movepi8_mask(kraw), hn = _mm512_movepi8_mask(kn);
        const __m512i kv = _mm512_maskz_mov_epi8(~hi, kraw), m = _mm512_permutex2var_epi8(ma, kv, mb), q = _mm512_permutex2var_epi8(na, kv, nb), o = _mm512_permutex2var_epi8(oa, kv, ob), x = _mm512_maskz_permutex2var_epi8(~hn, xa, kn, xb);
        const uint64_t id = TT(m, M_ID), semi = TT(m, M_SEMI), comma = TT(m, M_COMMA), colon = TT(m, M_COLON), lb = TT(m, M_LB), rb = TT(m, M_RB), asg = TT(m, M_ASG), star = TT(m, M_STAR);
        const uint64_t tyk = TT(q, N_TY), tag = TT(q, N_TAG), gt = TT(q, N_GOTO), cs = TT(q, N_CASE), df = TT(q, N_DFLT), rk = TT(q, N_RARE), sp = TT(q, N_SEP), vk = TT(q, N_V);
        const uint64_t da = TT(o, O_DA), ctrl = TT(o, O_CTRL), lp = TT(o, O_LP), rp = TT(o, O_RP), lbk = TT(o, O_LBK), str = TT(o, O_STR), fo = TT(o, O_FOR), ques = TT(o, O_QUES);
        const uint64_t xnod = TT(x, X_NOD), xend = TT(x, X_END), xlb = TT(x, X_LB), xrb = TT(x, X_RB), xcol = TT(x, X_COLON), xstr = TT(x, X_STR), cons = AFTER(TT(x, X_CON), c_con);
        const uint64_t tdm = _mm512_test_epi8_mask(tdv, tdv), pd0 = _mm512_testn_epi8_mask(pdv, pdv), pd1 = _mm512_cmpeq_epi8_mask(pdv, _mm512_set1_epi8(1));
        const uint64_t tid = id & AFTER(tag, c_tag), ty = tyk | tid | (tdm & ~(id & AFTER(da, c_da))), run = ty | star;
        unsigned long long s;
        // the `)` of a control head, as in the stream
        const uint64_t ctl = lp & AFTER(ctrl, c_ctrl), fl = lp & AFTER(fo, c_for), lp0 = lp & pd1, rp0 = rp & pd0, flags = (_pext_u64(ctl, lp0) << open0) | openctl, ctr = _pdep_u64(flags, rp0), nrp = (uint64_t)_mm_popcnt_u64(rp0);
        open0 += (uint64_t)_mm_popcnt_u64(lp0) - nrp; openctl = (flags >> (nrp & 63)) & open0;
        // case runs to its colon
        ac = _addcarry_u64(ac, ~colon, cs, &s); const uint64_t ccol = colon & s, incase = ~colon & ~s, dcol = colon & AFTER(df, c_df);
        const uint64_t ends = (sp & pd0) | ctr | ccol | dcol | fl, st0 = AFTER(ends, c_st), lab = id & st0 & xcol, lcol = AFTER(lab, c_lab), st = st0 | (lcol << 1);
        // a declaration runs from its type to the semicolon; in the head of a for its own depth is 1
        const uint64_t at = ty & st & ~(tdm & xnod), atf = at & AFTER(fl, c_fl);
        ar = _addcarry_u64(ar, ~semi, at, &s); const uint64_t reg = ~semi & ~s;
        af = _addcarry_u64(af, ~semi, atf, &s); const uint64_t regf = ~semi & ~s, base = (pd0 & ~regf) | (pd1 & regf);
        const uint64_t lend = ~(semi | (rb & TT(x, X_SEMI))), sepc = comma & reg & base;
        ab = _addcarry_u64(ab, lend, lb & reg, &s); const uint64_t sepd = sepc & ~(lend & ~s);
        // a declarator runs to its `=`, comma or semicolon; its name stays
        const uint64_t prun = reg & ~(asg | sepd), pst = (at | AFTER(sepd, c_pst)) & prun;
        ap = _addcarry_u64(ap, prun, pst, &s); const uint64_t part = prun & ~s, name = id & part & ~ty & xend;
        // types in parentheses: what stands behind them
        at_ = _addcarry_u64(at_, run, ty & ~AFTER(run, c_run) & AFTER(lp, c_lp), &s); const uint64_t tend = s & ~run;
        // a list begins behind `=` or behind a type in parentheses
        const uint64_t bl = xlb & (asg | (tend & rp)), list = AFTER(bl, c_cl), ext = KEQ(kraw, 104), szo = KEQ(kraw, 93);
        const uint64_t con = (cons | (lp & xlb)) & ~part; // a construct that is one value: only it is walked
        const uint64_t rare = rk | (cons & part) | (lb & (AFTER(tag, c_tag) | AFTER(tid, c_tg2))) | (lp & part) | (ext & (reg | st)) | (star & AFTER(gt, c_gt)) | (ques & incase) | (tend & (lp | lbk));
        vdrop[b >> 6] = (part & ~name) | (asg & reg & xlb) | lab | lcol | (id & AFTER(gt, c_gt)) | dcol; vfree[b >> 6] = (str & xstr) | ext; listb[b >> 6] = list; szb[b >> 6] = szo; anyl |= list; conb[b >> 6] = con; anyc |= con; c_con = TT(x, X_CON) >> 63;
#ifdef CAUSES
        { const uint64_t lv = _bzhi_u64(~0ull, n - b < 64 ? n - b : 64); n_ids += (uint64_t)_mm_popcnt_u64(id & lv); n_cast += (uint64_t)_mm_popcnt_u64(tend & rp & lv); n_tn += (uint64_t)_mm_popcnt_u64(tdm & lv); }
#endif
        vsep[b >> 6] = sepc | ccol; vopen[b >> 6] = 0; vclose[b >> 6] = 0; vval[b >> 6] = hi | vk; rareb[b >> 6] = rare; stb[b >> 6] = st; rngb[b >> 6] = 0; any |= rare;
        c_da = da >> 63; c_tag = tag >> 63; c_run = run >> 63; c_lp = lp >> 63; c_ctrl = ctrl >> 63; c_for = fo >> 63; c_fl = fl >> 63; c_st = (ends >> 63) | (lcol >> 63); c_lab = lab >> 63; c_pst = sepd >> 63; c_gt = gt >> 63; c_df = df >> 63; c_tg2 = tid >> 63; c_cl = bl >> 63;
    }
    SEC(0)
    for (uint32_t b = 0; b <= (n >> 6) + 1; b += 8) { const __m512i z = _mm512_setzero_si512(); _mm512_storeu_si512(sepb + b, z); _mm512_storeu_si512(dropb + b, z); _mm512_storeu_si512(openb + b, z); _mm512_storeu_si512(closeb + b, z); _mm512_storeu_si512(valb + b, z); _mm512_storeu_si512(badb + b, z); }
    const P0 P = { k, td, n };
    if (anyl != 0)
    {
        uint32_t behind = 0;
        for (uint32_t w = 0; w <= (n - 1) >> 6; w += 1)
            for (uint64_t r = listb[w]; r != 0; r &= r - 1) { const uint32_t o = w << 6 | (uint32_t)_tzcnt_u64(r); if (o >= behind && o < n) { behind = pm_list(k, pd, o, n); n_list += 1; lsto[nlst] = o; lste[nlst++] = behind; } }
    }
    SEC(1)
    for (uint32_t w = 0; w <= (n - 1) >> 6; w += 1)
        for (uint64_t r = szb[w]; r != 0; r &= r - 1)
        {
            // sizeof with a value: a constant, and its operand is dropped; the `)` has the depth of the sizeof itself
            const uint32_t i = w << 6 | (uint32_t)_tzcnt_u64(r); if (i >= n || (k[i + 1] == 16 && p0_type(&P, i + 2))) continue;
            const uint64_t e = KEQ(_mm512_loadu_si512(k + i + 2), 17) & _mm512_cmpeq_epi8_mask(_mm512_loadu_si512(pd + i + 2), _mm512_set1_epi8((char)pd[i])); const uint32_t l = (uint32_t)_tzcnt_u64(e) + 2, g = k[i + l + 1];
            if (__builtin_expect(k[i + 1] != 16 || l > 50 || g == 16 || g == 20 || g == 26 || g == 27 || g == 18, 0)) { p0_expr(&P, i); continue; }
            uint64_t d; uint8_t* const at = (uint8_t*)dropb + ((i + 1) >> 3); memcpy(&d, at, 8); d |= _bzhi_u64(~0ull, l) << ((i + 1) & 7); memcpy(at, &d, 8); SETB(valb, i);
        }
    SEC(2)
#define RANGE(a, z) for (uint32_t e_ = a; e_ < z;) { const uint32_t l_ = 64 - (e_ & 63) < z - e_ ? 64 - (e_ & 63) : z - e_; rngb[e_ >> 6] |= _bzhi_u64(~0ull, l_) << (e_ & 63); e_ += l_; }
    if (anyc != 0)
    {
        uint32_t behind = 0;
        for (uint32_t w = 0; w <= (n - 1) >> 6; w += 1)
            for (uint64_t r = conb[w]; r != 0; r &= r - 1) { const uint32_t i = w << 6 | (uint32_t)_tzcnt_u64(r); if (i < behind || i >= n) continue; behind = p0_expr(&P, i); RANGE(i, behind) }
    }
    if (any != 0)
    {
        uint32_t done = 0;
        for (uint32_t w = 0; w <= (n - 1) >> 6; w += 1)
            for (uint64_t r = rareb[w]; r != 0; r &= r - 1)
            {
                const uint32_t i = w << 6 | (uint32_t)_tzcnt_u64(r); if (i < done || i >= n) continue;
                uint32_t v = w; uint64_t g = stb[v] & _bzhi_u64(~0ull, (i & 63) + 1); while (g == 0 && v != 0) { v -= 1; g = stb[v]; }
                uint32_t a = g != 0 ? v << 6 | (63 - (uint32_t)_lzcnt_u64(g)) : 0; a = a < done ? done : a;
                done = p0_walk(&P, a, i); n_rare += 1;
#ifdef CAUSES
                { const uint32_t key = (i != 0 ? k[i - 1] : 0) << 8 | k[i]; ccn[key] += 1; cct[key] += done - a; }
#endif
                RANGE(a, done)
            }
    }
    SEC(3)
#define MERGE(to, from) _mm512_storeu_si512(to + b, _mm512_ternarylogic_epi64(_mm512_loadu_si512(to + b), _mm512_loadu_si512(from + b), rg, 0xf4))
    for (uint32_t b = 0; b <= (n - 1) >> 6; b += 8) { const __m512i rg = _mm512_loadu_si512(rngb + b); MERGE(dropb, vdrop); MERGE(dropb, vfree); MERGE(sepb, vsep); MERGE(openb, vopen); MERGE(closeb, vclose); MERGE(valb, vval); }
}
