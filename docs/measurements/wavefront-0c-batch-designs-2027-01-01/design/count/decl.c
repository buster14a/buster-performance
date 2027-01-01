// decl.c: local declarations by lists (part 2). Finds the names, their types, registers and slots, binds and unbinds them in order, and compares with what today's compiler bound.
// ./decl NAME [tokens a chunk]     reads NAME.wfr and NAME.loc, which record.sh writes
#include <buster/compiler/unit.c>
#include <buster/compiler/cli.c>
#include "wfr.h"
#ifndef MAXN
#define MAXN 8192 // -DMAXN=65536 takes functions of any length whole
#endif
#define PAD 128
#define NI static __attribute__((noinline))
#define T64 __attribute__((aligned(64)))
#define PICKM(c, a, b) ({ uint32_t x_ = (uint32_t)(b); __asm__("test %[t], %[t]\n\tcmovne %[v], %[x]" : [x] "+r"(x_) : [t] "r"((uint32_t)(c)), [v] "r"((uint32_t)(a)) : "cc"); x_; })
enum { C_TY = 1, C_TAG = 2, C_BR = 4, C_END = 8, C_NEXT = 16 };  // a type's keyword; struct union enum; ; { }; ; {; = , ;
static uint8_t T[128] T64, below[64] T64, byteof[64] T64, iota8[64] T64; static uint32_t *nametype; // by name or tag: bit 31 when it is no plain type
static uint8_t Kb[MAXN + 2 * PAD], PD[MAXN + PAD], TD[MAXN + PAD]; static uint64_t L[MAXN + PAD];
#define K (Kb + PAD)
static uint16_t spos[MAXN + PAD]; static uint32_t ns; static uint16_t dpos[MAXN + PAD]; static uint64_t nameb[MAXN / 64 + 4], fsb[MAXN / 64 + 4];
static uint64_t *bind, *tk, nval[MAXN + PAD]; static uint32_t nd, nn, nb, nf;
 static uint32_t stsize[1u << 14];
// By token: what a name is. The ordered loop reads it in the order of the places, so nothing has to be sorted.
static struct { uint32_t tyat_[MAXN + PAD], totat_[MAXN + PAD], D_[MAXN + PAD], nslot[MAXN], nfirst_[MAXN]; uint64_t fcnt_[MAXN], fmay[MAXN]; int32_t fslot_[MAXN]; uint16_t npos_[MAXN + PAD], bp[2 * MAXN]; uint8_t BD_[MAXN + PAD], bn[2 * MAXN], ncode[MAXN + PAD]; } W T64; static uint8_t w8[128] T64;
#define tyat W.tyat_
#define totat W.totat_
 static uint64_t endb[MAXN / 64 + 4]; static uint32_t codety[256]; static uint16_t rest[MAXN]; static uint8_t rfor[MAXN]; static uint32_t nrest;
#define D W.D_
#define BD W.BD_
#define npos W.npos_
#define nfirst W.nfirst_
#define fcnt W.fcnt_
#define fslot W.fslot_
#define EQ(v, x) _mm512_cmpeq_epi8_mask(v, _mm512_set1_epi8((char)(x)))
#define TS(v, x) _mm512_test_epi8_mask(v, _mm512_set1_epi8((char)(x)))
static inline __attribute__((always_inline)) uint32_t put(uint16_t* d, uint32_t n, uint64_t m, uint32_t b) // the places of m's bits, at most 32
{
    _mm512_storeu_si512(d + n, _mm512_add_epi16(_mm512_set1_epi16((short)b), _mm512_cvtepu8_epi16(_mm512_castsi512_si256(_mm512_maskz_compress_epi8(m, _mm512_load_si512(iota8))))));
    return n + (uint32_t)_mm_popcnt_u64(m);
}
enum { C_ID = 32, C_STARC = 64, C_VB = 128 };
static uint8_t T2[128] T64; // 1: behind a name that `&` doesn't take; 2: a value ends here
// Where a declaration starts, and the names behind a prefix `&`. In the compiler the stream pass hands both over, because it has the masks (stream4.h, DECLS).
static uint64_t atb[MAXN / 64 + 4], afb[MAXN / 64 + 4]; static uint8_t dfor[MAXN + PAD]; static uint16_t ap[MAXN + PAD]; static uint32_t na;
NI void pd_starts(const uint8_t* restrict k, uint32_t n)
{
    const __m512i ta = _mm512_load_si512(T), tb = _mm512_load_si512(T + 64), one = _mm512_set1_epi8(1), t2a = _mm512_load_si512(T2), t2b = _mm512_load_si512(T2 + 64);
    uint64_t cst = 1, pf = 0, ps = 0, pt = 0; uint32_t d = 0, m = 0, sb = 0;
    for (uint32_t b = 0; b < n; b += 64)
    {
        const __m512i kv = _mm512_loadu_si512(k + b), c = _mm512_permutex2var_epi8(ta, kv, tb), pv = _mm512_loadu_si512(PD + b);
        const uint64_t br = _mm512_mask_test_epi8_mask(_mm512_testn_epi8_mask(pv, pv), c, _mm512_set1_epi8(C_BR)), fr = EQ(kv, 86);
        const uint64_t ty = TS(c, C_TY) | _mm512_test_epi8_mask(_mm512_loadu_si512(TD + b), one), atf = (fr << 2 | pf) & ty, at = (br << 1 | cst) & ty | atf;
        const __m512i b4 = _mm512_permutex2var_epi8(t2a, _mm512_loadu_si512(k + b - 1), t2b), x2 = _mm512_permutex2var_epi8(t2a, _mm512_loadu_si512(k + b + 2), t2b);
        cst = br >> 63; pf = fr >> 62; _mm256_storeu_si256((__m256i*)(dfor + d), _mm512_castsi512_si256(_mm512_maskz_compress_epi8(at, _mm512_maskz_set1_epi8(atf, 1)))); d = put(dpos, d, at, b); atb[b >> 6] = at; afb[b >> 6] = atf;
        // `{` behind struct or union and maybe a tag: what it holds are members.
        const uint64_t su = EQ(_mm512_or_si512(kv, one), WF_TOK_KW_UNION), s1 = su << 1 | ps, tg = s1 & TS(c, C_ID), body = (s1 | tg << 1 | pt) & EQ(kv, 18); ps = su >> 63; pt = tg >> 63;
        if (__builtin_expect(body != 0, 0)) sb = put(spos, sb, body, b);
        m = put(ap, m, EQ(kv, WF_TOK_AMP) & EQ(_mm512_loadu_si512(k + b + 1), 1) & ~(TS(b4, 2) | TS(x2, 1)), b);
    }
    nd = d; na = m; ns = sb;
}
// Members of a structure that is declared in a function aren't locals.
NI void pd_members(const uint8_t* restrict k)
{
    for (uint32_t j = 0; j < ns; j += 1)
    {
        const __m512i out = _mm512_set1_epi8((char)(BD[spos[j]] - 1)); // `{` has the depth inside, `}` the one outside
        uint64_t m = ~0ull << (spos[j] & 63), e = 0;
        for (uint32_t b = spos[j] & ~63u; e == 0; b += 64, m = ~0ull)
        {
            e = EQ(_mm512_loadu_si512(k + b), 19) & _mm512_cmpeq_epi8_mask(_mm512_loadu_si512(BD + b), out) & m; nameb[b >> 6] &= ~(m & (e ^ (e - 1)));
            if (b > MAXN) break;
        }
    }
}
// A name of a `for`'s head belongs one level further in, with its body, whose `}` ends both.
// The ends of inner blocks that have a declaration: from one at depth 2 or 3 a sum carries into the `}` that ends its block; behind a deeper one every `}` up to the end of the block at depth 2 counts.
NI void pd_ends(const uint8_t* restrict k, uint32_t n)
{
    unsigned char c1 = 0, c2 = 0, c3 = 0; const __m512i one = _mm512_set1_epi8(1), two = _mm512_set1_epi8(2), three = _mm512_set1_epi8(3);
    for (uint32_t b = 0; b < n; b += 64)
    {
        const __m512i bv = _mm512_loadu_si512(BD + b); const uint64_t af = afb[b >> 6], at = atb[b >> 6] & ~af, cb = EQ(_mm512_loadu_si512(k + b), 19), d1 = _mm512_cmpeq_epi8_mask(bv, one), d2 = _mm512_cmpeq_epi8_mask(bv, two), d3 = _mm512_cmpeq_epi8_mask(bv, three), g1 = ~(cb & d1), g2 = ~(cb & d2);
        unsigned long long s1, s2, s3; const uint64_t l2 = (at & d2) | (af & d1), l3 = (at & d3) | (af & d2); c1 = _addcarry_u64(c1, g1, l2, &s1); c3 = _addcarry_u64(c3, g2, l3, &s3); c2 = _addcarry_u64(c2, g1, (at | af) & ~(d1 & at | l2 | l3), &s2);
        endb[b >> 6] = ((s1 | s2) & ~g1) | (s3 & ~g2) | (cb & g1 & ~s2);
    }
}
// The functions in which a name's address is taken: one bit each.
NI void pd_taken(void)
{
    uint32_t fb = ~0u; static uint32_t before[MAXN / 64 + 4]; for (uint32_t x = 0; x < MAXN / 64; x += 1) { before[x] = fb; fb += (uint32_t)_mm_popcnt_u64(fsb[x]); }
#pragma clang loop vectorize(disable) unroll_count(2)
    for (uint32_t i = 0; i < na; i += 1) { const uint32_t q = ap[i]; tk[D[q + 1u]] |= 1ull << ((before[q >> 6] + (uint32_t)_mm_popcnt_u64(_bzhi_u64(fsb[q >> 6], (q & 63) + 1u))) & 63); }
}
#define LANE 0x0101010101010101ull
// Eight declarations at once: the first 8 tokens of each are 8 bits of every mask, and the additions stay inside their lanes, because bit 7 is never part of a run.
NI void pd_decls(const uint8_t* restrict k)
{
    const __m512i ta = _mm512_load_si512(T), tb = _mm512_load_si512(T + 64), wa = _mm512_load_si512(w8), wb = _mm512_load_si512(w8 + 64), zero = _mm512_setzero_si512();
    const __m256i pm = _mm256_set1_epi32(BUSTER_WF_TY_PTR_MASK), strec = _mm256_set1_epi32(BUSTER_WF_TY_STRUCT), lowm = _mm256_set1_epi32(3 | BUSTER_WF_TY_UNSIGNED | BUSTER_WF_TY_FLOAT), y1 = _mm256_set1_epi32(1);
    uint32_t r = 0; memset(nameb, 0, sizeof nameb);
    for (uint32_t i = 0; i < nd; i += 8)
    {
        const __m256i p = _mm256_cvtepu16_epi32(_mm_loadu_si128((const __m128i*)(dpos + i)));
        const __m512i kv = _mm512_i32gather_epi64(p, k, 1), c = _mm512_permutex2var_epi8(ta, kv, tb), td = _mm512_i32gather_epi64(p, TD, 1);
        const uint64_t id = TS(c, C_ID), tag = TS(c, C_TAG), star = TS(c, C_STARC), ty = (TS(c, C_TY) | (_mm512_test_epi8_mask(td, td) & id) | (tag << 1 & id)) & ~(LANE << 7);
        const uint64_t e1 = (ty + LANE) & ~ty, spec = (e1 - LANE) & ty, ru = (spec | star) & ~(LANE << 7), e2 = (ru + LANE) & ~ru;        // the first token behind the specifiers, and behind the stars
        const uint64_t nx = TS(c, C_NEXT), ab = (EQ(kv, 32) << 0) & (EQ(kv, 18) >> 1), ok = e2 & id & (nx >> 1) & ~(ab >> 1) & ~(LANE << 7);                    // a name, then = , or ; and no brace behind =
        const uint64_t more = EQ(kv, 23) & (e2 << 1) & ~LANE, stars = (e2 - LANE) & star & ~spec;
        const __mmask8 good = (__mmask8)_mm512_cmpneq_epi64_mask(_mm512_movm_epi8(ok), zero), vol = (__mmask8)_mm512_cmpneq_epi64_mask(_mm512_movm_epi8(EQ(kv, 79) & spec), zero);
        // Places in bytes of each lane: the lowest set byte's number.
        const __m512i e2v = _mm512_maskz_set1_epi8(e2, -1), low2 = _mm512_sub_epi64(e2v, _mm512_set1_epi64(1)), at = _mm512_srli_epi64(_mm512_popcnt_epi64(_mm512_andnot_si512(e2v, low2)), 3);
        const __m512i nmv = _mm512_maskz_set1_epi8(spec & id, -1), named = _mm512_srli_epi64(_mm512_popcnt_epi64(_mm512_andnot_si512(nmv, _mm512_sub_epi64(nmv, _mm512_set1_epi64(1)))), 3);
        const __mmask8 isn = (__mmask8)_mm512_test_epi64_mask(nmv, nmv);
        const __m256i np = _mm256_add_epi32(p, _mm512_cvtepi64_epi32(at)), code = _mm512_cvtepi64_epi32(_mm512_sad_epu8(_mm512_maskz_permutex2var_epi8(spec, wa, kv, wb), zero)), st = _mm512_cvtepi64_epi32(_mm512_popcnt_epi64(_mm512_maskz_set1_epi8(stars, 1)));
        __m256i bt = _mm256_mmask_i32gather_epi32(_mm256_i32gather_epi32((const int*)codety, _mm256_and_si256(code, _mm256_set1_epi32(255)), 4), isn, _mm256_i32gather_epi32((const int*)D, _mm256_add_epi32(p, _mm512_cvtepi64_epi32(named)), 4), (const int*)nametype, 4); bt = _mm256_and_si256(bt, _mm256_set1_epi32((int)(0x80000000u | BUSTER_WF_TY_MASK)));
        // A pointer's word from that of what it points to (wf_ty_ptr), and one more level for each further star.
        const __mmask8 isp = _mm256_test_epi32_mask(st, st), pp = _mm256_test_epi32_mask(bt, pm), vo = _mm256_cmpeq_epi32_mask(bt, _mm256_set1_epi32((int)wf_ty_void()));
        const __m256i lo = _mm256_and_si256(bt, lowm);
        __m256i q = _mm256_or_si256(_mm256_or_si256(lo, _mm256_set1_epi32(3 | BUSTER_WF_TY_UNSIGNED | 1 << BUSTER_WF_TY_PTR_SHIFT)), _mm256_and_si256(bt, _mm256_set1_epi32(BUSTER_WF_TY_STRUCT | BUSTER_WF_TY_SID_MASK)));
        q = _mm256_or_si256(q, _mm256_slli_epi32(_mm256_and_si256(lo, _mm256_set1_epi32(3)), BUSTER_WF_TY_PELEM_SHIFT)); q = _mm256_mask_or_epi32(q, _mm256_test_epi32_mask(lo, _mm256_set1_epi32(BUSTER_WF_TY_UNSIGNED)), q, _mm256_set1_epi32(BUSTER_WF_TY_PUNSIGNED));
        q = _mm256_mask_mov_epi32(q, vo, _mm256_set1_epi32(3 | 1 << BUSTER_WF_TY_PTR_SHIFT)); q = _mm256_mask_add_epi32(q, pp, bt, _mm256_set1_epi32(1 << BUSTER_WF_TY_PTR_SHIFT));
        const __m256i t = _mm256_mask_add_epi32(bt, isp, q, _mm256_slli_epi32(_mm256_sub_epi32(st, y1), BUSTER_WF_TY_PTR_SHIFT));
        const __mmask8 rec = _mm256_cmpeq_epi32_mask(_mm256_and_si256(t, _mm256_or_si256(strec, pm)), strec), vl = vol & ~isp, in = (__mmask8)_bzhi_u32(255, nd - i);
        const __m256i size = _mm256_mmask_i32gather_epi32(_mm256_set1_epi32(8), rec, _mm256_srli_epi32(_mm256_and_si256(t, _mm256_set1_epi32(BUSTER_WF_TY_SID_MASK)), BUSTER_WF_TY_ID_SHIFT), (const int*)stsize, 4);
        const __m256i tot8 = _mm256_and_si256(_mm256_add_epi32(size, _mm256_set1_epi32(7)), _mm256_set1_epi32(-8));
        const __mmask8 known = (__mmask8)~_mm256_movepi32_mask(bt), g = good & in & known;
        _mm256_mask_i32scatter_epi32((int*)tyat, g, np, t, 4); _mm256_mask_i32scatter_epi32((int*)totat, g, np, _mm256_or_si256(_mm256_mask_or_epi32(tot8, _mm256_cmpgt_epu32_mask(tot8, _mm256_set1_epi32(8)), tot8, _mm256_set1_epi32(4)), _mm256_or_si256(_mm256_maskz_set1_epi32((__mmask8)~(rec | vl), 1), _mm256_or_si256(_mm256_maskz_set1_epi32(_mm256_test_epi32_mask(t, pm), 2), _mm256_slli_epi32(_mm256_cvtepu8_epi32(_mm_loadl_epi64((const __m128i*)(dfor + i))), 31)))), 4); // the size; bit 0: may have a register, 1: a pointer, 2: aligned to 16, 31: in a `for`'s head
        // The names' bits, and the declarations that go on behind a comma or look different.
        uint32_t pl[8]; _mm256_storeu_si256((__m256i*)pl, np); for (uint32_t x = 0; x < 8; x += 1) nameb[pl[x] >> 6] |= (uint64_t)((g >> x) & 1) << (pl[x] & 63);
        const __mmask8 oth = (__mmask8)(in & known & (~good | (__mmask8)_mm512_cmpneq_epi64_mask(_mm512_movm_epi8(more), zero)));
        _mm_storeu_si128((__m128i*)(rest + r), _mm_maskz_compress_epi16(oth, _mm_loadu_si128((const __m128i*)(dpos + i)))); _mm_storel_epi64((__m128i*)(rfor + r), _mm_maskz_compress_epi8(oth, _mm_loadl_epi64((const __m128i*)(dfor + i)))); r += (uint32_t)_mm_popcnt_u32(oth);
    }
    nrest = r;
}
// The names behind a comma, one declaration at a time.
NI void pd_rest(const uint8_t* restrict k)
{
    const __m512i ta = _mm512_load_si512(T), tb = _mm512_load_si512(T + 64);
#pragma clang loop vectorize(disable) unroll(disable)
    for (uint32_t i = 0; i < nrest; i += 1)
    {
        const uint32_t p = rest[i]; const __m512i kv = _mm512_loadu_si512(k + p), c = _mm512_permutex2var_epi8(ta, kv, tb);
        const uint64_t id = TS(c, C_ID), ty = TS(c, C_TY) | (_mm512_test_epi8_mask(_mm512_loadu_si512(TD + p), _mm512_set1_epi8(1)) & id) | (TS(c, C_TAG) << 1 & id), lev = _mm512_cmpeq_epi8_mask(_mm512_loadu_si512(PD + p), _mm512_set1_epi8((char)PD[p]));
        const uint64_t in = _bzhi_u64(~0ull, (uint32_t)_tzcnt_u64(TS(c, C_END))), com = EQ(kv, 23) & lev & in, asg = EQ(kv, 32) & lev & in, star = TS(c, C_STARC), ini = ~com & ~(~com + asg), good = TS(c, C_NEXT) >> 1 & ~((asg >> 1) & (EQ(kv, 18) >> 2));
        uint64_t nam = id & lev & in & ~ini & ~ty & (ty | star | com) << 1; const uint32_t len = (uint32_t)_tzcnt_u64(~ty); const bool named_ = (id & _bzhi_u64(~0ull, len)) != 0;
        uint32_t cd = 0, nt = 1u << 30, from = len; for (uint32_t x = 0; x < (len < 4 ? len : 4); x += 1) { cd += w8[k[p + x]] + (k[p + x] == 79 ? 256u : 0u); nt = k[p + x] == 1 ? nametype[D[p + x]] : nt; } nt &= ~(1u << 30);
        const uint32_t bt = named_ ? nt : codety[cd & 255]; if ((bt & 0x80000000u) != 0) continue;
        while (nam != 0)
        {
            const uint32_t q = (uint32_t)_tzcnt_u64(nam), st = (uint32_t)_mm_popcnt_u64(star & ~ini & _bzhi_u64(~0ull, q) & ~_bzhi_u64(~0ull, from)), t = p + q; nam &= nam - 1; from = q;
            uint32_t w = bt; for (uint32_t x = 0; x < st; x += 1) w = wf_ty_ptr(w, 0u);
            const bool rec = (w & (BUSTER_WF_TY_STRUCT | BUSTER_WF_TY_PTR_MASK)) == BUSTER_WF_TY_STRUCT; const uint32_t ok = (uint32_t)(good >> q) & 1u;
            { const uint32_t z = ((rec ? stsize[(w & BUSTER_WF_TY_SID_MASK) >> BUSTER_WF_TY_ID_SHIFT] : 8u) + 7u) & ~7u; tyat[t] = w; totat[t] = (uint32_t)rfor[i] << 31 | z | (z > 8u) << 2 | ((w & BUSTER_WF_TY_PTR_MASK) != 0) << 1 | (!rec && !(cd & 256u && st == 0)); } nameb[t >> 6] |= (uint64_t)ok << (t & 63);
        }
    }
}
// In order, over the names, the ends of blocks that have some and the starts of functions: the register or slot of each name. No branch in it.
NI void pd_places(uint32_t n)
{
    uint32_t o = 0;
    for (uint32_t b = 0; b <= n; b += 64)
    {
        const uint64_t na = nameb[b >> 6], fs = fsb[b >> 6], m = na | fs | endb[b >> 6];
        _mm256_storeu_si256((__m256i*)(W.bn + o), _mm512_castsi512_si256(_mm512_maskz_compress_epi8(m, _mm512_or_si512(_mm512_maskz_set1_epi8(na, 1), _mm512_maskz_set1_epi8(fs, 2)))));
        o = put(W.bp, o, m, b);
    }
    nb = o;
    // cnt: 4 bits a depth, how many registers the names at that depth and outside it have. may: 16 bits for each kind of name, whether it gets register 0, 1, 2, ...
    uint64_t cnt = 0, may = 0; uint32_t i = 0, f = ~0u; int32_t slot = 0; __typeof__(W)* w = &W; const uint64_t* tkp = tk; __asm__("" : "+r"(w));
#pragma clang loop vectorize(disable) unroll(disable)
    for (uint32_t j = 0; j < o; j += 1)
    {
        const uint32_t t = w->bp[j], kd = w->bn[j]; f += kd >> 1;
        __asm__("test $2, %b[c]\n\tcmovne %[a], %[x]\n\tcmovne %[h], %[y]\n\tcmovne %[u], %[z]" : [x] "+r"(cnt), [y] "+r"(slot), [z] "+r"(may) : [c] "r"(kd), [a] "m"(w->fcnt_[f]), [h] "m"(w->fslot_[f]), [u] "m"(w->fmay[f]) : "cc");
        const uint32_t so = w->totat_[t], d4 = (w->BD_[t] + (so >> 31 & kd)) * 4u, nc = (uint32_t)(cnt >> (d4 & 63)) & 15u;
        const uint32_t ur = kd & (uint32_t)(may >> (((so & 3u) * 16u + nc) & 63)) & ~(uint32_t)(tkp[w->D_[t]] >> (f & 63));
        const int32_t al = (int32_t)((so & 4u) * 4u - ((so >> 2) & 1u)), sl = ((slot - al) & ~al) - (int32_t)(so & 0x7ffffff8u);
        slot = (int32_t)PICKM(kd & ~ur & 1u, sl, slot);
        w->nslot[i] = (uint32_t)slot; w->ncode[i] = (uint8_t)(nc | (ur & 1u) << 7); w->npos_[i] = (uint16_t)t; i += kd & 1u;
        cnt ^= (cnt ^ (nc + (ur & 1u)) * 0x1111111111111111ull) & (~0ull << (d4 & 63)); w->nfirst_[f] = i;
    }
    nn = i;
    // The values, 16 at a time.
    enum { FL = BUSTER_WF_VAL_FAST_LOCAL, FS = BUSTER_WF_VAL_FAST_LOCAL | BUSTER_WF_VAL_LVAL | BUSTER_WF_VAL_STACK };
    const __m128i regs = _mm_or_si128(_mm_broadcastq_epi64(_mm_loadl_epi64((const __m128i*)wf_callee_regs)), _mm_set1_epi8((char)FL));
    for (uint32_t x = 0; x < i; x += 16)
    {
        const __m128i cd = _mm_loadu_si128((const __m128i*)(W.ncode + x)); const __mmask16 ur = _mm_movepi8_mask(cd);
        const __m512i lo = _mm512_or_si512(_mm512_cvtepu8_epi32(_mm_mask_shuffle_epi8(_mm_set1_epi8((char)(WF_REG_RBP | FS)), ur, regs, _mm_and_si128(cd, _mm_set1_epi8(7)))), _mm512_slli_epi32(_mm512_i32gather_epi32(_mm512_cvtepu16_epi32(_mm256_loadu_si256((const __m256i*)(npos + x))), tyat, 4), 8));
        const __m512i hi = _mm512_maskz_loadu_epi32((__mmask16)~ur, W.nslot + x), a = _mm512_unpacklo_epi32(lo, hi), b = _mm512_unpackhi_epi32(lo, hi);
        _mm512_storeu_si512(nval + x, _mm512_permutex2var_epi64(a, _mm512_setr_epi64(0, 1, 8, 9, 2, 3, 10, 11), b)); _mm512_storeu_si512(nval + x + 8, _mm512_permutex2var_epi64(a, _mm512_setr_epi64(4, 5, 12, 13, 6, 7, 14, 15), b));
    }
}
// Each function's names are bound before its operands are read and unbound behind them.
NI void pd_bind(void)
{
    static uint64_t prev[MAXN]; uint32_t a = 0;
    for (uint32_t f = 0; f < nf; f += 1)
    {
        const uint32_t e = nfirst[f];
#pragma clang loop vectorize(disable) unroll(disable)
        for (uint32_t i = a; i < e; i += 1) { const uint32_t id = D[npos[i]]; prev[i] = bind[id]; bind[id] = nval[i]; }
        __asm__ volatile("" ::: "memory"); // here the names pass runs
#pragma clang loop vectorize(disable) unroll(disable)
        for (uint32_t i = e; i-- > a;) bind[D[npos[i]]] = prev[i];
        a = e;
    }
}
NI void pd_untake(void) { for (uint32_t i = 0; i < na; i += 1) tk[D[ap[i] + 1u]] = 0; }
#undef K
#define K (Kb + PAD)
int main(int argc, char** argv)
{
    char name[256]; snprintf(name, sizeof name, DATA "/%s.wfr", argv[1]); const Wfr w = wfr_open(name); const uint32_t chunk = argc > 2 ? (uint32_t)atoi(argv[2]) : 6144;
    bind = calloc(8, 1u << 20); tk = calloc(8, 1u << 20); nametype = calloc(4, 1u << 20); uint8_t* istd = calloc(1, 1u << 20); uint64_t* loc = calloc(8, w.h.n_toks + 1u); uint64_t* fst = calloc(8, w.h.n_funcs + 1u);
    snprintf(name, sizeof name, DATA "/%s.loc", argv[1]);
    { FILE* f = fopen(name, "r"); uint64_t h[2]; uint32_t at = 0; static uint64_t buf[1u << 20]; while (fread(h, 8, 2, f) == 2) { const uint32_t n = (uint32_t)h[0], id = (uint32_t)(h[0] >> 32); if (fread(buf, 8, n, f) != n) break; uint32_t g = at; while (g < w.h.n_funcs && (w.f[g].fn_id != id || w.f[g].tok_count != n)) g++; if (g < w.h.n_funcs) { memcpy(loc + w.f[g].tok_start, buf, 8ull * n); fst[g] = h[1] | 1ull << 24; at = g + 1; } } fclose(f); }
    for (int i = 0; i < 64; i += 1) { below[i] = (uint8_t)((2u << (i & 7)) - 1u); byteof[i] = (uint8_t)(i >> 3); iota8[i] = (uint8_t)i; }
    { const uint8_t ty[] = { 65, 66, 67, 68, 69, 70, 71, 72, 73, 74, 78, 79, 95, 96, 97 }; for (uint32_t i = 0; i < sizeof ty; i += 1) T[ty[i]] |= C_TY; }
    { const struct { uint8_t k, w; } b[] = { { 71, 1 }, { 70, 2 }, { 66, 4 }, { 67, 8 }, { 68, 16 }, { 69, 32 }, { 96, 128 }, { 97, 160 }, { 65, 192 }, { 95, 224 } }; for (uint32_t i = 0; i < 10; i += 1) w8[b[i].k] = b[i].w; }
    T[1] = C_ID; T[58] = C_STARC; T2[1] = T2[2] = T2[3] = T2[21] = T2[62] = T2[63] = 2; T2[27] = T2[20] = T2[16] = 1;
    T[72] |= C_TAG; T[73] |= C_TAG; T[74] |= C_TAG; T[18] = C_BR | C_END; T[19] = C_BR; T[22] = C_BR | C_END | C_NEXT; T[32] = T[23] = C_NEXT;
    for (uint32_t i = 0; i < w.h.n_structs; i += 1) if (w.st[i].sid < (1u << 14)) stsize[w.st[i].sid] = w.st[i].size;
    // The types of names and keywords, as the compiler's tables would have them: from the specifiers that it read.
    for (uint32_t i = 0; i < 1u << 20; i += 1) nametype[i] = 0x80000000u;
    uint64_t clash = 0; for (uint32_t i = 0; i < w.h.n_syms; i += 1) if (w.s[i].kind == 7) istd[w.s[i].ident_id] = 1;
    for (uint32_t i = 0; i < w.h.n_toks; i += 1) { const uint64_t r = loc[i]; const uint32_t len = (uint32_t)(r >> 48), k0 = w.t[i].kind; if (r == 0 || r == ~0ull || len == 0 || len > 4 || !(k0 > 64 || (k0 == 1 && istd[w.t[i].data]))) continue;
        uint32_t id = 0; for (uint32_t q = 0; q < len; q += 1) { if (w.t[i + q].kind == 1) id = w.t[i + q].data; }
        const uint32_t ty = (uint32_t)r & BUSTER_WF_TY_MASK; if (id != 0) { clash += nametype[id] >> 31 == 0 && (nametype[id] & BUSTER_WF_TY_MASK) != ty; nametype[id] = ty | 1u << 30; } else { uint32_t c8 = 0; for (uint32_t q = 0; q < len; q += 1) c8 += w8[w.t[i + q].kind & 127]; codety[c8 & 255] = ty; } }
    pc_open(); pc_calibrate(); Pc ps = { 0 }; enum { PH = 7 }; static const char* pn[PH] = { "ends of blocks", "eight declarations at once", "behind a comma, members", "addresses taken", "registers and slots", "bind and unbind", "clear" }; Pc acc[PH] = { { 0 } };
    uint64_t toks = 0, all = 0, other = 0, leave = 0, same = 0, stype = 0, splace = 0, chunks = 0, sdecl = 0, sb = 0, sa = 0, sr = 0, sst = 0, skipped = 0, why[128] = { 0 }; uint32_t shown = 0;
    for (uint32_t fi = 0; fi < w.h.n_funcs;)
    {
        uint32_t n = 0; nf = 0; memset(fsb, 0, sizeof fsb);
        while (fi < w.h.n_funcs && nf < 64)
        {
            const Func* f = &w.f[fi]; if (f->tok_count > chunk || fst[fi] == 0) { skipped += f->tok_count; fi += 1; continue; } if (n + f->tok_count > chunk) break;
            fsb[n >> 6] |= 1ull << (n & 63); fcnt[nf] = (fst[fi] & 15) * 0x1111111111111111ull; { const uint32_t u_ = (fst[fi] >> 8) & 255; W.fmay[nf] = (uint64_t)((1u << u_) - 1u) << 16 | (uint64_t)((1u << (u_ < 4 ? u_ : 4)) - 1u) << 48; } fslot[nf] = (int32_t)(fst[fi] >> 32);
            for (uint32_t i = 0; i < f->tok_count; i += 1) { const Tok* u = &w.t[f->tok_start + i]; K[n + i] = u->kind; PD[n + i] = u->pdepth; BD[n + i] = u->bdepth; D[n + i] = u->data < (1u << 20) ? u->data : 0; TD[n + i] = u->kind == 1 && u->data < (1u << 20) ? istd[u->data] : 0; L[n + i] = loc[f->tok_start + i]; }
            n += f->tok_count; nf += 1; fi += 1;
        }
        if (n == 0) break;
        memset(K + n, 22, PAD); memset(PD + n, 0, PAD); memset(TD + n, 0, PAD); memset(BD + n, 0, PAD); fsb[n >> 6] |= 1ull << (n & 63); D[n] = 0; K[-1] = 22; fcnt[nf] = 0; W.fmay[nf] = 0; fslot[nf] = 0;
        // What today's function has to do, from the recording, so that what follows in the same function stays comparable.
        static uint64_t want[MAXN / 64 + 4]; memset(want, 0, sizeof want);
        for (uint32_t i = 0; i < n; i += 1) if (L[i] != 0 && L[i] != ~0ull && K[i] == 1 && !(TD[i] && (i == 0 || K[i - 1] != 1)) && (L[i] & BUSTER_WF_VAL_FAST_LOCAL) && (K[i + 1] == 32 || K[i + 1] == 22 || K[i + 1] == 23 || K[i + 1] == 20) && !TD[i]) want[i >> 6] |= 1ull << (i & 63);
        for (int rep = 0; rep < 2; rep += 1)
        {
            Pc p[PH + 3]; Pc r0 = pc_now(); pd_starts(K, n); p[0] = pc_now(); pd_ends(K, n); p[1] = pc_now(); pd_decls(K); p[2] = pc_now(); pd_rest(K); pd_members(K); p[3] = pc_now(); sst += rep * ns;
            static uint64_t lv[MAXN / 64 + 4]; memset(lv, 0, sizeof lv);
            for (uint32_t i = 0; i < n; i += 1) { const bool mine = (nameb[i >> 6] >> (i & 63)) & 1, his = (want[i >> 6] >> (i & 63)) & 1; if (rep == 1) { all += his; other += mine && !his; if (mine && !his && getenv("SURPLUS")) { printf("SURPLUS d%u:", BD[i]); for (int q = -9; q < 9; q += 1) printf(q ? " %u" : " [%u]", K[i + q]); printf("\n"); } leave += his && !mine; if (his && !mine) why[K[i + 1] == 32 && K[i + 2] == 18 ? 18 : K[i + 1] & 127] += 1; }
                if (his && !mine) { lv[i >> 6] |= 1ull << (i & 63); nameb[i >> 6] |= 1ull << (i & 63); tyat[i] = (uint32_t)(L[i] >> 8) & BUSTER_WF_TY_MASK; totat[i] = (uint32_t)(PD[i] == 1) << 31 | 8u | (((uint32_t)L[i] & BUSTER_WF_VAL_STACK) == 0); } if (mine && !his) nameb[i >> 6] &= ~(1ull << (i & 63)); }
            Pc q0 = pc_now(); pd_taken(); Pc q1 = pc_now(); pd_places(n); Pc q2 = pc_now(); pd_bind(); Pc q3 = pc_now(); pd_untake(); Pc q4 = pc_now();
            if (rep == 1)
            {
                pc_add(&ps, r0, p[0]); pc_add(&acc[0], p[0], p[1]); pc_add(&acc[1], p[1], p[2]); pc_add(&acc[2], p[2], p[3]); pc_add(&acc[3], q0, q1); pc_add(&acc[4], q1, q2); pc_add(&acc[5], q2, q3); pc_add(&acc[6], q3, q4); sdecl += nd; sb += nb; sa += na; sr += nrest;
                for (uint32_t i = 0; i < nn; i += 1) if (!((lv[npos[i] >> 6] >> (npos[i] & 63)) & 1))
                {
                    const uint64_t h = L[npos[i]], v = nval[i]; const bool ty = ((h ^ v) >> 8 & BUSTER_WF_TY_MASK) == 0, pl = ((h ^ v) & 255) == 0; same += ty && pl; stype += ty; splace += pl;
                    if (!(ty && pl) && shown++ < 14) { printf("DIFFER %s:", ty ? "place" : "type"); for (uint32_t t = npos[i] > 5 ? npos[i] - 5u : 0; t < npos[i] + 3u; t += 1) printf(" %u", K[t]); printf("   mine %lx his %lx\n", v, h); }
                }
            }
        }
        toks += n; chunks += 1;
    }
    uint64_t bound = 0; for (uint32_t i = 1; i < 1u << 20; i += 1) bound += bind[i] != 0;
    printf("%s: %lu chunks, %lu tokens (%lu in functions that are longer than a chunk left out), %lu type names with two types\n", argv[1], chunks, toks, skipped, clash);
    printf("  %lu locals today, %lu found, %lu found that aren't any; to today's function %lu (%.1f%%):", all, all - leave, other, leave, 100.0 * leave / all); for (int i = 0; i < 128; i += 1) if (why[i]) printf(" %d:%lu", i, why[i]);
    printf("\n  of the other %lu the same type and place %lu (%.2f%%), type %lu, place %lu; still bound at the end %lu\n", all - leave, same, 100.0 * same / (all - leave), stype, splace, bound);
    Pc s = { 0 }; for (int i = 0; i < PH; i += 1) { printf("  %-26s %6.2f instr/token %7.1f a local %6.3f mispredictions a local %6.2f cycles/token here\n", pn[i], (double)acc[i].ins / toks, (double)acc[i].ins / all, (double)acc[i].mis / all, (double)acc[i].cyc / toks); s.ins += acc[i].ins; s.mis += acc[i].mis; s.cyc += acc[i].cyc; }
    printf("  %-26s %6.2f instr/token %7.1f a local %6.3f mispredictions a local %6.2f cycles/token here; %lu declarations, %lu of them not at once, %lu places in order, %lu addresses, %lu structures with members\n", "sum", (double)s.ins / toks, (double)s.ins / all, (double)s.mis / all, (double)s.cyc / toks, sdecl, sr, sb, sa, sst);
    printf("  (starts and & by a pass of their own: %.2f instr/token, %.1f a local)\n", (double)ps.ins / toks, (double)ps.ins / all);
    return 0;
}
