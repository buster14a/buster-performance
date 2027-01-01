// Jumps and labels by lists, complete: the third label of `for`, `do ... while`, the targets of break and continue. Places are tokens; several at one token stand in the order in which they are written.
#pragma once
static uint16_t dl[MAXN + PAD], lp3[MAXN + PAD], brkp[MAXN + 2 * PAD], conp[MAXN + 2 * PAD], ck3[MAXN + PAD], sm1[MAXN + PAD], hix[MAXN + PAD]; static uint32_t cm3[MAXN + PAD], ncm3, nodo; static uint8_t evk3[MAXN + PAD], tabH3[128] T64;
enum { H3_LOOP = 1, H3_DO = 2, H3_SW = 4 };
enum { O_LABEL = 1u << 30, O_JMP = 2u << 30 }; // and the label: 4 a head, 0xffff for the function's end
static uint32_t tm3[8][5] T64; // by kind: at the head; at the body's end: one, two, three
// All ones where x isn't 0. clang would turn a plain choice into a branch again (x86-cmov-conversion): 23 instead of 6 mispredictions per 1,000 tokens.
static inline uint32_t NZ(uint32_t x) { uint32_t m = 0u - (uint32_t)(x != 0); __asm__("" : "+r"(m)); return m; }
#define PICK(c, a, b) ((b) ^ (((a) ^ (b)) & NZ(c)))
static uint16_t pl[MAXN + PAD], fe[MAXN + PAD], jrow[MAXN + PAD]; static uint8_t zero3[MAXN + PAD]; static uint32_t nfe; // loops and switches; each function's last token
static void ctl3_tables(void)
{
    tabEv[82] |= 64; tabEv[88] |= 64; tabEv[89] |= 64; tabEv[94] |= 64;
    tabH3[85] = tabH3[86] = H3_LOOP; tabH3[87] = H3_LOOP | H3_DO; tabH3[90] = H3_SW;
    const uint32_t L = O_LABEL, J = O_JMP; // label numbers: 0 top, 1 continue, 2 end, 3 else
    const uint32_t t[8][5] = { { 0 }, { 0, 0, 0, L | 3 }, { 0, 0, 0, L | 2 }, { L | 0, 0, J | 0, L | 2 }, { L | 0, L | 1, J | 0, L | 2 }, { L | 0, 0, J | 0, L | 2 }, { 0, 0, 0, L | 2 }, { 0 } };
    memcpy(tm3, t, sizeof t);
}
enum { EV_JUMP = 64 };
// The events of ctl.h, and the `;` of every jump statement.
static __attribute__((noinline)) void pc_events3(const uint8_t* restrict k, const uint8_t* restrict pd, uint32_t n)
{
    const __m512i ta = _mm512_load_si512(tabEv), tb = _mm512_load_si512(tabEv + 64);
    uint64_t c_b = 0; unsigned char cy = 0; uint32_t o = 0;
    __m512i i0 = _mm512_load_si512(iota16);
    for (uint32_t b = 0; b < n; b += 64)
    {
        const __m512i kv = _mm512_loadu_si512(k + b), e = _mm512_permutex2var_epi8(ta, kv, tb), pv = _mm512_loadu_si512(pd + b);
        const uint64_t live = _bzhi_u64(~0ull, n - b < 64 ? n - b : 64) & ~(dropb[b >> 6] | openb[b >> 6] | closeb[b >> 6]);
        const uint64_t kw = _mm512_mask_test_epi8_mask(live, e, _mm512_set1_epi8(EV_KW)), br = _mm512_mask_test_epi8_mask(live, e, _mm512_set1_epi8(EV_BR)), ed = _mm512_mask_test_epi8_mask(live, e, _mm512_set1_epi8(EV_ELDO));
        const uint64_t semi = _mm512_mask_test_epi8_mask(live & _mm512_testn_epi8_mask(pv, pv), e, _mm512_set1_epi8(EV_SEMI)), lb = _mm512_cmpeq_epi8_mask(kv, _mm512_set1_epi8(18));
        const uint64_t ctr = ctrb[b >> 6], open = ctr | ed | _mm512_mask_test_epi8_mask(live, e, _mm512_set1_epi8(EV_JUMP)), st = ((open << 1) | c_b) & ~lb; // a body without braces
        c_b = open >> 63;
        unsigned long long sum;
        cy = _addcarry_u64(cy, ~semi, st, &sum);
        // the carry leaves a run of other tokens at the `;` that ends it
        const uint64_t ends = semi & ((sum ^ ~semi ^ st) | st); // and an empty body's own
        const uint64_t m = kw | br | ctr | ends;
        const __m512i i1 = _mm512_add_epi16(i0, _mm512_set1_epi16(32));
        const uint32_t h = (uint32_t)_mm_popcnt_u32((uint32_t)m);
        _mm512_storeu_si512(evk + o, _mm512_maskz_compress_epi8(m, kv));
        _mm512_storeu_si512(evt + o, _mm512_maskz_compress_epi16((__mmask32)m, i0));
        _mm512_storeu_si512(evt + o + h, _mm512_maskz_compress_epi16((__mmask32)(m >> 32), i1));
        i0 = _mm512_add_epi16(i1, _mm512_set1_epi16(32));
        o += (uint32_t)_mm_popcnt_u64(m);
    }
    evk[o] = evk[o + 1] = 0;
    nev = o;
}
static __attribute__((noinline)) void pc_bulk3(const uint8_t* restrict k)
{
    const uint32_t m = nev;
    const __m512i ta = _mm512_load_si512(tabHead), tb = _mm512_load_si512(tabHead + 64), ua = _mm512_load_si512(tabH3), ub = _mm512_load_si512(tabH3 + 64);
    uint32_t nh = 0, nb = 0, nj = 0, nd = 0, np = 0;
    for (uint32_t i = 0; i < m; i += 64)
    {
        const __m512i kv = _mm512_loadu_si512(evk + i), e = _mm512_permutex2var_epi8(ta, kv, tb), u = _mm512_permutex2var_epi8(ua, kv, ub), ix0 = _mm512_add_epi16(_mm512_load_si512(iota16), _mm512_set1_epi16((short)i));
        const uint64_t in = _bzhi_u64(~0ull, m - i < 64 ? m - i : 64);
        nh = pick_events(_mm512_mask_test_epi8_mask(in, e, _mm512_set1_epi8(HH)), ix0, hl, nh);
        nb = pick_events(_mm512_mask_test_epi8_mask(in, e, _mm512_set1_epi8(HB)), ix0, bl, nb);
        nj = pick_events(_mm512_mask_test_epi8_mask(in, e, _mm512_set1_epi8(HJ)), ix0, jl, nj);
        nd = pick_events(_mm512_mask_test_epi8_mask(in, u, _mm512_set1_epi8(H3_DO)), ix0, dl, nd);
        np = pick_events(_mm512_mask_test_epi8_mask(in, u, _mm512_set1_epi8(H3_LOOP | H3_SW)), ix0, pl, np);
        _mm512_storeu_si512(evk3 + i, kv);
    }
    uint32_t semi = m;
#pragma clang loop vectorize(disable) unroll_count(4)
    for (uint32_t i = m; i-- > 0;) { semi = PICK(evk[i] == 22, i, semi); nsem[i] = (uint16_t)semi; eix[evt[i]] = (uint16_t)i; }
    nsem[m] = (uint16_t)m; evt[m] = evt[m + 1] = evt[m + 2] = (uint16_t)(evt[m - (m != 0)] + 1); // a chunk may have no event
    static uint16_t st[MAXN + 2]; uint32_t d = 1;
#pragma clang loop vectorize(disable) unroll_count(4)
    for (uint32_t j = 0; j < nb; j += 1)
    {
        const uint32_t i = bl[j], open = evk[i] == 18;
        d += open;
        const uint32_t s = st[d];
        const uint32_t at = PICK(open, i, s);
        st[d] = (uint16_t)at;
        pairx[at] = (uint16_t)PICK(open, m, i); // one that the chunk doesn't close ends with it
        d -= 1 - open;
        d |= d == 0;
    }
    // The `while` behind a `do` in braces is its tail and no head of its own.
#pragma clang loop vectorize(disable) unroll(disable)
    for (uint32_t j = 0; j < nd; j += 1)
    {
        const uint32_t x = pairx[dl[j] + 1u] + 1u;
        const bool brace = evk[dl[j] + 1u] == 18 && evt[dl[j] + 1u] == evt[dl[j]] + 1u;
        nodo += !brace;
        if (brace) evk3[x] = 0;
    }
    // The jump statement that ends at a `;`, for what stands behind it.
#pragma clang loop vectorize(disable) unroll_count(4)
    for (uint32_t j = 0; j < nj; j += 1) { const uint32_t t = evt[jl[j]], q = k[t - (t != 0)], own = (q == 17) | (q == 84); jrow[evt[nsem[jl[j]]]] = (uint16_t)((j + 1u) | own << 15); }
    uint32_t c = 0;
#pragma clang loop vectorize(disable)
    for (uint32_t j = nh; j-- > 0;)
    {
        const uint32_t i = hl[j], kd = evk3[i], be = i + (tabHead[kd] >> 5), bt = evt[be] + 1u, x = eix[bt], f = tabHead[k[bt]], g = tabKind[kd], dw = kd == 87;
        uint32_t e = nsem[be];
        e ^= (e ^ pairx[x]) & NZ(f & HB);
        e ^= (e ^ endof[x]) & NZ(f & HH);
        e += dw * 3u;                                                       // `while`, `)` and `;` behind the body of a do
        e = e < m ? e : m;
        const uint32_t key = evt[e], els = (kd == 83) & (k[key + 1u] == 84), x2 = eix[key + 1u], e2 = e ^ ((e ^ endof[x2]) & NZ(els)), id = j * 4u;
        endof[i] = (uint16_t)e2; hix[i] = (uint16_t)j;
        // An `if` with an else jumps over it at its end.
        // A jump statement at its end already leaves it, and then nothing goes to the label behind the else.
        const uint32_t brace = k[key] == 19, r = jrow[key - brace], dead = NZ(r) & NZ(els) & ~(0u - ((r >> 15) & brace)), a = (O_JMP | (hix[x2] * 4u + 2u)) & NZ(els) & ~dead, *const q = tm3[g];
        cm3[(4u * (nh - 1u - hix[x2]) + 2u) & dead | (MAXN & ~dead)] = 0;
        ck3[c] = (uint16_t)key; cm3[c] = q[1] + (id & NZ(q[1]));
        ck3[c + 1] = (uint16_t)key; cm3[c + 1] = q[2] + (id & NZ(q[2])) + a;
        ck3[c + 2] = (uint16_t)key; cm3[c + 2] = q[3] + (id & NZ(q[3]));
        const uint32_t at = evt[i]; ck3[c + 3] = (uint16_t)PICK(kd == 86, sm1[i], at); cm3[c + 3] = q[0] + (id & NZ(q[0]));
        c += 4;
    }
    // Which loop or switch each event is in: the outer ones first, the inner ones write over them.
#pragma clang loop vectorize(disable) unroll(disable)
    for (uint32_t j = 0; j < np; j += 1)
    {
        const uint32_t i = pl[j], h = hix[i], live = NZ(evk3[i]);        // nothing for the tail of a do
        uint32_t len = (endof[i] - i + 1u) & live, t = i;
        const __m512i b = _mm512_set1_epi16((short)(h * 4u + 2u)), q = _mm512_set1_epi16((short)(h * 4u + 1u));
        const __mmask32 lo = (__mmask32)(0u - (uint32_t)(evk[i] != 90));  // `continue` passes through a switch
        for (; len > 32; t += 32, len -= 32) { _mm512_storeu_si512(brkp + t, b); _mm512_mask_storeu_epi16(conp + t, lo, q); }
        _mm512_mask_storeu_epi16(brkp + t, _bzhi_u32(~0u, len), b);
        _mm512_mask_storeu_epi16(conp + t, _bzhi_u32(~0u, len) & lo, q);
    }
    cm3[c] = 0;
    c += 1;
#pragma clang loop vectorize(disable) unroll_count(4)
    for (uint32_t j = 0; j < nj; j += 1) { const uint32_t i = jl[j], kd = evk[i]; ck3[c + j] = evt[i]; cm3[c + j] = O_JMP | (0xffffu ^ ((0xffffu ^ brkp[i]) & NZ(kd == 88)) ^ ((0xffffu ^ conp[i]) & NZ(kd == 89))); }
    // The `return` that ends a function falls through to its end; `do ... while (0)` doesn't jump back.
    for (uint32_t j = 0; j < nfe; j += 1) cm3[c - 1u + (jrow[fe[j]] & 0x7fffu)] = 0;
    for (uint32_t j = 0; j < nd; j += 1)
    {
        const uint32_t i = dl[j], t = evt[pairx[i + 1u] + 1u];
        cm3[4u * (nh - 1u - hix[i]) + 1u] &= ~(NZ(k[t + 2u] == 2) & NZ(k[t + 3u] == 17) & NZ(zero3[t + 2u]));
    }
#pragma clang loop vectorize(disable) unroll_count(4)
    for (uint32_t j = 0; j < nj; j += 1) jrow[evt[nsem[jl[j]]]] = 0;
    c += nj;
    uint32_t o = 0;
    for (uint32_t i = 0; i < c; i += 16)
    {
        const __m512i v = _mm512_loadu_si512(cm3 + i);
        const __mmask16 w = _mm512_mask_test_epi32_mask((__mmask16)_bzhi_u32(0xffff, c - i < 16 ? c - i : 16), v, v);
        const __m256i kk = _mm256_loadu_si256((const __m256i*)(ck3 + i));
        _mm512_storeu_si512(cm3 + o, _mm512_maskz_compress_epi32(w, v));
        _mm256_storeu_si256((__m256i*)(ck3 + o), _mm256_maskz_compress_epi16(w, kk));
        o += (uint32_t)_mm_popcnt_u32(w);
    }
    nh_ = nh; ncm3 = o;
}
static uint32_t* chf3; static bool ctl3_last;
// The first `;` of each `for`, by the stream pass's separators: here by plain C, as the places of handles know it.
static void ctl3_semis(const uint8_t* k, uint32_t n) { nfe = 0;
    for (uint32_t i = 0; i < n; i += 1) { zero3[i] = k[i] == 2 && D[i] == 0; if (i + 1 == n ? ctl3_last : chf3[i + 1] != chf3[i]) fe[nfe++] = (uint16_t)i; }
    for (uint32_t i = 0; i < nev; i += 1) if (evk[i] == 86) { uint32_t t = evt[i] + 1u; while (t < n && k[t] != 22) t += 1; sm1[i] = (uint16_t)t; } }
// Compares labels and jumps with today's, function by function: those that lie whole in the chunk and have no && || ?: switch goto.
static uint64_t c3_fn, c3_ok, c3_ops, c3_all, c3_shown;
static void ctl3_compare(uint32_t n)
{
    for (uint32_t a = 0; a < n;)
    {
        uint32_t b = a + 1; while (b < n && chf[b] == chf[a]) b += 1;
        const Fm* f = &fmops[chf[a]]; bool take = cht[a] == 0 && f->n_mop != 0 && b < n; uint32_t ctl = 0;
        for (uint32_t i = a; i < b && take; i += 1) { const uint8_t q = K[i]; take = !(q == 43 || q == 44 || q == 25 || (q >= 90 && q <= 92) || q == 94); ctl += q >= 82 && q <= 89; }
        c3_all += 1;
        if (take && ctl != 0)
        {
            static uint32_t mine[MAXN], his[MAXN], map1[1u << 20], map2[1u << 20], e1[MAXN], e2[MAXN]; static uint32_t ep; uint32_t nm = 0, nh = 0, n1 = 0, n2 = 0; ep += 1;
            // by place; the count is small, so one pass a token list
            static uint16_t ord[MAXN]; uint32_t no = 0; for (uint32_t i = 0; i < ncm3; i += 1) if (ck3[i] >= a && ck3[i] < b) { uint32_t p = no++; while (p > 0 && ck3[ord[p - 1]] > ck3[i]) { ord[p] = ord[p - 1]; p -= 1; } ord[p] = (uint16_t)i; }
            for (uint32_t i = 0; i < no; i += 1) mine[nm++] = cm3[ord[i]];
            for (uint32_t i = 0; i < f->n_mop; i += 1) { const uint32_t op = (uint32_t)f->m[i] & 63; if (op == 1 || op == 53) his[nh++] = (op == 1 ? O_LABEL : O_JMP) | ((uint32_t)(f->m[i] >> 32) & 0xfffff); }
            // the same numbers for the same labels, in the order in which they come up
            static uint32_t s1[1u << 20], s2[1u << 20];
            for (uint32_t i = 0; i < nm; i += 1) { const uint32_t l = mine[i] & 0xfffff; if (s1[l] != ep) { s1[l] = ep; map1[l] = n1++; } e1[i] = (mine[i] & 0xc0000000u) | map1[l]; }
            for (uint32_t i = 0; i < nh; i += 1) { const uint32_t l = his[i] & 0xfffff; if (s2[l] != ep) { s2[l] = ep; map2[l] = n2++; } e2[i] = (his[i] & 0xc0000000u) | map2[l]; }
            const bool same = nm == nh && memcmp(e1, e2, 4 * nm) == 0;
            c3_fn += 1; c3_ok += same; c3_ops += nh;
            if (!same && c3_shown++ < 6 && b - a < 220) { printf("JUMPS differ in function of %u tokens:", b - a); for (uint32_t i = a; i < b; i += 1) printf(" %u", K[i]); printf("\n   mine:"); for (uint32_t i = 0; i < nm; i += 1) printf(" %c%u", e1[i] >> 30 == 1 ? 'L' : 'J', e1[i] & 0xfffff); printf("\n   his: "); for (uint32_t i = 0; i < nh; i += 1) printf(" %c%u", e2[i] >> 30 == 1 ? 'L' : 'J', e2[i] & 0xfffff); printf("\n"); }
        }
        a = b;
    }
}
