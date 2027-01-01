// The kernels, second form: a handle's micro-ops go as one row of four to the place that its order gives it.
#pragma once
#include "kbin.h"
typedef struct { uint32_t key, pad; uint64_t v; } Mem;
static Mem* mem_tab; static uint32_t mem_shift;
typedef struct { const uint8_t *R, *RW, *RT; const uint16_t *L, *X, *O, *row; uint16_t* esc; } Batch;
// A handle in its kind's list: values, tokens, row, class and two registers.
typedef struct { uint16_t L, X, O, F, row, R, RW, RT; } Rec;
typedef struct { const Rec* rec; const uint16_t *L, *X, *O; uint16_t* esc; } B3;
typedef struct { __m512i LX, OF, rR, WT; } C16; // 16 handles by columns, two in a register
static uint16_t c16a[32] __attribute__((aligned(64))), c16b[32] __attribute__((aligned(64)));
static __attribute__((constructor)) void c16tab(void) { for (int f = 0; f < 4; f += 1) for (int r = 0; r < 8; r += 1) { c16a[8 * f + r] = (uint16_t)(8 * r + f); c16b[8 * f + r] = (uint16_t)(8 * r + f + 4); } }
static inline __attribute__((always_inline)) C16 cols16(const Rec* p)
{
    const __m512i z0 = _mm512_loadu_si512(p), z1 = _mm512_loadu_si512(p + 4), z2 = _mm512_loadu_si512(p + 8), z3 = _mm512_loadu_si512(p + 12), ia = _mm512_load_si512(c16a), ib = _mm512_load_si512(c16b);
    const __m512i t0 = _mm512_permutex2var_epi16(z0, ia, z1), t1 = _mm512_permutex2var_epi16(z2, ia, z3), u0 = _mm512_permutex2var_epi16(z0, ib, z1), u1 = _mm512_permutex2var_epi16(z2, ib, z3), l = _mm512_setr_epi64(0, 1, 8, 9, 2, 3, 10, 11), h = _mm512_setr_epi64(4, 5, 12, 13, 6, 7, 14, 15);
    return (C16){ _mm512_permutex2var_epi64(t0, l, t1), _mm512_permutex2var_epi64(t0, h, t1), _mm512_permutex2var_epi64(u0, l, u1), _mm512_permutex2var_epi64(u0, h, u1) };
}
#define LOW(z) _mm512_castsi512_si256(z)
#define HIGH(z) _mm512_extracti64x4_epi64(z, 1)
#define KC_L LOW(cq.LX)
#define KC_X HIGH(cq.LX)
#define KC_O LOW(cq.OF)
#define KC_F HIGH(cq.OF)
#define KC_row LOW(cq.rR)
#define KC_R HIGH(cq.rR)
#define KC_RW LOW(cq.WT)
#define KC_RT HIGH(cq.WT)
#define IXC(name, v) Ix name; _mm256_store_si256((__m256i*)name.i, _mm256_maskz_mov_epi16(in, v))
#define W16(v) _mm512_cvtepu16_epi32(v)
static uint64_t rows[65536][4] __attribute__((aligned(64)));
static uint8_t kt_pre[64] __attribute__((aligned(64)));
#define OR3(a, b, c) _mm512_ternarylogic_epi32(a, b, c, 0xfe)
#define M4(a, b, c, d) OR3(a, b, _mm512_or_si512(c, d))
AI __m512i w8(const uint8_t* p) { return _mm512_cvtepu8_epi32(_mm_loadu_si128((const __m128i*)p)); }
typedef struct { uint16_t i[16] __attribute__((aligned(32))); } Ix;
// The indexes of up to 16 handles; those behind the batch's end point at the spare entry.
#define IX(name, p) Ix name; _mm256_store_si256((__m256i*)name.i, _mm256_maskz_loadu_epi16(in, (p) + i))
#define IN const __mmask16 in = (__mmask16)_bzhi_u32(0xffff, n - i < 16 ? n - i : 16)
AI void row_pair(const uint16_t* row, int j, __m512i lo) { _mm256_store_si256((__m256i*)rows[row[j]], _mm512_castsi512_si256(lo)); _mm256_store_si256((__m256i*)rows[row[j + 1]], _mm512_extracti64x4_epi64(lo, 1)); }
// 16 rows from four columns, each as low and high halves. Absent micro-ops are zero.
AI void rows16(const uint16_t* row, V2 a, V2 b, V2 c, V2 d)
{
    const __m512i t0 = _mm512_unpacklo_epi32(a.lo, a.hi), t1 = _mm512_unpackhi_epi32(a.lo, a.hi), t2 = _mm512_unpacklo_epi32(b.lo, b.hi), t3 = _mm512_unpackhi_epi32(b.lo, b.hi);
    const __m512i t4 = _mm512_unpacklo_epi32(c.lo, c.hi), t5 = _mm512_unpackhi_epi32(c.lo, c.hi), t6 = _mm512_unpacklo_epi32(d.lo, d.hi), t7 = _mm512_unpackhi_epi32(d.lo, d.hi);
    const __m512i u[4] = { _mm512_unpacklo_epi64(t0, t2), _mm512_unpackhi_epi64(t0, t2), _mm512_unpacklo_epi64(t1, t3), _mm512_unpackhi_epi64(t1, t3) };
    const __m512i v[4] = { _mm512_unpacklo_epi64(t4, t6), _mm512_unpackhi_epi64(t4, t6), _mm512_unpacklo_epi64(t5, t7), _mm512_unpackhi_epi64(t5, t7) };
    const __m512i l = _mm512_setr_epi64(0, 1, 8, 9, 2, 3, 10, 11), h = _mm512_setr_epi64(4, 5, 12, 13, 6, 7, 14, 15);
#pragma clang loop unroll(full)
    for (int j = 0; j < 4; j += 1)
    {
        const __m512i x = _mm512_permutex2var_epi64(u[j], l, v[j]), y = _mm512_permutex2var_epi64(u[j], h, v[j]);
        _mm256_store_si256((__m256i*)rows[row[j]], _mm512_castsi512_si256(x));
        _mm256_store_si256((__m256i*)rows[row[j + 4]], _mm512_extracti64x4_epi64(x, 1));
        _mm256_store_si256((__m256i*)rows[row[j + 8]], _mm512_castsi512_si256(y));
        _mm256_store_si256((__m256i*)rows[row[j + 12]], _mm512_extracti64x4_epi64(y, 1));
    }
}
// The same for one or two micro-ops a handle.
AI void rows16_2(const uint16_t* row, V2 a, V2 b)
{
    const __m512i t0 = _mm512_unpacklo_epi32(a.lo, a.hi), t1 = _mm512_unpackhi_epi32(a.lo, a.hi), t2 = _mm512_unpacklo_epi32(b.lo, b.hi), t3 = _mm512_unpackhi_epi32(b.lo, b.hi);
    const __m512i u[4] = { _mm512_unpacklo_epi64(t0, t2), _mm512_unpackhi_epi64(t0, t2), _mm512_unpacklo_epi64(t1, t3), _mm512_unpackhi_epi64(t1, t3) };
#pragma clang loop unroll(full)
    for (int j = 0; j < 4; j += 1)
    {
        _mm256_store_si256((__m256i*)rows[row[j]], _mm256_zextsi128_si256(_mm512_castsi512_si128(u[j])));
        _mm256_store_si256((__m256i*)rows[row[j + 4]], _mm256_zextsi128_si256(_mm512_extracti32x4_epi32(u[j], 1)));
        _mm256_store_si256((__m256i*)rows[row[j + 8]], _mm256_zextsi128_si256(_mm512_extracti32x4_epi32(u[j], 2)));
        _mm256_store_si256((__m256i*)rows[row[j + 12]], _mm256_zextsi128_si256(_mm512_extracti32x4_epi32(u[j], 3)));
    }
}
#define SL(x, k) _mm512_slli_epi32(x, k)
#define REG(x) _mm512_and_si512(x, S1(15))
#define PTR(x) _mm512_test_epi32_mask(x, S1(BUSTER_WF_TY_PTR_MASK << 8))
#define MZ(m, a) (V2){ _mm512_maskz_mov_epi32(m, (a).lo), _mm512_maskz_mov_epi32(m, (a).hi) }

static __attribute__((noinline)) void k_binary2(uint64_t* restrict val, const Batch* restrict B, uint32_t n, const uint8_t* restrict tidx)
{
    const __m512i tl = _mm512_load_si512(kt_load), tcl = _mm512_load_si512(kt_crossl), tcr = _mm512_load_si512(kt_crossr), tp = _mm512_load_si512(kt_prom);
    const __m512i to = _mm512_load_si512(kt_op), tf = _mm512_load_si512(kt_opf), tcc = _mm512_load_si512(kt_cc), ti = _mm512_load_si512(tidx);
    for (uint32_t i = 0; i < n; i += 16)
    {
        IN; IX(li, B->L); IX(xi, B->X); IX(ro, B->row);
        const V2 l = fetch16(val, li.i), r = fetch16(val, xi.i);
        const __m512i t = w8(B->RT + i);
        const __mmask16 pl = PTR(l.lo), pr = PTR(r.lo);
        const __m512i fl = form_index(l.lo, pl), fr = form_index(r.lo, pr);
        const __m512i chk = S1(BUSTER_WF_FORM_CHECK), arr = S1(BUSTER_WF_TY_ARRAY << 8);
        const __m512i bad = _mm512_ternarylogic_epi32(_mm512_and_si512(l.lo, _mm512_mask_mov_epi32(chk, pl, arr)), r.lo, _mm512_mask_mov_epi32(chk, pr, arr), 0xf8);
        const __m512i oi = _mm512_ternarylogic_epi32(_mm512_and_si512(TAB(ti, w8(B->R + i)), BYTE0), r.lo, S1(0x30), 0xf8);
        const __m512i of = TAB(tf, oi);
        const __mmask16 cmp = _mm512_test_epi32_mask(of, S1(KF_CMP)), shift = _mm512_test_epi32_mask(of, S1(KF_SHIFT)), shr = _mm512_test_epi32_mask(of, S1(KF_SHR));
        const __m512i cross = _mm512_ternarylogic_epi32(TAB(tcl, fl), TAB(tcr, fr), _mm512_mask_mov_epi32(S1(63), cmp, S1(15)), 0x80);
        const __m512i stop = OR3(bad, cross, _mm512_and_si512(of, S1(KF_SLOW)));
        const __mmask16 ok = _mm512_testn_epi32_mask(stop, stop) & _mm512_cmpneq_epi32_mask(_mm512_and_si512(r.lo, S1(0x6f)), t);
        const __m512i tyl = _mm512_and_si512(TAB(tp, fl), S1(7)), tyr = _mm512_and_si512(TAB(tp, fr), S1(7));
        const __m512i both = _mm512_mask_or_epi32(tyl, (__mmask16)~shift, tyl, tyr), ty = _mm512_mask_mov_epi32(both, cmp, S1(2));
        __m512i opb = _mm512_ternarylogic_epi32(TAB(to, oi), SL(tyl, 6), S1(0x40), 0x78);
        opb = _mm512_mask_xor_epi32(opb, shr & _mm512_test_epi32_mask(tyl, S1(4)), opb, S1(WF_MOP_SAR_RI ^ WF_MOP_SHR_RI));
        const __m512i cc = TAB(tcc, _mm512_ternarylogic_epi32(of, SL(both, 3), S1(32), 0xd8)), lreg = REG(l.lo), t8 = SL(t, 8);
        const __m512i dst = _mm512_mask_mov_epi32(t, cmp & _mm512_testn_epi32_mask(l.lo, S1(0x30)), lreg);
        const __mmask16 ma = ok & _mm512_cmpneq_epi32_mask(_mm512_and_si512(l.lo, S1(0x3f)), dst);
        const V2 a = { _mm512_maskz_ternarylogic_epi32(ma, _mm512_and_si512(TAB(tl, fl), BYTE0), SL(dst, 8), SL(lreg, 12), 0xfe), _mm512_maskz_mov_epi32(ma, l.hi) };
        const V2 b = { _mm512_maskz_ternarylogic_epi32(ok, _mm512_and_si512(opb, BYTE0), SL(dst, 8), SL(REG(r.lo), 12), 0xfe), _mm512_maskz_mov_epi32(ok, r.hi) };
        const V2 c = { _mm512_maskz_ternarylogic_epi32(ok & cmp, t8, SL(REG(cc), 16), S1(WF_MOP_SETCC | (2u << 6)), 0xfe), _mm512_setzero_si512() };
        rows16(ro.i, a, b, c, (V2){ _mm512_setzero_si512(), _mm512_setzero_si512() });
        B->esc[i >> 4] = (uint16_t)(in & ~ok);
        put16(val, li.i, _mm512_or_si512(t, SL(ty, 8)), _mm512_setzero_si512());
    }
}
static __attribute__((noinline)) void k_assign2(uint64_t* restrict val, const Batch* restrict B, uint32_t n)
{
    const __m512i tl = _mm512_load_si512(kt_load), tcl = _mm512_load_si512(kt_crossl), tcr = _mm512_load_si512(kt_crossr), ts = _mm512_load_si512(kt_store);
    for (uint32_t i = 0; i < n; i += 16)
    {
        IN; IX(li, B->L); IX(xi, B->X); IX(ro, B->row);
        const V2 l = fetch16(val, li.i), r = fetch16(val, xi.i);
        const __m512i t = w8(B->RT + i);
        const __mmask16 pl = PTR(l.lo), pr = PTR(r.lo);
        const __m512i fl = form_index(l.lo, pl), fr = form_index(r.lo, pr);
        const __m512i chk = S1(BUSTER_WF_FORM_CHECK), arr = S1(BUSTER_WF_TY_ARRAY << 8);
        const __m512i bad = _mm512_ternarylogic_epi32(_mm512_and_si512(l.lo, _mm512_mask_mov_epi32(chk, pl, arr)), r.lo, _mm512_mask_mov_epi32(chk, pr, arr), 0xf8);
        const __m512i cross = _mm512_ternarylogic_epi32(TAB(tcl, fl), TAB(tcr, fr), S1(0x42), 0x80);
        const __mmask16 null = _mm512_cmpeq_epi32_mask(r.lo, S1(BUSTER_WF_VAL_NULL)) & _mm512_testn_epi32_mask(r.hi, r.hi);
        const __m512i dif = _mm512_maskz_andnot_epi32((__mmask16)~null, _mm512_maskz_mov_epi32(_mm512_testn_epi32_mask(l.lo, S1(0xfffff800)), S1(0x7ff)), _mm512_xor_si512(l.lo, r.lo));
        const __m512i stop = OR3(bad, cross, _mm512_and_si512(dif, S1(0xfffff800)));
        const __mmask16 mem = _mm512_test_epi32_mask(l.lo, S1(0x10)), ok = _mm512_testn_epi32_mask(stop, stop) & _mm512_cmpneq_epi32_mask(_mm512_and_si512(l.lo, S1(0x5f)), _mm512_or_si512(t, S1(0x10)));
        const __m512i lreg = REG(l.lo), vreg = _mm512_mask_mov_epi32(lreg, mem, t), v8 = SL(vreg, 8);
        const __mmask16 ma = ok & _mm512_cmpneq_epi32_mask(_mm512_and_si512(r.lo, S1(0x3f)), vreg);
        const V2 a = { _mm512_maskz_ternarylogic_epi32(ma, _mm512_and_si512(TAB(tl, fr), BYTE0), v8, SL(REG(r.lo), 12), 0xfe), _mm512_maskz_mov_epi32(ma, r.hi) };
        const V2 b = { _mm512_maskz_ternarylogic_epi32(ok & mem, _mm512_and_si512(TAB(ts, fl), BYTE0), v8, SL(lreg, 12), 0xfe), _mm512_maskz_mov_epi32(ok & mem, l.hi) };
        rows16_2(ro.i, a, b);
        B->esc[i >> 4] = (uint16_t)(in & ~ok);
        put16(val, li.i, _mm512_ternarylogic_epi32(l.lo, vreg, S1(0xffffff00), 0xe4), _mm512_setzero_si512());
    }
}
#ifndef KEEP
#define KEEP(ok, old, lo_, hi_) _mm512_mask_mov_epi32((old).lo, (ok), lo_), _mm512_mask_mov_epi32((old).hi, (ok), hi_)
#endif
static __attribute__((noinline)) void k_member2(uint64_t* restrict val, const B3* restrict B, const uint32_t* restrict data, uint32_t n, uint32_t arrow_class)
{
    const Mem* const restrict tab = mem_tab;
    const __m128i sh = _mm_cvtsi32_si128((int)mem_shift);
    for (uint32_t i = 0; i < n; i += 16)
    {
        IN; const C16 cq = cols16(B->rec + i); IXC(li, KC_L); IXC(oi, KC_O); IXC(ro, KC_row);
        const V2 l = fetch16(val, li.i);
        const __mmask16 ar = _mm_cmpeq_epi8_mask(_mm256_cvtepi16_epi8(KC_R), _mm_set1_epi8((char)arrow_class));
        uint32_t ids[16] __attribute__((aligned(64))), at[16] __attribute__((aligned(64)));
#pragma clang loop unroll(full) vectorize(disable)
        for (int j = 0; j < 16; j += 1) ids[j] = data[oi.i[j] + 1u];
        const __m512i key = _mm512_ternarylogic_epi32(SL(_mm512_srli_epi32(l.lo, 16), 19), _mm512_load_si512(ids), S1(0x7ffff), 0xf8);
        _mm512_store_si512(at, _mm512_srl_epi32(_mm512_mullo_epi32(key, S1(0x9e3779b1)), sh));
        __m512i q[4];
#pragma clang loop unroll(full) vectorize(disable)
        for (int j = 0; j < 4; j += 1)
            q[j] = _mm512_inserti64x4(_mm512_castsi256_si512(_mm256_inserti128_si256(_mm256_castsi128_si256(_mm_load_si128((const __m128i*)(tab + at[j]))), _mm_load_si128((const __m128i*)(tab + at[j + 4])), 1)),
                                      _mm256_inserti128_si256(_mm256_castsi128_si256(_mm_load_si128((const __m128i*)(tab + at[j + 8]))), _mm_load_si128((const __m128i*)(tab + at[j + 12])), 1), 1);
        const __m512i a = _mm512_unpacklo_epi32(q[0], q[1]), b = _mm512_unpacklo_epi32(q[2], q[3]), c = _mm512_unpackhi_epi32(q[0], q[1]), d = _mm512_unpackhi_epi32(q[2], q[3]);
        const __m512i mk = _mm512_unpacklo_epi64(a, b), ml = _mm512_unpacklo_epi64(c, d), mh = _mm512_unpackhi_epi64(c, d);
        const __m512i mask = _mm512_mask_mov_epi32(S1(0x4000f000), ar, S1(0x4000f020)), want = _mm512_mask_mov_epi32(S1(0x8000), ar, S1(0x9000));
        const __mmask16 ok = _mm512_cmpeq_epi32_mask(_mm512_and_si512(l.lo, mask), want) & _mm512_cmpeq_epi32_mask(mk, key) & _mm512_test_epi32_mask(ml, ml), loads = ok & ar & _mm512_test_epi32_mask(l.lo, S1(0x10));
        const __m512i w = W16(KC_RW), reg = REG(l.lo);
        const V2 a1 = { _mm512_maskz_ternarylogic_epi32(loads, S1(WF_MOP_LOAD_DISP | (3u << 6)), SL(w, 8), SL(reg, 12), 0xfe), _mm512_maskz_mov_epi32(loads, l.hi) };
        rows16_2(ro.i, a1, (V2){ _mm512_setzero_si512(), _mm512_setzero_si512() });
        B->esc[i >> 4] = (uint16_t)(in & ~ok);
        const __m512i inh = _mm512_mask_mov_epi32(_mm512_and_si512(l.lo, S1(0x4f)), ar, reg);
        put16(val, li.i, KEEP(ok, l, (_mm512_add_epi32(ml, _mm512_mask_mov_epi32(inh, loads, w))), (_mm512_mask_add_epi32(mh, (__mmask16)~ar, mh, l.hi))));
    }
}
static __attribute__((noinline)) void k_prefix2(uint64_t* restrict val, const Batch* restrict B, const uint32_t* restrict data, uint32_t n)
{
    const __m512i tl = _mm512_load_si512(kt_load), tp = _mm512_load_si512(kt_pre), tr = _mm512_load_si512(kt_prom);
    for (uint32_t i = 0; i < n; i += 16)
    {
        IN; IX(xi, B->X); IX(oi, B->O); IX(ro, B->row);
        const V2 r = fetch16(val, xi.i);
        uint32_t cty[16] __attribute__((aligned(64)));
#pragma clang loop unroll(full) vectorize(disable)
        for (int j = 0; j < 16; j += 1) cty[j] = data[oi.i[j]]; // a cast's type stands at its parenthesis
        const __m512i t = w8(B->RT + i), k = TAB(tp, w8(B->R + i));
        const __mmask16 pr = PTR(r.lo);
        const __m512i fr = form_index(r.lo, pr), reg = SL(REG(r.lo), 12), t8 = SL(t, 8);
        const __mmask16 cast = _mm512_test_epi32_mask(k, S1(0x40)), amp = _mm512_test_epi32_mask(k, S1(0x80)), star = _mm512_test_epi32_mask(k, S1(0x20)), alu = _mm512_test_epi32_mask(k, S1(0x10)), not = _mm512_test_epi32_mask(k, S1(8));
        const __mmask16 lval = _mm512_test_epi32_mask(r.lo, S1(0x10)), disp = _mm512_test_epi32_mask(r.hi, r.hi), same = _mm512_cmpeq_epi32_mask(_mm512_and_si512(r.lo, S1(0x3f)), t);
        __m512i op = _mm512_and_si512(TAB(tl, fr), BYTE0);
        op = _mm512_mask_mov_epi32(op, amp, _mm512_mask_mov_epi32(S1(WF_MOP_MOV_RR | (3u << 6)), disp, S1(WF_MOP_LEA_DISP | (3u << 6))));
        const __mmask16 ma = (__mmask16)((amp | (star & lval) | alu) & ~same);
        const V2 a = { _mm512_maskz_ternarylogic_epi32(ma, op, t8, reg, 0xfe), _mm512_maskz_mov_epi32(ma, r.hi) };
        const __m512i ty = _mm512_and_si512(TAB(tr, fr), S1(7)), w64 = SL(_mm512_and_si512(ty, S1(1)), 6);
        const V2 b = { _mm512_maskz_ternarylogic_epi32(alu, _mm512_or_si512(w64, S1(WF_MOP_XOR_RR | (2u << 6))), t8, SL(t, 12), 0xfe), _mm512_setzero_si512() };
        const V2 c = { _mm512_maskz_ternarylogic_epi32(not, t8, S1(WF_MOP_SETCC | (2u << 6)), SL(ty, 16), 0xfe), _mm512_setzero_si512() };
        rows16(ro.i, a, b, c, (V2){ _mm512_setzero_si512(), _mm512_setzero_si512() });
        const __m512i tyw = _mm512_srli_epi32(r.lo, 8);
        const __m512i elem = _mm512_or_si512(_mm512_and_si512(_mm512_srli_epi32(tyw, 19), S1(3)), _mm512_and_si512(_mm512_srli_epi32(tyw, 21), S1(4)));
        const __m512i sid = _mm512_and_si512(tyw, S1(BUSTER_WF_TY_STRUCT | BUSTER_WF_TY_SID_MASK));
        const __m512i pointee = _mm512_mask_mov_epi32(elem, _mm512_test_epi32_mask(tyw, S1(BUSTER_WF_TY_STRUCT)), sid);
        const __m512i ptr = OR3(S1(3u | BUSTER_WF_TY_UNSIGNED | (1u << BUSTER_WF_TY_PTR_SHIFT)), SL(_mm512_and_si512(tyw, S1(3)), BUSTER_WF_TY_PELEM_SHIFT), sid);
        __m512i rty = _mm512_mask_mov_epi32(ty, star, pointee);
        rty = _mm512_mask_mov_epi32(rty, amp, ptr);
        rty = _mm512_mask_mov_epi32(rty, cast, _mm512_load_si512(cty));
        __m512i form = _mm512_mask_or_epi32(t, star, t, S1(0x10));
        form = _mm512_mask_mov_epi32(form, cast, _mm512_and_si512(r.lo, BYTE0));
        const __mmask16 deep = _mm512_test_epi32_mask(r.lo, S1(0x6000 | (BUSTER_WF_TY_ARRAY << 8) | (BUSTER_WF_TY_FLOAT << 8)));
        B->esc[i >> 4] = (uint16_t)(in & (deep | (__mmask16)~(cast | amp | star | alu)));
        put16(val, xi.i, _mm512_or_si512(form, SL(rty, 8)), _mm512_maskz_mov_epi32(cast, r.hi));
    }
}
static __attribute__((noinline)) void k_index2(uint64_t* restrict val, const Batch* restrict B, uint32_t n)
{
    const __m512i tl = _mm512_load_si512(kt_load);
    for (uint32_t i = 0; i < n; i += 16)
    {
        IN; IX(li, B->L); IX(xi, B->X); IX(ro, B->row);
        const V2 l = fetch16(val, li.i), r = fetch16(val, xi.i);
        const __m512i w = w8(B->RW + i), w_8 = SL(w, 8);
        const __mmask16 lval = _mm512_test_epi32_mask(l.lo, S1(0x10)), arr = _mm512_test_epi32_mask(l.lo, S1(BUSTER_WF_TY_ARRAY << 8)), imm = _mm512_test_epi32_mask(r.lo, S1(0x20));
        const __m512i tyw = _mm512_srli_epi32(l.lo, 8), elem = _mm512_and_si512(_mm512_srli_epi32(tyw, 19), S1(3));
        const __mmask16 st = _mm512_test_epi32_mask(tyw, S1(BUSTER_WF_TY_STRUCT)), pr = PTR(r.lo), ok = (__mmask16)~(st | _mm512_test_epi32_mask(l.lo, S1(0x6000)) | pr);
        const __m512i fr = form_index(r.lo, pr);
        const __mmask16 ma = ok & (lval | arr), mb = ok & (__mmask16)~imm;
        const V2 a = { _mm512_maskz_ternarylogic_epi32(ma, _mm512_mask_mov_epi32(S1(WF_MOP_LOAD_DISP | (3u << 6)), arr, S1(WF_MOP_LEA_DISP | (3u << 6))), w_8, SL(REG(l.lo), 12), 0xfe), _mm512_maskz_mov_epi32(ma, l.hi) };
        const V2 b = { _mm512_maskz_ternarylogic_epi32(mb, _mm512_or_si512(_mm512_and_si512(TAB(tl, fr), BYTE0), S1(0x40)), S1(WF_REG_RCX << 8), SL(REG(r.lo), 12), 0xfe), _mm512_maskz_mov_epi32(mb, r.hi) };
        const V2 c = { _mm512_maskz_ternarylogic_epi32(mb, _mm512_or_si512(S1(WF_MOP_ADD_RR | (3u << 6)), SL(w, 12)), w_8, SL(elem, 20), 0xfe), _mm512_setzero_si512() };
        rows16(ro.i, a, b, c, (V2){ _mm512_setzero_si512(), _mm512_setzero_si512() });
        const __m512i rty = _mm512_or_si512(elem, _mm512_and_si512(_mm512_srli_epi32(tyw, 21), S1(4)));
        B->esc[i >> 4] = (uint16_t)(in & ~ok);
        put16(val, li.i, OR3(w, S1(0x10), SL(rty, 8)), _mm512_maskz_sllv_epi32(imm, r.hi, elem));
    }
}
static __attribute__((noinline)) void k_arg2(uint64_t* restrict val, const Batch* restrict B, uint32_t n, uint32_t first_class)
{
    const __m512i tl = _mm512_load_si512(kt_load), regs = _mm512_broadcast_i32x4(_mm_setr_epi8(WF_REG_RDI, WF_REG_RSI, WF_REG_RDX, WF_REG_RCX, WF_REG_R8, WF_REG_R9, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1));
    const __m128i iota = _mm_setr_epi8(0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15), low = _mm_set1_epi8(-128);
    __m128i carry = _mm_setzero_si128();
    for (uint32_t i = 0; i < n; i += 16)
    {
        IN; IX(oi, B->O); IX(ro, B->row);
        const V2 r = fetch16(val, oi.i);
        const __mmask16 f = _mm_cmpeq_epi8_mask(_mm_loadu_si128((const __m128i*)(B->R + i)), _mm_set1_epi8((char)first_class));
        __m128i s = _mm_mask_mov_epi8(_mm_mask_mov_epi8(low, 1, carry), f, iota);
        s = _mm_max_epi8(s, _mm_alignr_epi8(s, low, 15));
        s = _mm_max_epi8(s, _mm_alignr_epi8(s, low, 14));
        s = _mm_max_epi8(s, _mm_alignr_epi8(s, low, 12));
        s = _mm_max_epi8(s, _mm_alignr_epi8(s, low, 8));
        carry = _mm_sub_epi8(_mm_shuffle_epi8(s, _mm_set1_epi8(15)), _mm_set1_epi8(16));
        const __m512i num = _mm512_cvtepu8_epi32(_mm_sub_epi8(iota, s)), reg = _mm512_and_si512(_mm512_shuffle_epi8(regs, num), BYTE0);
        const __mmask16 pr = PTR(r.lo);
        const __m512i fr = form_index(r.lo, pr), bad = _mm512_and_si512(r.lo, _mm512_mask_mov_epi32(S1(BUSTER_WF_FORM_CHECK & ~0x8800u), pr, S1(BUSTER_WF_TY_ARRAY << 8)));
        const __mmask16 ok = _mm512_testn_epi32_mask(bad, bad) & _mm512_cmple_epu32_mask(num, S1(5));
        const V2 a = { _mm512_maskz_ternarylogic_epi32(ok, _mm512_and_si512(TAB(tl, fr), BYTE0), SL(reg, 8), SL(REG(r.lo), 12), 0xfe), _mm512_maskz_mov_epi32(ok, r.hi) };
        rows16_2(ro.i, a, (V2){ _mm512_setzero_si512(), _mm512_setzero_si512() });
        B->esc[i >> 4] = (uint16_t)(in & ~ok);
    }
}
// A call: CALL, and its result into the register in which it is wanted; the move of a waiting left value is the same one.
static __attribute__((noinline)) void k_call2(uint64_t* restrict val, const Batch* restrict B, uint32_t n)
{
    for (uint32_t i = 0; i < n; i += 16)
    {
        IN; IX(li, B->L); IX(ro, B->row);
        const V2 l = fetch16(val, li.i);
        const __m512i t = w8(B->RT + i);
        const __mmask16 fn = _mm512_cmpeq_epi32_mask(REG(l.lo), S1(WF_SYM_FUNC)), ok = fn & _mm512_testn_epi32_mask(l.hi, S1((1u << 31) | (1u << 23) | 1u)), mv = ok & _mm512_test_epi32_mask(t, t);
        const V2 a = { _mm512_maskz_mov_epi32(ok, S1(WF_MOP_CALL_REL32 | (2u << 6))), _mm512_maskz_mov_epi32(ok, l.hi) };
        const V2 b = { _mm512_maskz_or_epi32(mv, S1(WF_MOP_MOV_RR | (3u << 6)), SL(t, 8)), _mm512_setzero_si512() };
        rows16_2(ro.i, a, b);
        B->esc[i >> 4] = (uint16_t)(in & ~ok);
        put16(val, li.i, _mm512_or_si512(t, _mm512_and_si512(l.lo, S1(0xffffff00))), _mm512_setzero_si512());
    }
}
static __attribute__((noinline)) void k_cond2(uint64_t* restrict val, const Batch* restrict B, const uint32_t* restrict label, uint32_t n)
{
    const __m512i tl = _mm512_load_si512(kt_load);
    for (uint32_t i = 0; i < n; i += 16)
    {
        IN; IX(xi, B->X); IX(ro, B->row);
        const V2 r = fetch16(val, xi.i);
        const __mmask16 pr = PTR(r.lo), mem = _mm512_test_epi32_mask(r.lo, S1(0x30));
        const __m512i fr = form_index(r.lo, pr), reg = REG(r.lo), vr = _mm512_maskz_mov_epi32((__mmask16)~mem, reg);
        const __m512i bad = _mm512_and_si512(r.lo, _mm512_mask_mov_epi32(S1(BUSTER_WF_FORM_CHECK & ~0x8800u), pr, S1(BUSTER_WF_TY_ARRAY << 8)));
        const __mmask16 ok = _mm512_testn_epi32_mask(bad, bad), ma = ok & mem;
        const V2 a = { _mm512_maskz_or_epi32(ma, _mm512_and_si512(TAB(tl, fr), BYTE0), SL(reg, 12)), _mm512_maskz_mov_epi32(ma, r.hi) };
        const V2 b = { _mm512_maskz_ternarylogic_epi32(ok, S1(WF_MOP_TEST_RR | (2u << 6)), SL(vr, 8), SL(vr, 12), 0xfe), _mm512_setzero_si512() };
        const V2 c = { _mm512_maskz_mov_epi32(ok, S1(WF_MOP_JCC_REL32 | (2u << 6) | (WF_CC_E << 16) | (BUSTER_WF_MOP_FLAG_BRANCH << 20))), _mm512_maskz_loadu_epi32(ok, label + i) };
        rows16(ro.i, a, b, c, (V2){ _mm512_setzero_si512(), _mm512_setzero_si512() });
        B->esc[i >> 4] = (uint16_t)(in & ~ok);
    }
}
