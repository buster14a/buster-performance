#ifndef BUSTER_C5505_CENSUS_H
#define BUSTER_C5505_CENSUS_H

#include <immintrin.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct C5505GuardStats C5505GuardStats;
struct C5505GuardStats
{
    uint64_t total;
    uint64_t hits;
    uint64_t transitions;
    uint64_t hit_streaks;
    uint64_t hit_streak_len1;
    uint64_t hit_streak_len2;
    uint64_t hit_streak_len3p;
    uint64_t cur_hit_run;
    int last_state; // -1 none, 0 miss, 1 hit
};

static inline void c5505_guard_record(C5505GuardStats* g, bool hit)
{
    g->total += 1u;
    if (hit)
    {
        g->hits += 1u;
        g->cur_hit_run += 1u;
        if (g->last_state == 0)
        {
            g->transitions += 1u;
        }
        g->last_state = 1;
    }
    else
    {
        if (g->last_state == 1)
        {
            g->transitions += 1u;
            g->hit_streaks += 1u;
            if (g->cur_hit_run == 1u) g->hit_streak_len1 += 1u;
            else if (g->cur_hit_run == 2u) g->hit_streak_len2 += 1u;
            else g->hit_streak_len3p += 1u;
            g->cur_hit_run = 0u;
        }
        g->last_state = 0;
    }
}

static inline void c5505_guard_flush(C5505GuardStats* g)
{
    if (g->last_state == 1 && g->cur_hit_run > 0u)
    {
        g->hit_streaks += 1u;
        if (g->cur_hit_run == 1u) g->hit_streak_len1 += 1u;
        else if (g->cur_hit_run == 2u) g->hit_streak_len2 += 1u;
        else g->hit_streak_len3p += 1u;
        g->cur_hit_run = 0u;
        g->last_state = -1;
    }
}

typedef struct C5505Stats C5505Stats;
struct C5505Stats
{
    uint64_t funcs;
    uint64_t body_toks;
    uint64_t body_chunk64_aligned;
    uint64_t stmt_total;
    uint64_t stmt_ident_fast_assign;
    uint64_t stmt_ident_eval_expr;
    uint64_t stmt_if_while;
    uint64_t stmt_return_eval;

    uint64_t eval_calls;
    uint64_t eval_top_calls;
    uint64_t eval_nested_calls;
    uint64_t eval_toks;
    uint64_t eval_len_hist[8]; // 0:<=1, 1:2-3, 2:4-5, 3:6-8, 4:9-15, 5:16-31, 6:32-63, 7:>=64

    uint64_t win_per_eval;
    uint64_t win_chunk64_aligned;
    uint64_t win_chunk64_slide16;
    uint32_t cur_fn_aligned_chunk;
    uint32_t cur_fn_slide_base;
    uint32_t cur_fn_body_end;

    // Member chain census inside wf_eval_expr spans
    uint64_t member_ops_total;
    uint64_t member_ops_fast_chain;
    uint64_t member_chains_len1;
    uint64_t member_chains_len2;
    uint64_t member_chains_len3p;
    uint64_t eval_starts_member_fast;
    uint64_t eval_has_any_member;

    // Prospective whole-expression tiers (zero Pratt stack / AVX-512 tree)
    uint64_t tier_s0_single_atom;     // single IDENT or INT (len==1)
    uint64_t tier_s1_pure_member;     // M (p->f, p->a->b)
    uint64_t tier_s2_member_assign;   // M=A, A=M, M=M, A=A
    uint64_t tier_s3_simple_cmp;      // X cmp Y (X,Y in {A,M})
    uint64_t tier_s4_simple_binop;    // X op Y
    uint64_t tier_s5_assign_binop;    // X = Y op Z
    uint64_t tier_s6_simple_unary;    // u X
    uint64_t tier_s7_tree_le16;       // multi-op tree <= 16 toks
    uint64_t tier_s7_tree_17_64;      // multi-op tree 17..64 toks

    uint64_t toks_s0_s6;
    uint64_t toks_tree_le16;
    uint64_t toks_tree_le64;

    uint64_t ops_covered_member;
    uint64_t ops_covered_unary;
    uint64_t ops_covered_binop;
    uint64_t ops_covered_assign;

    // Partial AVX-512 link coverage inside refused expressions (from 64-tok VPERMB kernel)
    uint64_t refused_evals;
    uint64_t refused_toks;
    uint64_t partial_vpermb_links_in_refused;
    uint64_t partial_member_links_in_refused;
    uint64_t partial_alu_assign_links_in_refused;
    uint64_t all_vpermb_links;
    uint64_t all_vpermb_rev_ok;

    // Refusal primary reason histogram
    uint64_t ref_call;
    uint64_t ref_cast_or_lparen_ty;
    uint64_t ref_subscript;
    uint64_t ref_incdec;
    uint64_t ref_short_circuit;
    uint64_t ref_compound_assign;
    uint64_t ref_rare_atom;
    uint64_t ref_nonfast_bind;
    uint64_t ref_ternary;
    uint64_t ref_gt64;
    uint64_t ref_divmod;
    uint64_t ref_other;

    C5505GuardStats g_member_start;
    C5505GuardStats g_simple_s1_s6;
    C5505GuardStats g_tree_le16;
    C5505GuardStats g_tree_le64;

    FILE* tok_dump_fp;
};

static C5505Stats g_c5505;

// Exact #5505 AVX-512 4-round VPERMB forward + reverse link kernel on a 64-token window
static const uint8_t c5505_w_lut[64] __attribute__((aligned(64))) = {
    [1] = 32, [2] = 32, [3] = 32, [4] = 32, [5] = 32, [6] = 32, // atoms
    [26] = 30, [27] = 30, // . ->
    [28] = 29,            // ~ (prefix)
    [32] = 5,             // = (right-assoc: odd)
    [45] = 12,            // |
    [46] = 14,            // ^
    [47] = 16,            // & (binary; prefix upgraded below)
    [48] = 18, [49] = 18, // == !=
    [50] = 20, [51] = 20, [52] = 20, [53] = 20, // < <= > >=
    [54] = 22, [55] = 22, // << >>
    [56] = 24, [57] = 24, // + - (binary; prefix upgraded below)
    [58] = 26, [59] = 26, [60] = 26, // * / % (prefix * upgraded below)
    [61] = 29,            // ! (prefix)
};

// Left/right guard bounds for delimiters/unknowns (exact #5505 semantics)
static const uint8_t c5505_lguard_lut[64] __attribute__((aligned(64))) = {
    [0]=31, [7]=31, [8]=31, [9]=31, [10]=31, [11]=31, [12]=31, [13]=31, [14]=31, [15]=31,
    [16]=0,  // ( bounds left side with 0 -> wait: opening '(' blocks links crossing left! Set 31 on LPAREN for left?
             // Wait: if L is '(', then L is to the left of token i -> token i CAN'T link past '(' to left,
             // and '(' itself has w=0 so stronger=max(w[L],w[R]) must beat left_guard[L].
             // Setting lguard['(']=0 lets token i link to R inside '(a + b)', while lguard[')']=31 blocks!
    [17]=31, // )
    [18]=0,  // {
    [19]=31, // }
    [20]=0,  // [
    [21]=31, // ]
    [22]=0,  // ;
    [23]=0,  // ,
    [24]=6,  // :
    [25]=6,  // ?
    [29]=31, [30]=31, [31]=31,
    [33]=31, [34]=31, [35]=31, [36]=31, [37]=31, [38]=31, [39]=31, [40]=31, [41]=31, [42]=31,
    [43]=8,  // ||
    [44]=10, // &&
    [62]=31, [63]=31,
};

static const uint8_t c5505_rguard_lut[64] __attribute__((aligned(64))) = {
    [0]=31, [7]=31, [8]=31, [9]=31, [10]=31, [11]=31, [12]=31, [13]=31, [14]=31, [15]=31,
    [16]=31, // ( on right (e.g. f(x)) blocks linking across '('!
    [17]=0,  // )
    [18]=31, // {
    [19]=0,  // }
    [20]=31, // [
    [21]=0,  // ]
    [22]=0,  // ;
    [23]=0,  // ,
    [24]=6,  // :
    [25]=6,  // ?
    [29]=31, [30]=31, [31]=31,
    [33]=31, [34]=31, [35]=31, [36]=31, [37]=31, [38]=31, [39]=31, [40]=31, [41]=31, [42]=31,
    [43]=8,  // ||
    [44]=10, // &&
    [62]=31, [63]=31,
};

static inline void c5505_compute_links_64(const uint8_t* kinds64, uint8_t owner_out[64], uint8_t lchild_out[64], uint8_t rchild_out[64])
{
    const __m512i vk = _mm512_loadu_si512((const void*)kinds64);
    const __mmask64 m_lt64 = _mm512_testn_epi8_mask(vk, _mm512_set1_epi8((char)0xc0));
    const __m512i lut_w = _mm512_load_si512((const void*)c5505_w_lut);
    const __m512i lut_lg = _mm512_load_si512((const void*)c5505_lguard_lut);
    const __m512i lut_rg = _mm512_load_si512((const void*)c5505_rguard_lut);

    __m512i w = _mm512_maskz_permutexvar_epi8(m_lt64, vk, lut_w);
    // Upgrade prefix +, -, *, & when preceded by non-atom/non-rparen/non-rbracket
    // Prev token is shifted right by 1 lane (lane 0 gets 0 -> non-value)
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

    const __m512i vk_prev = _mm512_maskz_permutexvar_epi8(UINT64_C(0xfffffffffffffffe), idx_m1, vk);
    // Value-ending prev tokens: atoms (1..6), RPAREN (17), RBRACKET (21), INC/DEC (62,63)
    const __mmask64 prev_atom = _mm512_cmple_epu8_mask(vk_prev, _mm512_set1_epi8(6)) &
                                _mm512_cmpneq_epu8_mask(vk_prev, _mm512_setzero_si512());
    const __mmask64 prev_val = prev_atom |
                               _mm512_cmpeq_epu8_mask(vk_prev, _mm512_set1_epi8(17)) |
                               _mm512_cmpeq_epu8_mask(vk_prev, _mm512_set1_epi8(21)) |
                               _mm512_cmpge_epu8_mask(vk_prev, _mm512_set1_epi8(62));
    const __mmask64 is_ambig_u = _mm512_cmpeq_epu8_mask(vk, _mm512_set1_epi8(47)) |
                                 _mm512_cmpeq_epu8_mask(vk, _mm512_set1_epi8(56)) |
                                 _mm512_cmpeq_epu8_mask(vk, _mm512_set1_epi8(57)) |
                                 _mm512_cmpeq_epu8_mask(vk, _mm512_set1_epi8(58));
    // Field name after . or -> is metadata, not an operand -> mark w = 32? Actually if field has w=32, it links to ./-> on left!
    w = _mm512_mask_mov_epi8(w, is_ambig_u & ~prev_val, _mm512_set1_epi8(29));

    const __m512i v1 = _mm512_set1_epi8(1);
    const __m512i w_odd = _mm512_and_si512(w, v1);
    const __m512i w_lthr = _mm512_add_epi8(w, w_odd);                // w + (w & 1)
    const __m512i w_rthr = _mm512_add_epi8(w, _mm512_xor_si512(w_odd, v1)); // w + ((w ^ 1) & 1)

    __m512i L = idx_m1;
    __m512i R = idx_p1;

    for (int round = 0; round < 4; round += 1)
    {
        const __m512i wL = _mm512_permutexvar_epi8(L, w);
        const __m512i wR = _mm512_permutexvar_epi8(R, w);
        const __mmask64 stopL = _mm512_cmplt_epu8_mask(wL, w_lthr);
        const __mmask64 stopR = _mm512_cmplt_epu8_mask(wR, w_rthr);
        L = _mm512_mask_permutexvar_epi8(L, ~stopL, L, L);
        R = _mm512_mask_permutexvar_epi8(R, ~stopR, R, R);
    }

    const __m512i wL = _mm512_permutexvar_epi8(L, w);
    const __m512i wR = _mm512_permutexvar_epi8(R, w);
    const __mmask64 stopL = _mm512_cmplt_epu8_mask(wL, w_lthr);
    const __mmask64 stopR = _mm512_cmplt_epu8_mask(wR, w_rthr);
    const __mmask64 resolved = stopL & stopR;

    const __m512i lg_all = _mm512_mask_permutexvar_epi8(_mm512_set1_epi8(31), m_lt64, vk, lut_lg);
    const __m512i rg_all = _mm512_mask_permutexvar_epi8(_mm512_set1_epi8(31), m_lt64, vk, lut_rg);
    const __m512i lgL = _mm512_permutexvar_epi8(L, lg_all);
    const __m512i rgR = _mm512_permutexvar_epi8(R, rg_all);
    const __m512i bound = _mm512_max_epu8(lgL, rgR);
    const __m512i stronger = _mm512_max_epu8(wL, wR);

    const __mmask64 live = _mm512_cmpneq_epu8_mask(w, _mm512_setzero_si512()) & UINT64_C(0x7ffffffffffffffe);
    const __mmask64 take = live & resolved &
                           _mm512_cmplt_epu8_mask(stronger, _mm512_set1_epi8(32)) &
                           _mm512_cmpgt_epu8_mask(stronger, bound);
    const __mmask64 wL_even = _mm512_testn_epi8_mask(wL, v1);
    const __mmask64 preferL = _mm512_cmpgt_epu8_mask(wL, wR) | (_mm512_cmpeq_epu8_mask(wL, wR) & wL_even);
    const __m512i cand = _mm512_mask_mov_epi8(R, preferL, L);
    const __m512i owner = _mm512_mask_mov_epi8(_mm512_set1_epi8((char)0xff), take, cand);
    _mm512_storeu_si512((void*)owner_out, owner);

    if (lchild_out != NULL && rchild_out != NULL)
    {
        const __m512i v_id = _mm512_set_epi8(
            63,62,61,60,59,58,57,56,55,54,53,52,51,50,49,48,
            47,46,45,44,43,42,41,40,39,38,37,36,35,34,33,32,
            31,30,29,28,27,26,25,24,23,22,21,20,19,18,17,16,
            15,14,13,12,11,10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 0);
        // Reverse lookup: start at idx_m1 / idx_p1 and follow L / R jumping 4, 2, 1 inside (L, i) and (i, R)
        __m512i L2 = _mm512_permutexvar_epi8(L, L);
        __m512i L4 = _mm512_permutexvar_epi8(L2, L2);
        __m512i cL = idx_m1;
        __m512i t = _mm512_permutexvar_epi8(cL, L4);
        cL = _mm512_mask_mov_epi8(cL, _mm512_cmpgt_epu8_mask(t, L), t);
        t = _mm512_permutexvar_epi8(cL, L2);
        cL = _mm512_mask_mov_epi8(cL, _mm512_cmpgt_epu8_mask(t, L), t);
        t = _mm512_permutexvar_epi8(cL, L);
        cL = _mm512_mask_mov_epi8(cL, _mm512_cmpgt_epu8_mask(t, L), t);
        const __mmask64 okL = _mm512_cmpeq_epu8_mask(_mm512_permutexvar_epi8(cL, owner), v_id);
        _mm512_storeu_si512((void*)lchild_out, _mm512_mask_mov_epi8(_mm512_set1_epi8((char)0xff), okL, cL));

        __m512i R2 = _mm512_permutexvar_epi8(R, R);
        __m512i R4 = _mm512_permutexvar_epi8(R2, R2);
        __m512i cR = idx_p1;
        t = _mm512_permutexvar_epi8(cR, R4);
        cR = _mm512_mask_mov_epi8(cR, _mm512_cmplt_epu8_mask(t, R), t);
        t = _mm512_permutexvar_epi8(cR, R2);
        cR = _mm512_mask_mov_epi8(cR, _mm512_cmplt_epu8_mask(t, R), t);
        t = _mm512_permutexvar_epi8(cR, R);
        cR = _mm512_mask_mov_epi8(cR, _mm512_cmplt_epu8_mask(t, R), t);
        const __mmask64 okR = _mm512_cmpeq_epu8_mask(_mm512_permutexvar_epi8(cR, owner), v_id);
        _mm512_storeu_si512((void*)rchild_out, _mm512_mask_mov_epi8(_mm512_set1_epi8((char)0xff), okR, cR));
    }
}

static inline bool c5505_is_simple_operand(
    const WfEngine* eng, const uint8_t* kinds, const uint32_t* datas, uint32_t p, uint32_t end,
    uint32_t* next_p_out, bool* is_member_out)
{
    if (p >= end) return false;
    const uint8_t k = kinds[p];
    if (k == WF_TOK_INT)
    {
        *next_p_out = p + 1u;
        *is_member_out = false;
        return true;
    }
    if (k == WF_TOK_IDENT)
    {
        if (!wf_bind_is_fast(eng->binds[datas[p]])) return false;
        uint32_t q = p + 1u;
        bool has_mem = false;
        while (q + 1u < end && (kinds[q] == WF_TOK_ARROW || kinds[q] == WF_TOK_DOT) && kinds[q + 1u] == WF_TOK_IDENT)
        {
            has_mem = true;
            q += 2u;
        }
        *next_p_out = q;
        *is_member_out = has_mem;
        return true;
    }
    return false;
}

static inline bool c5505_is_fast_alu_binop(uint8_t k)
{
    return (k >= WF_TOK_BITOR && k <= WF_TOK_STAR);
}

static inline bool c5505_is_cmp_op(uint8_t k)
{
    return (k >= WF_TOK_EQ && k <= WF_TOK_GE);
}

static inline void c5505_on_func_body(const uint8_t* kinds, uint32_t p, uint32_t body_end)
{
    g_c5505.funcs += 1u;
    if (body_end > p)
    {
        const uint32_t n = body_end - p;
        g_c5505.body_toks += (uint64_t)n;
        g_c5505.body_chunk64_aligned += (uint64_t)(((body_end - 1u) >> 6) - (p >> 6) + 1u);
        if (g_c5505.tok_dump_fp != NULL)
        {
            const uint8_t sep = 0u;
            (void)fwrite(kinds + p, 1u, n, g_c5505.tok_dump_fp);
            (void)fwrite(&sep, 1u, 1u, g_c5505.tok_dump_fp);
        }
    }
    g_c5505.cur_fn_aligned_chunk = UINT32_MAX;
    g_c5505.cur_fn_slide_base = UINT32_MAX;
    g_c5505.cur_fn_body_end = body_end;
}

static inline void c5505_on_eval_expr_done(const WfEngine* eng, uint32_t p, uint32_t end_p, uint32_t stk_top_before)
{
    const uint8_t* const kinds = eng->tok_kind;
    const uint32_t* const datas = eng->tok_data;
    const uint32_t len = end_p > p ? (end_p - p) : 0u;

    g_c5505.eval_calls += 1u;
    if (stk_top_before == 0u) g_c5505.eval_top_calls += 1u;
    else g_c5505.eval_nested_calls += 1u;
    g_c5505.eval_toks += len;

    uint32_t b = 7u;
    if (len <= 1u) b = 0u;
    else if (len <= 3u) b = 1u;
    else if (len <= 5u) b = 2u;
    else if (len <= 8u) b = 3u;
    else if (len <= 15u) b = 4u;
    else if (len <= 31u) b = 5u;
    else if (len <= 63u) b = 6u;
    g_c5505.eval_len_hist[b] += 1u;

    // Window refresh policy accounting (top-level sequential cursor)
    g_c5505.win_per_eval += 1u;
    if ((p >> 6) != g_c5505.cur_fn_aligned_chunk)
    {
        g_c5505.win_chunk64_aligned += 1u;
        g_c5505.cur_fn_aligned_chunk = (p >> 6);
    }
    if (g_c5505.cur_fn_slide_base == UINT32_MAX || p < g_c5505.cur_fn_slide_base || p >= g_c5505.cur_fn_slide_base + 48u)
    {
        g_c5505.win_chunk64_slide16 += 1u;
        g_c5505.cur_fn_slide_base = p;
    }

    // Member chain scan across [p, end_p)
    bool has_any_member = false;
    bool starts_member_fast = (len >= 3u && kinds[p] == WF_TOK_IDENT &&
                               (kinds[p + 1u] == WF_TOK_ARROW || kinds[p + 1u] == WF_TOK_DOT) &&
                               wf_bind_is_fast(eng->binds[datas[p]]));
    if (starts_member_fast) g_c5505.eval_starts_member_fast += 1u;
    c5505_guard_record(&g_c5505.g_member_start, starts_member_fast);

    for (uint32_t q = p; q < end_p; q += 1u)
    {
        if (kinds[q] == WF_TOK_ARROW || kinds[q] == WF_TOK_DOT)
        {
            g_c5505.member_ops_total += 1u;
            has_any_member = true;
            // Start of chain?
            if (q > p && kinds[q - 1u] == WF_TOK_IDENT &&
                !(q >= p + 2u && (kinds[q - 2u] == WF_TOK_ARROW || kinds[q - 2u] == WF_TOK_DOT)))
            {
                const bool fast_base = wf_bind_is_fast(eng->binds[datas[q - 1u]]);
                uint32_t steps = 0u;
                uint32_t r = q;
                while (r + 1u < end_p && (kinds[r] == WF_TOK_ARROW || kinds[r] == WF_TOK_DOT) && kinds[r + 1u] == WF_TOK_IDENT)
                {
                    steps += 1u;
                    r += 2u;
                }
                if (steps == 1u) g_c5505.member_chains_len1 += 1u;
                else if (steps == 2u) g_c5505.member_chains_len2 += 1u;
                else if (steps >= 3u) g_c5505.member_chains_len3p += 1u;
                if (fast_base) g_c5505.member_ops_fast_chain += steps;
            }
        }
    }
    if (has_any_member) g_c5505.eval_has_any_member += 1u;

    // Classify simple whole expressions S0..S6
    bool is_simple = false;
    if (len == 1u && (kinds[p] == WF_TOK_INT || (kinds[p] == WF_TOK_IDENT && wf_bind_is_fast(eng->binds[datas[p]]))))
    {
        g_c5505.tier_s0_single_atom += 1u;
        is_simple = true;
    }
    else if (len > 0u)
    {
        uint32_t q1 = 0u;
        bool m1 = false;
        // S6: unary X
        if ((kinds[p] == WF_TOK_LNOT || kinds[p] == WF_TOK_BITNOT || kinds[p] == WF_TOK_MINUS ||
             kinds[p] == WF_TOK_AMP || kinds[p] == WF_TOK_STAR) &&
            c5505_is_simple_operand(eng, kinds, datas, p + 1u, end_p, &q1, &m1) && q1 == end_p)
        {
            g_c5505.tier_s6_simple_unary += 1u;
            is_simple = true;
        }
        else if (c5505_is_simple_operand(eng, kinds, datas, p, end_p, &q1, &m1))
        {
            if (q1 == end_p && m1)
            {
                g_c5505.tier_s1_pure_member += 1u;
                is_simple = true;
            }
            else if (q1 < end_p)
            {
                const uint8_t op1 = kinds[q1];
                uint32_t q2 = 0u;
                bool m2 = false;
                if (op1 == WF_TOK_ASSIGN && c5505_is_simple_operand(eng, kinds, datas, q1 + 1u, end_p, &q2, &m2))
                {
                    if (q2 == end_p)
                    {
                        g_c5505.tier_s2_member_assign += 1u;
                        is_simple = true;
                    }
                    else if (q2 < end_p && c5505_is_fast_alu_binop(kinds[q2]))
                    {
                        uint32_t q3 = 0u;
                        bool m3 = false;
                        if (c5505_is_simple_operand(eng, kinds, datas, q2 + 1u, end_p, &q3, &m3) && q3 == end_p)
                        {
                            g_c5505.tier_s5_assign_binop += 1u;
                            is_simple = true;
                        }
                    }
                }
                else if (c5505_is_cmp_op(op1) && c5505_is_simple_operand(eng, kinds, datas, q1 + 1u, end_p, &q2, &m2) && q2 == end_p)
                {
                    g_c5505.tier_s3_simple_cmp += 1u;
                    is_simple = true;
                }
                else if (c5505_is_fast_alu_binop(op1) && !c5505_is_cmp_op(op1) &&
                         c5505_is_simple_operand(eng, kinds, datas, q1 + 1u, end_p, &q2, &m2) && q2 == end_p)
                {
                    g_c5505.tier_s4_simple_binop += 1u;
                    is_simple = true;
                }
            }
        }
    }

    // Prospective full-tree eligibility check on [p, end_p) (<= 64 toks, only fast leaves + supported ops + parens)
    bool tree_elig = (len > 0u && len <= 62u);
    uint32_t ref_reason = 0u; // 1=gt64, 2=call, 3=cast, 4=sub, 5=incdec, 6=sc, 7=cassign, 8=rare_atom, 9=nonfast, 10=tern, 11=divmod, 12=other
    uint32_t n_mem = 0u, n_un = 0u, n_bin = 0u, n_asg = 0u;
    if (!tree_elig)
    {
        ref_reason = (len > 62u) ? 1u : 12u;
    }
    else
    {
        for (uint32_t q = p; q < end_p; q += 1u)
        {
            const uint8_t k = kinds[q];
            const bool is_field = (q > p && (kinds[q - 1u] == WF_TOK_ARROW || kinds[q - 1u] == WF_TOK_DOT));
            if (k == WF_TOK_IDENT)
            {
                if (q + 1u < end_p && kinds[q + 1u] == WF_TOK_LPAREN)
                {
                    tree_elig = false; ref_reason = 2u; break;
                }
                if (!is_field && !wf_bind_is_fast(eng->binds[datas[q]]))
                {
                    tree_elig = false; ref_reason = 9u; break;
                }
            }
            else if (k == WF_TOK_INT)
            {
            }
            else if (k == WF_TOK_ARROW || k == WF_TOK_DOT)
            {
                n_mem += 1u;
            }
            else if (k == WF_TOK_ASSIGN)
            {
                n_asg += 1u;
            }
            else if (k >= WF_TOK_BITOR && k <= WF_TOK_STAR)
            {
                // binary or prefix
                const bool prev_is_val = (q > p && (kinds[q - 1u] == WF_TOK_IDENT || kinds[q - 1u] == WF_TOK_INT || kinds[q - 1u] == WF_TOK_RPAREN));
                if (!prev_is_val && (k == WF_TOK_AMP || k == WF_TOK_PLUS || k == WF_TOK_MINUS || k == WF_TOK_STAR))
                    n_un += 1u;
                else
                    n_bin += 1u;
            }
            else if (k == WF_TOK_BITNOT || k == WF_TOK_LNOT)
            {
                n_un += 1u;
            }
            else if (k == WF_TOK_LPAREN)
            {
                const uint8_t k1 = (q + 1u < end_p) ? kinds[q + 1u] : 0u;
                const bool is_ty = (wf_role_lut[k1] & BUSTER_WF_ROLE_TYPE_START) != 0u || k1 == WF_TOK_LBRACE ||
                                   (k1 == WF_TOK_IDENT && q + 2u < end_p &&
                                    (wf_role_lut[kinds[q + 2u]] & BUSTER_WF_ROLE_AFTER_TDEF) != 0u &&
                                    wf_bind_sym_kind(eng->binds[datas[q + 1u]]) == WF_SYM_TYPEDEF);
                if (is_ty) { tree_elig = false; ref_reason = 3u; break; }
            }
            else if (k == WF_TOK_RPAREN)
            {
            }
            else if (k == WF_TOK_LBRACKET || k == WF_TOK_RBRACKET)
            {
                tree_elig = false; ref_reason = 4u; break;
            }
            else if (k == WF_TOK_INC || k == WF_TOK_DEC)
            {
                tree_elig = false; ref_reason = 5u; break;
            }
            else if (k == WF_TOK_LAND || k == WF_TOK_LOR)
            {
                tree_elig = false; ref_reason = 6u; break;
            }
            else if (k >= WF_TOK_ADD_ASSIGN && k <= WF_TOK_SHR_ASSIGN)
            {
                tree_elig = false; ref_reason = 7u; break;
            }
            else if (k >= WF_TOK_STR && k <= WF_TOK_FLOAT)
            {
                tree_elig = false; ref_reason = 8u; break;
            }
            else if (k == WF_TOK_QUESTION || k == WF_TOK_COLON)
            {
                tree_elig = false; ref_reason = 10u; break;
            }
            else if (k == WF_TOK_SLASH || k == WF_TOK_PERCENT)
            {
                tree_elig = false; ref_reason = 11u; break;
            }
            else
            {
                tree_elig = false; ref_reason = 12u; break;
            }
        }
    }

    if (is_simple)
    {
        g_c5505.toks_s0_s6 += len;
    }
    if (tree_elig)
    {
        if (!is_simple)
        {
            if (len <= 16u) g_c5505.tier_s7_tree_le16 += 1u;
            else g_c5505.tier_s7_tree_17_64 += 1u;
        }
        if (len <= 16u) g_c5505.toks_tree_le16 += len;
        g_c5505.toks_tree_le64 += len;
        g_c5505.ops_covered_member += n_mem;
        g_c5505.ops_covered_unary += n_un;
        g_c5505.ops_covered_binop += n_bin;
        g_c5505.ops_covered_assign += n_asg;
    }
    else
    {
        g_c5505.refused_evals += 1u;
        g_c5505.refused_toks += len;
        switch (ref_reason)
        {
            case 1u: g_c5505.ref_gt64 += 1u; break;
            case 2u: g_c5505.ref_call += 1u; break;
            case 3u: g_c5505.ref_cast_or_lparen_ty += 1u; break;
            case 4u: g_c5505.ref_subscript += 1u; break;
            case 5u: g_c5505.ref_incdec += 1u; break;
            case 6u: g_c5505.ref_short_circuit += 1u; break;
            case 7u: g_c5505.ref_compound_assign += 1u; break;
            case 8u: g_c5505.ref_rare_atom += 1u; break;
            case 9u: g_c5505.ref_nonfast_bind += 1u; break;
            case 10u: g_c5505.ref_ternary += 1u; break;
            case 11u: g_c5505.ref_divmod += 1u; break;
            default: g_c5505.ref_other += 1u; break;
        }
    }

    c5505_guard_record(&g_c5505.g_simple_s1_s6, is_simple && len > 1u);
    c5505_guard_record(&g_c5505.g_tree_le16, tree_elig && len > 1u && len <= 16u);
    c5505_guard_record(&g_c5505.g_tree_le64, tree_elig && len > 1u);

    // Run #5505 64-tok VPERMB link kernel on the expression window [p, min(end_p, p+62)) surrounded by sentinel ';'
    if (len >= 2u)
    {
        uint8_t win[64];
        uint8_t own[64], lc[64], rc[64];
        memset(win, WF_TOK_SEMI, sizeof(win));
        const uint32_t clen = len > 62u ? 62u : len;
        memcpy(win + 1u, kinds + p, clen);
        c5505_compute_links_64(win, own, lc, rc);
        for (uint32_t i = 1u; i <= clen; i += 1u)
        {
            const uint8_t o = own[i];
            if (o != 0xffu && o >= 1u && o <= clen)
            {
                const uint8_t ok = win[o];
                g_c5505.all_vpermb_links += 1u;
                if (lc[o] == i || rc[o] == i) g_c5505.all_vpermb_rev_ok += 1u;
                if (!tree_elig)
                {
                    g_c5505.partial_vpermb_links_in_refused += 1u;
                    if (ok == WF_TOK_ARROW || ok == WF_TOK_DOT) g_c5505.partial_member_links_in_refused += 1u;
                    else if (ok == WF_TOK_ASSIGN || (ok >= WF_TOK_BITOR && ok <= WF_TOK_STAR))
                        g_c5505.partial_alu_assign_links_in_refused += 1u;
                }
            }
        }
    }
}

static inline void c5505_init_dump(void)
{
    const char* dp = getenv("WF_C5505_DUMP_TOKS");
    if (dp != NULL && dp[0] != '\0')
    {
        g_c5505.tok_dump_fp = fopen(dp, "wb");
    }
}

static inline void c5505_report(void)
{
    if (g_c5505.tok_dump_fp != NULL)
    {
        fclose(g_c5505.tok_dump_fp);
        g_c5505.tok_dump_fp = NULL;
    }
    c5505_guard_flush(&g_c5505.g_member_start);
    c5505_guard_flush(&g_c5505.g_simple_s1_s6);
    c5505_guard_flush(&g_c5505.g_tree_le16);
    c5505_guard_flush(&g_c5505.g_tree_le64);

    const char* outp = getenv("WF_C5505_OUT");
    FILE* f = (outp != NULL && outp[0] != '\0') ? fopen(outp, "w") : stderr;
    if (f == NULL) f = stderr;
    const C5505Stats* s = &g_c5505;
    fprintf(f, "funcs\t%llu\n", (unsigned long long)s->funcs);
    fprintf(f, "body_toks\t%llu\n", (unsigned long long)s->body_toks);
    fprintf(f, "body_chunk64_aligned\t%llu\n", (unsigned long long)s->body_chunk64_aligned);
    fprintf(f, "stmt_total\t%llu\n", (unsigned long long)s->stmt_total);
    fprintf(f, "stmt_ident_fast_assign\t%llu\n", (unsigned long long)s->stmt_ident_fast_assign);
    fprintf(f, "stmt_ident_eval_expr\t%llu\n", (unsigned long long)s->stmt_ident_eval_expr);
    fprintf(f, "stmt_if_while\t%llu\n", (unsigned long long)s->stmt_if_while);
    fprintf(f, "stmt_return_eval\t%llu\n", (unsigned long long)s->stmt_return_eval);
    fprintf(f, "eval_calls\t%llu\n", (unsigned long long)s->eval_calls);
    fprintf(f, "eval_top_calls\t%llu\n", (unsigned long long)s->eval_top_calls);
    fprintf(f, "eval_nested_calls\t%llu\n", (unsigned long long)s->eval_nested_calls);
    fprintf(f, "eval_toks\t%llu\n", (unsigned long long)s->eval_toks);
    for (int i = 0; i < 8; i += 1)
        fprintf(f, "eval_len_hist_%d\t%llu\n", i, (unsigned long long)s->eval_len_hist[i]);
    fprintf(f, "win_per_eval\t%llu\n", (unsigned long long)s->win_per_eval);
    fprintf(f, "win_chunk64_aligned\t%llu\n", (unsigned long long)s->win_chunk64_aligned);
    fprintf(f, "win_chunk64_slide16\t%llu\n", (unsigned long long)s->win_chunk64_slide16);
    fprintf(f, "member_ops_total\t%llu\n", (unsigned long long)s->member_ops_total);
    fprintf(f, "member_ops_fast_chain\t%llu\n", (unsigned long long)s->member_ops_fast_chain);
    fprintf(f, "member_chains_len1\t%llu\n", (unsigned long long)s->member_chains_len1);
    fprintf(f, "member_chains_len2\t%llu\n", (unsigned long long)s->member_chains_len2);
    fprintf(f, "member_chains_len3p\t%llu\n", (unsigned long long)s->member_chains_len3p);
    fprintf(f, "eval_starts_member_fast\t%llu\n", (unsigned long long)s->eval_starts_member_fast);
    fprintf(f, "eval_has_any_member\t%llu\n", (unsigned long long)s->eval_has_any_member);
    fprintf(f, "tier_s0_single_atom\t%llu\n", (unsigned long long)s->tier_s0_single_atom);
    fprintf(f, "tier_s1_pure_member\t%llu\n", (unsigned long long)s->tier_s1_pure_member);
    fprintf(f, "tier_s2_member_assign\t%llu\n", (unsigned long long)s->tier_s2_member_assign);
    fprintf(f, "tier_s3_simple_cmp\t%llu\n", (unsigned long long)s->tier_s3_simple_cmp);
    fprintf(f, "tier_s4_simple_binop\t%llu\n", (unsigned long long)s->tier_s4_simple_binop);
    fprintf(f, "tier_s5_assign_binop\t%llu\n", (unsigned long long)s->tier_s5_assign_binop);
    fprintf(f, "tier_s6_simple_unary\t%llu\n", (unsigned long long)s->tier_s6_simple_unary);
    fprintf(f, "tier_s7_tree_le16\t%llu\n", (unsigned long long)s->tier_s7_tree_le16);
    fprintf(f, "tier_s7_tree_17_64\t%llu\n", (unsigned long long)s->tier_s7_tree_17_64);
    fprintf(f, "toks_s0_s6\t%llu\n", (unsigned long long)s->toks_s0_s6);
    fprintf(f, "toks_tree_le16\t%llu\n", (unsigned long long)s->toks_tree_le16);
    fprintf(f, "toks_tree_le64\t%llu\n", (unsigned long long)s->toks_tree_le64);
    fprintf(f, "ops_covered_member\t%llu\n", (unsigned long long)s->ops_covered_member);
    fprintf(f, "ops_covered_unary\t%llu\n", (unsigned long long)s->ops_covered_unary);
    fprintf(f, "ops_covered_binop\t%llu\n", (unsigned long long)s->ops_covered_binop);
    fprintf(f, "ops_covered_assign\t%llu\n", (unsigned long long)s->ops_covered_assign);
    fprintf(f, "refused_evals\t%llu\n", (unsigned long long)s->refused_evals);
    fprintf(f, "refused_toks\t%llu\n", (unsigned long long)s->refused_toks);
    fprintf(f, "all_vpermb_links\t%llu\n", (unsigned long long)s->all_vpermb_links);
    fprintf(f, "all_vpermb_rev_ok\t%llu\n", (unsigned long long)s->all_vpermb_rev_ok);
    fprintf(f, "partial_vpermb_links_in_refused\t%llu\n", (unsigned long long)s->partial_vpermb_links_in_refused);
    fprintf(f, "partial_member_links_in_refused\t%llu\n", (unsigned long long)s->partial_member_links_in_refused);
    fprintf(f, "partial_alu_assign_links_in_refused\t%llu\n", (unsigned long long)s->partial_alu_assign_links_in_refused);
    fprintf(f, "ref_gt64\t%llu\n", (unsigned long long)s->ref_gt64);
    fprintf(f, "ref_call\t%llu\n", (unsigned long long)s->ref_call);
    fprintf(f, "ref_cast\t%llu\n", (unsigned long long)s->ref_cast_or_lparen_ty);
    fprintf(f, "ref_subscript\t%llu\n", (unsigned long long)s->ref_subscript);
    fprintf(f, "ref_incdec\t%llu\n", (unsigned long long)s->ref_incdec);
    fprintf(f, "ref_short_circuit\t%llu\n", (unsigned long long)s->ref_short_circuit);
    fprintf(f, "ref_compound_assign\t%llu\n", (unsigned long long)s->ref_compound_assign);
    fprintf(f, "ref_rare_atom\t%llu\n", (unsigned long long)s->ref_rare_atom);
    fprintf(f, "ref_nonfast_bind\t%llu\n", (unsigned long long)s->ref_nonfast_bind);
    fprintf(f, "ref_ternary\t%llu\n", (unsigned long long)s->ref_ternary);
    fprintf(f, "ref_divmod\t%llu\n", (unsigned long long)s->ref_divmod);
    fprintf(f, "ref_other\t%llu\n", (unsigned long long)s->ref_other);

    const struct { const char* name; const C5505GuardStats* g; } gs[4] = {
        {"g_member_start", &s->g_member_start},
        {"g_simple_s1_s6", &s->g_simple_s1_s6},
        {"g_tree_le16",    &s->g_tree_le16},
        {"g_tree_le64",    &s->g_tree_le64},
    };
    for (int i = 0; i < 4; i += 1)
    {
        const C5505GuardStats* g = gs[i].g;
        fprintf(f, "%s_hits\t%llu\n", gs[i].name, (unsigned long long)g->hits);
        fprintf(f, "%s_transitions\t%llu\n", gs[i].name, (unsigned long long)g->transitions);
        fprintf(f, "%s_streaks\t%llu\n", gs[i].name, (unsigned long long)g->hit_streaks);
        fprintf(f, "%s_len1\t%llu\n", gs[i].name, (unsigned long long)g->hit_streak_len1);
        fprintf(f, "%s_len2\t%llu\n", gs[i].name, (unsigned long long)g->hit_streak_len2);
        fprintf(f, "%s_len3p\t%llu\n", gs[i].name, (unsigned long long)g->hit_streak_len3p);
    }
    if (f != stderr) fclose(f);
}

#endif
