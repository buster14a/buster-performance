// Third form of the kernels: today's exact micro-ops. Differs from k2.h in index, prefix, assign, args, call; adds leaves.
#pragma once
#include "k2.h"

enum { RT_COND = 0x40 };
#define BV(c, op, d, s) { _mm512_maskz_ternarylogic_epi32(c, op, SL(d, 8), SL(s, 12), 0xfe), _mm512_setzero_si512() }
static uint32_t k3_stride[1u << 14] __attribute__((aligned(64)));
// Two constants of 32 bits: |, ^, &, the comparisons, the shifts, +, -, * by the operator's number.
AI __m512i fold16(__m512i op, __m512i x, __m512i y, __mmask16 uns)
{
#define OPK(k) _mm512_cmpeq_epi32_mask(op, S1(k))
#define CK(k, s, u) v = _mm512_mask_mov_epi32(v, OPK(k), _mm512_maskz_mov_epi32((__mmask16)((s & (__mmask16)~uns) | (u & uns)), S1(1)))
    __m512i v = _mm512_or_si512(x, y);
    v = _mm512_mask_xor_epi32(v, OPK(1), x, y); v = _mm512_mask_and_epi32(v, OPK(2), x, y);
    const __mmask16 eq = _mm512_cmpeq_epi32_mask(x, y), lts = _mm512_cmplt_epi32_mask(x, y), ltu = _mm512_cmplt_epu32_mask(x, y);
    v = _mm512_mask_mov_epi32(v, OPK(3), _mm512_maskz_mov_epi32(eq, S1(1))); v = _mm512_mask_mov_epi32(v, OPK(4), _mm512_maskz_mov_epi32((__mmask16)~eq, S1(1)));
    CK(5, lts, ltu); CK(6, (__mmask16)~(lts | eq), (__mmask16)~(ltu | eq)); CK(7, (lts | eq), (ltu | eq)); CK(8, (__mmask16)~lts, (__mmask16)~ltu);
    v = _mm512_mask_sllv_epi32(v, OPK(9), x, y); v = _mm512_mask_srav_epi32(v, OPK(10) & (__mmask16)~uns, x, y); v = _mm512_mask_srlv_epi32(v, OPK(10) & uns, x, y);
    v = _mm512_mask_add_epi32(v, OPK(11), x, y); v = _mm512_mask_sub_epi32(v, OPK(12), x, y);
    return _mm512_mask_mullo_epi32(v, OPK(13), x, y);
}
// The operation that narrows a value in register t to a char or a short of the type's sign.
AI __m512i narrow_op(__m512i ty) { return _mm512_add_epi32(S1(WF_MOP_MOVZX8_RR | (2u << 6)), _mm512_add_epi32(SL(_mm512_and_si512(ty, S1(1)), 1), _mm512_maskz_mov_epi32(_mm512_testn_epi32_mask(ty, S1(4)), S1(1)))); }
static uint32_t k3_arr_stride[1u << 13] __attribute__((aligned(64))), k3_arr_elem[1u << 13] __attribute__((aligned(64)));
#define ARRID(tyw) _mm512_and_si512(_mm512_srli_epi32(tyw, 8), S1(0x1fff))
// What one step of a pointer or an array goes: from the type's word, or from the tables of structures and arrays where there is one.
AI __m512i stride16(__m512i tyw, __mmask16 in)
{
    const __mmask16 st = _mm512_test_epi32_mask(tyw, S1(BUSTER_WF_TY_STRUCT)), deep = _mm512_test_epi32_mask(tyw, S1(0x60)), av = _mm512_test_epi32_mask(tyw, S1(BUSTER_WF_TY_ARRAY | BUSTER_WF_TY_VOID));
    __m512i stride = _mm512_sllv_epi32(S1(1), _mm512_mask_mov_epi32(_mm512_and_si512(_mm512_srli_epi32(tyw, 19), S1(3)), deep, S1(3)));
    const __mmask16 big = in & st & (__mmask16)~deep, arr = in & av & (__mmask16)~(deep | st) & _mm512_test_epi32_mask(tyw, S1(BUSTER_WF_TY_SID_MASK));
    if (big != 0) stride = _mm512_mask_i32gather_epi32(stride, big, ARRID(tyw), k3_stride, 4);
    if (arr != 0) stride = _mm512_mask_i32gather_epi32(stride, arr, ARRID(tyw), k3_arr_stride, 4);
    return stride;
}
// An operator that leaves must find its operand where it was: its lane keeps the old value.
static uint16_t regl[8192 / 16 + 64]; // whose left value waited in a register: it has to live over the calls on the right
static uint8_t regw[8192 + 64];
#define WAITS(l, in) _mm_storeu_si128((__m128i*)(regw + i), _mm512_cvtepi32_epi8((l).lo)); regl[i >> 4] = (uint16_t)((in) & _mm512_testn_epi32_mask((l).lo, S1(0x60)) & _mm512_cmpneq_epi32_mask(_mm512_and_si512((l).lo, S1(15)), S1(WF_REG_RBX)) & _mm512_cmplt_epi32_mask(_mm512_and_si512((l).lo, S1(15)), S1(12)))
#define KEEP(ok, old, lo_, hi_) _mm512_mask_mov_epi32((old).lo, (ok), lo_), _mm512_mask_mov_epi32((old).hi, (ok), hi_)
static __attribute__((noinline)) void k_binary3(uint64_t* restrict val, const B3* restrict B, uint32_t n, const uint8_t* restrict tidx)
{
    const __m512i tl = _mm512_load_si512(kt_load), tcl = _mm512_load_si512(kt_crossl), tcr = _mm512_load_si512(kt_crossr), tp = _mm512_load_si512(kt_prom);
    const __m512i to = _mm512_load_si512(kt_op), tf = _mm512_load_si512(kt_opf), tcc = _mm512_load_si512(kt_cc), ti = _mm512_load_si512(tidx);
    for (uint32_t i = 0; i < n; i += 16)
    {
        IN; const C16 cq = cols16(B->rec + i); IXC(li, KC_L); IXC(xi, KC_X); IXC(ro, KC_row);
        const V2 l = fetch16(val, li.i), r = fetch16(val, xi.i); WAITS(l, in);
        const __m512i rt = W16(KC_RT), t = _mm512_and_si512(rt, S1(15));
        const __mmask16 pl = PTR(l.lo), pr = PTR(r.lo), cond = _mm512_test_epi32_mask(rt, S1(RT_COND));
        const __m512i fl = form_index(l.lo, pl), fr = form_index(r.lo, pr);
        const __m512i chk = S1(BUSTER_WF_FORM_CHECK), arr = S1(BUSTER_WF_TY_ARRAY << 8);
        const __m512i bad = _mm512_ternarylogic_epi32(_mm512_and_si512(l.lo, _mm512_mask_mov_epi32(chk, pl, arr)), r.lo, _mm512_mask_mov_epi32(chk, pr, arr), 0xf8);
        const __m512i oi = _mm512_ternarylogic_epi32(_mm512_and_si512(TAB(ti, W16(KC_R)), BYTE0), r.lo, S1(0x30), 0xf8);
        const __m512i of = TAB(tf, oi);
        const __mmask16 cmp = _mm512_test_epi32_mask(of, S1(KF_CMP)), shift = _mm512_test_epi32_mask(of, S1(KF_SHIFT)), shr = _mm512_test_epi32_mask(of, S1(KF_SHR));
        const __m512i cross = _mm512_ternarylogic_epi32(TAB(tcl, fl), TAB(tcr, fr), _mm512_mask_mov_epi32(S1(63), cmp, S1(15)), 0x80);
        const __m512i stop = OR3(bad, cross, _mm512_and_si512(of, S1(KF_SLOW)));
        const __mmask16 ok = _mm512_testn_epi32_mask(stop, stop) & _mm512_cmpneq_epi32_mask(_mm512_and_si512(r.lo, S1(0x6f)), t) & (__mmask16)~_mm512_test_epi32_mask(_mm512_and_si512(l.lo, r.lo), S1(0x20)) & _mm512_cmpneq_epi32_mask(l.lo, S1(0)) & _mm512_cmpneq_epi32_mask(r.lo, S1(0));
        const __m512i tyl = _mm512_and_si512(TAB(tp, fl), S1(7)), tyr = _mm512_and_si512(TAB(tp, fr), S1(7));
        const __m512i both = _mm512_mask_or_epi32(tyl, (__mmask16)~shift, tyl, tyr), ty = _mm512_mask_mov_epi32(both, cmp, S1(2));
        __m512i opb = _mm512_ternarylogic_epi32(TAB(to, oi), SL(tyl, 6), S1(0x40), 0x78);
        opb = _mm512_mask_xor_epi32(opb, shr & _mm512_test_epi32_mask(tyl, S1(4)), opb, S1(WF_MOP_SAR_RI ^ WF_MOP_SHR_RI));
        const __m512i cc = TAB(tcc, _mm512_ternarylogic_epi32(of, SL(both, 3), S1(32), 0xd8)), lreg = REG(l.lo), t8 = SL(t, 8);
        const __m512i dst = _mm512_mask_mov_epi32(t, cmp & _mm512_testn_epi32_mask(l.lo, S1(0x30)), lreg);
        const __mmask16 ma = ok & _mm512_cmpneq_epi32_mask(_mm512_and_si512(l.lo, S1(0x3f)), dst), flags = cmp & cond;
        const V2 a = { _mm512_maskz_ternarylogic_epi32(ma, _mm512_and_si512(TAB(tl, fl), BYTE0), SL(dst, 8), SL(lreg, 12), 0xfe), _mm512_maskz_mov_epi32(ma, l.hi) };
        const V2 b = { _mm512_maskz_ternarylogic_epi32(ok, _mm512_and_si512(opb, BYTE0), SL(dst, 8), SL(REG(r.lo), 12), 0xfe), _mm512_maskz_mov_epi32(ok, r.hi) };
        const V2 c = { _mm512_maskz_ternarylogic_epi32(ok & cmp & (__mmask16)~flags, t8, SL(REG(cc), 16), S1(WF_MOP_SETCC | (2u << 6)), 0xfe), _mm512_setzero_si512() };
        rows16(ro.i, a, b, c, (V2){ _mm512_setzero_si512(), _mm512_setzero_si512() });
        const __mmask16 kk = in & (__mmask16)~_mm512_test_epi32_mask(of, S1(KF_SLOW)) & _mm512_test_epi32_mask(_mm512_and_si512(l.lo, r.lo), S1(0x20)) & _mm512_testn_epi32_mask(_mm512_or_si512(l.lo, r.lo), S1(0xfffff800)) & _mm512_cmpneq_epi32_mask(tyl, S1(3)) & _mm512_cmpneq_epi32_mask(tyl, S1(7)) & _mm512_cmpneq_epi32_mask(tyr, S1(3)) & _mm512_cmpneq_epi32_mask(tyr, S1(7));
        __m512i kv = _mm512_setzero_si512();
        if (kk != 0) kv = fold16(_mm512_and_si512(TAB(ti, W16(KC_R)), S1(15)), l.hi, r.hi, _mm512_test_epi32_mask(both, S1(4)));
        B->esc[i >> 4] = (uint16_t)(in & ~(ok | kk));
        // A comparison that a condition takes stays in the flags: its condition code stands where a displacement would.
        put16(val, li.i, KEEP(ok | kk, l, (_mm512_mask_mov_epi32(_mm512_mask_mov_epi32(_mm512_or_si512(t, SL(ty, 8)), flags, S1(0x260)), kk, _mm512_or_si512(S1(0x20), SL(ty, 8)))), (_mm512_mask_mov_epi32(_mm512_maskz_and_epi32(flags, cc, S1(15)), kk, kv))));
    }
}
static __attribute__((noinline)) void k_assign3(uint64_t* restrict val, const B3* restrict B, uint32_t n)
{
    const __m512i tl = _mm512_load_si512(kt_load), tcl = _mm512_load_si512(kt_crossl), tcr = _mm512_load_si512(kt_crossr), ts = _mm512_load_si512(kt_store);
    for (uint32_t i = 0; i < n; i += 16)
    {
        IN; const C16 cq = cols16(B->rec + i); IXC(li, KC_L); IXC(xi, KC_X); IXC(ro, KC_row);
        const V2 l = fetch16(val, li.i), r = fetch16(val, xi.i); WAITS(l, in);
        const __m512i t = _mm512_and_si512(W16(KC_RT), S1(15));
        const __mmask16 pl = PTR(l.lo), pr = PTR(r.lo);
        const __m512i fl = form_index(l.lo, pl), fr0 = form_index(r.lo, pr);
        const __m512i chk = S1(BUSTER_WF_FORM_CHECK), arr = S1(BUSTER_WF_TY_ARRAY << 8);
        const __m512i bad = _mm512_ternarylogic_epi32(_mm512_and_si512(l.lo, _mm512_mask_mov_epi32(chk, pl, arr)), r.lo, _mm512_mask_mov_epi32(chk, pr, arr), 0xf8);
        const __mmask16 imm = _mm512_test_epi32_mask(r.lo, S1(0x20)), scal = _mm512_testn_epi32_mask(l.lo, S1(0xfffff800)), ints = scal & _mm512_testn_epi32_mask(r.lo, S1(0xfffff800));
        const __mmask16 null = imm & _mm512_testn_epi32_mask(r.hi, r.hi) & (__mmask16)(pl | pr | ints);
        const __m512i any = S1(BUSTER_WF_TY_VOID << 8), ld = _mm512_xor_si512(l.lo, r.lo);
        const __mmask16 vp = pl & pr & _mm512_test_epi32_mask(_mm512_or_si512(l.lo, r.lo), any) & _mm512_testn_epi32_mask(_mm512_or_si512(l.lo, r.lo), S1(0x6000)) & (_mm512_testn_epi32_mask(l.lo, S1(BUSTER_WF_TY_SID_MASK << 8)) | _mm512_testn_epi32_mask(r.lo, S1(BUSTER_WF_TY_SID_MASK << 8)));
        const __mmask16 compat = (_mm512_cmpneq_epi32_mask(r.lo, S1(0)) & ints) | null | vp | _mm512_testn_epi32_mask(ld, S1(0xfffff800));
        const __mmask16 mem = _mm512_test_epi32_mask(l.lo, S1(0x10)), ok = _mm512_testn_epi32_mask(bad, bad) & compat & _mm512_cmpneq_epi32_mask(_mm512_and_si512(l.lo, S1(0x5f)), _mm512_or_si512(t, S1(0x10)));
        // A constant takes the size of its place, another integer is extended to it.
        const __mmask16 l64 = pl | _mm512_cmpeq_epi32_mask(_mm512_and_si512(l.lo, S1(0x300)), S1(0x300)), r32 = ints & (__mmask16)~imm & _mm512_cmpneq_epi32_mask(_mm512_and_si512(r.lo, S1(0x300)), S1(0x300));
        const __m512i op = _mm512_mask_mov_epi32(TAB(tl, fr0), imm, _mm512_mask_mov_epi32(S1(WF_MOP_MOV_RI32 | 0x80), l64, S1(WF_MOP_MOV_RI32 | 0xc0)));
        const __m512i lreg = REG(l.lo), vreg = _mm512_mask_mov_epi32(lreg, mem, t), v8 = SL(vreg, 8), v12 = SL(vreg, 12);
        const __mmask16 ma = ok & _mm512_cmpneq_epi32_mask(_mm512_and_si512(r.lo, S1(0x3f)), vreg), sgn = _mm512_testn_epi32_mask(r.lo, S1(0x400));
        const V2 a = { _mm512_maskz_ternarylogic_epi32(ma, _mm512_and_si512(op, BYTE0), v8, SL(_mm512_maskz_mov_epi32((__mmask16)~imm, REG(r.lo)), 12), 0xfe), _mm512_maskz_mov_epi32(ma, r.hi) };
        const __mmask16 wd = ok & l64 & r32 & (sgn | (__mmask16)~ma), nar = ok & (__mmask16)~mem & scal & _mm512_testn_epi32_mask(l.lo, S1(0x200));
        __m512i o2 = _mm512_mask_mov_epi32(S1(WF_MOP_MOV_RR | (2u << 6)), sgn, S1(WF_MOP_MOVSXD_RR | (3u << 6)));
        o2 = _mm512_mask_mov_epi32(o2, nar, narrow_op(_mm512_srli_epi32(l.lo, 8)));
        const V2 b = { _mm512_maskz_ternarylogic_epi32(wd | nar, o2, v8, v12, 0xfe), _mm512_setzero_si512() };
        const V2 c = { _mm512_maskz_ternarylogic_epi32(ok & mem, _mm512_and_si512(TAB(ts, fl), BYTE0), v8, SL(lreg, 12), 0xfe), _mm512_maskz_mov_epi32(ok & mem, l.hi) };
        rows16(ro.i, a, b, c, (V2){ _mm512_setzero_si512(), _mm512_setzero_si512() });
        B->esc[i >> 4] = (uint16_t)(in & ~ok);
        put16(val, li.i, KEEP(ok, l, (_mm512_ternarylogic_epi32(l.lo, vreg, S1(0xffffff00), 0xe4)), (_mm512_setzero_si512())));
    }
}
static __attribute__((noinline)) void k_prefix3(uint64_t* restrict val, const B3* restrict B, const uint32_t* restrict data, uint32_t n)
{
    const __m512i tl = _mm512_load_si512(kt_load), tp = _mm512_load_si512(kt_pre), tr = _mm512_load_si512(kt_prom);
    for (uint32_t i = 0; i < n; i += 16)
    {
        IN; const C16 cq = cols16(B->rec + i); IXC(xi, KC_X); IXC(oi, KC_O); IXC(ro, KC_row);
        const V2 r = fetch16(val, xi.i);
        uint32_t cty[16] __attribute__((aligned(64)));
#pragma clang loop unroll(full) vectorize(disable)
        for (int j = 0; j < 16; j += 1) cty[j] = data[oi.i[j]]; // a cast's type stands at its parenthesis
        const __m512i t = _mm512_and_si512(W16(KC_RT), S1(15)), k = TAB(tp, W16(KC_R)), ct = _mm512_load_si512(cty);
        const __mmask16 pr = PTR(r.lo), imm = _mm512_test_epi32_mask(r.lo, S1(0x20));
        const __m512i fr = form_index(r.lo, pr), t8 = SL(t, 8), tyw = _mm512_srli_epi32(r.lo, 8);
        const __mmask16 cast = _mm512_test_epi32_mask(k, S1(0x40)), amp = _mm512_test_epi32_mask(k, S1(0x80)), star = _mm512_test_epi32_mask(k, S1(0x20)), alu = _mm512_test_epi32_mask(k, S1(0x10)), not = _mm512_test_epi32_mask(k, S1(8));
        const __mmask16 lval = _mm512_test_epi32_mask(r.lo, S1(0x10)), disp = _mm512_test_epi32_mask(r.hi, r.hi), same = _mm512_cmpeq_epi32_mask(_mm512_and_si512(r.lo, _mm512_mask_mov_epi32(S1(0x3f), amp, S1(15))), t) & (__mmask16)~(amp & disp);
        // A cast keeps the value's place where the bits stay; where the width grows or shrinks, the value is loaded and converted.
        const __mmask16 ints = _mm512_testn_epi32_mask(_mm512_or_si512(tyw, ct), S1(~7u)), wide = _mm512_test_epi32_mask(ct, S1(2)), samesz = _mm512_testn_epi32_mask(_mm512_xor_si512(tyw, ct), S1(3));
        const __mmask16 ptrs = pr & _mm512_test_epi32_mask(ct, S1(BUSTER_WF_TY_PTR_MASK)) & _mm512_testn_epi32_mask(_mm512_or_si512(tyw, ct), S1(BUSTER_WF_TY_ARRAY));
        const __mmask16 keeps = cast & ((ints & wide & samesz) | ptrs | (imm & _mm512_testn_epi32_mask(tyw, S1(~7u)) & wide & _mm512_test_epi32_mask(ct, S1(BUSTER_WF_TY_PTR_MASK)) & _mm512_testn_epi32_mask(r.hi, r.hi)));
        const __mmask16 known = _mm512_cmpneq_epi32_mask(r.lo, S1(0));
        const __mmask16 tovoid = cast & _mm512_test_epi32_mask(ct, S1(BUSTER_WF_TY_VOID)) & _mm512_testn_epi32_mask(ct, S1(BUSTER_WF_TY_PTR_MASK));
        const __mmask16 kc = cast & imm & ints & (_mm512_test_epi32_mask(tyw, S1(3)) & (_mm512_testn_epi32_mask(tyw, S1(4)) | _mm512_cmpge_epi32_mask(r.hi, S1(0)) | (__mmask16)~_mm512_cmpeq_epi32_mask(_mm512_and_si512(ct, S1(3)), S1(3))));
        const __mmask16 conv = cast & ints & (__mmask16)~(wide & samesz) & (__mmask16)~imm;
        const __mmask16 up = conv & _mm512_cmpeq_epi32_mask(_mm512_and_si512(ct, S1(3)), S1(3)) & _mm512_testn_epi32_mask(tyw, S1(4)), down = conv & (__mmask16)~wide;
        const __mmask16 fold = alu & imm;
        __m512i op = _mm512_and_si512(TAB(tl, fr), BYTE0);
        op = _mm512_mask_mov_epi32(op, amp, _mm512_mask_mov_epi32(S1(WF_MOP_MOV_RR | (3u << 6)), disp, S1(WF_MOP_LEA_DISP | (3u << 6))));
        const __mmask16 ma = (__mmask16)((amp | (star & lval) | (alu & ~imm) | conv) & ~same);
        const V2 a = { _mm512_maskz_ternarylogic_epi32(ma, op, t8, SL(REG(r.lo), 12), 0xfe), _mm512_maskz_mov_epi32(ma, r.hi) };
        const __m512i ty = _mm512_and_si512(TAB(tr, fr), S1(7)), w64 = SL(_mm512_and_si512(ty, S1(1)), 6);
        const __mmask16 neg = _mm512_test_epi32_mask(k, S1(1));
        __m512i o2 = _mm512_mask_mov_epi32(S1(WF_MOP_NOT_R | (2u << 6)), neg, S1(WF_MOP_NEG_R | (2u << 6)));
        o2 = _mm512_mask_mov_epi32(o2, not, _mm512_or_si512(S1(WF_MOP_TEST_RR | (2u << 6)), SL(t, 12)));
        o2 = _mm512_or_si512(o2, w64);
        o2 = _mm512_mask_mov_epi32(o2, up, _mm512_or_si512(S1(WF_MOP_MOVSXD_RR | (3u << 6)), SL(t, 12)));
        const __m512i nar = _mm512_add_epi32(S1(WF_MOP_MOVZX8_RR | (2u << 6)), _mm512_add_epi32(SL(_mm512_and_si512(ct, S1(1)), 1), _mm512_maskz_mov_epi32(_mm512_testn_epi32_mask(ct, S1(4)), S1(1))));
        o2 = _mm512_mask_mov_epi32(o2, down, _mm512_or_si512(nar, SL(t, 12)));
        const V2 b = { _mm512_maskz_or_epi32((alu & (__mmask16)~imm) | up | down, o2, t8), _mm512_setzero_si512() };
        const V2 c = { _mm512_maskz_ternarylogic_epi32(not & (__mmask16)~imm, t8, S1(WF_MOP_SETCC | (2u << 6)), S1(WF_CC_E << 16), 0xfe), _mm512_setzero_si512() };
        const __mmask16 nc = not & (__mmask16)~imm & _mm512_test_epi32_mask(W16(KC_RT), S1(RT_COND)) & (__mmask16)~_mm512_cmpeq_epi32_mask(_mm512_and_si512(r.lo, S1(0x60)), S1(0x60)), ncf = not & _mm512_cmpeq_epi32_mask(_mm512_and_si512(r.lo, S1(0x70)), S1(0x60));
        const __m512i nreg = _mm512_mask_mov_epi32(REG(r.lo), lval, t);
        const V2 a_ = { _mm512_maskz_mov_epi32((__mmask16)~((nc & (__mmask16)~lval) | ncf), a.lo), _mm512_maskz_mov_epi32((__mmask16)~((nc & (__mmask16)~lval) | ncf), a.hi) };
        const __mmask16 n64 = pr | _mm512_cmpeq_epi32_mask(_mm512_and_si512(tyw, S1(3)), S1(3));
        const V2 b_ = { _mm512_mask_mov_epi32(_mm512_maskz_mov_epi32((__mmask16)~ncf, b.lo), nc, _mm512_ternarylogic_epi32(_mm512_mask_mov_epi32(S1(WF_MOP_TEST_RR | (2u << 6)), n64, S1(WF_MOP_TEST_RR | (3u << 6))), SL(nreg, 8), SL(nreg, 12), 0xfe)), b.hi };
        const V2 c_ = { _mm512_maskz_mov_epi32((__mmask16)~(nc | ncf), c.lo), c.hi };
        rows16(ro.i, a_, b_, c_, (V2){ _mm512_setzero_si512(), _mm512_setzero_si512() });
        const __m512i elem = _mm512_or_si512(_mm512_and_si512(_mm512_srli_epi32(tyw, 19), S1(3)), _mm512_and_si512(_mm512_srli_epi32(tyw, 21), S1(4)));
        const __m512i sid = _mm512_and_si512(tyw, S1(BUSTER_WF_TY_STRUCT | BUSTER_WF_TY_SID_MASK));
        __m512i pointee = _mm512_mask_mov_epi32(elem, _mm512_test_epi32_mask(tyw, S1(BUSTER_WF_TY_STRUCT)), sid);
        pointee = _mm512_mask_sub_epi32(pointee, _mm512_test_epi32_mask(tyw, S1(0x60)), tyw, S1(16));
        const __m512i ptr = OR3(S1(3u | BUSTER_WF_TY_UNSIGNED | (1u << BUSTER_WF_TY_PTR_SHIFT)), _mm512_or_si512(SL(_mm512_and_si512(tyw, S1(3)), BUSTER_WF_TY_PELEM_SHIFT), SL(_mm512_and_si512(tyw, S1(4)), 21)), sid);
        __m512i rty = _mm512_mask_mov_epi32(ty, star, pointee);
        rty = _mm512_mask_mov_epi32(rty, amp, _mm512_mask_add_epi32(ptr, pr, tyw, S1(16)));
        rty = _mm512_mask_mov_epi32(rty, not, S1(2));
        rty = _mm512_mask_mov_epi32(rty, cast, ct);
        __m512i form = _mm512_mask_mov_epi32(t, star, _mm512_or_si512(_mm512_mask_mov_epi32(REG(r.lo), lval, t), S1(0x10)));
        form = _mm512_mask_mov_epi32(form, keeps | tovoid | kc, _mm512_and_si512(r.lo, S1(0x7f)));
        form = _mm512_mask_mov_epi32(form, fold, S1(0x20));
        __m512i hi = _mm512_maskz_mov_epi32(keeps | tovoid, r.hi);
        { const __m512i sh = _mm512_maskz_mov_epi32((__mmask16)~wide, _mm512_sub_epi32(S1(24), SL(_mm512_and_si512(ct, S1(1)), 3))), up = _mm512_sllv_epi32(r.hi, sh); hi = _mm512_mask_mov_epi32(hi, kc, _mm512_mask_mov_epi32(_mm512_srav_epi32(up, sh), _mm512_test_epi32_mask(ct, S1(4)), _mm512_srlv_epi32(up, sh))); }
        const __m512i fneg = _mm512_mask_xor_epi32(_mm512_sub_epi32(S1(0), r.hi), (__mmask16)~neg, r.hi, S1(~0u));
        hi = _mm512_mask_mov_epi32(hi, fold, _mm512_mask_mov_epi32(fneg, not, _mm512_maskz_mov_epi32((__mmask16)~disp, S1(1))));
        const __m512i deep = _mm512_or_si512(_mm512_and_si512(tyw, _mm512_mask_mov_epi32(S1(BUSTER_WF_TY_BITFIELD | BUSTER_WF_TY_FLOAT), pr, S1(BUSTER_WF_TY_FLOAT))), _mm512_maskz_mov_epi32((__mmask16)~amp, _mm512_and_si512(tyw, S1(BUSTER_WF_TY_ARRAY))));
        const __mmask16 flags = _mm512_cmpeq_epi32_mask(_mm512_and_si512(r.lo, S1(0x60)), S1(0x60)) & (__mmask16)~ncf;
        const __mmask16 okamp = amp & lval & (pr | _mm512_testn_epi32_mask(tyw, S1(~7u)) | (_mm512_test_epi32_mask(tyw, S1(BUSTER_WF_TY_STRUCT)) & (__mmask16)~pr)), okstar = star & pr & _mm512_testn_epi32_mask(tyw, S1(BUSTER_WF_TY_VOID));
        const __mmask16 ok = ((okamp | okstar | (alu & (__mmask16)~(pr & (__mmask16)~not) & _mm512_testn_epi32_mask(tyw, _mm512_mask_mov_epi32(S1(BUSTER_WF_TY_STRUCT), pr, S1(0)))) | keeps | kc | conv) & _mm512_testn_epi32_mask(deep, deep) & (__mmask16)~flags & known) | tovoid | ncf;
        B->esc[i >> 4] = (uint16_t)(in & (__mmask16)~ok);
        put16(val, xi.i, KEEP(ok, r, (_mm512_mask_mov_epi32(_mm512_or_si512(form, SL(rty, 8)), nc | ncf, S1(0x260))), (_mm512_mask_mov_epi32(_mm512_mask_mov_epi32(hi, nc, S1(WF_CC_E)), ncf, _mm512_xor_si512(r.hi, S1(1))))));
    }
}
// An index has two rows: the index in r11, and the base with the scaled sum.
static __attribute__((noinline)) void k_index3(uint64_t* restrict val, const B3* restrict B, uint32_t n)
{
    const __m512i tl = _mm512_load_si512(kt_load);
    for (uint32_t i = 0; i < n; i += 16)
    {
        IN; const C16 cq = cols16(B->rec + i); IXC(li, KC_L); IXC(xi, KC_X); IXC(ro, KC_row);
        const V2 l = fetch16(val, li.i), r = fetch16(val, xi.i);
        const __m512i w = W16(KC_RW), tyw = _mm512_srli_epi32(l.lo, 8), ity = _mm512_srli_epi32(r.lo, 8);
        const __mmask16 lval = _mm512_test_epi32_mask(l.lo, S1(0x10)), arr = _mm512_test_epi32_mask(tyw, S1(BUSTER_WF_TY_ARRAY)), imm = _mm512_test_epi32_mask(r.lo, S1(0x20)), st = _mm512_test_epi32_mask(tyw, S1(BUSTER_WF_TY_STRUCT)), deep = _mm512_test_epi32_mask(tyw, S1(0x60));
        const __m512i stride = stride16(tyw, in);
        const __mmask16 aid = arr & (__mmask16)~(st | deep) & _mm512_test_epi32_mask(tyw, S1(BUSTER_WF_TY_SID_MASK));
        const __mmask16 ok = PTR(l.lo) & (_mm512_testn_epi32_mask(tyw, S1(BUSTER_WF_TY_VOID)) | aid) & _mm512_testn_epi32_mask(ity, S1(~7u)) & _mm512_test_epi32_mask(stride, stride) & (__mmask16)~_mm512_test_epi32_mask(l.lo, S1(0x20));
        const __m256i fo = _mm256_sub_epi16(KC_F, KC_O);
        const __mmask16 scratch = _mm256_cmpneq_epi16_mask(fo, _mm256_set1_epi16(3)) & _mm512_testn_epi32_mask(l.lo, S1(0x40)) & _mm512_cmplt_epu32_mask(_mm512_sub_epi32(REG(l.lo), S1(WF_REG_R8)), S1(3)) & (_mm512_test_epi32_mask(l.hi, l.hi) | _mm512_testn_epi32_mask(tyw, S1(BUSTER_WF_TY_ARRAY)));
        const __m512i fr = form_index(r.lo, 0), r11 = S1(WF_REG_R11 << 8), lg = _mm512_sub_epi32(S1(31), _mm512_lzcnt_epi32(stride));
        const __mmask16 var = ok & (__mmask16)~imm, pow2 = _mm512_testn_epi32_mask(stride, _mm512_sub_epi32(stride, S1(1))), sib = pow2 & _mm512_cmple_epu32_mask(stride, S1(8));
        const __mmask16 narrow = _mm512_cmpneq_epi32_mask(_mm512_and_si512(ity, S1(3)), S1(3)), sgn = _mm512_testn_epi32_mask(ity, S1(4));
        const V2 a = { _mm512_maskz_ternarylogic_epi32(var, _mm512_and_si512(TAB(tl, fr), BYTE0), r11, SL(REG(r.lo), 12), 0xfe), _mm512_maskz_mov_epi32(var, r.hi) };
        const V2 b = { _mm512_maskz_mov_epi32(var & narrow & sgn, S1(WF_MOP_MOVSXD_RR | (3u << 6) | (WF_REG_R11 * 0x1100u))), _mm512_setzero_si512() };
        rows16_2(ro.i, a, b);
        const __mmask16 mb = ok & lval & (__mmask16)~(imm & arr);
        const __m512i br = _mm512_mask_mov_epi32(REG(l.lo), mb, w), w_8 = SL(w, 8);
        const V2 c = { _mm512_maskz_ternarylogic_epi32(mb, _mm512_mask_mov_epi32(S1(WF_MOP_LOAD_DISP | (3u << 6)), arr, S1(WF_MOP_LEA_DISP | (3u << 6))), w_8, SL(REG(l.lo), 12), 0xfe), _mm512_maskz_mov_epi32(mb, l.hi) };
        const __m512i scale = _mm512_mask_mov_epi32(S1(WF_MOP_IMUL_RI | (3u << 6) | (WF_REG_R11 * 0x1100u)), pow2, S1(WF_MOP_SHL_RI | (3u << 6) | (WF_REG_R11 << 8)));
        const V2 d = { _mm512_maskz_mov_epi32(var, _mm512_mask_or_epi32(scale, sib, w_8, _mm512_or_si512(SL(lg, 6), S1(WF_MOP_LEA_SIB | (WF_REG_R11 << 16))))), _mm512_maskz_mov_epi32(var & (__mmask16)~sib, _mm512_mask_mov_epi32(stride, pow2, lg)) };
        const V2 d1 = { _mm512_mask_or_epi32(d.lo, var & sib, d.lo, SL(br, 12)), d.hi };
        const __mmask16 far = var & (__mmask16)~sib;
        const V2 e = { _mm512_maskz_ternarylogic_epi32(far & _mm512_cmpneq_epi32_mask(br, w), S1(WF_MOP_MOV_RR | (3u << 6)), w_8, SL(br, 12), 0xfe), _mm512_setzero_si512() };
        const V2 f = { _mm512_maskz_ternarylogic_epi32(far, S1(WF_MOP_ADD_RR | (3u << 6) | (WF_REG_R11 << 12)), w_8, _mm512_setzero_si512(), 0xfe), _mm512_setzero_si512() };
        Ix r2; for (int j = 0; j < 16; j += 1) r2.i[j] = (uint16_t)(ro.i[j] + 1); // the second row
        rows16(r2.i, c, d1, e, f);
        const __m512i uns = _mm512_and_si512(_mm512_srli_epi32(tyw, 21), S1(4));
        __m512i rty = _mm512_mask_mov_epi32(_mm512_or_si512(_mm512_and_si512(_mm512_srli_epi32(tyw, 19), S1(3)), uns), st, _mm512_and_si512(tyw, S1(BUSTER_WF_TY_STRUCT | BUSTER_WF_TY_SID_MASK)));
        rty = _mm512_mask_sub_epi32(rty, deep, _mm512_andnot_si512(S1(BUSTER_WF_TY_ARRAY), tyw), S1(16));
        if ((in & aid) != 0) rty = _mm512_mask_i32gather_epi32(rty, in & aid, ARRID(tyw), k3_arr_elem, 4);
        const __mmask16 inplace = imm & arr & lval;
        const __m512i form = _mm512_mask_mov_epi32(_mm512_or_si512(_mm512_mask_mov_epi32(w, imm, br), S1(0x10)), inplace, _mm512_and_si512(l.lo, S1(0x5f)));
        B->esc[i >> 4] = (uint16_t)(in & ~(ok & (__mmask16)~scratch));
        put16(val, li.i, KEEP(ok & (__mmask16)~scratch, l, (_mm512_or_si512(form, SL(rty, 8))), (_mm512_maskz_add_epi32(imm, _mm512_mullo_epi32(r.hi, stride), _mm512_maskz_mov_epi32(inplace, l.hi)))));
    }
}
// A leaf that needs its address first: a global, a function's name, a string.
static __attribute__((noinline)) void k_leaf3(uint64_t* restrict val, const B3* restrict B, uint32_t n)
{
    for (uint32_t i = 0; i < n; i += 16)
    {
        IN; const C16 cq = cols16(B->rec + i); IXC(li, KC_L); IXC(ro, KC_row);
        const V2 l = fetch16(val, li.i);
        const __m512i w = W16(KC_RW);
        const __mmask16 str = _mm512_cmpeq_epi32_mask(_mm512_and_si512(l.lo, S1(0xff)), S1(0x30)), fn = _mm512_cmpeq_epi32_mask(l.lo, l.lo) & _mm512_cmpeq_epi32_mask(_mm512_and_si512(l.lo, S1(0xff)), S1(WF_SYM_FUNC));
        const __m512i m = _mm512_mask_or_epi32(S1(WF_MOP_LEA_RIP | (3u << 6) | (BUSTER_WF_MOP_FLAG_RELOC << 20)), str, S1(WF_MOP_LEA_RIP | (3u << 6) | (BUSTER_WF_MOP_FLAG_RELOC << 20)), S1(1u << 16));
        rows16_2(ro.i, (V2){ _mm512_maskz_or_epi32(in, m, SL(w, 8)), S1(0x51070000) }, (V2){ _mm512_setzero_si512(), _mm512_setzero_si512() });
        const __mmask16 arr = _mm512_test_epi32_mask(l.lo, S1(BUSTER_WF_TY_ARRAY << 8));
        const __m512i form = _mm512_mask_or_epi32(w, (__mmask16)~(str | fn | arr), w, S1(0x10));
        const __mmask16 lv_ = _mm512_cmpeq_epi32_mask(_mm512_and_si512(l.lo, S1(0xff)), S1(0x50)) | (str & _mm512_test_epi32_mask(l.lo, S1(BUSTER_WF_TY_FLOAT << 8)));
        B->esc[i >> 4] = (uint16_t)(in & (fn | lv_));
        put16(val, li.i, KEEP((__mmask16)~(in & (fn | lv_)), l, (_mm512_mask_mov_epi32(_mm512_or_si512(form, _mm512_and_si512(l.lo, S1(0xffffff00))), str, _mm512_or_si512(form, S1((3u | 4u * 0 | (1u << BUSTER_WF_TY_PTR_SHIFT)) << 8)))), (_mm512_setzero_si512())));
    }
}
// Arguments. L: the register's number, 8 for a 64-bit parameter, 16 for a value that then waits in the frame, 32 for the load from there.
static __attribute__((noinline)) void k_arg3(uint64_t* restrict val, const B3* restrict B, uint32_t n)
{
    const __m512i tl = _mm512_load_si512(kt_load), regs = _mm512_broadcast_i32x4(_mm_setr_epi8(WF_REG_RDI, WF_REG_RSI, WF_REG_RDX, WF_REG_RCX, WF_REG_R8, WF_REG_R9, WF_REG_RAX, WF_REG_RAX, -1, -1, -1, -1, -1, -1, -1, -1));
    for (uint32_t i = 0; i < n; i += 16)
    {
        IN; const C16 cq = cols16(B->rec + i); IXC(oi, KC_O); IXC(ro, KC_row);
        const V2 r = fetch16(val, oi.i);
        const __m512i how = _mm512_maskz_cvtepu16_epi32(in, KC_L);
        const __mmask16 wide = _mm512_test_epi32_mask(how, S1(8)), keep = _mm512_test_epi32_mask(how, S1(16)), again = _mm512_test_epi32_mask(how, S1(32)), num = _mm512_test_epi32_mask(how, S1(64)), comp = _mm512_test_epi32_mask(how, S1(128));
        const __m512i reg = _mm512_and_si512(_mm512_shuffle_epi8(regs, _mm512_and_si512(how, S1(7))), BYTE0), tyw = _mm512_srli_epi32(r.lo, 8);
        const __mmask16 pr = PTR(r.lo), str = _mm512_cmpeq_epi32_mask(_mm512_and_si512(r.lo, S1(0xff)), S1(0x30)), imm = _mm512_test_epi32_mask(r.lo, S1(0x20)) & (__mmask16)~str;
        const __m512i fr = form_index(r.lo, pr), bad = _mm512_and_si512(r.lo, _mm512_mask_mov_epi32(S1(BUSTER_WF_FORM_CHECK & ~0x8800u), pr, S1(0)));
        const __mmask16 arr = pr & _mm512_test_epi32_mask(tyw, S1(BUSTER_WF_TY_ARRAY)) & _mm512_test_epi32_mask(r.lo, S1(0x10)), flags = _mm512_cmpeq_epi32_mask(_mm512_and_si512(r.lo, S1(0x70)), S1(0x60));
        const __mmask16 ok = (_mm512_testn_epi32_mask(bad, bad) | str | again) & (__mmask16)~(num | flags | (str & _mm512_test_epi32_mask(r.lo, S1(BUSTER_WF_TY_FLOAT << 8)))) & _mm512_cmpneq_epi32_mask(r.lo, S1(0));
        __m512i op = _mm512_and_si512(TAB(tl, fr), BYTE0);
        op = _mm512_mask_or_epi32(op, imm & wide & (__mmask16)~comp, op, S1(0x40));
        op = _mm512_mask_mov_epi32(op, arr, S1(WF_MOP_LEA_DISP | (3u << 6)));
        op = _mm512_mask_mov_epi32(op, str, S1(WF_MOP_LEA_RIP | (3u << 6) | (1u << 16) | (BUSTER_WF_MOP_FLAG_RELOC << 20)));
        op = _mm512_mask_mov_epi32(op, again, S1(WF_MOP_LOAD_DISP | (3u << 6)));
        const __m512i src = _mm512_mask_mov_epi32(_mm512_maskz_mov_epi32((__mmask16)~(imm | str), REG(r.lo)), again, S1(WF_REG_RBP));
        const __mmask16 ma = ok & (again | _mm512_cmpneq_epi32_mask(_mm512_and_si512(r.lo, S1(0x3f)), reg));
        const __mmask16 wd = ok & wide & (__mmask16)~(pr | (imm & (__mmask16)~comp) | str | again) & _mm512_cmpneq_epi32_mask(_mm512_and_si512(tyw, S1(3)), S1(3)), sgn = _mm512_testn_epi32_mask(tyw, S1(4));
        const V2 a = { _mm512_maskz_ternarylogic_epi32(ma, op, SL(reg, 8), SL(src, 12), 0xfe), _mm512_maskz_mov_epi32(ma, _mm512_mask_mov_epi32(r.hi, again | str, S1(0x51070000))) };
        const V2 b = { _mm512_maskz_ternarylogic_epi32(wd & (sgn | (__mmask16)~ma), _mm512_mask_mov_epi32(S1(WF_MOP_MOV_RR | (2u << 6)), sgn, S1(WF_MOP_MOVSXD_RR | (3u << 6))), SL(reg, 8), SL(reg, 12), 0xfe), _mm512_setzero_si512() };
        const V2 c = { _mm512_maskz_or_epi32(ok & keep, S1(WF_MOP_STORE_DISP | (3u << 6) | (WF_REG_RBP << 12)), SL(reg, 8)), _mm512_maskz_mov_epi32(ok & keep, S1(0x51070000)) };
        rows16(ro.i, a, b, c, (V2){ _mm512_setzero_si512(), _mm512_setzero_si512() });
        B->esc[i >> 4] = (uint16_t)(in & ~ok);
    }
}
static __attribute__((noinline)) void k_call3(uint64_t* restrict val, const B3* restrict B, uint32_t n)
{
    for (uint32_t i = 0; i < n; i += 16)
    {
        IN; const C16 cq = cols16(B->rec + i); IXC(li, KC_L); IXC(ro, KC_row);
        const V2 l = fetch16(val, li.i);
        const __m512i w = W16(KC_RW), t = w;
        // Nothing waits in this context: the result stays in rax, whatever the context's last register is.
        const __mmask16 fn = _mm512_cmpeq_epi32_mask(_mm512_and_si512(l.lo, S1(0x8f)), S1(WF_SYM_FUNC)), ok = fn & _mm512_testn_epi32_mask(l.hi, S1(1u)) & (_mm512_testn_epi32_mask(l.lo, S1(BUSTER_WF_TY_STRUCT << 8)) | PTR(l.lo)), mv = ok & _mm512_test_epi32_mask(t, t), nr = ok & _mm512_testn_epi32_mask(l.lo, S1(0xfffffa00)) & _mm512_test_epi32_mask(l.hi, S1(1u << 23));
        const V2 a = { _mm512_maskz_mov_epi32(ok, S1(WF_MOP_CALL_REL32 | (3u << 6) | (BUSTER_WF_MOP_FLAG_RELOC << 20))), _mm512_maskz_mov_epi32(ok, S1(0x51070000)) };
        const V2 b = { _mm512_maskz_or_epi32(mv | nr, _mm512_mask_mov_epi32(S1(WF_MOP_MOV_RR | (3u << 6)), nr, narrow_op(_mm512_srli_epi32(l.lo, 8))), SL(t, 8)), _mm512_setzero_si512() };
        rows16_2(ro.i, a, b);
        B->esc[i >> 4] = (uint16_t)(in & ~ok);
        put16(val, li.i, KEEP(ok, l, (_mm512_or_si512(t, _mm512_and_si512(l.lo, S1(0xffffff00)))), (_mm512_setzero_si512())));
    }
}
// x++, ++x and their opposites: two rows.
static uint8_t kt_step[64] __attribute__((aligned(64))), kt_cas[64] __attribute__((aligned(64)));
static __attribute__((noinline)) void k_step3(uint64_t* restrict val, const B3* restrict B, uint32_t n)
{
    const __m512i tl = _mm512_load_si512(kt_load), ts = _mm512_load_si512(kt_store), tk = _mm512_load_si512(kt_step);
    for (uint32_t i = 0; i < n; i += 16)
    {
        IN; const C16 cq = cols16(B->rec + i); IXC(ro, KC_row);
        const __m128i rc = _mm256_cvtepi16_epi8(KC_R);
        const __m512i k = TAB(tk, _mm512_cvtepu8_epi32(rc)); // 1: +, 2: behind the operand
        const __mmask16 inc = _mm512_test_epi32_mask(k, S1(1)), post = _mm512_test_epi32_mask(k, S1(2));
        Ix li; _mm256_store_si256((__m256i*)li.i, _mm256_maskz_mov_epi16(in, _mm256_mask_blend_epi16(post, KC_X, KC_L)));
        const V2 v = fetch16(val, li.i);
        const __m512i tyw = _mm512_srli_epi32(v.lo, 8);
        const __mmask16 p = PTR(v.lo), lv = _mm512_test_epi32_mask(v.lo, S1(0x10));
        const __m512i dst = _mm512_mask_mov_epi32(_mm512_and_si512(W16(KC_RT), S1(15)), post, W16(KC_RW)), fl = form_index(v.lo, p), stride = _mm512_mask_mov_epi32(S1(1), p, stride16(tyw, in & p));
        const __mmask16 aid = _mm512_testn_epi32_mask(tyw, S1(BUSTER_WF_TY_STRUCT)) & _mm512_test_epi32_mask(tyw, S1(BUSTER_WF_TY_SID_MASK));
        const __mmask16 ok = (__mmask16)((p & _mm512_testn_epi32_mask(tyw, S1(BUSTER_WF_TY_ARRAY | BUSTER_WF_TY_VOID)) & (__mmask16)~aid & _mm512_test_epi32_mask(stride, stride)) | _mm512_testn_epi32_mask(tyw, S1(~7u))) & (__mmask16)~_mm512_test_epi32_mask(v.lo, S1(0x20)) & (__mmask16)~(lv & _mm512_cmpeq_epi32_mask(_mm512_and_si512(v.lo, S1(0x4f)), dst));
        const __mmask16 w64 = p | _mm512_cmpeq_epi32_mask(_mm512_and_si512(tyw, S1(3)), S1(3)), nar = ok & (__mmask16)~p & _mm512_testn_epi32_mask(tyw, S1(2));
        const __m512i sz = _mm512_mask_mov_epi32(S1(2u << 6), w64, S1(3u << 6)), vr = REG(v.lo), wr = _mm512_mask_mov_epi32(vr, lv, _mm512_mask_mov_epi32(dst, post, S1(WF_REG_R11))), d8 = SL(dst, 8), w_8 = SL(wr, 8), w12 = SL(wr, 12);
        const V2 a = { _mm512_maskz_ternarylogic_epi32(ok & lv, _mm512_and_si512(TAB(tl, fl), BYTE0), d8, SL(vr, 12), 0xfe), _mm512_maskz_mov_epi32(ok & lv, v.hi) };
        const V2 b = { _mm512_maskz_or_epi32(ok & post, _mm512_or_si512(sz, S1(WF_MOP_MOV_RR)), _mm512_mask_mov_epi32(_mm512_or_si512(d8, SL(vr, 12)), lv, _mm512_or_si512(S1(WF_REG_R11 << 8), SL(dst, 12)))), _mm512_setzero_si512() };
        rows16_2(ro.i, a, b);
        Ix r2; for (int j = 0; j < 16; j += 1) r2.i[j] = (uint16_t)(ro.i[j] + 1);
        const V2 c = { _mm512_maskz_ternarylogic_epi32(ok, sz, _mm512_mask_mov_epi32(S1(WF_MOP_SUB_RI), inc, S1(WF_MOP_ADD_RI)), w_8, 0xfe), _mm512_maskz_mov_epi32(ok, stride) };
        const V2 d = { _mm512_maskz_ternarylogic_epi32(nar, narrow_op(tyw), w_8, w12, 0xfe), _mm512_setzero_si512() };
        const V2 e = { _mm512_maskz_ternarylogic_epi32(ok & lv, _mm512_and_si512(TAB(ts, fl), BYTE0), w_8, SL(vr, 12), 0xfe), _mm512_maskz_mov_epi32(ok & lv, v.hi) };
        rows16(r2.i, c, d, e, (V2){ _mm512_setzero_si512(), _mm512_setzero_si512() });
        B->esc[i >> 4] = (uint16_t)(in & ~ok);
        put16(val, li.i, KEEP(ok, v, (_mm512_or_si512(_mm512_and_si512(v.lo, S1(0xffffff00)), _mm512_mask_mov_epi32(wr, post | lv, dst))), (_mm512_setzero_si512())));
    }
}
// +=, -=, &=, |= and ^= between integers: two rows.
static __attribute__((noinline)) void k_cassign3(uint64_t* restrict val, const B3* restrict B, uint32_t n)
{
    const __m512i tl = _mm512_load_si512(kt_load), ts = _mm512_load_si512(kt_store), tk = _mm512_load_si512(kt_cas);
    for (uint32_t i = 0; i < n; i += 16)
    {
        IN; const C16 cq = cols16(B->rec + i); IXC(li, KC_L); IXC(xi, KC_X); IXC(ro, KC_row);
        const V2 l = fetch16(val, li.i), r = fetch16(val, xi.i); WAITS(l, in);
        const __m512i k = _mm512_and_si512(TAB(tk, W16(KC_R)), BYTE0), tyl = _mm512_srli_epi32(l.lo, 8), tyr = _mm512_srli_epi32(r.lo, 8), t = _mm512_and_si512(W16(KC_RT), S1(15));
        const __mmask16 lv = _mm512_test_epi32_mask(l.lo, S1(0x10)), l64 = _mm512_cmpeq_epi32_mask(_mm512_and_si512(tyl, S1(3)), S1(3)), r64 = _mm512_cmpeq_epi32_mask(_mm512_and_si512(tyr, S1(3)), S1(3)), sgn = _mm512_testn_epi32_mask(tyr, S1(4));
        const __mmask16 imm = _mm512_test_epi32_mask(r.lo, S1(0x20)) & ((__mmask16)~l64 | _mm512_cmpge_epi32_mask(r.hi, S1(0)));
        const __mmask16 ok = _mm512_test_epi32_mask(k, k) & _mm512_testn_epi32_mask(_mm512_or_si512(tyl, tyr), S1(~7u)) & (__mmask16)~(_mm512_test_epi32_mask(r.lo, S1(0x20)) & (__mmask16)~imm) & _mm512_cmpneq_epi32_mask(_mm512_and_si512(l.lo, S1(0x5f)), _mm512_or_si512(t, S1(0x10)));
        const __m512i fl = form_index(l.lo, 0), fr = form_index(r.lo, 0), cur = _mm512_mask_mov_epi32(REG(l.lo), lv, t), c8 = SL(cur, 8), sz = _mm512_mask_mov_epi32(S1(2u << 6), l64, S1(3u << 6));
        const __mmask16 var = ok & (__mmask16)~imm;
        const V2 a = { _mm512_maskz_ternarylogic_epi32(var, _mm512_and_si512(TAB(tl, fr), BYTE0), S1(WF_REG_R11 << 8), SL(REG(r.lo), 12), 0xfe), _mm512_maskz_mov_epi32(var, r.hi) };
        const V2 b = { _mm512_maskz_mov_epi32(var & l64 & (__mmask16)~r64 & sgn, S1(WF_MOP_MOVSXD_RR | (3u << 6) | (WF_REG_R11 * 0x1100u))), _mm512_setzero_si512() };
        rows16_2(ro.i, a, b);
        Ix r2; for (int j = 0; j < 16; j += 1) r2.i[j] = (uint16_t)(ro.i[j] + 1);
        const V2 c = { _mm512_maskz_ternarylogic_epi32(ok & lv, _mm512_and_si512(TAB(tl, fl), BYTE0), c8, SL(REG(l.lo), 12), 0xfe), _mm512_maskz_mov_epi32(ok & lv, l.hi) };
        const __m512i op = _mm512_mask_add_epi32(k, imm, k, S1(WF_MOP_ADD_RI - WF_MOP_ADD_RR));
        const V2 d = { _mm512_maskz_ternarylogic_epi32(ok, _mm512_or_si512(op, sz), c8, _mm512_maskz_mov_epi32((__mmask16)~imm, S1(WF_REG_R11 << 12)), 0xfe), _mm512_maskz_mov_epi32(ok & imm, r.hi) };
        const V2 e = { _mm512_maskz_ternarylogic_epi32(ok & _mm512_testn_epi32_mask(tyl, S1(2)), narrow_op(tyl), c8, SL(cur, 12), 0xfe), _mm512_setzero_si512() };
        const V2 f = { _mm512_maskz_ternarylogic_epi32(ok & lv, _mm512_and_si512(TAB(ts, fl), BYTE0), c8, SL(REG(l.lo), 12), 0xfe), _mm512_maskz_mov_epi32(ok & lv, l.hi) };
        rows16(r2.i, c, d, e, f);
        B->esc[i >> 4] = (uint16_t)(in & ~ok);
        put16(val, li.i, KEEP(ok, l, (_mm512_or_si512(_mm512_and_si512(l.lo, S1(0xffffff00)), cur)), (_mm512_setzero_si512())));
    }
}
// What takes a value into a jump or out of the function. if, while: jump if not. &&, ||: the left side's jump, and the right side's value goes on. return: into rax.
static __attribute__((noinline)) void k_cond3(uint64_t* restrict val, const B3* restrict B, uint32_t n, uint32_t c_land, uint32_t c_lor, uint32_t c_ret)
{
    const __m512i tl = _mm512_load_si512(kt_load);
    for (uint32_t i = 0; i < n; i += 16)
    {
        IN; const C16 cq = cols16(B->rec + i); IXC(li, KC_L); IXC(xi, KC_X); IXC(ro, KC_row);
        const __m128i rc = _mm256_cvtepi16_epi8(KC_R);
        const __mmask16 lor = _mm_cmpeq_epi8_mask(rc, _mm_set1_epi8((char)c_lor)), logic = (__mmask16)(in & (_mm_cmpeq_epi8_mask(rc, _mm_set1_epi8((char)c_land)) | lor)), ret = in & _mm_cmpeq_epi8_mask(rc, _mm_set1_epi8((char)c_ret));
        Ix vi; _mm256_store_si256((__m256i*)vi.i, _mm256_mask_mov_epi16(_mm256_load_si256((const __m256i*)xi.i), logic, _mm256_load_si256((const __m256i*)li.i)));
        const V2 v = fetch16(val, vi.i);
        const __mmask16 pr = PTR(v.lo), flags = _mm512_cmpeq_epi32_mask(_mm512_and_si512(v.lo, S1(0x70)), S1(0x60)), mem = _mm512_test_epi32_mask(v.lo, S1(0x30)) & (__mmask16)~flags, imm = mem & _mm512_test_epi32_mask(v.lo, S1(0x20));
        const __m512i tyw = _mm512_srli_epi32(v.lo, 8), fr = form_index(v.lo, pr), how = _mm512_maskz_cvtepu16_epi32(ret, _mm256_load_si256((const __m256i*)li.i));
        const __m512i own = _mm512_maskz_mov_epi32(logic, _mm512_and_si512(W16(KC_RW), S1(15))), reg = _mm512_mask_mov_epi32(_mm512_mask_mov_epi32(own, (__mmask16)~(mem | ret), REG(v.lo)), ret, S1(0)), r8_ = SL(reg, 8);
        const __m512i bad = _mm512_and_si512(v.lo, _mm512_mask_mov_epi32(S1(BUSTER_WF_FORM_CHECK & ~0x8800u), pr, S1(0)));
        const __mmask16 arr = pr & _mm512_test_epi32_mask(tyw, S1(BUSTER_WF_TY_ARRAY)), ok = (flags & (__mmask16)~ret) | (_mm512_testn_epi32_mask(bad, bad) & (__mmask16)~(arr & (__mmask16)~ret) & (__mmask16)~(imm & (__mmask16)~ret) & _mm512_cmpneq_epi32_mask(v.lo, S1(0)) & (__mmask16)~(ret & _mm512_test_epi32_mask(how, S1(64))));
        const __mmask16 ma = ok & (__mmask16)~flags & _mm512_cmpneq_epi32_mask(_mm512_and_si512(v.lo, S1(0x3f)), reg) & (mem | ret);
        __m512i op = _mm512_and_si512(TAB(tl, fr), BYTE0);
        op = _mm512_mask_mov_epi32(op, arr & _mm512_test_epi32_mask(v.lo, S1(0x10)), S1(WF_MOP_LEA_DISP | (3u << 6)));
        const V2 a = { _mm512_maskz_ternarylogic_epi32(ma, op, r8_, SL(_mm512_maskz_mov_epi32((__mmask16)~imm, REG(v.lo)), 12), 0xfe), _mm512_maskz_mov_epi32(ma, v.hi) };
        const __mmask16 w64 = pr | _mm512_cmpeq_epi32_mask(_mm512_and_si512(tyw, S1(3)), S1(3)), sgn = _mm512_testn_epi32_mask(tyw, S1(4)), test = ok & (__mmask16)~(flags | ret);
        const __mmask16 up = ok & ret & _mm512_test_epi32_mask(how, S1(8)) & (__mmask16)~w64 & (sgn | (__mmask16)~ma), down = ok & ret & _mm512_test_epi32_mask(how, S1(16)) & (__mmask16)~imm;
        __m512i o2 = _mm512_or_si512(_mm512_mask_mov_epi32(S1(WF_MOP_TEST_RR | (2u << 6)), w64, S1(WF_MOP_TEST_RR | (3u << 6))), _mm512_setzero_si512());
        o2 = _mm512_mask_mov_epi32(o2, up, _mm512_mask_mov_epi32(S1(WF_MOP_MOV_RR | (2u << 6)), sgn, S1(WF_MOP_MOVSXD_RR | (3u << 6))));
        o2 = _mm512_mask_mov_epi32(o2, down, narrow_op(how));
        const V2 b = { _mm512_maskz_ternarylogic_epi32(test | up | down, o2, r8_, SL(reg, 12), 0xfe), _mm512_setzero_si512() };
        const __m512i cc = _mm512_xor_si512(_mm512_mask_mov_epi32(S1(WF_CC_E ^ 1), flags, v.hi), _mm512_maskz_mov_epi32((__mmask16)~lor, S1(1)));
        const V2 c = { _mm512_maskz_or_epi32(ok & (__mmask16)~ret, S1(WF_MOP_JCC_REL32 | (2u << 6) | (BUSTER_WF_MOP_FLAG_BRANCH << 20)), SL(cc, 16)), _mm512_maskz_mov_epi32(ok & (__mmask16)~ret, S1(0x51070000)) };
        rows16(ro.i, a, b, c, (V2){ _mm512_setzero_si512(), _mm512_setzero_si512() });
        B->esc[i >> 4] = (uint16_t)(in & ~ok);
        if (logic != 0) { const V2 x = fetch16(val, xi.i); _mm256_store_si256((__m256i*)li.i, _mm256_maskz_mov_epi16(logic & ok, _mm256_load_si256((const __m256i*)li.i))); put16(val, li.i, x.lo, x.hi); }
    }
}
