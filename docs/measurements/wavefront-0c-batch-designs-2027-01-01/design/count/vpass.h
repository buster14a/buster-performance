// The leaves, the calls and the contexts as mask arithmetic. Same results as the plain C passes of pipe3.c.
#pragma once
static bool further;
static uint64_t handb[MAXN / 64 + 4], localb[MAXN / 64 + 4], symbb[MAXN / 64 + 4], notout[MAXN / 64 + 4];
static uint8_t tabSel[64] T64, iota8v[64] T64, evenb[64] T64, v0idx[64] T64, v1idx[64] T64, laneb[64] T64, lowb[64] T64, bitb[64] T64;
static void vtables(void)
{
    for (int i = 0; i < 64; i += 1) { iota8v[i] = (uint8_t)i; evenb[i] = (uint8_t)(2 * i); v0idx[i] = (uint8_t)(i < 16 ? 8 * i : i < 32 ? 8 * (i - 16) + 3 : 0); laneb[i] = (uint8_t)(i >> 3); lowb[i] = (uint8_t)((2u << (i & 7)) - 1); bitb[i] = (uint8_t)(1u << (i & 7)); }
    for (int i = 0; i < 64; i += 1) v1idx[i] = (uint8_t)(i < 16 ? i : i < 32 ? i - 16 + 32 : i < 48 ? i - 32 + 16 : i); // low bytes of 32 values, then their fourth bytes
    memset(tabSel, 0, 64);
    tabSel[C_ARG1] = 1 | 16; tabSel[C_V] = 1; tabSel[C_CP] = 2 | 4; tabSel[C_LBK] = 4; tabSel[C_LAND] = tabSel[C_LOR] = 8; tabSel[C_RET] = 32; tabSel[C_QUES] = 64;
    tabLast[43] = tabLast[44] = 0xc0; if (further) tabLast[25] = 0xc0; // the condition of a ?: stays in the flags
}
#define C16(m, v) _mm512_maskz_compress_epi16((__mmask32)(m), v)
AI uint32_t put2(uint16_t* d, uint32_t n, uint64_t m, __m512i a, __m512i b) { _mm512_storeu_si512(d + n, C16(m, a)); _mm512_storeu_si512(d + n + _mm_popcnt_u32((uint32_t)m), C16(m >> 32, b)); return n; }
// For the operators that leave. A value's low byte says what the names pass has found where it isn't a value yet: 0x50 a leaf that today's function lowers, 0x51 a constant that it computes.
enum { LV_LEAF = 0x50, LV_CONST = 0x51 };
static uint16_t constl[MAXN + PAD], quesl[MAXN + PAD], xh[MAXN + PAD], lvl[MAXN + PAD]; static uint32_t nconst, nques, nlvl, nfurther, nsix; static uint16_t six[MAXN + PAD]; static uint32_t lsto[MAXN / 2 + PAD], lste[MAXN / 2 + PAD], nlst; static uint64_t callb[MAXN / 64 + 4];
static __attribute__((noinline)) void v15_leaves(const uint8_t* restrict k, const uint8_t* restrict pd, uint32_t n)
{
    uint32_t m = 0; nconst = 0;
    const __m512i pick = _mm512_load_si512(v0idx), pair = _mm512_load_si512(v1idx);
    __m512i ix = _mm512_load_si512(iota16);
    for (uint32_t i = 0; i < nval; i += 64)
    {
        __m512i q[4];
#pragma clang loop unroll(full)
        for (int j = 0; j < 4; j += 1) q[j] = _mm512_permutex2var_epi8(_mm512_loadu_si512(val + i + 16 * j), pick, _mm512_loadu_si512(val + i + 16 * j + 8));
        const __m512i a = _mm512_permutexvar_epi8(pair, _mm512_inserti64x4(q[0], _mm512_castsi512_si256(q[1]), 1)), b = _mm512_permutexvar_epi8(pair, _mm512_inserti64x4(q[2], _mm512_castsi512_si256(q[3]), 1));
        const __m512i lo = _mm512_inserti64x4(a, _mm512_castsi512_si256(b), 1), ty3 = _mm512_shuffle_i64x2(a, b, 0xee);
        const uint64_t loc = _mm512_movepi8_mask(lo), sym = _mm512_cmplt_epu8_mask(_mm512_sub_epi8(lo, _mm512_set1_epi8(WF_SYM_GLOBAL_DATA)), _mm512_set1_epi8(4)), fn = _mm512_cmpeq_epi8_mask(lo, _mm512_set1_epi8(WF_SYM_FUNC)), str = _mm512_cmpeq_epi8_mask(lo, _mm512_set1_epi8(0x30));
        const uint64_t in = _bzhi_u64(~0ull, nval - i < 64 ? nval - i : 64), stay = stayb[i >> 6];
        handb[i >> 6] = _mm512_test_epi8_mask(lo, _mm512_set1_epi8((char)0xa0)) & _mm512_testn_epi8_mask(ty3, _mm512_set1_epi8(0x40));
        localb[i >> 6] = loc;
        symbb[i >> 6] = sym;
        const uint64_t leaf = in & ((sym & ~(fn & stay)) | (str & ~stay) | _mm512_cmpeq_epi8_mask(lo, _mm512_set1_epi8(LV_LEAF))), cons = in & _mm512_cmpeq_epi8_mask(lo, _mm512_set1_epi8(LV_CONST));
        if (cons != 0) { put2(constl, nconst, cons, ix, _mm512_add_epi16(ix, _mm512_set1_epi16(32))); nconst += (uint32_t)_mm_popcnt_u64(cons); }
        const uint32_t n0 = (uint32_t)_mm_popcnt_u32((uint32_t)leaf);
        const __m512i t0 = _mm512_loadu_si512(vtok + i), t1 = _mm512_loadu_si512(vtok + i + 32), one = _mm512_set1_epi16(1), ix1 = _mm512_add_epi16(ix, _mm512_set1_epi16(32));
        const __m512i c0 = C16(leaf, t0), c1 = C16(leaf >> 32, t1);
        _mm512_storeu_si512(LS.L + m, C16(leaf, ix)); _mm512_storeu_si512(LS.L + m + n0, C16(leaf >> 32, ix1));
        _mm512_storeu_si512(LS.O + m, c0); _mm512_storeu_si512(LS.O + m + n0, c1);
        _mm512_storeu_si512(LS.F + m, _mm512_add_epi16(c0, one)); _mm512_storeu_si512(LS.F + m + n0, _mm512_add_epi16(c1, one));
        _mm512_storeu_si512(LS.R + m, _mm512_set1_epi8(C_LEAFH));
        m += (uint32_t)_mm_popcnt_u64(leaf);
        ix = _mm512_add_epi16(ix1, _mm512_set1_epi16(32));
    }
    LS.n = nleaf = m;
    // An operator in front of a parenthesis: what ends inside of it isn't the last of its context.
    uint64_t c = 0;
    uint32_t nf = 0;
    static uint16_t fl[MAXN + PAD];
    ix = _mm512_load_si512(iota16);
    for (uint32_t b = 0; b < n; b += 64)
    {
        const uint64_t lp = _mm512_cmpeq_epi8_mask(_mm512_loadu_si512(k + b), _mm512_set1_epi8(16)), pr = preb[b >> 6], f = lp & ((pr << 1) | c);
        const __m512i ix1 = _mm512_add_epi16(ix, _mm512_set1_epi16(32));
        notout[b >> 6] = 0;
        c = pr >> 63;
        put2(fl, nf, f, ix, ix1);
        nf += (uint32_t)_mm_popcnt_u64(f);
        ix = _mm512_add_epi16(ix1, _mm512_set1_epi16(32));
    }
    for (uint32_t j = 0; j < nf; j += 1)
    {
        uint32_t a = fl[j];
        const __m512i d = _mm512_set1_epi8((char)(pd[a] - 1));
        uint64_t e;
        a += 1;
        while ((e = _mm512_mask_cmpeq_epi8_mask(_mm512_cmpeq_epi8_mask(_mm512_loadu_si512(pd + a), d), _mm512_loadu_si512(k + a), _mm512_set1_epi8(17))) == 0 && a < n) a += 64;
        a += (uint32_t)_tzcnt_u64(e);
        SETB(notout, a);
    }
    // The register that the last operator before each token writes, from the right: closing parentheses pass it on.
    const __m512i la = _mm512_load_si512(tabLast), lb = _mm512_load_si512(tabLast + 64), open = _mm512_set1_epi8((char)0xfe);
    _mm512_store_si512(lastr + ((n + 63) & ~63u), _mm512_setzero_si512());
    for (uint32_t b = (n + 63) & ~63u; b != 0;)
    {
        b -= 64;
        const __m512i kv = _mm512_loadu_si512(k + b);
        const uint64_t ctr = ctrb_[b >> 6], rp = _mm512_cmpeq_epi8_mask(kv, _mm512_set1_epi8(17)) & ~(ctr | notout[b >> 6]);
        __m512i l = _mm512_mask_mov_epi8(_mm512_permutex2var_epi8(la, kv, lb), ctr, _mm512_set1_epi8(0x40));
        l = _mm512_maskz_mov_epi8(~(sepb[b >> 6] | closeb[b >> 6]), l);
        _mm512_store_si512(lastr + b, l);
        // Each run of them takes the register behind its last one.
        const __m512i nx = _mm512_loadu_si512(lastr + b + 1), lane = _mm512_load_si512(laneb);
        const uint64_t st = rp & ~(rp << 1), cu = (uint64_t)_mm_cvtsi128_si64(_mm_popcnt_epi8(_mm_cvtsi64_si128((long long)st))) * 0x0101010101010100ull;
        const __m512i rk1 = _mm512_add_epi8(_mm512_popcnt_epi8(_mm512_and_si512(_mm512_shuffle_epi8(_mm512_set1_epi64((long long)st), lane), _mm512_load_si512(lowb))), _mm512_shuffle_epi8(_mm512_set1_epi64((long long)cu), lane));
        const __m512i v = _mm512_permutexvar_epi8(_mm512_sub_epi8(rk1, _mm512_set1_epi8(1)), _mm512_maskz_compress_epi8(rp & ~(rp >> 1), nx));
        _mm512_store_si512(lastr + b, _mm512_mask_mov_epi8(l, rp & _mm512_cmpneq_epi8_mask(v, open), v));
    }
}
static uint16_t AL[MAXN + PAD], AO[MAXN + PAD], AF[MAXN + PAD], CO[MAXN + PAD], CL[MAXN + PAD], CX[MAXN + PAD], LO_[MAXN + PAD], RE_[MAXN + PAD]; static uint8_t AR[MAXN + PAD]; static uint32_t nctx;
static uint16_t AH[MAXN + PAD], MH[MAXN + PAD], GF[MAXN + PAD], cgrp[MAXN + PAD]; // for the calls that leave: an argument's handles, a group's first argument, a call's group
AI uint64_t bits_at(const uint64_t* bm, __m512i o0, __m512i o1, uint32_t top, __m512i bsel) // the bits at 64 numbers of 16 bits
{
    const __m512i ev = _mm512_load_si512(evenb), at = _mm512_permutex2var_epi8(_mm512_srli_epi16(o0, 3), ev, _mm512_srli_epi16(o1, 3));
    uint64_t r = _mm512_test_epi8_mask(_mm512_permutex2var_epi8(_mm512_loadu_si512(bm), at, _mm512_loadu_si512(bm + 8)), bsel);
    if (top > 1024)
    {
        const __m512i page = _mm512_permutex2var_epi8(_mm512_srli_epi16(o0, 10), ev, _mm512_srli_epi16(o1, 10));
        r &= _mm512_testn_epi8_mask(page, page);
        for (uint32_t t = 1; t * 1024 < top; t += 1) r |= _mm512_mask_test_epi8_mask(_mm512_cmpeq_epi8_mask(page, _mm512_set1_epi8((char)t)), _mm512_permutex2var_epi8(_mm512_loadu_si512(bm + 16 * t), at, _mm512_loadu_si512(bm + 16 * t + 8)), bsel);
    }
    return r;
}
AI __m512i bit_sel(__m512i o0, __m512i o1) { return _mm512_shuffle_epi8(_mm512_load_si512(bitb), _mm512_and_si512(_mm512_permutex2var_epi8(o0, _mm512_load_si512(evenb), o1), _mm512_set1_epi8(7))); }
static __attribute__((noinline)) void v25_calls(uint32_t ntok)
{
    const uint32_t m0 = LS.n;
    uint32_t na = 0, nc = 0, nl = 0, nre = 0, m = m0;
    const __m512i sel = _mm512_load_si512(tabSel);
    nctx = 0; nques = 0; nlvl = 0; nsix = 0;
    __m512i ix = _mm512_add_epi16(_mm512_load_si512(iota16), _mm512_set1_epi16((short)(nleaf & ~63u)));
    for (uint32_t i = nleaf & ~63u; i < m0; i += 64)
    {
        const __m512i r = _mm512_loadu_si512(LS.R + i), s = _mm512_permutexvar_epi8(r, sel), ix1 = _mm512_add_epi16(ix, _mm512_set1_epi16(32));
        const uint64_t in = _bzhi_u64(~0ull, m0 - i < 64 ? m0 - i : 64);
#define SEL(b) _mm512_mask_test_epi8_mask(in, s, _mm512_set1_epi8(b))
        const uint64_t a = SEL(1), cp = SEL(2), cx = SEL(4), lg = SEL(8), re = SEL(32), qu = SEL(64);
        put2(quesl, nques, qu, _mm512_loadu_si512(LS.O + i), _mm512_loadu_si512(LS.O + i + 32)); nques += (uint32_t)_mm_popcnt_u64(qu);
        const __m512i l0 = _mm512_loadu_si512(LS.L + i), l1 = _mm512_loadu_si512(LS.L + i + 32), o0 = _mm512_loadu_si512(LS.O + i), o1 = _mm512_loadu_si512(LS.O + i + 32);
        put2(AL, na, a, l0, l1); put2(AO, na, a, o0, o1); put2(AF, na, a, _mm512_loadu_si512(LS.F + i), _mm512_loadu_si512(LS.F + i + 32));
        _mm512_storeu_si512(AR + na, _mm512_maskz_compress_epi8(a, r)); put2(AH, na, a, ix, ix1);
        na += (uint32_t)_mm_popcnt_u64(a);
        put2(CO, nc, cp, o0, o1); put2(CL, nc, cp, l0, l1);
        nc += (uint32_t)_mm_popcnt_u64(cp);
        put2(CX, nctx, cx, ix, ix1);
        nctx += (uint32_t)_mm_popcnt_u64(cx);
        put2(LO_, nl, lg, ix, ix1);
        nl += (uint32_t)_mm_popcnt_u64(lg);
        put2(RE_, nre, re, ix, ix1);
        nre += (uint32_t)_mm_popcnt_u64(re);
        ix = _mm512_add_epi16(ix1, _mm512_set1_epi16(32));
    }
#pragma clang loop unroll_count(4) vectorize(disable)
    for (uint32_t i = 0; i < nc; i += 1) callv[CO[i]] = CL[i];
    if (further) { memset(callb, 0, ntok / 8 + 16); for (uint32_t i = 0; i < nc; i += 1) SETB(callb, CO[i]); }
    _mm512_storeu_si512(AR + na, _mm512_set1_epi8(C_ARG1));
    const __m512i iota = _mm512_load_si512(iota8v), two = _mm512_set1_epi16(2), four = _mm512_set1_epi16(4), b16 = _mm512_set1_epi8(16);
    const __m512i argr = _mm512_broadcast_i32x4(_mm_setr_epi8(WF_REG_RDI, WF_REG_RSI, WF_REG_RDX, WF_REG_RCX, WF_REG_R8, WF_REG_R9, WF_REG_RAX, WF_REG_RAX, 0, 0, 0, 0, 0, 0, 0, 0));
    uint32_t ng = 0;
    for (uint32_t j = 0, cnt; j < na; j += cnt)
    {
        // Whole calls: the window ends before the last one if that goes on behind it.
        const __m512i ar = _mm512_loadu_si512(AR + j);
        const uint64_t s0 = _mm512_cmpeq_epi8_mask(ar, _mm512_set1_epi8(C_ARG1));
        const uint32_t cut = AR[j + 64] == C_ARG1 ? 64 : 63 - (uint32_t)_lzcnt_u64(s0);
        cnt = cut < na - j ? cut : na - j;
        const uint64_t in = _bzhi_u64(~0ull, cnt), S = s0 & in, E = (S >> 1) | (1ull << (cnt - 1)), inner = in & ~E;
        const __m512i f0 = _mm512_loadu_si512(AF + j), f1 = _mm512_loadu_si512(AF + j + 32), d0 = _mm512_sub_epi16(f0, _mm512_loadu_si512(AL + j)), d1 = _mm512_sub_epi16(f1, _mm512_loadu_si512(AL + j + 32));
        const uint64_t one = _mm512_cmpeq_epi16_mask(d0, two) | (uint64_t)_mm512_cmpeq_epi16_mask(d1, two) << 32, thr = _mm512_cmpeq_epi16_mask(d0, four) | (uint64_t)_mm512_cmpeq_epi16_mask(d1, four) << 32;
        const __m512i o0 = _mm512_loadu_si512(AO + j), o1 = _mm512_loadu_si512(AO + j + 32), bs = bit_sel(o0, o1);
        const uint64_t plain = one & bits_at(handb, o0, o1, nval, bs), local = bits_at(localb, o0, o1, nval, bs);
        // The first and the second computed argument of each call: a subtraction stops at the lowest bit of each segment.
        const uint64_t x = in & ~plain, xp = x | E, first = xp & ~(xp - S) & x, x2 = x & ~first, xq = x2 | E, below = ~xq & (xq - S);
        const uint64_t many = (((x2 & inner) + inner) | x2) & E, M = (many << 1) - _pdep_u64(_pext_u64(many, E), S);
        const uint64_t early = below & M & ~first, store = M & ~early;
        // The number of each one's call, and its place in it.
        const uint64_t cu = (uint64_t)_mm_cvtsi128_si64(_mm_popcnt_epi8(_mm_cvtsi64_si128((long long)S))) * 0x0101010101010100ull;
        const __m512i lane = _mm512_load_si512(laneb), rk1 = _mm512_add_epi8(_mm512_popcnt_epi8(_mm512_and_si512(_mm512_shuffle_epi8(_mm512_set1_epi64((long long)S), lane), _mm512_load_si512(lowb))), _mm512_shuffle_epi8(_mm512_set1_epi64((long long)cu), lane));
        const __m512i r = _mm512_sub_epi8(rk1, _mm512_set1_epi8(1)), a = _mm512_sub_epi8(iota, _mm512_permutexvar_epi8(r, _mm512_maskz_compress_epi8(S, iota)));
        // Which parameters are 64 bits wide.
        const uint32_t calls = (uint32_t)_mm_popcnt_u64(S);
        uint16_t par[64 + 32], end[64 + 32]; uint8_t wide[64] T64, full[64] T64;
        put2(par, 0, S, _mm512_loadu_si512(AL + j), _mm512_loadu_si512(AL + j + 32)); put2(end, 0, E, f0, f1);
#pragma clang loop unroll(disable) vectorize(disable)
        for (uint32_t i = 0; i < calls; i += 1) { const uint64_t cv = val[callv[par[i]]]; wide[i] = (uint8_t)(cv >> 49); full[i] = further ? (uint8_t)(((cv & 0x8f) != WF_SYM_FUNC) | ((cv >> 32) & (cv >> 55) & 1)) : 0; cgrp[par[i]] = (uint16_t)(ng + i); }
        { const __m512i j0 = _mm512_add_epi16(_mm512_load_si512(iota16), _mm512_set1_epi16((short)j)); put2(GF, ng, S, j0, _mm512_add_epi16(j0, _mm512_set1_epi16(32))); } ng += calls;
        for (uint64_t s7 = in & _mm512_cmpeq_epi8_mask(a, _mm512_set1_epi8(6)); s7 != 0; s7 &= s7 - 1) { uint8_t rr[64] T64; _mm512_store_si512(rr, r); six[nsix++] = par[rr[_tzcnt_u64(s7)]]; } // more than six arguments: some go on the stack, which only the whole call can do
        const __mmask64 few = _mm512_cmplt_epu8_mask(a, _mm512_set1_epi8(6)), w64 = _mm512_mask_test_epi8_mask(few, _mm512_permutexvar_epi8(r, _mm512_load_si512(wide)), _mm512_shuffle_epi8(_mm512_load_si512(bitb), a));
        const __m512i how0 = _mm512_mask_mov_epi8(_mm512_set1_epi8(64), few, a), how = _mm512_mask_add_epi8(how0, w64, how0, _mm512_set1_epi8(8));
        __m512i hw = _mm512_mask_mov_epi8(how, store & ~first, _mm512_ternarylogic_epi32(how, _mm512_set1_epi8(7), _mm512_set1_epi8(6), 0xba));
        hw = _mm512_mask_add_epi8(hw, store, hw, b16);
        hw = _mm512_mask_add_epi8(hw, store | first, hw, _mm512_set1_epi8((char)0x80));
        _mm512_storeu_si512(AR + j, _mm512_mask_mov_epi8(ar, early, _mm512_set1_epi8(C_ARGN)));
        _mm512_mask_storeu_epi16(AL + j, (__mmask32)in, _mm512_cvtepu8_epi16(_mm512_castsi512_si256(hw)));
        _mm512_mask_storeu_epi16(AL + j + 32, (__mmask32)(in >> 32), _mm512_cvtepu8_epi16(_mm512_extracti64x4_epi64(hw, 1)));
        // Behind the call's last argument: what is at hand when nothing else comes, and what has waited in the frame.
        const __m512i e0 = _mm512_loadu_si512(end), e1 = _mm512_loadu_si512(end + 32), q0 = _mm512_permutex2var_epi16(e0, _mm512_cvtepu8_epi16(_mm512_castsi512_si256(r)), e1), q1 = _mm512_permutex2var_epi16(e0, _mm512_cvtepu8_epi16(_mm512_extracti64x4_epi64(r, 1)), e1);
        const uint64_t late = in & ~(M | first), lst = x;
        // Where a computed argument ends, the register of its last operator.
        const uint64_t ful = _mm512_test_epi8_mask(_mm512_permutexvar_epi8(r, _mm512_load_si512(full)), _mm512_set1_epi8(1));
        const __m512i to = _mm512_maskz_add_epi8(first & few & ~ful, _mm512_shuffle_epi8(argr, a), _mm512_maskz_mov_epi8(thr & local, _mm512_set1_epi8(0x20)));
        uint8_t tb[64] T64; uint16_t fb[64 + 32];
        _mm512_store_si512(tb, _mm512_maskz_compress_epi8(lst, to)); put2(fb, 0, lst, f0, f1);
        const uint32_t nlst = (uint32_t)_mm_popcnt_u64(lst);
#pragma clang loop unroll(disable) vectorize(disable)
        for (uint32_t i = 0; i < nlst; i += 1) { const uint32_t f = fb[i], t = tb[i]; lastr[f] = (uint8_t)(t & ~((uint32_t)(K[f - 2] != 27) << 5)); }
        const __m512i inc = _mm512_set1_epi16(1);
        _mm512_storeu_si512(AF + j, _mm512_mask_add_epi16(f0, (__mmask32)late, q0, inc)); _mm512_storeu_si512(AF + j + 32, _mm512_mask_add_epi16(f1, (__mmask32)(late >> 32), q1, inc));
        const __m512i he = _mm512_mask_mov_epi8(how, store, _mm512_ternarylogic_epi32(how, _mm512_set1_epi8(71), _mm512_set1_epi8(32), 0xea));
        put2(LS.O, m, M, o0, o1); put2(LS.F, m, M, q0, q1); put2(LS.L, m, M, _mm512_cvtepu8_epi16(_mm512_castsi512_si256(he)), _mm512_cvtepu8_epi16(_mm512_extracti64x4_epi64(he, 1)));
        _mm512_storeu_si512(LS.R + m, _mm512_set1_epi8(C_ARGE)); _mm512_storeu_si512(LS.E + m, _mm512_setzero_si512());
        { const __m512i m1 = _mm512_add_epi16(_mm512_load_si512(iota16), _mm512_set1_epi16((short)m)); const uint32_t ml = (uint32_t)_mm_popcnt_u32((uint32_t)M); _mm512_storeu_si512(MH + j, _mm512_maskz_expand_epi16((__mmask32)M, m1)); _mm512_storeu_si512(MH + j + 32, _mm512_maskz_expand_epi16((__mmask32)(M >> 32), _mm512_add_epi16(m1, _mm512_set1_epi16((short)ml)))); }
        m += (uint32_t)_mm_popcnt_u64(M);
    }
    GF[ng] = (uint16_t)na;
    // Back to their places among the handles.
    na = 0;
    for (uint32_t i = nleaf & ~63u; i < m0; i += 64)
    {
        const __m512i r = _mm512_loadu_si512(LS.R + i);
        const uint64_t in = _bzhi_u64(~0ull, m0 - i < 64 ? m0 - i : 64), a = _mm512_mask_test_epi8_mask(in, _mm512_permutexvar_epi8(r, sel), _mm512_set1_epi8(1)), pre = _mm512_cmplt_epu8_mask(_mm512_sub_epi8(r, _mm512_set1_epi8(C_PRE)), _mm512_set1_epi8(C_SIZEOF - C_PRE)) ;
        const uint32_t h = (uint32_t)_mm_popcnt_u32((uint32_t)a);
        const __m512i l0 = _mm512_loadu_si512(LS.L + i), l1 = _mm512_loadu_si512(LS.L + i + 32);
        _mm512_storeu_si512(LS.E + i, _mm512_maskz_mov_epi8(pre & bits_at(preb, l0, l1, ntok, bit_sel(l0, l1)), _mm512_set1_epi8(1)));
        _mm512_storeu_si512(LS.R + i, _mm512_mask_expand_epi8(r, a, _mm512_loadu_si512(AR + na)));
        _mm512_storeu_si512(LS.L + i, _mm512_mask_expand_epi16(l0, (__mmask32)a, _mm512_loadu_si512(AL + na)));
        _mm512_storeu_si512(LS.L + i + 32, _mm512_mask_expand_epi16(l1, (__mmask32)(a >> 32), _mm512_loadu_si512(AL + na + h)));
        _mm512_storeu_si512(LS.F + i, _mm512_mask_expand_epi16(_mm512_loadu_si512(LS.F + i), (__mmask32)a, _mm512_loadu_si512(AF + na)));
        _mm512_storeu_si512(LS.F + i + 32, _mm512_mask_expand_epi16(_mm512_loadu_si512(LS.F + i + 32), (__mmask32)(a >> 32), _mm512_loadu_si512(AF + na + h)));
        na += (uint32_t)_mm_popcnt_u64(a);
    }
    nlog = 0;
    for (uint32_t j = 0; j < nl; j += 1)
    {
        const uint32_t i = LO_[j], f = LS.F[i], la = lastr[f], v = (uint32_t)((la & 0x40) == 0) | (uint32_t)(la >= 0xfe) | ((uint32_t)(K[f] == 17) & (uint32_t)(GETB(ctrb_, f) ^ 1)), o = LS.O[i] - 1u;
        if (further && v) { LS.R[i] = LS.R[i] == C_LAND ? C_LANDV : C_LORV; lvl[nlvl++] = LS.O[i]; LS.E[i] = 0; continue; } // as a value: an operator like the others, whose jump has a row of its own
        logf_[nlog++] = (uint16_t)f; LS.E[i] = (uint8_t)(v << 1); LS.F[i] = LS.O[i]; LS.O[i] = (uint16_t)o;
        valctx[o >> 6] = (valctx[o >> 6] & ~(1ull << (o & 63))) | (uint64_t)v << (o & 63);
    }
    for (uint32_t j = 0; j < nre; j += 1)
    {
        const uint32_t i = RE_[j], rt = retty[vtok[LS.X[i]]];
        LS.L[i] = (uint16_t)((rt & 0x70) | (uint32_t)((rt & 3) == 3) ? 8 : (rt & ~7u) ? 64 : (rt & 2) ? 0 : 16 | (rt & 7));
    }
    if (further) // rows at places where no operator ends: a ?:'s jump at its `?`, the constant of && as a value, and what clears a list's object
    {
        const uint32_t cnt[3] = { nques, nlvl, nlst }; nfurther = m;
        for (uint32_t w = 0; w < 3; w += 1)
            for (uint32_t j = 0; j < cnt[w]; j += 1) { const uint16_t f = w == 0 ? quesl[j] : w == 1 ? lvl[j] : (uint16_t)lsto[j]; LS.R[m] = C_XTRA; LS.L[m] = LS.X[m] = 0; LS.O[m] = LS.F[m] = f; LS.E[m] = 0; xh[f] = (uint16_t)m; m += 1; }
    }
    LS.n = m;
    gr[rounds_n++] = (uint16_t)m;
    if (repairing) { memset(ncp, 0, sizeof ncp); for (uint32_t i = 0; i < m; i += 1) if (LS.R[i] == C_CP) ncp[LS.O[i] + 1] = 1; for (uint32_t i = 1; i < MAXN; i += 1) ncp[i] = (uint16_t)(ncp[i] + ncp[i - 1]); }
}
