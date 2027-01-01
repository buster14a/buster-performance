// The whole chain over recorded bodies: leaves, stream, rounds, calls, places and registers, split by kind, kernels into rows, rows pressed together.
// ./pipe4 CORPUS TOKENS_A_CHUNK [first]: with `first` it counts the first pass of a fresh process and checks nothing.
#define V3
#include <buster/compiler/unit.c>
#include <buster/compiler/cli.c>
#include "wfr.h"
#include "k3.h"
static uint64_t ctrb_[65536 / 64 + 4];
#define CTRB(i, x) ctrb_[i] = (x)
#include "stream4.h"
static int repairing;
// Leaves that need their address first, as handles of their own before the first round.
static uint32_t nleaf; static uint8_t lastr[MAXN + 2 * PAD] T64, based[MAXN + 2 * PAD] T64; static uint16_t callv[MAXN + PAD];
static __attribute__((noinline)) void p15_leaves(const uint8_t* k, uint32_t n)
{
    uint32_t m = 0;
    for (uint32_t i = 1; i < nval; i += 1)
    {
        const uint32_t t = vtok[i], v = (uint32_t)val[i], kind = v & 15;
        const bool fn = kind == WF_SYM_FUNC, sym = k[t] == 1 && (v & 0xf0) == 0 && kind >= WF_SYM_GLOBAL_DATA && kind <= WF_SYM_FUNC && !(fn && k[t + 1] == 16);
        const bool str = k[t] == 3 && !((k[t - 1] == 16 || k[t - 1] == 23) && (k[t + 1] == 17 || k[t + 1] == 23));
        if (sym || str) { LS.R[m] = C_LEAFH; LS.L[m] = (uint16_t)i; LS.X[m] = 0; LS.O[m] = (uint16_t)t; LS.F[m] = (uint16_t)(t + 1); m += 1; }
    }
    LS.n = nleaf = m;
    for (uint32_t b = 0; b < n + 64; b += 64) _mm512_store_si512(lastr + b, _mm512_permutex2var_epi8(_mm512_load_si512(tabLast), _mm512_loadu_si512(k + b), _mm512_load_si512(tabLast + 64)));
    for (uint32_t i = 0; i < n; i += 1) { if ((ctrb_[i >> 6] >> (i & 63)) & 1) lastr[i] = 0x40; if (k[i] == 43 || k[i] == 44) lastr[i] = 0xc0; if (GETB(sepb, i) || GETB(closeb, i)) lastr[i] = 0; }
    { static uint16_t st[MAXN]; static uint8_t outer[MAXN + PAD]; uint32_t d = 0; for (uint32_t i = 0; i < n; i += 1) { if (k[i] == 16) st[d++] = (uint16_t)i; if (k[i] == 17 && d != 0) { const uint32_t a = st[--d]; outer[i] = a == 0 || !(k[a - 1] == 61 || k[a - 1] == 28 || GETB(preb, a - 1) || k[a - 1] == 1); } }
      for (uint32_t i = n; i-- > 0;) if (k[i] == 17 && !((ctrb_[i >> 6] >> (i & 63)) & 1) && lastr[i + 1] != 0xfe && outer[i]) lastr[i] = lastr[i + 1]; }
}
// Where each argument is computed and loaded: today's order. An argument of one token that is at hand waits for the computed ones.
static uint64_t n_call[4], n_args[4], n_live; static uint16_t ncp[MAXN + PAD], logf_[MAXN + PAD]; static uint64_t valctx[MAXN / 64 + 4]; static uint32_t nlog, retty[MAXN + PAD];
static __attribute__((noinline)) void p25_calls(void)
{
    uint32_t m = LS.n;
    for (uint32_t i = 0; i < LS.n; i += 1) if (LS.R[i] == C_CP) callv[LS.O[i]] = LS.L[i];
    for (uint32_t i = nleaf; i < LS.n; i += 1)
    {
        if (LS.R[i] != C_ARG1) continue;
        uint32_t e = i + 1; while (e < LS.n && LS.R[e] == C_V) e += 1;
        const uint32_t par = LS.L[i], q = LS.F[e - 1]; const uint64_t bv = val[callv[par]];
        const uint32_t p64 = (bv & 15) == WF_SYM_FUNC ? wf_bind_fn_p64_mask(bv) : 0;
        uint32_t first = ~0u, second = ~0u, comp = 0;
        uint16_t l0[256]; for (uint32_t h = i; h < e && h - i < 256; h += 1) l0[h - i] = LS.L[h];
        for (uint32_t h = i; h < e; h += 1)
        {
            const uint64_t v = val[LS.O[h]];
            const bool plain = LS.F[h] - LS.L[h] == 2 && ((v & 0x80) != 0 || (v & 0x20) != 0) && !(((uint32_t)v >> 8) & BUSTER_WF_TY_ARRAY);
            if (!plain) { comp += 1; if (first == ~0u) first = h; else if (second == ~0u) second = h; }
        }
        n_call[comp > 2 ? 2 : comp] += 1; n_args[comp > 2 ? 2 : comp] += e - i;
        for (uint32_t h = i; h < e; h += 1)
        {
            const uint32_t a = h - i, how = (a < 6 ? a | ((p64 >> a) & 1) << 3 : 64);
            if (comp < 2)
            {
                LS.L[h] = (uint16_t)how;
                if (h == first) { LS.L[h] |= 128; lastr[LS.F[h]] = a < 6 ? wf_arg_regs[a] | (LS.F[h] - LS.X[h] == 0 ? 0 : 0) | (((uint32_t)val[LS.O[h]] & 0x80) != 0 && K[LS.F[h] - 2] == 27 && (h == i ? LS.F[h] - par : LS.F[h] - l0[h - i]) == 4 ? 0x20 : 0) : 0; } else LS.F[h] = (uint16_t)(q + 1);
            }
            else if (h != first && h < second) { LS.R[m] = C_ARGE; LS.O[m] = LS.O[h]; LS.L[m] = (uint16_t)how; LS.F[m] = (uint16_t)q; LS.X[m] = 0; m += 1; LS.R[h] = C_ARGN; }
            else
            {
                lastr[LS.F[h]] = h == first && a < 6 ? wf_arg_regs[a] | (((uint32_t)val[LS.O[h]] & 0x80) != 0 && K[LS.F[h] - 2] == 27 && (h == i ? LS.F[h] - par : LS.F[h] - l0[h - i]) == 4 ? 0x20 : 0) : 0;
                LS.L[h] = (uint16_t)((h == first ? how : (how & ~7u) | 6) | 16 | 128);
                LS.R[m] = C_ARGE; LS.O[m] = LS.O[h]; LS.L[m] = (uint16_t)((how & 71) | 32); LS.F[m] = (uint16_t)q; LS.X[m] = 0; m += 1;
            }
        }
        i = e - 1;
    }
    nlog = 0;
    for (uint32_t i = nleaf; i < LS.n; i += 1)
    {
        const uint8_t c = LS.R[i];
        if (c == C_LAND || c == C_LOR) { logf_[nlog++] = LS.F[i]; LS.E[i] = (lastr[LS.F[i]] & 0x40) == 0 || lastr[LS.F[i]] >= 0xfe || (K[LS.F[i]] == 17 && !((ctrb_[LS.F[i] >> 6] >> (LS.F[i] & 63)) & 1)) ? 2 : 0; LS.F[i] = LS.O[i]; LS.O[i] -= 1; if (LS.E[i] == 2) SETB(valctx, LS.O[i]); else valctx[LS.O[i] >> 6] &= ~(1ull << (LS.O[i] & 63)); continue; }
        LS.E[i] = tabG[c] == G_PRE && GETB(preb, LS.L[i]);
        if (c == C_RET) { const uint32_t rt = retty[LS.X[i] < nval ? vtok[LS.X[i]] : 0]; LS.L[i] = (uint16_t)((rt & 0x70) || (rt & 3) == 3 ? 8 : (rt & ~7u) ? 64 : (rt & 2) ? 0 : 16 | (rt & 7)); }
    }
    LS.n = m;
    gr[rounds_n++] = (uint16_t)m;
    if (repairing) { memset(ncp, 0, sizeof ncp); for (uint32_t i = 0; i < m; i += 1) if (LS.R[i] == C_CP) ncp[LS.O[i] + 1] = 1; for (uint32_t i = 1; i < MAXN; i += 1) ncp[i] = (uint16_t)(ncp[i] + ncp[i - 1]); }
}
// P3: the place of each handle's rows and how many left values wait when it is done, in its own context.
static uint16_t S0[MAXN + 2 * PAD] T64, rk[MAXN + PAD], rb[MAXN + PAD], dp[MAXN + PAD], rowi[MAXN + PAD], wt[MAXN + PAD]; static uint8_t RWl[MAXN + PAD], RTl[MAXN + PAD], lsl[MAXN + PAD], bsl[MAXN + PAD], rsl[MAXN + PAD], rootd[MAXN + 2 * PAD] T64, tabW[64] T64, tabRoot[64] T64, tabN[64] T64;
static uint32_t nrows;
#include "vpass.h"
static uint16_t ctx[MAXN + 2 * PAD] T64, cxl[MAXN + PAD];
static uint16_t* const cs = S0 + 1; // what token T adds stands at cs[T]
static uint16_t ziplo[32] T64, ziphi[32] T64, evw[32] T64, odw[32] T64; static uint32_t pka[MAXN + 2 * PAD], pkb[MAXN + 2 * PAD], qa[MAXN + PAD], qb[MAXN + PAD];
static __attribute__((constructor)) void ztab(void) { for (int i = 0; i < 32; i += 1) { ziplo[i] = (uint16_t)((i >> 1) + (i & 1) * 32); ziphi[i] = (uint16_t)((i >> 1) + 16 + (i & 1) * 32); evw[i] = (uint16_t)(2 * i); odw[i] = (uint16_t)(2 * i + 1); } }
static uint64_t out[MAXN * 2]; static uint8_t ternrt[MAXN + PAD];
static void heads_for(uint32_t n) // set-up, not timed: two masks more a vector in the stream pass
{
    memset(forlp, 0, n / 8 + 24); memset(forco, 0, n / 8 + 24); nfors = 0;
    for (uint32_t i = 0; i + 1 < n; i += 1)
    {
        if (K[i] != 86 || K[i + 1] != 16) continue;
        uint32_t s[2] = { 0, 0 }, k = 0, d = 1, j = i + 2;
        for (; j < n && d != 0; j += 1) { d += K[j] == 16; d -= K[j] == 17; if (K[j] == 22 && d == 1 && k < 2) s[k++] = j; }
        if (k != 2) continue;
        SETB(forlp, i + 1); SETB(forco, s[0]); fors[nfors][0] = (uint16_t)s[1]; fors[nfors++][1] = (uint16_t)(j - 1);
    }
}
static void lasts_for(void) { for (uint32_t i = 0; i < nfors; i += 1) for (uint32_t k = 0; k < 2; k += 1) { const uint32_t s = fors[i][k]; uint32_t t = s; do { lastr[t] = k == 0 ? 0x40 : 0; t -= 1; } while (K[t] == 17); } }
static __attribute__((noinline)) void p3_ranks(uint32_t n)
{
    const uint32_t m = LS.n;
    for (uint32_t i = 0; i <= n + 1; i += 32) _mm512_store_si512(S0 + i, _mm512_setzero_si512());
    for (uint32_t i = 0; i <= n + 1; i += 32) _mm512_store_si512(ctx + i, _mm512_setzero_si512());
    const __m512i tw = _mm512_load_si512(tabW), one = _mm512_set1_epi16(1);
    for (uint32_t i = 0; i < m; i += 64)
    {
        // The rows, and minus 1 in the top four bits for an operator that ends the wait of its left value.
        const __m512i w = _mm512_permutexvar_epi8(_mm512_loadu_si512(LS.R + i), tw);
        const __m512i lo = _mm512_cvtepu8_epi16(_mm512_castsi512_si256(w)), hi = _mm512_cvtepu8_epi16(_mm512_extracti64x4_epi64(w, 1)), mk = _mm512_set1_epi16((short)0xf003);
        _mm512_storeu_si512(wt + i, _mm512_and_si512(_mm512_or_si512(_mm512_slli_epi16(lo, 8), lo), mk));
        _mm512_storeu_si512(wt + i + 32, _mm512_and_si512(_mm512_or_si512(_mm512_slli_epi16(hi, 8), hi), mk));
    }
    static uint16_t decll[MAXN + PAD], asgl[MAXN + PAD]; uint32_t ndecl = 0, nasg = 0;
    if (further)
    {
        // `T x =`: the name stands behind a type, whose tokens are gone. The value goes straight to the local's register, or to rax, and nothing waits for it.
        __m512i ix = _mm512_load_si512(iota16);
        for (uint32_t i = 0; i < m; i += 64)
        {
            const uint64_t t = _mm512_cmpeq_epi8_mask(_mm512_loadu_si512(LS.R + i), _mm512_set1_epi8(C_BIN)) & _bzhi_u64(~0ull, m - i < 64 ? m - i : 64);
            const __m512i i2 = _mm512_add_epi16(ix, _mm512_set1_epi16(32)); put2(asgl, nasg, t, ix, i2); nasg += (uint32_t)_mm_popcnt_u64(t); ix = _mm512_add_epi16(i2, _mm512_set1_epi16(32));
        }
#pragma clang loop vectorize(disable) unroll(disable)
        for (uint32_t i = 0; i < nasg; i += 1)
        {
            const uint32_t h = asgl[i], o = LS.O[h], f = LS.F[h], c = (uint32_t)(K[o - (uint32_t)(o > 0)] == 1) & (uint32_t)GETB(dropb, (o - 2) & (0u - (uint32_t)(o > 1))) & (uint32_t)(o > 1), mk = 0u - c;
            const uint64_t v = out[o - (uint32_t)(o > 0)]; const uint32_t r = (uint32_t)v & 15 & (0u - (uint32_t)((v & 0x90) == 0x80));
            decll[ndecl] = (uint16_t)o; ndecl += c; wt[h] &= (uint16_t)~(mk & 0xf000); lastr[f] = (uint8_t)((lastr[f] & ~mk) | (r & mk));
        }
    }
#pragma clang loop vectorize(disable) unroll_count(4)
    for (uint32_t i = 0; i < m; i += 1) { const uint32_t f = LS.F[i], c = cs[f]; rk[i] = (uint16_t)c; cs[f] = (uint16_t)(c + wt[i]); }
    for (uint32_t i = 0; i < nlog; i += 1) cs[logf_[i]] = (uint16_t)(cs[logf_[i]] - (1u << 12));
    static uint64_t quesb[MAXN / 64 + 4]; if (further && nques != 0) for (uint32_t i = 0; i < m; i += 64) for (uint64_t t = _mm512_cmpeq_epi8_mask(_mm512_loadu_si512(LS.R + i), _mm512_set1_epi8(C_TERN)) & _bzhi_u64(~0ull, m - i < 64 ? m - i : 64); t != 0; t &= t - 1) SETB(quesb, LS.O[i + _tzcnt_u64(t)]); // what a `?` chooses from stands behind its condition's register
    if (further) for (uint32_t i = 0; i < ndecl; i += 1) { const uint32_t o = decll[i]; binb[o >> 6] &= ~(1ull << (o & 63)); }
    uint64_t cb = 0;
    __m512i carry = _mm512_setzero_si512();
    for (uint32_t i = 0; i <= n + 1; i += 32)
    {
        // S0[i] belongs to token i - 1, and a left value waits from the token behind its operator: two places on
        const uint64_t bw = binb[i >> 6] | quesb[i >> 6], bits = (((i & 32) != 0 ? bw >> 32 : bw) & 0xffffffffull), sh = (bits << 2) | cb;
        cb = (bits >> 30) & 3;
        __m512i x = _mm512_add_epi16(_mm512_load_si512(S0 + i), _mm512_maskz_set1_epi16((__mmask32)sh, 1 << 12));
        x = _mm512_add_epi16(x, _mm512_bslli_epi128(x, 2));
        x = _mm512_add_epi16(x, _mm512_bslli_epi128(x, 4));
        x = _mm512_add_epi16(x, _mm512_bslli_epi128(x, 8));
        const __m512i e = _mm512_shuffle_epi8(x, _mm512_set1_epi16(0x0f0e)), e1 = _mm512_maskz_shuffle_i64x2(0xfc, e, e, 0x90), s = _mm512_add_epi16(e, e1);
        x = _mm512_add_epi16(_mm512_add_epi16(x, carry), _mm512_add_epi16(e1, _mm512_maskz_shuffle_i64x2(0xf0, s, s, 0x40)));
        carry = _mm512_permutexvar_epi16(_mm512_set1_epi16(31), x);
        _mm512_store_si512(S0 + i, x);
    }
    nrows = S0[n + 1] & 0xfff;
    if (further && nques != 0) memset(quesb, 0, n / 8 + 16);
    const uint16_t *const before = S0, *const upto = S0 + 1;
    // Each call and each pair of brackets is a context of its own, in which the registers start again. The outer ones are the later ones.
    // Low byte: how many left values wait outside of it; high byte: where its registers start.
#pragma clang loop unroll(disable) vectorize(disable)
    for (uint32_t j = nctx; j-- > 0;)
    {
        const uint32_t i = CX[j], l = LS.L[i], o = LS.O[i], idx = LS.R[i] == C_LBK, w = upto[o] >> 12;
        const uint32_t g = idx & (uint32_t)(vtok[l] == o - 1) & (uint32_t)GETB(symbb, l), s = w ^ ((w ^ ((ctx[o] >> 8) - 1u)) & (0u - g)), q = LS.X[i];
        uint32_t len = (q ^ ((q ^ (LS.F[i] - 1u)) & (0u - idx))) - o; // arithmetic: which of the two it is can't be predicted
        uint16_t* at = ctx + o + 1;
        const __m512i v = _mm512_set1_epi16((short)(w | s << 8));
        for (; len > 64; len -= 32, at += 32) _mm512_storeu_si512(at, v);
        const uint64_t cover = _bzhi_u64(~0ull, len);
        _mm512_mask_storeu_epi16(at, (__mmask32)cover, v);
        _mm512_mask_storeu_epi16(at + 32, (__mmask32)(cover >> 32), v);
    }
#define PKA(x, y, t) _mm512_storeu_si512(t, _mm512_permutex2var_epi16(x, zl, y)); _mm512_storeu_si512(t + 16, _mm512_permutex2var_epi16(x, zh, y))
    {
        const __m512i zl = _mm512_load_si512(ziplo), zh = _mm512_load_si512(ziphi);
        for (uint32_t t = 0; t <= n; t += 32)
        {
            const __m512i be = _mm512_loadu_si512(before + t), la = _mm512_cvtepu8_epi16(_mm256_loadu_si256((const __m256i*)(lastr + t))), up = _mm512_loadu_si512(upto + t), cx = _mm512_loadu_si512(ctx + t);
            PKA(be, la, pka + t); PKA(up, cx, pkb + t);
        }
    }
#pragma clang loop vectorize(disable) unroll_count(4)
    for (uint32_t i = 0; i < m; i += 1) { qa[i] = pka[LS.F[i]]; qb[i] = pkb[LS.O[i]]; }
    const __m512i ev = _mm512_load_si512(evenb), od = _mm512_add_epi8(ev, _mm512_set1_epi8(1));
    const __m512i regs = _mm512_broadcast_i32x4(_mm_setr_epi8(WF_REG_R8, WF_REG_R9, WF_REG_R10, WF_REG_RSI, WF_REG_RDI, WF_REG_RDX, WF_REG_RCX, WF_REG_RAX, -1, -1, -1, -1, -1, -1, -1, -1)), low = _mm512_set1_epi16(0xfff);
    for (uint32_t i = 0; i < m; i += 64)
    {
        const __m512i ew = _mm512_load_si512(evw), ow = _mm512_load_si512(odw);
        const __m512i a0 = _mm512_loadu_si512(qa + i), a1 = _mm512_loadu_si512(qa + i + 16), a2 = _mm512_loadu_si512(qa + i + 32), a3 = _mm512_loadu_si512(qa + i + 48), b0 = _mm512_loadu_si512(qb + i), b1 = _mm512_loadu_si512(qb + i + 16), b2 = _mm512_loadu_si512(qb + i + 32), b3 = _mm512_loadu_si512(qb + i + 48);
        const __m512i rb0 = _mm512_permutex2var_epi16(a0, ew, a1), rb1 = _mm512_permutex2var_epi16(a2, ew, a3), last_ = _mm512_permutex2var_epi8(_mm512_permutex2var_epi16(a0, ow, a1), ev, _mm512_permutex2var_epi16(a2, ow, a3));
        const __m512i dp0 = _mm512_permutex2var_epi16(b0, ew, b1), dp1 = _mm512_permutex2var_epi16(b2, ew, b3), cx0 = _mm512_permutex2var_epi16(b0, ow, b1), cx1 = _mm512_permutex2var_epi16(b2, ow, b3);
        for (uint32_t j = 0; j < 64; j += 32) _mm512_storeu_si512(rowi + i + j, _mm512_add_epi16(one, _mm512_add_epi16(_mm512_and_si512(j == 0 ? rb0 : rb1, low), _mm512_and_si512(_mm512_loadu_si512(rk + i + j), low))));
        const __m512i d0 = _mm512_permutex2var_epi8(_mm512_srli_epi16(dp0, 12), ev, _mm512_srli_epi16(dp1, 12));
        const __m512i c0 = cx0, c1 = cx1, d = _mm512_sub_epi8(d0, _mm512_permutex2var_epi8(c0, od, c1)), own = _mm512_shuffle_epi8(regs, d), last = last_;
        const __m512i dr = _mm512_sub_epi8(d0, _mm512_permutex2var_epi8(c0, ev, c1));
        const __mmask64 zero = _mm512_testn_epi8_mask(dr, dr), root = zero & (__mmask64)~_mm512_movepi8_mask(last) & _mm512_testn_epi8_mask(_mm512_loadu_si512(LS.E + i), _mm512_set1_epi8(1));
        // `p->m` alone as an argument: p goes through the argument's register too.
        const __mmask64 thru = root & _mm512_test_epi8_mask(last, _mm512_set1_epi8(0x20)) & _mm512_cmpeq_epi8_mask(_mm512_loadu_si512(LS.R + i), _mm512_set1_epi8(C_ARROW));
        const __m512i lr = _mm512_and_si512(last, _mm512_set1_epi8(0x4f)), cf = _mm512_and_si512(last, _mm512_set1_epi8(0x40));
        const __m512i own_ = _mm512_mask_mov_epi8(own, (__mmask64)~_mm512_cmpge_epu8_mask(last, _mm512_set1_epi8(-2)), _mm512_or_si512(own, cf));
        const __mmask64 stay = zero & _mm512_testn_epi8_mask(d, d) & _mm512_cmpeq_epi8_mask(_mm512_loadu_si512(LS.R + i), _mm512_set1_epi8(C_CP)) & _mm512_cmpneq_epi8_mask(last, _mm512_set1_epi8(-2));
        _mm512_storeu_si512(RWl + i, _mm512_mask_mov_epi8(_mm512_mask_mov_epi8(own, thru, lr), stay, _mm512_setzero_si512()));
        _mm512_storeu_si512(RTl + i, _mm512_mask_mov_epi8(own_, root, lr));
        if (further && nques != 0) for (uint64_t t = _mm512_cmpeq_epi8_mask(_mm512_loadu_si512(LS.R + i), _mm512_set1_epi8(C_TERN)) & _bzhi_u64(~0ull, m - i < 64 ? m - i : 64); t != 0; t &= t - 1) ternrt[LS.O[i + _tzcnt_u64(t)]] = RTl[i + _tzcnt_u64(t)]; // the first value goes where the result does
    }
}
// P4: the lists by kind.
typedef struct { uint8_t R[MAXN + PAD], RW[MAXN + PAD], RT[MAXN + PAD]; uint16_t L[MAXN + PAD], X[MAXN + PAD], O[MAXN + PAD], F[MAXN + PAD], row[MAXN + PAD], esc[MAXN / 16 + 64]; uint32_t n; } Kind;
static Kind KL[G_N]; static uint16_t ke[64][G_N];
// Whole records of 16 bytes go to the kind's list, one store a handle. Compressing each column for each kind took 103 compresses for 64 handles.
enum { KCAP = 8192, KSTEP = KCAP * 16 + 832 }; // not a power of two apart, or all lists would want the same sets of the L1D
static uint8_t KR[(G_N + 1) * KSTEP] T64; static Rec rtmp[32] T64;
#define KREC(k) ((Rec*)(KR + (k) * KSTEP))
 static uint64_t kmb[MAXN / 64 + 4][16] T64; static uint32_t kcb[MAXN / 64 + 4][16] T64, kev[64][16] T64, rpos[64] T64, rbase0[16] T64; static uint8_t iota8k[64] T64;
static __attribute__((constructor)) void rtab(void) { for (uint32_t k = 0; k < 16; k += 1) rbase0[k] = (k < G_N ? k : G_N) * KSTEP; for (int i = 0; i < 64; i += 1) iota8k[i] = (uint8_t)i; }
static __attribute__((noinline)) void p4_split(void)
{
    const __m512i g = _mm512_load_si512(tabG), iota = _mm512_load_si512(iota8k);
    __m512i base = _mm512_load_si512(rbase0); uint8_t* const kr = KR;
    for (uint32_t i = 0; i < LS.n; i += 64)
    {
        const __mmask64 in = _bzhi_u64(~0ull, LS.n - i < 64 ? LS.n - i : 64);
        const __m512i gv = _mm512_mask_permutexvar_epi8(_mm512_set1_epi8(G_N), in, _mm512_loadu_si512(LS.R + i), g);
        // A handle's number among those of its kind in this block: the n-th set bit of the kind's mask gets n.
        __m512i pos = _mm512_setzero_si512(); uint64_t* const km = kmb[i >> 6];
#pragma clang loop unroll(full)
        for (uint32_t k = 0; k < G_N; k += 1) { const __mmask64 m = _mm512_cmpeq_epi8_mask(gv, _mm512_set1_epi8((char)k)); pos = _mm512_mask_expand_epi8(pos, m, iota); km[k] = m; }
        _mm512_store_si512(kcb[i >> 6], base);
#define PART(q) _mm512_store_si512(rpos + 16 * q, _mm512_add_epi32(_mm512_permutexvar_epi32(_mm512_cvtepu8_epi32(_mm512_extracti32x4_epi32(gv, q)), base), _mm512_slli_epi32(_mm512_cvtepu8_epi32(_mm512_extracti32x4_epi32(pos, q)), 4)))
        PART(0); PART(1); PART(2); PART(3);
        base = _mm512_add_epi32(base, _mm512_slli_epi32(_mm512_inserti64x4(_mm512_castsi256_si512(_mm512_cvtepi64_epi32(_mm512_popcnt_epi64(_mm512_load_si512(km)))), _mm512_cvtepi64_epi32(_mm512_popcnt_epi64(_mm512_load_si512(km + 8))), 1), 4));
#pragma clang loop unroll(full)
        for (uint32_t h = 0; h < 64; h += 32)
        {
            const uint32_t at = i + h; uint8_t* const t = (uint8_t*)rtmp;
#define W8(p) _mm512_cvtepu8_epi16(_mm256_loadu_si256((const __m256i*)((p) + at)))
            const __m512i c0 = _mm512_loadu_si512(LS.L + at), c1 = _mm512_loadu_si512(LS.X + at), c2 = _mm512_loadu_si512(LS.O + at), c3 = _mm512_loadu_si512(LS.F + at), c4 = _mm512_loadu_si512(rowi + at), c5 = W8(LS.R), c6 = W8(RWl), c7 = W8(RTl);
            const __m512i a0 = _mm512_unpacklo_epi16(c0, c1), a1 = _mm512_unpackhi_epi16(c0, c1), a2 = _mm512_unpacklo_epi16(c2, c3), a3 = _mm512_unpackhi_epi16(c2, c3), a4 = _mm512_unpacklo_epi16(c4, c5), a5 = _mm512_unpackhi_epi16(c4, c5), a6 = _mm512_unpacklo_epi16(c6, c7), a7 = _mm512_unpackhi_epi16(c6, c7);
            const __m512i b0 = _mm512_unpacklo_epi32(a0, a2), b1 = _mm512_unpackhi_epi32(a0, a2), b2 = _mm512_unpacklo_epi32(a1, a3), b3 = _mm512_unpackhi_epi32(a1, a3), b4 = _mm512_unpacklo_epi32(a4, a6), b5 = _mm512_unpackhi_epi32(a4, a6), b6 = _mm512_unpacklo_epi32(a5, a7), b7 = _mm512_unpackhi_epi32(a5, a7);
            _mm512_store_si512(t, _mm512_unpacklo_epi64(b0, b4)); _mm512_store_si512(t + 64, _mm512_unpackhi_epi64(b0, b4)); _mm512_store_si512(t + 128, _mm512_unpacklo_epi64(b1, b5)); _mm512_store_si512(t + 192, _mm512_unpackhi_epi64(b1, b5));
            _mm512_store_si512(t + 256, _mm512_unpacklo_epi64(b2, b6)); _mm512_store_si512(t + 320, _mm512_unpackhi_epi64(b2, b6)); _mm512_store_si512(t + 384, _mm512_unpacklo_epi64(b3, b7)); _mm512_store_si512(t + 448, _mm512_unpackhi_epi64(b3, b7));
#pragma clang loop unroll(full) vectorize(disable)
            for (uint32_t x = 0; x < 32; x += 1) _mm_store_si128((__m128i*)(kr + rpos[h + x]), _mm_load_si128((const __m128i*)(t + (x & 7) * 64 + (x >> 3) * 16)));
        }
    }
    const uint32_t w = (LS.n + 63) >> 6; _mm512_store_si512(kcb[w], base); _mm512_store_si512(kmb[w], _mm512_setzero_si512()); _mm512_store_si512(kmb[w] + 8, _mm512_setzero_si512());
    // Behind each list stand 16 empty records: a kernel always reads 16.
    for (uint32_t k = 0; k < G_N; k += 1) for (uint32_t x = 0; x < 256; x += 64) _mm512_storeu_si512(kr + kcb[w][k] + x, _mm512_setzero_si512());
    const __m512i zero = _mm512_load_si512(rbase0);
    for (uint32_t r = 0; r < rounds_n; r += 1) // how far each round got in each list
    {
        const uint32_t e = gr[r], at = e >> 6; const __m512i low = _mm512_set1_epi64((long long)_bzhi_u64(~0ull, e & 63));
        const __m512i c = _mm512_inserti64x4(_mm512_castsi256_si512(_mm512_cvtepi64_epi32(_mm512_popcnt_epi64(_mm512_and_si512(low, _mm512_load_si512(kmb[at]))))), _mm512_cvtepi64_epi32(_mm512_popcnt_epi64(_mm512_and_si512(low, _mm512_load_si512(kmb[at] + 8)))), 1);
        _mm512_store_si512(kev[r], _mm512_add_epi32(_mm512_srli_epi32(_mm512_sub_epi32(_mm512_load_si512(kcb[at]), zero), 4), c));
    }
}
// The columns once more, for the comparison only.
static void p4_columns(void)
{
    for (uint32_t k = 0; k < G_N; k += 1)
    {
        Kind* q = &KL[k]; q->n = rounds_n != 0 ? kev[rounds_n - 1][k] : 0; for (uint32_t r = 0; r < rounds_n; r += 1) ke[r][k] = (uint16_t)kev[r][k];
        for (uint32_t i = 0; i < q->n; i += 1) { const Rec* x = &KREC(k)[i]; q->L[i] = x->L; q->X[i] = x->X; q->O[i] = x->O; q->F[i] = x->F; q->row[i] = x->row; q->R[i] = (uint8_t)x->R; q->RW[i] = (uint8_t)x->RW; q->RT[i] = (uint8_t)x->RT; }
    }
}
uint64_t vdummy[MAXN + PAD];
static uint32_t lbl[MAXN + PAD]; static uint8_t escf[G_N][MAXN + PAD], livef[2][MAXN + PAD];
static uint64_t escn[G_N], stepn[G_N], why[8];
static void repair(uint32_t g, uint32_t f, uint32_t n, const uint64_t* oldl, const uint64_t* oldx);
static void lv_why(uint32_t g, uint32_t i, uint64_t l, uint64_t x);
#include "leave.h"
static __attribute__((noinline)) void p5_kernels(void)
{
    uint32_t a[G_N] = { 0 }; nwait = 0; if (leaving) lv_ranks(n_tok);
    if (leaving) for (uint32_t i = nfurther; i < LS.n; i += 1) _mm256_storeu_si256((__m256i*)rows[rowi[i]], _mm256_setzero_si256());
    for (uint32_t r = 0; r < rounds_n; r += 1)
        for (uint32_t g = 0; g < (leaving ? G_N : G_OTHER); g += 1)
        {
            if (g == G_OTHER) { const uint32_t f = a[g], n = kev[r][g] - f; a[g] = kev[r][g]; if (repairing) for (uint32_t i = 0; i < n; i += 1) { const Rec* q = &KREC(g)[f + i]; if (q->R != C_XTRA && q->R != C_OPENI) lv_why(g, f + i, val[q->L], val[q->X]); } if (n != 0) LVT(g, lv_other(KREC(g) + f, n)); if (r + 1 == rounds_n && nwait != 0) LVT(G_N + 1, lv_live()); continue; }
            if (g == G_ARG && r + 1 != rounds_n) continue; // nothing reads what an argument leaves: all at the end, side by side
            const uint32_t f = a[g], n = kev[r][g] - f;
            a[g] = kev[r][g];
            if (n == 0) continue;
            Kind* q = &KL[g];
            uint16_t esc[MAXN / 16 + 64];
const B3 B3_ = { KREC(g) + f, q->L + f, q->X + f, q->O + f, esc }, B = B3_;
            static uint64_t ol[MAXN], ox[MAXN];
            if (repairing && !leaving && g <= G_ASG) for (uint32_t i = 0; i < n; i += 1) { const uint64_t l = val[B.L[i]]; const uint32_t rg = (uint32_t)l & 15; if (!(l & 0x60) && rg != 3 && rg < 12 && ncp[q->F[f + i]] != ncp[q->O[f + i]]) { livef[g][f + i] = 1; n_live += 1; } else livef[g][f + i] = 0; }
            if (repairing) for (uint32_t i = 0; i < n; i += 1) { ol[i] = val[B.L[i]]; ox[i] = val[(g == G_ARG ? B.O : B.X)[i]]; }
            switch (g)
            {
            case G_BIN: k_binary3(val, &B3_, n, tabIdx); break;
            case G_ASG: k_assign3(val, &B3_, n); break;
            case G_MEM: k_member2(val, &B, D, n, C_ARROW); break;
            case G_PRE: k_prefix3(val, &B3_, D, n); break;
            case G_IDX: k_index3(val, &B3_, n); break;
            case G_ARG: k_arg3(val, &B3_, n); break;
            case G_CALL: k_call3(val, &B3_, n); break;
            case G_LEAF: k_leaf3(val, &B3_, n); break;
            case G_STEP: k_step3(val, &B3_, n); break;
            case G_CAS: k_cassign3(val, &B3_, n); break;
            case G_COND: k_cond3(val, &B3_, n, C_LAND, C_LOR, C_RET); break;
            }
            if (leaving && (g <= G_ASG || g == G_CAS)) LVT(G_N, lv_waits(g, KREC(g) + f, n));
            val[0] = 0; // the lanes behind a list's end wrote there, and a missing operand reads it
            if (repairing) { memset(escf[g] + f, 0, n); memcpy(q->esc, esc, 2 * ((n + 15) / 16)); repair(g, f, n, ol, ox); }
            if (leaving && g == G_CALL && nsix != 0) for (uint32_t i = 0; i < n; i += 1) for (uint32_t j = 0; j < nsix; j += 1) if (KREC(g)[f + i].O == six[j]) esc[i >> 4] |= (uint16_t)(1u << (i & 15));
            if (leaving) { const uint32_t c = lv_pick(esc, n); if (c != 0) { if (E->const_val_count > lv_maxc) lv_maxc = E->const_val_count; LVT(g, lv_kernel(g, KREC(g) + f, n, c, val)); } }
        }
}
// P6: all rows in order, without the holes.
static uint32_t nout;
static __attribute__((noinline)) uint64_t* lv_far(uint64_t* o, uint32_t i) // two rows of which one stands in the side buffer
{
    for (uint32_t r = i; r < i + 2; r += 1)
    {
        const uint64_t a = rows[r][0];
        if ((a & 0xff) == LV_MARK) { const uint32_t k = (uint32_t)(a >> 8) & 0xffffff; const uint64_t* s = side + (a >> 32); for (uint32_t j = 0; j < k; j += 8) _mm512_storeu_si512(o + j, _mm512_loadu_si512(s + j)); o += k; }
        else { const __m256i x = _mm256_loadu_si256((const __m256i*)rows[r]); const __mmask8 m = _mm256_test_epi64_mask(x, x); _mm256_storeu_si256((__m256i*)o, _mm256_maskz_compress_epi64(m, x)); o += _mm_popcnt_u32(m); }
    }
    return o;
}
static __attribute__((noinline)) void p6_press(void)
{
    uint64_t* o = out;
    const __m512i mark = _mm512_set1_epi64(LV_MARK);
    for (uint32_t i = 1; i <= nrows; i += 2)
    {
        const __m512i x = _mm512_loadu_si512(rows[i]);
        const __mmask8 far_ = _mm512_cmpeq_epi64_mask(_mm512_and_si512(x, mark), mark);
        if (__builtin_expect(far_ != 0, 0)) { o = lv_far(o, i); continue; }
        const __mmask8 m = _mm512_test_epi64_mask(x, x);
        _mm512_storeu_si512(o, _mm512_maskz_compress_epi64(m, x));
        o += _mm_popcnt_u32(m);
    }
    nout = (uint32_t)(o - out);
}
// What the fallback of one operator would leave as its value, by plain C: for the share of operators that leave the fast path, not counted.
static uint32_t* hk; static uint64_t* hv; static uint32_t hbits = 18;
static bool hfind(uint32_t key, uint64_t* v) { uint32_t i = (key * 0x9e3779b1u) >> (32 - hbits); while (hk[i] != 0) { if (hk[i] == key) { *v = hv[i]; return true; } i = (i + 1) & ((1u << hbits) - 1); } return false; }
static void hput(uint32_t key, uint64_t v) { uint32_t i = (key * 0x9e3779b1u) >> (32 - hbits); while (hk[i] != 0 && hk[i] != key) i = (i + 1) & ((1u << hbits) - 1); hk[i] = key; hv[i] = v; }
static const char* cname[64];
static uint64_t kinds_esc[G_N][64];
typedef struct { char s[64]; uint32_t n; } Why; static Why whys[4096]; static uint32_t nwhy;
static const char* tcls(uint64_t v) { const uint32_t t = (uint32_t)v >> 8; static char b[4][24]; static int q; q = (q + 1) & 3; char* o = b[q]; const uint32_t d = (t >> 4) & 7;
    if (v == 0) return "?"; if (t & BUSTER_WF_TY_BITFIELD && !(d && !(t & 0x80))) { if (!d) return "bitfield"; } if (t & BUSTER_WF_TY_ARRAY) return (t & 0x80) ? "array-of-struct" : "array"; if (d) { sprintf(o, "ptr%u%s", d, (t & 0x80) ? "s" : ""); return o; } if (t & 0x80) return "struct"; if (t & 8) return "float"; sprintf(o, "%c%d", (t & 4) ? 'u' : 'i', 8 << (t & 3)); return o; }
static const char* fcls(uint64_t v) { return v == 0 ? "" : (v & 0x80) ? "local" : (v & 0x20) ? "imm" : (v & 0x10) ? ((v & 0x40) ? "slot" : "mem") : "reg"; }
static uint32_t why_add(const char* k, uint64_t l, uint64_t x, uint32_t t) { char b[64]; snprintf(b, 64, "%s %s.%s %s.%s%s", k, tcls(l), fcls(l), tcls(x), fcls(x), (x & 0x6f) == t && x != 0 ? " clash" : ""); uint32_t i = 0; while (i < nwhy && strcmp(whys[i].s, b) != 0) i++; if (i == nwhy && nwhy < 4096) strcpy(whys[nwhy++].s, b); if (i < 4096) whys[i].n++; return i; }
static int wcmp(const void* a, const void* b) { return (int)((const Why*)b)->n - (int)((const Why*)a)->n; }
static uint16_t escw[G_N][MAXN + PAD]; static void lv_why(uint32_t g, uint32_t i, uint64_t l, uint64_t x)
{
    static const char* kn[G_N] = { "bin", "asg", "mem", "pre", "idx", "arg", "call", "cond", "leaf", "step", "op=", "other" }; char nm[16]; const Kind* q = &KL[g];
    snprintf(nm, 16, "%s", g == G_BIN || g == G_PRE ? cname[q->R[i] & 63] : g == G_OTHER ? (q->R[i] == C_INITC ? "init" : q->R[i] == C_LANDV || q->R[i] == C_LORV ? "&&value" : "?:") : g == G_COND ? (q->R[i] == C_RET ? "return" : q->R[i] == C_COND ? "if" : "&&") : kn[g]);
    escn[g] += 1; escf[g][i] = 1; escw[g][i] = why_add(nm, g == G_ARG || g == G_PRE || g == G_COND ? 0 : l, g == G_MEM || g == G_CALL ? 0 : x, g <= G_ASG ? q->RT[i] : 255);
}
static void repair(uint32_t g, uint32_t f, uint32_t n, const uint64_t* oldl, const uint64_t* oldx)
{
    Kind* q = &KL[g];
    stepn[g] += (n + 15) / 16;
    if (g == G_COND) for (uint32_t i = 0; i < n; i += 1) if ((q->R[f + i] == C_LAND || q->R[f + i] == C_LOR) && GETB(valctx, q->O[f + i])) { q->esc[i >> 4] |= (uint16_t)(1u << (i & 15)); }
    for (uint32_t i = 0; i < n; i += 1)
    {
        if (((q->esc[i >> 4] >> (i & 15)) & 1) == 0) { if (g <= G_ASG && livef[g][i + f]) { escn[g] += 1; escf[g][f + i] = 1; why_add("over a call", 0, 0, 0); } continue; }
        if (leaving) { lv_why(g, f + i, oldl[i], oldx[i]); continue; }
        const uint64_t l = oldl[i], x = oldx[i]; const uint32_t lt = (uint32_t)l >> 8, xt = (uint32_t)x >> 8;
        escn[g] += 1; escf[g][f + i] = 1;
        { static const char* kn[G_N] = { "bin", "asg", "mem", "pre", "idx", "arg", "call", "cond", "leaf", "step", "op=", "other" }; char nm[16]; if (g == G_BIN || g == G_PRE) snprintf(nm, 16, "%s", cname[q->R[f + i] & 63]); else snprintf(nm, 16, "%s", kn[g]); why_add(nm, g == G_ARG || g == G_PRE || g == G_COND ? 0 : l, g == G_MEM || g == G_CALL ? 0 : x, g <= G_ASG ? q->RT[f + i] : 255); }
        uint64_t v = l & 0xffffffffull;
        if (g == G_MEM)
        {
            const uint32_t key = (((uint32_t)l >> 16) << 19) | (D[q->O[i] + 1u] & 0x7ffffu); uint64_t m;
            const bool ar = q->R[f + i] == C_ARROW;
            if ((lt & BUSTER_WF_TY_STRUCT) == 0) { kinds_esc[g][1] += 1; v = 0x10 | (uint64_t)2 << 8; }
            else if (!hfind(key, &m)) { kinds_esc[g][2] += 1; v = 0x10 | (uint64_t)2 << 8; }
            else { kinds_esc[g][3 + (ar ? 1 : 0)] += 1; v = (uint32_t)m + (ar ? q->RW[f + i] : (uint32_t)l & 0x4f); }
        }
        else if (g == G_BIN)
        {
            const uint32_t pl = (lt >> 4) & 7, pr = (xt >> 4) & 7, op = tabIdx[q->R[f + i]];
            kinds_esc[g][pl ? 1 : pr ? 2 : ((lt | xt) & BUSTER_WF_TY_FLOAT) ? 3 : ((lt ^ xt) & 7) ? 4 : ((l | x) & 0x80) ? 5 : 6] += 1;
            uint32_t t = pl ? lt : pr ? xt : ((lt | xt) & BUSTER_WF_TY_FLOAT) ? (BUSTER_WF_TY_FLOAT | 3) : ((lt | xt) & 3) == 3 ? (3 | ((lt | xt) & 4 & ((lt & 3) == (xt & 3) ? 7 : (lt & 3) == 3 ? lt : xt))) : 2;
            (void)op;
            v = q->RT[f + i] | (uint64_t)t << 8;
        }
        else if (g == G_ASG) { kinds_esc[g][(lt & BUSTER_WF_TY_BITFIELD) && !(lt & 0x70) ? 1 : (lt & BUSTER_WF_TY_STRUCT) && !(lt & 0x70) ? 2 : (lt & BUSTER_WF_TY_FLOAT) ? 3 : (lt & 0x70) ? 4 : ((l & 0x5f) == ((uint64_t)q->RT[f + i] | 0x10)) ? 5 : 6] += 1; v = q->RT[f + i] | (uint64_t)lt << 8; }
        else if (g == G_IDX)
        {
            const bool st = (lt & BUSTER_WF_TY_STRUCT) != 0; const uint32_t depth = (lt >> 4) & 7;
            kinds_esc[g][st ? 1 : 2] += 1;
            v = q->RW[f + i] | 0x10 | (uint64_t)(depth > 1 ? lt - 16 : st ? lt & (BUSTER_WF_TY_STRUCT | BUSTER_WF_TY_SID_MASK) : 2) << 8;
        }
        else if (g == G_CALL) { kinds_esc[g][((l & 15) != WF_SYM_FUNC) ? 1 : (l >> 63) ? 2 : ((l >> 55) & 1) ? 3 : 4] += 1; v = l & 0xffffff00ull; }
        else if (g == G_STEP || g == G_CAS) { kinds_esc[g][1] += 1; const bool pre = g == G_STEP && (q->R[f + i] == C_INCP || q->R[f + i] == C_DECP); const uint64_t u = pre ? x : l; val[pre ? q->X[f + i] : q->L[f + i]] = q->RT[f + i] | (u & 0xffffff00ull); continue; }
        else if (g == G_PRE)
        {
            const uint8_t c = q->R[f + i]; const uint32_t depth = (xt >> 4) & 7;
            kinds_esc[g][c - C_PRE + 1] += 1;
            if (c == C_DEREF) v = q->RT[f + i] | 0x10 | (uint64_t)(depth > 1 ? xt - 16 : xt & (BUSTER_WF_TY_STRUCT | BUSTER_WF_TY_SID_MASK)) << 8;
            else if (c == C_CAST) v = (x & 0xff) | (uint64_t)D[q->O[i]] << 8;
            else if (c == C_ADDR) v = q->RT[f + i] | (uint64_t)((xt & ~0x70u) + (depth + 1) * 16) << 8;
            else v = q->RT[f + i] | (uint64_t)xt << 8;
            val[q->X[f + i]] = v; continue;
        }
        else if (g == G_ARG) { kinds_esc[g][(xt & BUSTER_WF_TY_STRUCT) && !(xt & 0x70) ? 1 : (xt & BUSTER_WF_TY_FLOAT) ? 2 : (xt & BUSTER_WF_TY_ARRAY) ? 3 : (x & 0xf) == WF_SYM_FUNC ? 4 : 5] += 1; continue; }
        else { kinds_esc[g][1] += 1; continue; }
        val[q->L[f + i]] = v;
    }
}
#include "ref.h"
#include "cmp3.h"
#define ctrb ctrb_x
#include "ctl.h"
#include "ctl3.h"
#undef ctrb
#include "marks.h"
static Pc cz_; static uint64_t mkbad[5]; static uint32_t mkshown;
int main(int argc, char** argv)
{
    char name[256];
    snprintf(name, sizeof name, DATA "/%s.wfr", argv[1]);
    Wfr w = wfr_open(name);
#ifndef STEP
    if (getenv("PCTL") != NULL) { pctl_ = open(getenv("PCTL"), O_WRONLY); pack_ = open(getenv("PACK"), O_RDONLY); }
#endif
    const uint32_t chunk = (uint32_t)atoi(argv[2]);
    if (getenv("ENGINE") != NULL) { char a_[256]; snprintf(a_, sizeof a_, "%s/%s.args", getenv("ENGINE"), argv[1]); char l_[256]; snprintf(l_, sizeof l_, "%s/engine.so", getenv("ENGINE")); lv_open_engine(&w, l_, a_); }
    tables(); mtables(); kbin_tables(); names_init(); vtables();
    for (int i = 0; i < 64; i += 1) { tabN[i] = i == C_INITC && leaving ? 1 : i == C_LBK || tabG[i] == G_STEP || tabG[i] == G_CAS ? 2 : i == C_SEP || i == C_INITC || i == C_ARGN || i == C_LP ? 0 : 1; tabW[i] = ((tabG[i] == G_BIN || (leaving && (i == C_TERN || i == C_LANDV || i == C_LORV)) || tabG[i] == G_ASG || (i >= C_BIN && i < C_TERN)) && i != C_LAND && i != C_LOR ? 0xf0 : 0) | tabN[i]; }
    kt_step[C_INCP] = 1; kt_step[C_PINC] = 3; kt_step[C_PDEC] = 2; { const uint8_t ops[11] = { 0, WF_MOP_ADD_RR, WF_MOP_SUB_RR, 0, 0, 0, WF_MOP_AND_RR, WF_MOP_OR_RR, WF_MOP_XOR_RR, 0, 0 }; for (int i = 0; i < 11; i += 1) kt_cas[C_BIN + i] = ops[i]; }
    { char nm[256]; snprintf(nm, sizeof nm, DATA "/%s.arr", argv[1]); FILE* f = fopen(nm, "r"); uint32_t r[4]; while (fread(r, 16, 1, f) == 1) if (r[0] < (1u << 13)) { k3_arr_stride[r[0]] = r[1]; k3_arr_elem[r[0]] = r[3]; } fclose(f); }
    cname[C_LEAFH] = "leaf"; cname[C_ARGE] = "arg at the end"; cname[C_ARGN] = "-"; for (uint32_t i = 0; i < w.h.n_structs; i += 1) if (w.st[i].sid < (1u << 14)) k3_stride[w.st[i].sid] = w.st[i].size;
    for (int i = 0; i < 32; i += 1) iota16[i] = (uint16_t)i;
    uint8_t* istd = calloc(1, 1u << 20);
    for (uint32_t i = 0; i < w.h.n_syms; i += 1) if (w.s[i].kind == 7) istd[w.s[i].ident_id] = 1;
    uint64_t* vals = calloc(w.h.n_toks + 1, 8);
    snprintf(name, sizeof name, DATA "/%s.val", argv[1]);
    { FILE* f = fopen(name, "r"); uint64_t h; uint32_t at = 0; static uint64_t buf[1u << 20];
      while (fread(&h, 8, 1, f) == 1) { const uint32_t n = (uint32_t)h, id = (uint32_t)(h >> 32); if (fread(buf, 8, n, f) != n) break; uint32_t g = at; while (g < w.h.n_funcs && (w.f[g].fn_id != id || w.f[g].tok_count != n)) g++; if (g < w.h.n_funcs) { memcpy(vals + w.f[g].tok_start, buf, 8ull * n); at = g + 1; } } fclose(f); }
    hk = calloc(4, 1u << hbits); hv = calloc(8, 1u << hbits);
    snprintf(name, sizeof name, DATA "/%s.mem", argv[1]);
    { const uint32_t bits = 19; mem_tab = aligned_alloc(64, sizeof(Mem) << bits); memset(mem_tab, 0xff, sizeof(Mem) << bits); mem_shift = 32 - bits; FILE* f = fopen(name, "r"); uint64_t r[2]; while (fread(r, 16, 1, f) == 1) { mem_tab[((uint32_t)r[0] * 0x9e3779b1u) >> mem_shift] = (Mem){ (uint32_t)r[0], 0, r[1] }; hput((uint32_t)r[0], r[1]); } fclose(f); }
    cmp_open(argv[1], &w); const bool first = argc > 3 && strcmp(argv[3], "first") == 0; const int cr = first ? 0 : 1; cm_show = argc > 3 && !first ? (uint32_t)atoi(argv[3]) : 0;
    pc_open(); pc_calibrate();
#ifdef DECLS
    for (int i = 0; i < 64; i += 1) iota8d[i] = (uint8_t)i;
    tabThru[27] = tabThru[20] = tabThru[16] = 1; uint64_t sdn = 0, sda = 0;
#endif
    ctl_tables(); ctl2_tables(); ctl3_tables(); Pc cb = { 0 }; uint64_t scb = 0, sheads = 0; for (int i = 0; i < 256; i += 1) base_of[i] = bind;
    Pc cv = { 0 }; static uint32_t vwant[MAXN + PAD]; uint64_t slmax = 0, sbig = 0, slocal = 0, sother = 0, sglob = 0, swrong = 0; Pc ce = { 0 }, cw = { 0 }, cn = { 0 }, cc_ = { 0 }; uint64_t sev = 0, scm = 0, srun = 0, sdecl = 0, sdup = 0;
    Pc cl_ = { 0 }; uint64_t bad15 = 0, badl = 0, bad25 = 0, badl2 = 0;
    enum { PH = 6 }; Pc acc[PH] = { { 0 } }; static const char* pn[PH] = { "stream", "rounds", "ranks", "split", "kernels", "press" };
    static uint64_t oth[64]; uint64_t toks = 0, chunks = 0, mops = 0, hn[G_N] = { 0 }, nr = 0, left = 0, values = 0, hs = 0;
    for (int rep = 0; rep < (first ? 1 : 3); rep += 1)
    {
        repairing = rep == 2;
        for (uint32_t fi = 0, fo = 0; fi < w.h.n_funcs;)
        {
            // Whole functions while they fit; a longer one is cut behind a statement.
            uint32_t n = 0;
            while (fi < w.h.n_funcs)
            {
                const Func* f = &w.f[fi]; const Tok* t = &w.t[f->tok_start];
                uint32_t take = f->tok_count - fo;
                if (n + take > chunk) { take = chunk - n; while (take > 0 && !(t[fo + take - 1].pdepth == 0 && (t[fo + take - 1].kind == 22 || (t[fo + take - 1].kind == 19 && t[fo + take].kind != 23 && t[fo + take].kind != 22)))) take -= 1; }
                for (uint32_t i = 0; i < take; i += 1) { const Tok* u = &t[fo + i]; K[n + i] = u->kind; PD[n + i] = u->pdepth; D[n + i] = u->data; val0[n + i] = 0; out[n + i] = vals[f->tok_start + fo + i]; TD[n + i] = u->kind == 1 && u->data < (1u << 20) ? istd[u->data] : 0; chf[n + i] = fi; cht[n + i] = fo + i; retty[n + i] = f->ret_ty; }
                n += take; fo += take;
                if (fo < f->tok_count) break;
                fi += 1; fo = 0;
            }
            if (n == 0) { fprintf(stderr, "stuck at function %u token %u\n", fi, fo); fo += 1; continue; }
            for (uint32_t i = 0; i + 2 < n; i += 1) if (K[i] == 16 && K[i + 1] == 65 && K[i + 2] == 17) D[i] = BUSTER_WF_TY_VOID;
            memset(K + n, 22, 64); memset(TD + n, 0, 64); memset(PD + n, 0, 64); if (leaving) heads_for(n);
            static uint64_t mk0[5][MAXN / 64 + 8]; static uint64_t* const mkp[5] = { dropb, sepb, openb, closeb, valb };
            if (rep == 2) { p0_marks(K, TD, n); for (int q = 0; q < 5; q += 1) memcpy(mk0[q], mkp[q], 8 * (n / 64 + 2)); }
            STEP_CHUNK; Pc z0 = pc_now(); nlst = 0; if (getenv("PLAIN") != 0) p0_marks(K, TD, n); else pm_marks(K, TD, PD, n); Pc z1 = pc_now(); STEP_OFF; if (rep == cr) pc_add(&cz_, z0, z1);
            if (rep == 2)
                for (int q = 0; q < 5; q += 1)
                    for (uint32_t i = 0; i < n; i += 1)
                    {
                        const bool was = GETB(mk0[q], i), is = GETB(mkp[q], i);
                        if (was != is && !(q == 0 && (ty_of_kind[K[i]] || TD[i] || K[i] == 58))) { mkbad[q] += 1; if (mkshown < 24) { mkshown += 1; fprintf(stderr, "mark %d at %u: plain %d:", q, i, was); for (uint32_t j = i > 7 ? i - 7 : 0; j < i + 5; j += 1) fprintf(stderr, j == i ? " [%u]" : " %u", K[j]); fprintf(stderr, "\n"); } }
                    }
            Pc t[PH + 1];
            STEP_ON; t[0] = pc_now(); const uint32_t s = p1_stream(K, TD, PD, n, bufC[0] + PAD, bufI[0] + PAD);
            t[1] = pc_now(); STEP_OFF;
#ifdef DECLS
            if (rep == cr) { sdn += dndS; sda += dnaS; }
#endif
            // The values come from the names pass: here from the recording, with a walk over the tokens that stayed.
            if (leaving) lv_chunk(K, D, PD, n);
            val[0] = 0;
            for (uint32_t i = 1; i < nval; i += 1) val[i] = K[vtok[i]] == 5 ? 0 : K[vtok[i]] == 3 ? wf_val_pack(0u, 0x30u, wf_ty_ptr(wf_ty_scalar(0u, false), 0u), vtok[i]) : out[vtok[i]];

            if (leaving && rep == cr) lv_check(n);
            if (leaving) { lv_types(n); lv_values(n); }
            if (lv_debug) memcpy(lv_first, val, 8 * nval);
            memcpy(ctrb_x, ctrb_, sizeof ctrb_x);
            // Runs between declarations and ends of scopes that had some: where the names pass has to stop.
            {
                // A function's locals are bound once, when it starts: of a name that is declared twice, the last one. Each use then looks for the declaration whose block it is in (pn_places).
                nrun = 0; uint32_t vi = 1, nl = 0, fa = 0; static uint32_t lastof[1u << 20], ids[MAXN]; lfirst[0] = 0; llast[0] = 0xffff; lprev[0] = 0;
                for (uint32_t i = 0; i <= n; i += 1)
                {
                    if (i == n || (i != 0 && chf[i] != chf[i - 1]))
                    {
                        for (; vi < nval && vtok[vi] < i; vi += 1)
                        {
                            const uint32_t t = vtok[vi], j = K[t] == 1 ? lastof[D[t] & 0xfffff] : 0; uint32_t x = j; while (x != 0 && !(t >= lfirst[x] && t <= llast[x])) x = lprev[x];
                            vplace[vi] = j != 0 ? (uint64_t)j << 32 | BUSTER_WF_VAL_FAST_LOCAL : 0; vwant[vi] = x; if (rep == cr) { slocal += j != 0; sother += x != j; sglob += j != 0 && x == 0; }
                        }
                        if (nrun == 0 || runs[nrun - 1] != vi) runs[nrun++] = vi;
                        for (; fa < nl; fa += 1) lastof[ids[fa + 1]] = 0;
                        if (i == n) { lcount = nl + 1; slmax = nl > slmax ? nl : slmax; sbig += nl >= 127; break; }
                    }
                    if (K[i] == 1 && !GETB(dropb, i) && i != 0 && GETB(dropb, i - 1) && (K[i - 1] == 58 || ty_of_kind[K[i - 1]] || TD[i - 1]) && nl < 511)
                    {
                        // The block ends at its `}`; that of a name in a for's head with the statement.
                        uint32_t e = i; int dep = 0; if (PD[i] == 1) { while (e < n && !(K[e] == 17 && PD[e] == 0)) e += 1; e += 1; if (K[e] != 18) { while (e < n && !(K[e] == 22 && PD[e] == 0)) e += 1; } else { dep = 1; e += 1; for (; e < n && dep > 0; e += 1) dep += (K[e] == 18) - (K[e] == 19); e -= 1; } }
                        else for (; e < n && chf[e] == chf[i]; e += 1) { dep += K[e] == 18; if (K[e] == 19 && dep-- == 0) break; }
                        const uint32_t id = D[i] & 0xfffff; nl += 1; ids[nl] = id; lprev[nl] = (uint16_t)lastof[id]; lfirst[nl] = (uint16_t)i; llast[nl] = (uint16_t)(e < n ? e : n); lastof[id] = nl; if (rep == cr) { sdecl += 1; sdup += lprev[nl] != 0; }
                    }
                }
            }
            pc_events3(K, PD, n); chf3 = chf; ctl3_last = false; ctl3_semis(K, n); Pc y0 = pc_now(); pc_events3(K, PD, n); pc_bulk3(K); Pc y1 = pc_now(); if (rep == 2) ctl3_compare(n); if (rep == cr) { pc_add(&cb, y0, y1); scb += ncm3; sheads += nh_; }
            Pc x0 = pc_now(); pc_events(K, PD, n); Pc x1 = pc_now(); pc_walk(); Pc x2 = pc_now(); pn_names(K, D, vdummy); __asm__ volatile("" ::: "memory"); Pc x3 = pc_now(); pn_places(vplace, nval); Pc x4 = pc_now(); if (rep == cr) for (uint32_t i = 1; i < nval; i += 1) swrong += (uint32_t)(vplace[i] >> 32) != vwant[i];
            if (rep == cr) { pc_add(&ce, x0, x1); pc_add(&cw, x1, x2); pc_add(&cn, x2, x3); pc_add(&cv, x3, x4); sev += nev; scm += ncm; srun += nrun; }
            const bool check = rep == 0 && !first;
            static Lists P; static uint8_t plast[MAXN + 2 * PAD]; static uint64_t sbin[MAXN / 64 + 4]; static uint32_t pn15;
            if (check) { p15_leaves(K, n); pn15 = nleaf; P = LS; memcpy(plast, lastr, n + 1); }
            STEP_ON; Pc l0 = pc_now(); v15_leaves(K, PD, n); if (leaving) lasts_for(); if (leaving) LVT(G_N + 2, lv_before(n)); Pc l1 = pc_now(); if (rep == cr) pc_add(&cl_, l0, l1);
            if (check) { bad15 += pn15 != nleaf || memcmp(P.L, LS.L, 2 * nleaf) || memcmp(P.O, LS.O, 2 * nleaf) || memcmp(P.F, LS.F, 2 * nleaf); for (uint32_t i = 0; i < n; i += 1) if (plast[i] != lastr[i]) { if (badl < 12) fprintf(stderr, "last at %u kind %u: plain %x vector %x (next %u %x)\n", i, K[i], plast[i], lastr[i], K[i + 1], lastr[i + 1]); badl += 1; } }
            if (repairing) memset(rows, 0, sizeof rows);
            Pc t1 = pc_now(); p2_rounds(s, n); Pc t15 = pc_now(); { const uint8_t* C_ = bufC[(rounds_n - 1) & 1] + PAD; const uint16_t* I_ = bufI[(rounds_n - 1) & 1] + PAD; for (uint32_t i = 1; i < lastn; i += 1) if (C_[i] >= C_BIN && C_[i] < C_TERN) binb[I_[i] >> 6] &= ~(1ull << (I_[i] & 63)); } if (check) { P = LS; static uint8_t vlast[MAXN + 2 * PAD]; memcpy(vlast, lastr, n + 64); const uint32_t r0 = rounds_n; p25_calls(); static Lists Q; Q = LS; memcpy(plast, lastr, n + 1); rounds_n = r0; LS = P; memcpy(lastr, vlast, n + 64); v25_calls(n);
                bad25 += Q.n != LS.n; for (uint32_t i = nleaf; i < LS.n; i += 1) { const uint8_t c = LS.R[i]; const bool d = Q.R[i] != c || (c != C_ARGN && (Q.L[i] != LS.L[i] || Q.O[i] != LS.O[i] || Q.F[i] != LS.F[i])) || ((tabG[c] == G_PRE || c == C_LAND || c == C_LOR) && Q.E[i] != LS.E[i]); if (d) { if (bad25 < 12) fprintf(stderr, "handle %u of %u: plain %u %u %u %u %u vector %u %u %u %u %u\n", i, LS.n, Q.R[i], Q.L[i], Q.O[i], Q.F[i], Q.E[i], c, LS.L[i], LS.O[i], LS.F[i], LS.E[i]); bad25 += 1; } }
                for (uint32_t i = 0; i < n; i += 1) if (plast[i] != lastr[i]) { if (badl2 < 12) fprintf(stderr, "last after calls at %u kind %u: plain %x vector %x\n", i, K[i], plast[i], lastr[i]); badl2 += 1; } }
            else v25_calls(n); Pc t16 = pc_now(); if (rep == cr) pc_add(&cc_, t15, t16);
            t[2] = t15; Pc t2 = pc_now(); p3_ranks(n);
            t[3] = pc_now(); p4_split();
            t[4] = pc_now(); if (repairing) p4_columns(); p5_kernels();
            t[5] = pc_now(); p6_press();
            if (rep == 2 && getenv("DUMPI") != NULL) { static int shown; for (uint32_t i = 0; i < LS.n && shown < atoi(getenv("DUMPI")); i += 1) if (LS.R[i] == C_OPENI) { shown += 1; const uint32_t o = LS.O[i]; printf("list handle %u: L %u (tok %u) X %u (tok %u) O %u F %u row %u val L %lx X %lx; tokens", i, LS.L[i], vtok[LS.L[i]], LS.X[i], vtok[LS.X[i]], o, LS.F[i], rowi[i], val[LS.L[i]], val[LS.X[i]]); for (int j = -8; j < 30; j += 1) printf(" %s%u%s%s%s%s", j == 0 ? "[" : "", K[o + j], j == 0 ? "]" : "", GETB(openb, o + j) ? "o" : "", GETB(sepb, o + j) ? "s" : "", GETB(closeb, o + j) ? "c" : ""); printf("\n"); for (uint32_t h = 0; h < LS.n; h += 1) if (LS.R[h] == C_INITC && LS.O[h] >= o - 2 && LS.O[h] <= o + 20) printf("   element handle %u L %u X %u (tok %d) O %d F %d row %u\n", h, LS.L[h], LS.X[h], vtok[LS.X[h]] - o, LS.O[h] - o, LS.F[h] - o, rowi[h]); } }
            t[6] = pc_now(); STEP_OFF; for (uint32_t k = 0; k < G_N; k += 1) KL[k].n = rounds_n != 0 ? kev[rounds_n - 1][k] : 0; 
            if (rep == 2) cmp_chunk(n);
            if (rep != cr) continue;
            pc_add(&acc[0], t[0], t[1]); pc_add(&acc[1], t1, t[2]); t[2] = t2;
            for (int i = 2; i < PH; i += 1) pc_add(&acc[i], t[i], t[i + 1]);
            toks += n; chunks += 1; mops += nout; nr += rounds_n; left += lastn; values += nval; hs += LS.n;
            for (uint32_t g = 0; g < G_N; g += 1) hn[g] += KL[g].n;
            for (uint32_t i = 0; i < KL[G_OTHER].n; i += 1) oth[KREC(G_OTHER)[i].R & 63] += 1;
        }
    }
    const double N = (double)toks; double si = 0, sm = 0, sc = 0;
    printf("%s: %lu tokens, %lu chunks, %.1f rounds, %lu handles, %.3f values a token, %lu micro-ops, %.4f left a token\n", argv[1], toks, chunks, (double)nr / chunks, hs, values / N, mops, left / N);
    for (int i = 0; i < PH; i += 1) { printf("  %-10s %6.2f instr/token %6.2f mispredicts/Ktoken %6.2f cycles/token here\n", pn[i], acc[i].ins / N, 1000.0 * acc[i].mis / N, acc[i].cyc / N); sc += acc[i].cyc / N; si += acc[i].ins / N; sm += 1000.0 * acc[i].mis / N; }
    printf("  %-10s %6.2f instr/token %6.2f mispredicts/Ktoken %6.2f cycles/token here\n", "sum", si, sm, sc);
#ifdef CAUSES
    printf("names %lu, of types %lu; types in parentheses (casts, sizeof) %lu\n", n_ids, n_tn, n_cast);
    for (int z = 0; z < 4; z += 1) printf("section %s: %.2f instr %.2f mis/K %.2f cycles\n", (const char*[]){ "masks", "lists", "sizeof", "plain walk" }[z], csec[z].ins / N, 1000.0 * csec[z].mis / N, csec[z].cyc / N);
    for (int z = 0; z < 14; z += 1) { uint32_t best = 0; for (uint32_t q = 1; q < 65536; q += 1) if (cct[q] > cct[best]) best = q; if (cct[best]) printf("cause: %u behind %u: %u statements, %u tokens walked\n", best & 255, best >> 8, ccn[best], cct[best]); cct[best] = 0; }
#endif
    printf("  marks %.2f instr/token %.2f mis/Ktoken %.2f cycles/token here; %lu lists, %lu statements by the plain walk; other marks than the plain pass: drop %lu, separate %lu, open %lu, close %lu, value %lu\n", cz_.ins / N, 1000.0 * cz_.mis / N, cz_.cyc / N, n_list, n_rare, mkbad[0], mkbad[1], mkbad[2], mkbad[3], mkbad[4]);
    printf("  all of the chain, leaves and calls too: %.2f instr/token, %.2f mispredicts/Ktoken, %.2f cycles/token\n", si + (cl_.ins + cc_.ins) / N, sm + 1000.0 * (cl_.mis + cc_.mis) / N, sc + (cl_.cyc + cc_.cyc) / N);
    printf("  WITH THE MARKS: %.2f instr/token, %.2f mispredicts/Ktoken, %.2f cycles/token\n", si + (cz_.ins + cl_.ins + cc_.ins) / N, sm + 1000.0 * (cz_.mis + cl_.mis + cc_.mis) / N, sc + (cz_.cyc + cl_.cyc + cc_.cyc) / N);
#ifdef DECLS
    printf("  the stream pass found %lu declarations and %lu addresses\n", sdn, sda);
#endif
    printf("  slots and scopes of the values %.2f instr/token %.2f mis/Ktoken %.2f cycles/token here; %lu uses of names that a local has, %lu of them not the last one, %lu of these none of them; %lu wrong; at most %lu locals in a chunk, %lu times 127 or more\n", cv.ins / N, 1000.0 * cv.mis / N, cv.cyc / N, slocal, sother, sglob, swrong, slmax, sbig);
    printf("  control in bulk (with events) %.2f instr/token %.2f mis/Ktoken, %.2f cycles/token here, %lu heads, %lu labels and jumps\n", cb.ins / N, 1000.0 * cb.mis / N, cb.cyc / N, sheads, scb);
    printf("  events %.2f instr/token %.2f mis/Ktoken (%lu events); control walk %.2f, %.2f (%lu micro-ops); names %.2f, %.2f (%lu runs; %lu locals, %lu of them declared before in their function)\n", ce.ins / N, 1000.0 * ce.mis / N, sev, cw.ins / N, 1000.0 * cw.mis / N, scm, cn.ins / N, 1000.0 * cn.mis / N, srun, sdecl, sdup);
    static const char* gn[G_N] = { "binary", "assign", "member", "prefix", "index", "arg", "call", "cond", "leaf", "step", "op=", "other" };
    uint64_t eall = 0, hall = 0;
    for (uint32_t g = 0; g < G_N; g += 1) { printf("  %-7s %7lu, %4.1f a step, %5.1f%% escape:", gn[g], hn[g], stepn[g] ? (double)hn[g] / stepn[g] : 0, hn[g] ? 100.0 * escn[g] / hn[g] : 0); for (int i = 0; i < 16; i += 1) if (kinds_esc[g][i]) printf(" %d:%lu", i, kinds_esc[g][i]); printf("\n"); eall += g == G_OTHER ? hn[g] : escn[g]; hall += hn[g]; }
    if (leaving && lv_timed) { printf("handover by kind, cycles/instructions/mispredictions (number):"); for (uint32_t g = 0; g < G_N + 3; g += 1) printf(" %s %lu/%lu/%lu (%lu)", g < G_N ? gn[g] : g == G_N ? "what waits" : g == G_N + 1 ? "saves" : "before", lv_t[g].cyc, lv_t[g].ins, lv_t[g].mis, g < G_N ? lv_n[g] : 0); printf("\n"); }
    if (leaving) printf("  constants kept at most %u; sizes that fail %lu, lists that fail %lu\n", lv_maxc, lv_cnt[6], lv_cnt[7]);
    if (leaving) { printf("  lists: literal without a value %lu, name without one %lu, static %lu, done %lu, elements without a place %lu; other handles %lu; values that nobody knows:", lv_cnt[0], lv_cnt[1], lv_cnt[2], lv_cnt[3], lv_cnt[4], lv_cnt[5]); for (int i = 0; i < 256; i += 1) if (lv_odd[i]) printf(" %d:%lu", i, lv_odd[i]); printf("\n"); printf("  casts: type as recorded %lu, other %lu, unknown %lu\n  values by token, missing/there:", lv_cast[1], lv_cast[0], lv_cast[2]); for (int i = 0; i < 256; i += 1) if (lv_vk[i][0] + lv_vk[i][1]) printf(" %d:%lu/%lu", i, lv_vk[i][0], lv_vk[i][1]); printf("\n  names as recorded %lu, not %lu\n  calls: direct %lu, by plan %lu, variadic %lu, full %lu, through a pointer %lu, inlined (open) %lu; %lu have something waiting\n  left open:", lv_same, lv_diff, lv_paths[0], lv_paths[1], lv_paths[2], lv_paths[3], lv_paths[4], lv_inl, lv_over); for (uint32_t g = 0; g < G_N; g += 1) if (lv_n[g]) printf(" %s %lu of %lu", gn[g], lv_open[g], lv_n[g]); printf("\n"); }
    printf("  escapes %.1f%% of handles, %.3f a token\n", 100.0 * eall / hall, eall / N);
    printf("  calls %.2f instr/token %.2f mis/Ktoken; without a computed argument %lu (%lu arguments), one %lu (%lu), more %lu (%lu)\n", cc_.ins / N, 1000.0 * cc_.mis / N, n_call[0] / 3, n_args[0] / 3, n_call[1] / 3, n_args[1] / 3, n_call[2] / 3, n_args[2] / 3);
    printf("  leaves %.2f instr/token %.2f mis/Ktoken %.2f cycles; differences from the plain passes: %lu %lu %lu %lu\n", cl_.ins / N, 1000.0 * cl_.mis / N, cl_.cyc / N, bad15, badl, bad25, badl2);
    printf("  jumps and labels of %lu functions compared with today's: the same in %lu (%.1f%%), %lu labels and jumps; %u do without braces\n", c3_fn, c3_ok, 100.0 * c3_ok / c3_fn, c3_ops, nodo / 3);
    cmp_report(toks); printf("other:"); for (int i = 0; i < 64; i += 1) if (oth[i]) printf(" %s %lu", cname[i], oth[i]); printf("\n");
    qsort(whys, nwhy, sizeof(Why), wcmp); { uint64_t s = 0; for (uint32_t i = 0; i < nwhy; i++) s += whys[i].n; printf("causes: %lu\n", s); for (uint32_t i = 0; i < nwhy && i < 4000; i++) printf("%s%u %s", i % 4 ? " | " : "\n", whys[i].n, whys[i].s); printf("\n"); uint64_t rk[64] = { 0 }; (void)rk; }
    return 0;
}
