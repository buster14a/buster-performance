// The binary kernel (arithmetic and comparisons) and the assignment kernel, 16 operators at a time. Works on the engine's own value words and tables.
#pragma once
#include <immintrin.h>
#define AI static inline __attribute__((always_inline))
typedef struct { __m512i lo, hi; } V2;
// 16 values of val[] by 16 indexes of 16 bits: loads and inserts, which Zen 5 does in less time than gathers.
AI V2 fetch16(const uint64_t* restrict val, const uint16_t* restrict ix)
{
    __m128i q[8];
    for (int i = 0; i < 8; i += 1) q[i] = _mm_castpd_si128(_mm_loadh_pd(_mm_load_sd((const double*)(val + ix[2 * i])), (const double*)(val + ix[2 * i + 1])));
    const __m256i a = _mm256_inserti128_si256(_mm256_castsi128_si256(q[0]), q[1], 1), b = _mm256_inserti128_si256(_mm256_castsi128_si256(q[2]), q[3], 1);
    const __m256i c = _mm256_inserti128_si256(_mm256_castsi128_si256(q[4]), q[5], 1), d = _mm256_inserti128_si256(_mm256_castsi128_si256(q[6]), q[7], 1);
    const __m512i x = _mm512_inserti64x4(_mm512_castsi256_si512(a), b, 1), y = _mm512_inserti64x4(_mm512_castsi256_si512(c), d, 1);
    const __m512i even = _mm512_setr_epi32(0, 2, 4, 6, 8, 10, 12, 14, 16, 18, 20, 22, 24, 26, 28, 30), odd = _mm512_setr_epi32(1, 3, 5, 7, 9, 11, 13, 15, 17, 19, 21, 23, 25, 27, 29, 31);
    return (V2){ _mm512_permutex2var_epi32(x, even, y), _mm512_permutex2var_epi32(x, odd, y) };
}
AI void put16(uint64_t* restrict val, const uint16_t* restrict ix, __m512i lo, __m512i hi)
{
    const __m512i l = _mm512_setr_epi32(0, 16, 1, 17, 2, 18, 3, 19, 4, 20, 5, 21, 6, 22, 7, 23), h = _mm512_setr_epi32(8, 24, 9, 25, 10, 26, 11, 27, 12, 28, 13, 29, 14, 30, 15, 31);
    const __m512i x = _mm512_permutex2var_epi32(lo, l, hi), y = _mm512_permutex2var_epi32(lo, h, hi);
    const __m128i q[8] = { _mm512_castsi512_si128(x), _mm512_extracti32x4_epi32(x, 1), _mm512_extracti32x4_epi32(x, 2), _mm512_extracti32x4_epi32(x, 3),
                           _mm512_castsi512_si128(y), _mm512_extracti32x4_epi32(y, 1), _mm512_extracti32x4_epi32(y, 2), _mm512_extracti32x4_epi32(y, 3) };
#pragma clang loop unroll(full)
    for (int i = 0; i < 8; i += 1) { _mm_storel_pd((double*)(val + ix[2 * i]), _mm_castsi128_pd(q[i])); _mm_storeh_pd((double*)(val + ix[2 * i + 1]), _mm_castsi128_pd(q[i])); }
}
// 16 micro-ops or values from their halves, side by side.
AI void zip16(uint64_t* restrict out, __m512i lo, __m512i hi)
{
    const __m512i l = _mm512_setr_epi32(0, 16, 1, 17, 2, 18, 3, 19, 4, 20, 5, 21, 6, 22, 7, 23), h = _mm512_setr_epi32(8, 24, 9, 25, 10, 26, 11, 27, 12, 28, 13, 29, 14, 30, 15, 31);
    _mm512_storeu_si512(out, _mm512_permutex2var_epi32(lo, l, hi));
    _mm512_storeu_si512(out + 8, _mm512_permutex2var_epi32(lo, h, hi));
}
// 64-entry byte tables by form: storage in bits 0 and 1, the type's low bits in 2 to 4, a pointer in 5.
static uint8_t kt_load[64] __attribute__((aligned(64))), kt_crossl[64] __attribute__((aligned(64))), kt_crossr[64] __attribute__((aligned(64))), kt_prom[64] __attribute__((aligned(64)));
static uint8_t kt_store[64] __attribute__((aligned(64))), kt_op[64] __attribute__((aligned(64))), kt_opf[64] __attribute__((aligned(64))), kt_cc[64] __attribute__((aligned(64))), kt_push[64] __attribute__((aligned(64)));
enum { KF_SLOW = 0x80, KF_CMP = 0x40, KF_SHIFT = 0x20, KF_SHR = 0x10 }; // and the row in the low bits
static void kbin_tables(void)
{
    for (uint32_t i = 0; i < 64; i += 1)
    {
        const uint32_t st = i & 3u, t = (i >> 2) & 7u, ptr = i >> 5;
        const uint32_t idx = st | (t << 2) | (ptr << 5); // wf_operand_form's index has three pointer bits, the lowest is enough for depth 1
        const uint64_t f = wf_operand_form[idx];
        kt_load[i] = (uint8_t)f; kt_crossl[i] = (uint8_t)(f >> 32); kt_crossr[i] = (uint8_t)(f >> 40); kt_prom[i] = (uint8_t)((f >> 48) & 7u); kt_store[i] = (uint8_t)(f >> 56);
        const uint32_t op = wf_binop_op64[i], row = (op >> 10) & 15u;
        kt_op[i] = (uint8_t)op;
        kt_opf[i] = (uint8_t)(((op & 0x100u) != 0u ? KF_SLOW : 0u) | ((op & 0x200u) != 0u ? KF_CMP : 0u) | (row == 1u || row == 2u ? KF_SHIFT : 0u) | (row == 2u ? KF_SHR : 0u) | (row & 15u));
        kt_cc[i] = 0;
        kt_push[i] = (uint8_t)((BUSTER_WF_PUSH_MOVE_REGS >> (i & 0x2fu)) & 1u);
    }
    for (uint32_t row = 3; row < 9; row += 1) { kt_cc[row] = (uint8_t)(wf_binop_result[row * 64u] >> 16); kt_cc[row | 32u] = (uint8_t)(wf_binop_result[row * 64u + 4u] >> 16); }
}
// What a batch writes: four columns of micro-ops (the move of the waiting left value, the load, the operator, SETCC) and which of them are there.
typedef struct { uint64_t *p, *a, *b, *c; uint16_t *mp, *ma, *mb, *mc; uint16_t* esc; } Stage;
#define S1(x) _mm512_set1_epi32((int)(x))
AI __m512i form_index(__m512i lo, __mmask16 ptr)
{
    const __m512i sel = _mm512_ternarylogic_epi32(_mm512_srli_epi32(lo, 4), _mm512_srli_epi32(lo, 6), S1(3), 0xe4); // c ? a : b
    return _mm512_mask_or_epi32(_mm512_and_si512(sel, S1(31)), ptr, _mm512_and_si512(sel, S1(31)), S1(32));
}
#define TAB(t, ix) _mm512_permutexvar_epi8(ix, t)
#define BYTE0 S1(0xff)
// N operators: left and right values by index, the operator's number (the low four bits of wf_op_lut32), the register it goes to and the one in which its left value waits.
static __attribute__((noinline)) void k_binary(uint64_t* restrict val, const uint16_t* restrict L, const uint16_t* restrict X, const uint8_t* restrict op, const uint8_t* restrict tgt, const uint8_t* restrict wait, uint32_t n, const Stage* restrict S)
{
    const __m512i tl = _mm512_load_si512(kt_load), tcl = _mm512_load_si512(kt_crossl), tcr = _mm512_load_si512(kt_crossr), tp = _mm512_load_si512(kt_prom);
    const __m512i to = _mm512_load_si512(kt_op), tf = _mm512_load_si512(kt_opf), tcc = _mm512_load_si512(kt_cc), tpush = _mm512_load_si512(kt_push);
    for (uint32_t i = 0; i < n; i += 16)
    {
        V2 l = fetch16(val, L + i);
        const V2 r = fetch16(val, X + i);
        const __m512i t = _mm512_cvtepu8_epi32(_mm_loadu_si128((const __m128i*)(tgt + i))), w = _mm512_cvtepu8_epi32(_mm_loadu_si128((const __m128i*)(wait + i)));
        // The left value waits in its slot's register if it lies where the right value's code writes.
        const __mmask16 push = _mm512_test_epi32_mask(TAB(tpush, _mm512_and_si512(l.lo, S1(0x2f))), S1(1));
        zip16(S->p + i, _mm512_or_si512(_mm512_or_si512(_mm512_slli_epi32(w, 8), _mm512_slli_epi32(_mm512_and_si512(l.lo, S1(15)), 12)), S1(WF_MOP_MOV_RR | (3u << 6))), _mm512_setzero_si512());
        l.lo = _mm512_mask_ternarylogic_epi32(l.lo, push, w, S1(15), 0xd8); // the register of W under a mask of 15
        const __mmask16 pl = _mm512_test_epi32_mask(l.lo, S1(BUSTER_WF_TY_PTR_MASK << 8)), pr = _mm512_test_epi32_mask(r.lo, S1(BUSTER_WF_TY_PTR_MASK << 8));
        const __m512i fl = form_index(l.lo, pl), fr = form_index(r.lo, pr);
        const __m512i chk = S1(BUSTER_WF_FORM_CHECK), arr = S1(BUSTER_WF_TY_ARRAY << 8);
        const __m512i bad = _mm512_ternarylogic_epi32(_mm512_and_si512(l.lo, _mm512_mask_mov_epi32(chk, pl, arr)), r.lo, _mm512_mask_mov_epi32(chk, pr, arr), 0xf8);
        const __m512i oi = _mm512_ternarylogic_epi32(_mm512_cvtepu8_epi32(_mm_loadu_si128((const __m128i*)(op + i))), r.lo, S1(0x30), 0xf8);
        const __m512i of = TAB(tf, oi);
        const __mmask16 cmp = _mm512_test_epi32_mask(of, S1(KF_CMP)), shift = _mm512_test_epi32_mask(of, S1(KF_SHIFT)), shr = _mm512_test_epi32_mask(of, S1(KF_SHR));
        const __m512i cross = _mm512_ternarylogic_epi32(TAB(tcl, fl), TAB(tcr, fr), _mm512_mask_mov_epi32(S1(63), cmp, S1(15)), 0x80);
        const __m512i stop = _mm512_ternarylogic_epi32(bad, cross, _mm512_and_si512(of, S1(KF_SLOW)), 0xfe);
        const __mmask16 esc = _mm512_test_epi32_mask(stop, stop) | _mm512_cmpeq_epi32_mask(_mm512_and_si512(r.lo, S1(0x6f)), t);
        // The usual conversions, where both operands have one width: unsigned wins. A shift has its left operand's type, a comparison int.
        const __m512i tyl = _mm512_and_si512(TAB(tp, fl), S1(7)), tyr = _mm512_and_si512(TAB(tp, fr), S1(7));
        const __m512i both = _mm512_mask_or_epi32(tyl, (__mmask16)~shift, tyl, tyr);
        const __m512i ty = _mm512_mask_mov_epi32(both, cmp, S1(2));
        __m512i opb = _mm512_ternarylogic_epi32(TAB(to, oi), _mm512_slli_epi32(tyl, 6), S1(0x40), 0x78); // 64 bits by the left type: a ^ (b & c)
        opb = _mm512_mask_xor_epi32(opb, shr & _mm512_test_epi32_mask(tyl, S1(4)), opb, S1(WF_MOP_SAR_RI ^ WF_MOP_SHR_RI));
        const __m512i cc = TAB(tcc, _mm512_ternarylogic_epi32(of, _mm512_slli_epi32(both, 3), S1(32), 0xd8)); // the row, and bit 5 from "unsigned"
        const __m512i lreg = _mm512_and_si512(l.lo, S1(15));
        const __m512i dst = _mm512_mask_mov_epi32(t, cmp & _mm512_testn_epi32_mask(l.lo, S1(0x30)), lreg);
        const __m512i t8 = _mm512_slli_epi32(t, 8);
        zip16(S->a + i, _mm512_ternarylogic_epi32(_mm512_and_si512(TAB(tl, fl), BYTE0), t8, _mm512_slli_epi32(lreg, 12), 0xfe), l.hi);
        zip16(S->b + i, _mm512_ternarylogic_epi32(_mm512_and_si512(opb, BYTE0), _mm512_slli_epi32(dst, 8), _mm512_slli_epi32(_mm512_and_si512(r.lo, S1(15)), 12), 0xfe), r.hi);
        zip16(S->c + i, _mm512_ternarylogic_epi32(t8, _mm512_slli_epi32(_mm512_and_si512(cc, S1(15)), 16), S1(WF_MOP_SETCC | (2u << 6)), 0xfe), _mm512_setzero_si512());
        S->mp[i >> 4] = push;
        S->ma[i >> 4] = _mm512_cmpneq_epi32_mask(_mm512_and_si512(l.lo, S1(0x3f)), dst);
        S->mc[i >> 4] = cmp;
        S->esc[i >> 4] = esc;
        put16(val, L + i, _mm512_or_si512(t, _mm512_slli_epi32(ty, 8)), _mm512_setzero_si512());
    }
}
