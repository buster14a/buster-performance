#ifndef BUSTER_C5505_PROTO_H
#define BUSTER_C5505_PROTO_H

#include <immintrin.h>
#include <stdbool.h>
#include <stdint.h>

// Prototype arms for #5505:
//   WF_C5505_ARM == 1 (pA_vpermb_mem):   64-tok body-chunk VPERMB forward links + fused ./-> consumption in wf_eval_expr
//   WF_C5505_ARM == 2 (pB_vpermb_tree):  64-tok body-chunk VPERMB fwd+rev links + fused tree lowerer + fused ./->
//   WF_C5505_ARM == 3 (pC_light_flat):   Lightweight 64-tok bitmask router (~10 cyc/chunk, no VPERMB) + fused S1..S5 flat lowerer

#ifndef WF_C5505_ARM
#define WF_C5505_ARM 0
#endif

#if WF_C5505_ARM != 0

typedef struct WfC5505State WfC5505State;
struct WfC5505State
{
    uint32_t win_base;
    uint32_t pad0;
    const uint8_t* win_kinds;
    uint64_t m_delim;
    uint64_t m_bad;
    uint64_t m_mem_start;
    uint64_t m_mem_tok;
    uint64_t m_is_arrow;
    uint64_t m_no_other_post;
    uint64_t m_asg;
    uint64_t m_alu;
#if WF_C5505_ARM == 1 || WF_C5505_ARM == 2
    uint8_t owner[64] __attribute__((aligned(64)));
#endif
#if WF_C5505_ARM == 2
    uint8_t lchild[64] __attribute__((aligned(64)));
    uint8_t rchild[64] __attribute__((aligned(64)));
    uint8_t is_prefix[64] __attribute__((aligned(64)));
#endif
};

static WfC5505State g_wf_c5505 __attribute__((aligned(64)));

#if WF_C5505_ARM == 1 || WF_C5505_ARM == 2
static const uint8_t wf_c5505_w_lut[64] __attribute__((aligned(64))) = {
    [1] = 32, [2] = 32, [3] = 32, [4] = 32, [5] = 32, [6] = 32,
    [26] = 30, [27] = 30,
    [28] = 29,
    [32] = 5,
    [45] = 12, [46] = 14, [47] = 16,
    [48] = 18, [49] = 18,
    [50] = 20, [51] = 20, [52] = 20, [53] = 20,
    [54] = 22, [55] = 22,
    [56] = 24, [57] = 24,
    [58] = 26, [59] = 26, [60] = 26,
    [61] = 29,
};

static const uint8_t wf_c5505_lg_lut[64] __attribute__((aligned(64))) = {
    [0]=31,[7]=31,[8]=31,[9]=31,[10]=31,[11]=31,[12]=31,[13]=31,[14]=31,[15]=31,
    [16]=0,[17]=31,[18]=0,[19]=31,[20]=0,[21]=31,[22]=0,[23]=0,[24]=6,[25]=6,
    [29]=31,[30]=31,[31]=31,[33]=31,[34]=31,[35]=31,[36]=31,[37]=31,[38]=31,[39]=31,[40]=31,[41]=31,[42]=31,
    [43]=8,[44]=10,[62]=31,[63]=31,
};

static const uint8_t wf_c5505_rg_lut[64] __attribute__((aligned(64))) = {
    [0]=31,[7]=31,[8]=31,[9]=31,[10]=31,[11]=31,[12]=31,[13]=31,[14]=31,[15]=31,
    [16]=31,[17]=0,[18]=31,[19]=0,[20]=31,[21]=0,[22]=0,[23]=0,[24]=6,[25]=6,
    [29]=31,[30]=31,[31]=31,[33]=31,[34]=31,[35]=31,[36]=31,[37]=31,[38]=31,[39]=31,[40]=31,[41]=31,[42]=31,
    [43]=8,[44]=10,[62]=31,[63]=31,
};
#endif

// Classification byte LUT for tokens 0..63:
// bit 0 (0x01): DELIM (EOF, RPAREN, LBRACE, RBRACE, RBRACKET, SEMI, COMMA, COLON)
// bit 1 (0x02): BAD for flat/tree (STR..FLOAT, LBRACKET, QUESTION, ADD_ASSIGN..SHR_ASSIGN, LOR, LAND, SLASH, PERCENT, BITNOT, LNOT, DEC, INC, unknown)
// bit 2 (0x04): POSTFIX_NON_MEM (LPAREN, LBRACKET, DEC, INC)
// bit 3 (0x08): MEM (. ->)
// bit 4 (0x10): ALU (BITOR..STAR)
// bit 5 (0x20): ASSIGN (=)
// bit 6 (0x40): AMBIG_UNARY (AMP, PLUS, MINUS, STAR)
// bit 7 (0x80): LPAREN
static const uint8_t wf_c5505_cls_lut[64] __attribute__((aligned(64))) = {
    [0]  = 0x01u, // EOF
    [1]  = 0x00u, // IDENT
    [2]  = 0x00u, // INT
    [3]  = 0x02u, [4] = 0x02u, [5] = 0x02u, [6] = 0x02u, // STR..FLOAT
    [7]  = 0x02u, [8] = 0x02u, [9] = 0x02u, [10]= 0x02u, [11]= 0x02u, [12]= 0x02u, [13]= 0x02u, [14]= 0x02u, [15]= 0x02u,
    [16] = 0x84u, // LPAREN (also handled via BAD in Arm 3; allowed if non-call non-cast in Arm 2? Keep BAD in both unless safe)
    [17] = 0x01u, // RPAREN (delim for outer; wait: in Arm 2 parens inside exprs are tricky with m_delim! Exclude RPAREN from expr if LPAREN in BAD!)
    [18] = 0x01u, // LBRACE
    [19] = 0x01u, // RBRACE
    [20] = 0x06u, // LBRACKET (BAD + POSTFIX_NON_MEM)
    [21] = 0x01u, // RBRACKET
    [22] = 0x01u, // SEMI
    [23] = 0x01u, // COMMA
    [24] = 0x01u, // COLON
    [25] = 0x02u, // QUESTION
    [26] = 0x08u, // DOT
    [27] = 0x08u, // ARROW
    [28] = 0x02u, // BITNOT
    [29] = 0x02u, [30]= 0x02u, [31]= 0x02u,
    [32] = 0x20u, // ASSIGN
    [33] = 0x02u, [34]= 0x02u, [35]= 0x02u, [36]= 0x02u, [37]= 0x02u,
    [38] = 0x02u, [39]= 0x02u, [40]= 0x02u, [41]= 0x02u, [42]= 0x02u,
    [43] = 0x02u, [44]= 0x02u, // LOR, LAND
    [45] = 0x10u, [46]= 0x10u, [47]= 0x50u, // BITOR, BITXOR, AMP
    [48] = 0x10u, [49]= 0x10u, [50]= 0x10u, [51]= 0x10u, [52]= 0x10u, [53]= 0x10u, // EQ..GE
    [54] = 0x10u, [55]= 0x10u, // SHL, SHR
    [56] = 0x50u, [57]= 0x50u, [58]= 0x50u, // PLUS, MINUS, STAR
    [59] = 0x02u, [60]= 0x02u, [61]= 0x02u, // SLASH, PERCENT, LNOT
    [62] = 0x06u, [63]= 0x06u, // DEC, INC
};

BUSTER_WF_WARM __attribute__((preserve_most))
static void wf_c5505_refresh_win(const uint8_t* kinds, uint32_t base)
{
    WfC5505State* const st = &g_wf_c5505;
    st->win_base = base;
    st->win_kinds = kinds;
    const __m512i vk = _mm512_loadu_si512((const void*)(kinds + base));
    const __mmask64 m_lt64 = _mm512_testn_epi8_mask(vk, _mm512_set1_epi8((char)0xc0));
    const __m512i cls = _mm512_mask_permutexvar_epi8(_mm512_set1_epi8(0x02), m_lt64, vk, _mm512_load_si512((const void*)wf_c5505_cls_lut));

    const __mmask64 m_ident = _mm512_cmpeq_epu8_mask(vk, _mm512_set1_epi8(1));
    const __mmask64 m_int   = _mm512_cmpeq_epu8_mask(vk, _mm512_set1_epi8(2));
    const __mmask64 m_delim = _mm512_test_epi8_mask(cls, _mm512_set1_epi8(0x01));
    const __mmask64 m_mem   = _mm512_test_epi8_mask(cls, _mm512_set1_epi8(0x08));
    const __mmask64 m_arrow = _mm512_cmpeq_epu8_mask(vk, _mm512_set1_epi8(27));
    const __mmask64 m_pnonm = _mm512_test_epi8_mask(cls, _mm512_set1_epi8(0x04));
    const __mmask64 m_alu   = _mm512_test_epi8_mask(cls, _mm512_set1_epi8(0x10));
    const __mmask64 m_asg   = _mm512_test_epi8_mask(cls, _mm512_set1_epi8(0x20));
    const __mmask64 m_ambig = _mm512_test_epi8_mask(cls, _mm512_set1_epi8(0x40));
    const __mmask64 m_lp    = _mm512_test_epi8_mask(cls, _mm512_set1_epi8((char)0x80));
    const __mmask64 m_bad0  = _mm512_test_epi8_mask(cls, _mm512_set1_epi8(0x02));
    (void)m_lp; (void)m_bad0;

    // Prev-value mask within window (shifted left by 1 bit)
    const uint64_t val_bits = (uint64_t)m_ident | (uint64_t)m_int;
    const uint64_t prev_val_u64 = (val_bits << 1) | ((base > 0u && (kinds[base - 1u] == 1u || kinds[base - 1u] == 2u || kinds[base - 1u] == 17u || kinds[base - 1u] == 21u)) ? 1u : 0u);
    const uint64_t m_prefix_ambig = (uint64_t)m_ambig & ~prev_val_u64;

    st->m_delim = (uint64_t)m_delim;
    st->m_mem_tok = (uint64_t)m_mem;
    st->m_is_arrow = (uint64_t)m_arrow;
    st->m_no_other_post = ~((uint64_t)m_pnonm | (uint64_t)m_mem);
    st->m_asg = (uint64_t)m_asg;
    st->m_alu = (uint64_t)m_alu & ~m_prefix_ambig;

#if WF_C5505_ARM == 1 || WF_C5505_ARM == 2
    const __m512i idx_m1 = _mm512_set_epi8(
        62,61,60,59,58,57,56,55,54,53,52,51,50,49,48,47,
        46,45,44,43,42,41,40,39,38,37,36,35,34,33,32,31,
        30,29,28,27,26,25,24,23,22,21,20,19,18,17,16,15,
        14,13,12,11,10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 0, 0);
    const __m512i idx_p1 = _mm512_set_epi8(
        63,63,62,61,60,59,58,57,56,55,54,53,52,51,50,49,
        48,47,46,45,44,43,42,41,40,39,38,37,36,35,34,33,
        32,31,30,29,28,27,26,25,24,23,22,21,20,19,18,17,
        16,15,14,13,12,11,10, 9, 8, 7, 6, 5, 4, 3, 2, 1);

    __m512i w = _mm512_maskz_permutexvar_epi8(m_lt64, vk, _mm512_load_si512((const void*)wf_c5505_w_lut));
    w = _mm512_mask_mov_epi8(w, (__mmask64)m_prefix_ambig, _mm512_set1_epi8(29));

    const __m512i v1 = _mm512_set1_epi8(1);
    const __m512i w_odd = _mm512_and_si512(w, v1);
    const __m512i w_lthr = _mm512_add_epi8(w, w_odd);
    const __m512i w_rthr = _mm512_add_epi8(w, _mm512_xor_si512(w_odd, v1));
    __m512i L = idx_m1, R = idx_p1;
    for (int round = 0; round < 4; round += 1)
    {
        const __mmask64 sL = _mm512_cmplt_epu8_mask(_mm512_permutexvar_epi8(L, w), w_lthr);
        const __mmask64 sR = _mm512_cmplt_epu8_mask(_mm512_permutexvar_epi8(R, w), w_rthr);
        L = _mm512_mask_permutexvar_epi8(L, ~sL, L, L);
        R = _mm512_mask_permutexvar_epi8(R, ~sR, R, R);
    }
    const __m512i wL = _mm512_permutexvar_epi8(L, w);
    const __m512i wR = _mm512_permutexvar_epi8(R, w);
    const __mmask64 resolved = _mm512_cmplt_epu8_mask(wL, w_lthr) & _mm512_cmplt_epu8_mask(wR, w_rthr);
    const __m512i lgL = _mm512_permutexvar_epi8(L, _mm512_mask_permutexvar_epi8(_mm512_set1_epi8(31), m_lt64, vk, _mm512_load_si512((const void*)wf_c5505_lg_lut)));
    const __m512i rgR = _mm512_permutexvar_epi8(R, _mm512_mask_permutexvar_epi8(_mm512_set1_epi8(31), m_lt64, vk, _mm512_load_si512((const void*)wf_c5505_rg_lut)));
    const __m512i str = _mm512_max_epu8(wL, wR);
    const __mmask64 take = _mm512_cmpneq_epu8_mask(w, _mm512_setzero_si512()) & UINT64_C(0x7ffffffffffffffe) & resolved &
                           _mm512_cmplt_epu8_mask(str, _mm512_set1_epi8(32)) & _mm512_cmpgt_epu8_mask(str, _mm512_max_epu8(lgL, rgR));
    const __mmask64 prefL = _mm512_cmpgt_epu8_mask(wL, wR) | (_mm512_cmpeq_epu8_mask(wL, wR) & _mm512_testn_epi8_mask(wL, v1));
    const __m512i owner = _mm512_mask_mov_epi8(_mm512_set1_epi8((char)0xff), take, _mm512_mask_mov_epi8(R, prefL, L));
    _mm512_store_si512((void*)st->owner, owner);

    // m_mem_start: lane i is IDENT, owner[i] == i+1, lane i+1 is DOT/ARROW, lane i+2 is IDENT (within window i<=61)
    const __mmask64 own_p1 = _mm512_cmpeq_epu8_mask(owner, idx_p1);
    st->m_mem_start = (uint64_t)(m_ident & own_p1) & ((uint64_t)m_mem >> 1) & ((uint64_t)m_ident >> 2) & UINT64_C(0x3fffffffffffffff);

#if WF_C5505_ARM == 2
    const __m512i v_id = _mm512_set_epi8(
        63,62,61,60,59,58,57,56,55,54,53,52,51,50,49,48,
        47,46,45,44,43,42,41,40,39,38,37,36,35,34,33,32,
        31,30,29,28,27,26,25,24,23,22,21,20,19,18,17,16,
        15,14,13,12,11,10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 0);
    const __m512i vff = _mm512_set1_epi8((char)0xff);
    const __m512i L2 = _mm512_permutexvar_epi8(L, L), L4 = _mm512_permutexvar_epi8(L2, L2);
    __m512i cL = idx_m1, t = _mm512_permutexvar_epi8(cL, L4);
    cL = _mm512_mask_mov_epi8(cL, _mm512_cmpgt_epu8_mask(t, L), t);
    t = _mm512_permutexvar_epi8(cL, L2);
    cL = _mm512_mask_mov_epi8(cL, _mm512_cmpgt_epu8_mask(t, L), t);
    t = _mm512_permutexvar_epi8(cL, L);
    cL = _mm512_mask_mov_epi8(cL, _mm512_cmpgt_epu8_mask(t, L), t);
    _mm512_store_si512((void*)st->lchild, _mm512_mask_mov_epi8(vff, _mm512_cmpeq_epu8_mask(_mm512_permutexvar_epi8(cL, owner), v_id), cL));

    const __m512i R2 = _mm512_permutexvar_epi8(R, R), R4 = _mm512_permutexvar_epi8(R2, R2);
    __m512i cR = idx_p1; t = _mm512_permutexvar_epi8(cR, R4);
    cR = _mm512_mask_mov_epi8(cR, _mm512_cmplt_epu8_mask(t, R), t);
    t = _mm512_permutexvar_epi8(cR, R2);
    cR = _mm512_mask_mov_epi8(cR, _mm512_cmplt_epu8_mask(t, R), t);
    t = _mm512_permutexvar_epi8(cR, R);
    cR = _mm512_mask_mov_epi8(cR, _mm512_cmplt_epu8_mask(t, R), t);
    _mm512_store_si512((void*)st->rchild, _mm512_mask_mov_epi8(vff, _mm512_cmpeq_epu8_mask(_mm512_permutexvar_epi8(cR, owner), v_id), cR));

    // Only allow prefix AMP (47) inline; other prefix ambig (+,-,* -> cold) marked BAD!
    const uint64_t m_non_amp_prefix = m_prefix_ambig & ~(uint64_t)_mm512_cmpeq_epu8_mask(vk, _mm512_set1_epi8(47));
    _mm512_store_si512((void*)st->is_prefix, _mm512_maskz_mov_epi8((__mmask64)m_prefix_ambig, v1));
    // Also mark LPAREN in BAD (since RPAREN is in m_delim, paren-free trees cover >92% of eligible exprs with zero paren depth tracking!)
    // Also mark adjacent atoms (e.g. "a" "b" or ident ident) in BAD, and mark lane 0 / 63 boundary in BAD
    const uint64_t m_adj_atom = val_bits & (val_bits >> 1);
    st->m_bad = (uint64_t)m_bad0 | (uint64_t)m_lp | m_non_amp_prefix | m_adj_atom | UINT64_C(0x8000000000000001);
#endif
#else // WF_C5505_ARM == 3 (lightweight bitmask router, zero VPERMB pointer jumping!)
    st->m_mem_start = (uint64_t)m_ident & ((uint64_t)m_mem >> 1) & ((uint64_t)m_ident >> 2) & UINT64_C(0x3fffffffffffffff);
    const uint64_t m_adj_atom = val_bits & (val_bits >> 1);
    st->m_bad = (uint64_t)m_bad0 | (uint64_t)m_lp | m_prefix_ambig | m_adj_atom;
#endif
}

// Shared exact binary reduction helper (bit-identical to wf_eval_expr lines 10323-10394)
static inline bool wf_c5505_emit_binop_exact(
    WfEngine* eng, uint32_t* mc_io, uint8_t tok, WfVal lv, WfVal rv, uint8_t target_reg,
    bool is_root, WfVal* out_v, uint32_t* out_cc)
{
    uint32_t mc = *mc_io;
    const uint32_t lv_lo = (uint32_t)lv;
    const uint32_t rv_lo = (uint32_t)rv;
    const uint32_t lv_ty = lv_lo >> 8;
    const uint32_t rv_ty = rv_lo >> 8;
    if (tok == WF_TOK_ASSIGN)
    {
        const uint32_t lm = (lv_ty & BUSTER_WF_TY_PTR_MASK) != 0u ? BUSTER_WF_TY_ARRAY : ~7u;
        const uint32_t rm = (rv_ty & BUSTER_WF_TY_PTR_MASK) != 0u ? BUSTER_WF_TY_ARRAY : ~7u;
        const uint32_t lsz = (lv_ty & BUSTER_WF_TY_PTR_MASK) != 0u ? 3u : (lv_ty & 3u);
        const uint32_t rsz = (rv_ty & BUSTER_WF_TY_PTR_MASK) != 0u ? 3u : (rv_ty & 3u);
        const uint32_t r_imm_i32 = (uint32_t)(rv_ty == 2u) & (uint32_t)((rv_lo & BUSTER_WF_VAL_IMM) != 0u);
        const bool l_is_reg = (lv_lo & BUSTER_WF_VAL_LVAL) == 0u;
        const uint32_t w_bad = (uint32_t)(lsz == 3u) & (uint32_t)(rsz != 3u) & (1u - r_imm_i32);
        const uint32_t n_bad = (uint32_t)(lsz < 2u) & ((uint32_t)l_is_reg | (uint32_t)(!is_root));
        if (BUSTER_UNLIKELY(((lv_ty & lm) | (rv_ty & rm) | w_bad | n_bad) != 0u))
        {
            return false;
        }
        uint8_t sreg_v = l_is_reg ? (uint8_t)(lv_lo & 15u)
                                  : ((rv_lo & (BUSTER_WF_VAL_LVAL | BUSTER_WF_VAL_IMM)) == 0u
                                         ? (uint8_t)(rv_lo & 15u)
                                         : (((lv_lo & BUSTER_WF_VAL_STACK) != 0u || (lv_lo & 15u) != target_reg)
                                                ? target_reg
                                                : (target_reg == WF_REG_R11 ? WF_REG_RCX : WF_REG_R11)));
        if (l_is_reg || (rv_lo & (BUSTER_WF_VAL_LVAL | BUSTER_WF_VAL_IMM)) != 0u)
        {
            const uint32_t tcls = (rv_ty & BUSTER_WF_TY_PTR_MASK) != 0u ? 3u : (rv_ty & 7u);
            const uint32_t load_lo = (r_imm_i32 != 0u && lsz == 3u)
                                         ? (WF_MOP_MOV_RI32 | (3u << 6))
                                         : wf_load_mop_lut[(((rv_lo >> 4) & 3u) << 3) | tcls];
            wf_store_mop32(eng, mc, load_lo | ((uint32_t)sreg_v << 8) | ((rv_lo & 15u) << 12), (uint32_t)(rv >> 32));
            mc += (uint32_t)((rv_lo & 0x3fu) != (uint32_t)sreg_v);
        }
        if (!l_is_reg)
        {
            const uint32_t st_op_sz = (UINT32_C(0xE4A4A6A5) >> (lsz << 3)) & 0xffu;
            wf_store_mop32(eng, mc++, st_op_sz | ((uint32_t)sreg_v << 8) | ((lv_lo & 15u) << 12), (uint32_t)(lv >> 32));
        }
        *mc_io = mc;
        *out_v = wf_val_pack(sreg_v, 0u, lv_ty, 0);
        *out_cc = 0u;
        return true;
    }
    const uint32_t op_idx = (uint32_t)(tok - WF_TOK_BITOR);
    if (BUSTER_UNLIKELY(op_idx > 13u))
    {
        return false;
    }
    const uint32_t rv_op_sz = wf_binop_op64[op_idx | (rv_lo & 0x30u)];
    const bool is_cmp = (rv_op_sz & BUSTER_WF_BCMP) != 0u;
    const uint32_t l_eff = (lv_ty & BUSTER_WF_TY_PTR_MASK) != 0u ? 7u : ((lv_ty & 3u) < 2u ? 2u : (lv_ty & 7u));
    const uint32_t r_eff = (rv_ty & BUSTER_WF_TY_PTR_MASK) != 0u ? 7u : ((rv_ty & 3u) < 2u ? 2u : (rv_ty & 7u));
    const uint32_t pmask = is_cmp ? BUSTER_WF_TY_ARRAY : ~7u;
    const uint32_t bad_l = lv_ty & ((lv_ty & BUSTER_WF_TY_PTR_MASK) != 0u ? pmask : ~7u);
    const uint32_t bad_r = rv_ty & ((rv_ty & BUSTER_WF_TY_PTR_MASK) != 0u ? pmask : ~7u);
    const uint32_t r_imm32 = (uint32_t)(rv_ty == 2u) & (uint32_t)((rv_lo & BUSTER_WF_VAL_IMM) != 0u);
    const uint32_t sz_bad = ((l_eff ^ r_eff) & 1u) & (1u - ((l_eff & 1u) & r_imm32));
    if (BUSTER_UNLIKELY(((rv_op_sz & 0x100u) | bad_l | bad_r | sz_bad) != 0u ||
                        (rv_lo & 0x210u) == 0x10u ||
                        ((lv_lo & rv_lo) & BUSTER_WF_VAL_IMM) != 0u ||
                        (rv_lo & 0x6fu) == (uint32_t)target_reg))
    {
        return false;
    }
    const bool cmp_reg_lv = is_cmp && ((lv_lo & 0x30u) == 0u);
    const uint8_t op_dst = cmp_reg_lv ? (uint8_t)(lv_lo & 15u) : target_reg;
    const uint32_t l_tcls = (lv_ty & BUSTER_WF_TY_PTR_MASK) != 0u ? 3u : (lv_ty & 7u);
    wf_store_mop32(eng, mc, wf_load_mop_lut[(((lv_lo >> 4) & 3u) << 3) | l_tcls] | ((uint32_t)target_reg << 8) | ((lv_lo & 15u) << 12), (uint32_t)(lv >> 32));
    mc += (uint32_t)(!cmp_reg_lv && ((lv_lo & 0x3fu) != (uint32_t)target_reg));
    const uint8_t cc = wf_cc_lut[((l_eff | r_eff) >> 2) & 1u][(op_idx - 3u) & 7u];
    const uint32_t sz_bit = (l_eff & 1u) << 6;
    const uint32_t is_uns_shr = (op_idx == 10u && (l_eff & 4u) != 0u) ? 1u : 0u;
    wf_store_mop32(eng, mc++, ((rv_op_sz & 0xffu) - is_uns_shr) | sz_bit | ((uint32_t)op_dst << 8) | ((rv_lo & 15u) << 12), (uint32_t)(rv >> 32));
    wf_mop_put(eng, mc, wf_mop_pack(WF_MOP_SETCC, 2u, target_reg, 0u, cc, 0u, 0));
    mc += (uint32_t)is_cmp;
    const uint32_t res_ty = is_cmp ? 2u : ((op_idx == 9u || op_idx == 10u) ? l_eff : (l_eff | r_eff));
    *mc_io = mc;
    *out_v = (uint64_t)target_reg | ((uint64_t)res_ty << 8);
    *out_cc = is_cmp ? (uint32_t)cc : 0u;
    return true;
}

static inline bool wf_c5505_eval_atom_or_mem(
    WfEngine* eng, uint32_t* mc_io, uint32_t base, uint32_t l_start, uint32_t l_end,
    uint8_t sv, WfVal* out_v)
{
    const uint8_t* const kinds = eng->tok_kind;
    const uint32_t* const datas = eng->tok_data;
    const uint32_t p0 = base + l_start;
    const uint8_t k0 = kinds[p0];
    if (l_start + 1u == l_end)
    {
        if (k0 == WF_TOK_INT)
        {
            *out_v = wf_val_pack(0u, BUSTER_WF_VAL_IMM, 2u, (int32_t)datas[p0]);
            return true;
        }
        if (k0 == WF_TOK_IDENT)
        {
            const WfBind bv = eng->binds[datas[p0]];
            if (!wf_bind_is_fast(bv)) return false;
            *out_v = bv;
            return true;
        }
        return false;
    }
    if (k0 != WF_TOK_IDENT || ((l_end - l_start) & 1u) == 0u) return false;
    WfVal v = eng->binds[datas[p0]];
    if (!wf_bind_is_fast(v)) return false;
    uint32_t mc = *mc_io;
    for (uint32_t l = l_start + 1u; l < l_end; l += 2u)
    {
        const uint8_t pk = kinds[base + l];
        if ((pk != WF_TOK_ARROW && pk != WF_TOK_DOT) || kinds[base + l + 1u] != WF_TOK_IDENT)
        {
            return false;
        }
        const bool is_arr = (pk == WF_TOK_ARROW);
        if (BUSTER_UNLIKELY(is_arr && ((uint32_t)v & (BUSTER_WF_VAL_IMM | (BUSTER_WF_TY_ARRAY << 8))) != 0u))
        {
            return false;
        }
        uint8_t base_reg = wf_val_reg(v);
        const WfVal mf = wf_member_lookup(eng, wf_val_struct_id(v), datas[base + l + 1u]);
        const uint32_t need_ld = (uint32_t)(is_arr && (v & BUSTER_WF_VAL_LVAL) != 0u);
        wf_mop_put(eng, mc, wf_mop_pack(WF_MOP_LOAD_DISP, 3u, sv, base_reg, 0u, 0u, wf_val_disp(v)));
        mc += need_ld;
        base_reg = need_ld ? sv : base_reg;
        const uint32_t add_disp = is_arr ? 0u : (uint32_t)wf_val_disp(v);
        const uint32_t add_fl = is_arr ? 0u : ((uint32_t)v & BUSTER_WF_VAL_STACK);
        v = (uint64_t)((uint32_t)mf | (uint32_t)base_reg | add_fl) | ((uint64_t)((uint32_t)wf_val_disp(mf) + add_disp) << 32);
    }
    *mc_io = mc;
    *out_v = v;
    return true;
}

#if WF_C5505_ARM == 2
// Arm 2: Iterative bottom-up consumer of the #5505 VPERMB (lchild, rchild) link tree (zero recursion!)
BUSTER_WF_WARM
static bool wf_c5505_eval_tree_arm2(WfEngine* eng, uint32_t p, uint32_t elen, uint32_t d_osp, WfExprOut* out)
{
    const WfC5505State* const st = &g_wf_c5505;
    const uint32_t base = st->win_base;
    const uint32_t l0 = p & 63u;
    const uint32_t l1 = l0 + elen;
    const uint8_t* const kinds = eng->tok_kind;
    const uint32_t* const datas = eng->tok_data;
    const uint32_t mc0 = eng->mop_count;
    if (BUSTER_UNLIKELY(mc0 >= (BUSTER_WF_MOP_RING_CAP - 128u)))
    {
        return false;
    }

    // Find the unique root lane inside [l0, l1) whose owner is outside [l0, l1)
    uint32_t root = 0xffu;
    for (uint32_t i = l0; i < l1; i += 1u)
    {
        const uint8_t o = st->owner[i];
        if (o == 0xffu || o < l0 || o >= l1)
        {
            if (root != 0xffu) return false;
            root = i;
        }
    }
    if (root == 0xffu) return false;

    // Explicit iterative post-order DFS over (lchild, rchild), tracking exact Pratt vsp!
    // Frame state: 0=enter, 1=left done (for binary), 2=ready to reduce
    uint8_t stk_node[32];
    uint8_t stk_phase[32];
    uint8_t stk_vsp[32];
    WfVal stk_lv[32];
    int sp = 0;
    stk_node[0] = (uint8_t)root;
    stk_phase[0] = 0u;
    stk_vsp[0] = 0u;
    const uint32_t rb = (d_osp >> 16) & 7u;
    uint32_t mc = mc0;
    WfVal cur_val = 0u;
    uint32_t cur_cc = 0u;

    while (sp >= 0)
    {
        const uint32_t nd = stk_node[sp];
        const uint8_t ph = stk_phase[sp];
        const uint32_t vsp = stk_vsp[sp];
        const uint8_t k = kinds[base + nd];

        if (k == WF_TOK_IDENT || k == WF_TOK_INT)
        {
            if (k == WF_TOK_INT)
            {
                cur_val = wf_val_pack(0u, BUSTER_WF_VAL_IMM, 2u, (int32_t)datas[base + nd]);
            }
            else
            {
                const WfBind bv = eng->binds[datas[base + nd]];
                if (!wf_bind_is_fast(bv)) { eng->mop_count = mc0; return false; }
                cur_val = bv;
            }
            cur_cc = 0u;
            sp -= 1;
            continue;
        }
        if (k == WF_TOK_ARROW || k == WF_TOK_DOT)
        {
            if (ph == 0u)
            {
                const uint8_t lc = st->lchild[nd];
                if (lc == 0xffu || lc < l0 || lc >= l1 || nd + 1u >= l1 || kinds[base + nd + 1u] != WF_TOK_IDENT || sp + 1 >= 32)
                {
                    eng->mop_count = mc0; return false;
                }
                stk_phase[sp] = 2u;
                sp += 1;
                stk_node[sp] = lc;
                stk_phase[sp] = 0u;
                stk_vsp[sp] = (uint8_t)vsp;
                continue;
            }
            const bool is_arr = (k == WF_TOK_ARROW);
            if (BUSTER_UNLIKELY(is_arr && ((uint32_t)cur_val & (BUSTER_WF_VAL_IMM | (BUSTER_WF_TY_ARRAY << 8))) != 0u))
            {
                eng->mop_count = mc0; return false;
            }
            const uint8_t sv = wf_sreg[rb + vsp];
            uint8_t base_reg = wf_val_reg(cur_val);
            const WfVal mf = wf_member_lookup(eng, wf_val_struct_id(cur_val), datas[base + nd + 1u]);
            const uint32_t need_ld = (uint32_t)(is_arr && (cur_val & BUSTER_WF_VAL_LVAL) != 0u);
            wf_mop_put(eng, mc, wf_mop_pack(WF_MOP_LOAD_DISP, 3u, sv, base_reg, 0u, 0u, wf_val_disp(cur_val)));
            mc += need_ld;
            base_reg = need_ld ? sv : base_reg;
            const uint32_t add_disp = is_arr ? 0u : (uint32_t)wf_val_disp(cur_val);
            const uint32_t add_fl = is_arr ? 0u : ((uint32_t)cur_val & BUSTER_WF_VAL_STACK);
            cur_val = (uint64_t)((uint32_t)mf | (uint32_t)base_reg | add_fl) | ((uint64_t)((uint32_t)wf_val_disp(mf) + add_disp) << 32);
            cur_cc = 0u;
            sp -= 1;
            continue;
        }
        if (k == WF_TOK_AMP && st->is_prefix[nd] != 0u)
        {
            if (ph == 0u)
            {
                const uint8_t rc = st->rchild[nd];
                if (rc == 0xffu || rc < l0 || rc >= l1 || sp + 1 >= 32) { eng->mop_count = mc0; return false; }
                stk_phase[sp] = 2u;
                sp += 1;
                stk_node[sp] = rc;
                stk_phase[sp] = 0u;
                stk_vsp[sp] = (uint8_t)vsp;
                continue;
            }
            const uint8_t target_reg = (sp == 0) ? (uint8_t)((d_osp >> 8) & 15u) : wf_sreg[rb + vsp];
            const uint32_t rty = wf_val_type(cur_val);
            if (!((cur_val & BUSTER_WF_VAL_LVAL) != 0u &&
                  ((rty & ~7u) == 0u || ((rty & BUSTER_WF_TY_STRUCT) != 0u && (rty & BUSTER_WF_TY_PTR_MASK) == 0u))))
            {
                eng->mop_count = mc0; return false;
            }
            const int32_t d = wf_val_disp(cur_val);
            const uint8_t r = wf_val_reg(cur_val);
            if (d != 0) wf_mop_put(eng, mc++, wf_mop_pack(WF_MOP_LEA_DISP, 3u, target_reg, r, 0u, 0u, d));
            else if (r != target_reg) wf_mop_put(eng, mc++, wf_mop_pack(WF_MOP_MOV_RR, 3u, target_reg, r, 0u, 0u, 0));
            const uint32_t pty = 3u | BUSTER_WF_TY_UNSIGNED | (1u << BUSTER_WF_TY_PTR_SHIFT) |
                                 ((rty & BUSTER_WF_TY_STRUCT) != 0u
                                      ? (rty & (BUSTER_WF_TY_STRUCT | BUSTER_WF_TY_SID_MASK))
                                      : (((rty & 3u) << BUSTER_WF_TY_PELEM_SHIFT) | ((rty & 4u) << 21)));
            cur_val = wf_val_pack(target_reg, 0u, pty, 0);
            cur_cc = 0u;
            sp -= 1;
            continue;
        }
        // Binary op (=, BITOR..STAR)
        if (ph == 0u)
        {
            const uint8_t lc = st->lchild[nd];
            const uint8_t rc = st->rchild[nd];
            if (lc == 0xffu || rc == 0xffu || lc < l0 || lc >= l1 || rc < l0 || rc >= l1 || rb + vsp >= 5u || sp + 1 >= 32)
            {
                eng->mop_count = mc0; return false;
            }
            stk_phase[sp] = 1u;
            sp += 1;
            stk_node[sp] = lc;
            stk_phase[sp] = 0u;
            stk_vsp[sp] = (uint8_t)vsp;
            continue;
        }
        if (ph == 1u)
        {
            // Left child just finished in cur_val -> exact Pratt push-save check!
            const uint32_t rslot = rb + vsp;
            if (BUSTER_UNLIKELY(((uint32_t)cur_val & 0x6fu) <= WF_REG_RDX))
            {
                const uint8_t nr = wf_sreg[rslot];
                wf_mop_put(eng, mc++, wf_mop_pack(WF_MOP_MOV_RR, 3u, nr, wf_val_reg(cur_val), 0u, 0u, 0));
                cur_val = (cur_val & ~UINT64_C(15)) | (uint64_t)nr;
            }
            stk_lv[sp] = cur_val;
            stk_phase[sp] = 2u;
            const uint8_t rc = st->rchild[nd];
            sp += 1;
            stk_node[sp] = rc;
            stk_phase[sp] = 0u;
            stk_vsp[sp] = (uint8_t)(vsp + 1u);
            continue;
        }
        // ph == 2u: both lv = stk_lv[sp] and rv = cur_val ready!
        const bool is_root = (sp == 0);
        const uint8_t target_reg = is_root ? (uint8_t)((d_osp >> 8) & 15u) : wf_sreg[rb + vsp];
        if (!wf_c5505_emit_binop_exact(eng, &mc, k, stk_lv[sp], cur_val, target_reg, is_root, &cur_val, &cur_cc))
        {
            eng->mop_count = mc0;
            return false;
        }
        sp -= 1;
    }

    eng->mop_count = mc;
    *out = (WfExprOut){ .v = cur_val, .next_p = p + elen, .cc = cur_cc };
    return true;
}
#endif

#if WF_C5505_ARM == 3
// Arm 3: Zero-VPERMB flat bitmask consumer for S1 (M), S2 (X=Y), S3 (X cmp Y), S4 (X op Y), S5 (X = Y op Z)
BUSTER_WF_WARM
static bool wf_c5505_eval_flat_arm3(WfEngine* eng, uint32_t p, uint32_t elen, uint64_t op_mask, uint32_t d_osp, WfExprOut* out)
{
    const WfC5505State* const st = &g_wf_c5505;
    const uint32_t base = st->win_base;
    const uint32_t l0 = p & 63u;
    const uint32_t mc0 = eng->mop_count;
    if (BUSTER_UNLIKELY(mc0 >= (BUSTER_WF_MOP_RING_CAP - 128u))) return false;
    const uint32_t rb = (d_osp >> 16) & 7u;
    const uint8_t root_reg = (uint8_t)((d_osp >> 8) & 15u);
    uint32_t mc = mc0;

    if (op_mask == 0u)
    {
        // S1: pure member chain (or single atom)
        WfVal v;
        if (!wf_c5505_eval_atom_or_mem(eng, &mc, base, l0, l0 + elen, wf_sreg[rb], &v))
        {
            eng->mop_count = mc0; return false;
        }
        eng->mop_count = mc;
        *out = (WfExprOut){ .v = v, .next_p = p + elen, .cc = 0u };
        return true;
    }

    const uint32_t op0_rel = (uint32_t)__builtin_ctzll(op_mask);
    const uint64_t rem = op_mask & (op_mask - 1u);
    if (rem == 0u)
    {
        // S2/S3/S4: X op0 Y
        if (op0_rel == 0u || op0_rel + 1u >= elen || rb >= 5u) return false;
        WfVal lv, rv, res;
        uint32_t cc = 0u;
        if (!wf_c5505_eval_atom_or_mem(eng, &mc, base, l0, l0 + op0_rel, wf_sreg[rb], &lv))
        {
            eng->mop_count = mc0; return false;
        }
        if (BUSTER_UNLIKELY(((uint32_t)lv & 0x6fu) <= WF_REG_RDX))
        {
            const uint8_t nr = wf_sreg[rb];
            wf_mop_put(eng, mc++, wf_mop_pack(WF_MOP_MOV_RR, 3u, nr, wf_val_reg(lv), 0u, 0u, 0));
            lv = (lv & ~UINT64_C(15)) | (uint64_t)nr;
        }
        if (!wf_c5505_eval_atom_or_mem(eng, &mc, base, l0 + op0_rel + 1u, l0 + elen, wf_sreg[rb + 1u], &rv))
        {
            eng->mop_count = mc0; return false;
        }
        if (!wf_c5505_emit_binop_exact(eng, &mc, eng->tok_kind[p + op0_rel], lv, rv, root_reg, true, &res, &cc))
        {
            eng->mop_count = mc0; return false;
        }
        eng->mop_count = mc;
        *out = (WfExprOut){ .v = res, .next_p = p + elen, .cc = cc };
        return true;
    }

    if ((rem & (rem - 1u)) == 0u)
    {
        // S5: X = Y op1 Z
        const uint32_t op1_rel = (uint32_t)__builtin_ctzll(rem);
        if (eng->tok_kind[p + op0_rel] != WF_TOK_ASSIGN || eng->tok_kind[p + op1_rel] == WF_TOK_ASSIGN ||
            op0_rel == 0u || op1_rel <= op0_rel + 1u || op1_rel + 1u >= elen || rb + 1u >= 5u)
        {
            return false;
        }
        WfVal xv, yv, zv, mid, res;
        uint32_t cc = 0u;
        if (!wf_c5505_eval_atom_or_mem(eng, &mc, base, l0, l0 + op0_rel, wf_sreg[rb], &xv))
        {
            eng->mop_count = mc0; return false;
        }
        if (BUSTER_UNLIKELY(((uint32_t)xv & 0x6fu) <= WF_REG_RDX))
        {
            const uint8_t nr = wf_sreg[rb];
            wf_mop_put(eng, mc++, wf_mop_pack(WF_MOP_MOV_RR, 3u, nr, wf_val_reg(xv), 0u, 0u, 0));
            xv = (xv & ~UINT64_C(15)) | (uint64_t)nr;
        }
        if (!wf_c5505_eval_atom_or_mem(eng, &mc, base, l0 + op0_rel + 1u, l0 + op1_rel, wf_sreg[rb + 1u], &yv))
        {
            eng->mop_count = mc0; return false;
        }
        if (BUSTER_UNLIKELY(((uint32_t)yv & 0x6fu) <= WF_REG_RDX))
        {
            const uint8_t nr = wf_sreg[rb + 1u];
            wf_mop_put(eng, mc++, wf_mop_pack(WF_MOP_MOV_RR, 3u, nr, wf_val_reg(yv), 0u, 0u, 0));
            yv = (yv & ~UINT64_C(15)) | (uint64_t)nr;
        }
        if (!wf_c5505_eval_atom_or_mem(eng, &mc, base, l0 + op1_rel + 1u, l0 + elen, wf_sreg[rb + 2u], &zv))
        {
            eng->mop_count = mc0; return false;
        }
        if (!wf_c5505_emit_binop_exact(eng, &mc, eng->tok_kind[p + op1_rel], yv, zv, wf_sreg[rb + 1u], false, &mid, &cc))
        {
            eng->mop_count = mc0; return false;
        }
        if (!wf_c5505_emit_binop_exact(eng, &mc, WF_TOK_ASSIGN, xv, mid, root_reg, true, &res, &cc))
        {
            eng->mop_count = mc0; return false;
        }
        eng->mop_count = mc;
        *out = (WfExprOut){ .v = res, .next_p = p + elen, .cc = cc };
        return true;
    }
    return false;
}
#endif

#endif // WF_C5505_ARM != 0
#endif
