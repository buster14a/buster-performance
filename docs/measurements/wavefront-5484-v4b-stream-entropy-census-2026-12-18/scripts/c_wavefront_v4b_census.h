// Disposable read-only measurement probe for buster14a/buster#5484 Census V4-B.
// Zero mutation of compiler state or emitted .o bytes (verified 1,374/1,374 SHA-256 parity).
#pragma once

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum WfV4bStmtCat
{
    V4B_CAT_EXPR = 0,
    V4B_CAT_RETURN = 1,
    V4B_CAT_DECL_KW = 2,
    V4B_CAT_DECL_TDEF = 3,
    V4B_CAT_IF_HDR = 4,
    V4B_CAT_WHILE_HDR = 5,
    V4B_CAT_FOR_HDR = 6,
    V4B_CAT_SWITCH_HDR = 7,
    V4B_CAT_CASE_DEFAULT = 8,
    V4B_CAT_BRK_CONT_GOTO = 9,
    V4B_CAT_LABEL = 10,
    V4B_CAT_RBRACE = 11,
    V4B_CAT_LBRACE = 12,
    V4B_CAT_VOID_ZERO = 13,
    V4B_CAT_EMPTY_SEMI = 14,
    V4B_CAT_CTRL_OTHER = 15,
};

enum WfV4bBrSite
{
    V4B_BR_STMT_IDENT = 0,
    V4B_BR_STMT_TDEF = 1,
    V4B_BR_STMT_MICRO = 2,
    V4B_BR_STMT_RBRACE = 3,
    V4B_BR_STMT_ELSE_FR = 4,
    V4B_BR_STMT_ELSE_KW = 5,
    V4B_BR_STMT_IFWHILE = 6,
    V4B_BR_STMT_IF_LBRACE = 7,
    V4B_BR_STMT_LPAREN = 8,
    V4B_BR_STMT_RETURN = 9,
    V4B_BR_STMT_DECL_KW = 10,
    V4B_BR_EXPR_IDENT = 11,
    V4B_BR_EXPR_LPAREN_CALL = 12,
    V4B_BR_EXPR_ATOM_POST = 13,
    V4B_BR_EXPR_INT = 14,
    V4B_BR_EXPR_UNARY = 15,
    V4B_BR_EXPR_CAST_ID = 16,
    V4B_BR_EXPR_CAST_TDEF = 17,
    V4B_BR_EXPR_POST_LOOP = 18,
    V4B_BR_EXPR_POST_MEMB = 19,
    V4B_BR_EXPR_ARROW_DOT = 20,
    V4B_BR_EXPR_MEMB_L1 = 21,
    V4B_BR_EXPR_RPAREN_D = 22,
    V4B_BR_EXPR_RPAREN_K = 23,
    V4B_BR_EXPR_STOP = 24,
    V4B_BR_EXPR_PUSH_LT = 25,
    V4B_BR_EXPR_REDUCE_LP = 26,
    V4B_BR_EXPR_OSTK_POP = 27,
    V4B_BR_EXPR_OP_KIND = 28,
    V4B_BR_EXPR_IS_ASSIGN = 29,
    V4B_BR_EXPR_BINOP_FAST = 30,
    V4B_BR_EXPR_SC_PUSH = 31,
    V4B_BR_EXPR_OTOP_NZ = 32,
    V4B_BR_CALL_LEAF_SEP = 33,
    V4B_BR_CALL_ARG_IDENT = 34,
    V4B_BR_CALL_ARG_RPAREN = 35,
    V4B_BR_DECL_STAR = 36,
    V4B_BR_COND_CC = 37,
    V4B_BR_CALL_REG_LOOP = 38,
    V4B_BR_SITE_COUNT = 39,
};

#define V4B_SEM_TYPEDEF       (1u << 0)
#define V4B_SEM_GLOBAL_OR_TLS (1u << 1)
#define V4B_SEM_FLOAT         (1u << 2)
#define V4B_SEM_BITFIELD      (1u << 3)
#define V4B_SEM_VOLATILE      (1u << 4)
#define V4B_SEM_STRUCT_BYVAL  (1u << 5)
#define V4B_SEM_ARRAY_NONSCAL (1u << 6)
#define V4B_SEM_INT64_LIT     (1u << 7)
#define V4B_SEM_STR_LIT       (1u << 8)
#define V4B_SEM_CALL_COLD     (1u << 9)
#define V4B_SEM_CAST_SIZEOF   (1u << 10)
#define V4B_SEM_DEREF_ADDR    (1u << 11)
#define V4B_SEM_SUBSCRIPT     (1u << 12)
#define V4B_SEM_HAS_CALL      (1u << 13)
#define V4B_SEM_GT64          (1u << 14)

typedef struct WfV4bTok
{
    uint8_t kind;
    uint8_t bytes;
} WfV4bTok;

typedef struct WfV4bStmt
{
    uint32_t fn_idx;
    uint32_t tok_off;
    uint32_t tok_len;
    uint32_t text_bytes;
    uint32_t cond_tok_len;
    uint32_t ctrl_span_toks;
    uint32_t ctrl_span_bytes;
    uint64_t tdef_mask64;
    uint64_t fn_mask64;
    uint8_t cat;
    uint8_t flags;
    uint16_t sem_mask;
    uint16_t mops;
    uint16_t n_eval_expr;
    uint16_t n_atoms;
    uint16_t n_postfix;
    uint16_t n_infix;
    uint8_t n_call_hot;
    uint8_t n_call_reg_warm;
    uint8_t n_call_cold;
    uint8_t n_cond;
    uint8_t n_decl_warm;
    uint8_t n_init_mem;
    uint8_t n_ctrl_warm;
    uint8_t n_cold_expr;
} WfV4bStmt;

typedef struct WfV4bFunc
{
    uint32_t tok_off;
    uint32_t body_toks;
    uint32_t body_bytes;
    uint32_t n_params;
    uint32_t n_locals;
    uint32_t raw_amp_cnt;
    uint32_t amp_mask_bits;
    uint32_t unary_amp_cnt;
    uint32_t unary_pointee_cnt;
    uint32_t unary_global_fn_cnt;
    uint32_t unary_local_agg_cnt;
    uint32_t unary_local_scalar_cnt;
    uint32_t max_decl_to_amp_toks;
    uint32_t max_decl_to_amp_bytes;
    uint32_t max_for_span_toks;
    uint32_t max_for_span_bytes;
    uint8_t fn_nat;
    uint8_t amp_cat; // 0=amp_mask==0, 1=bin_only, 2=pointee_only, 3=global_fn_only, 4=local_agg_only, 5=true_local_scalar
    uint16_t pad0;
} WfV4bFunc;

typedef struct WfV4bFsItem
{
    uint32_t disambig_toks;
    uint32_t disambig_bytes;
    uint32_t full_toks;
    uint32_t full_bytes;
    uint8_t fs_kind; // 0=TYPEDEF, 1=STRUCT_UNION_ENUM, 2=FN_PROTO, 3=FN_DEF, 4=GLOBAL_NOINIT, 5=GLOBAL_INIT, 6=OTHER
    uint8_t pad0;
    uint16_t pad1;
} WfV4bFsItem;

typedef struct WfV4bAmpDist
{
    uint32_t decl_to_amp_toks;
    uint32_t decl_to_amp_bytes;
    uint8_t is_param;
    uint8_t is_agg;
    uint16_t pad0;
} WfV4bAmpDist;

typedef struct WfV4bLocalRec
{
    uint32_t ident_id;
    uint32_t decl_pos;
    uint8_t is_param;
    uint8_t is_agg;
} WfV4bLocalRec;

typedef struct WfV4bFileHeader
{
    char magic[4]; // "V4B1"
    uint32_t n_toks;
    uint32_t n_stmts;
    uint32_t n_brs;
    uint32_t n_funcs;
    uint32_t n_fs_items;
    uint32_t n_amp_dists;
    uint32_t reserved;
} WfV4bFileHeader;

typedef struct WfV4bState
{
    WfV4bTok* toks;
    uint32_t toks_len;
    uint32_t toks_cap;

    WfV4bStmt* stmts;
    uint32_t stmts_len;
    uint32_t stmts_cap;

    uint8_t* brs;
    uint32_t brs_len;
    uint32_t brs_cap;

    WfV4bFunc* funcs;
    uint32_t funcs_len;
    uint32_t funcs_cap;

    WfV4bFsItem* fs_items;
    uint32_t fs_len;
    uint32_t fs_cap;

    WfV4bAmpDist* amp_dists;
    uint32_t amp_len;
    uint32_t amp_cap;

    // Live per-function & per-statement state
    int32_t in_func;
    int32_t nested_depth;
    uint32_t cur_fn_idx;
    uint32_t cur_fn_body_start;
    uint32_t cur_fn_body_end;
    uint32_t cur_fn_tok_off;
    uint32_t cur_fn_max_for_toks;
    uint32_t cur_fn_max_for_bytes;
    uint32_t cur_stmt_p0;
    uint32_t cur_stmt_mops0;
    uint8_t cur_stmt_active;
    WfV4bStmt cur_stmt;

    WfV4bLocalRec fn_locals[4096];
    uint32_t fn_locals_n;
    uint32_t fn_nparams;
} WfV4bState;

static WfV4bState g_v4b;

static inline bool wf_v4b_is_word_tok(uint8_t k)
{
    return (k == WF_TOK_IDENT || k == WF_TOK_INT || k == WF_TOK_INT64 || k == WF_TOK_FLOAT || k >= WF_TOK_KW_FIRST);
}

static inline uint32_t wf_v4b_u64_digits(uint64_t v)
{
    uint32_t d = 1u;
    while (v >= 10u)
    {
        v /= 10u;
        d += 1u;
    }
    return d;
}

static inline uint32_t wf_v4b_tok_spell_len(const WfEngine* eng, const WfTile* tile, uint32_t i)
{
    static const uint8_t kw_lens[64] = {
        0, 4, 4, 5, 3, 4, 8, 6, 6, 5, 4, 7, 6, 6, 5, 8, // 64..79: base,void,char,short,int,long,unsigned,signed,struct,union,enum,typedef,static,extern,const,volatile
        6, 8, 6, 2, 4, 5, 3, 2, 5, 8, 6, 4, 7, 6, 4, 5, // 80..95: inline,restrict,return,if,else,while,for,do,break,continue,switch,case,default,sizeof,goto,_Bool
        5, 6, 4, 8, 8, 8, 14, 13, 13, 7, 8, 8, 9, 13, 8, 10, // 96..111: float,double,auto,register,_Alignof,_Generic,_Static_assert,__attribute__,__extension__,__asm__,__int128,_Complex,_Noreturn,_Thread_local,_Alignas,__typeof__
        18, 16, 16, 17, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16 // 112..127: __builtin_va_* etc.
    };
    const uint8_t k = tile->kind[i];
    if (k == WF_TOK_IDENT)
    {
        const uint32_t id = tile->data[i];
        const uint32_t l = (id < eng->ident_count) ? (uint32_t)eng->ident_str_len[id] : 1u;
        return l > 0u ? l : 1u;
    }
    if (k == WF_TOK_INT)
    {
        return wf_v4b_u64_digits((uint64_t)tile->data[i]);
    }
    if (k == WF_TOK_INT64)
    {
        const uint32_t iid = tile->data[i];
        const uint64_t v = (iid < eng->i64_count) ? eng->i64_pool[iid] : 0u;
        return wf_v4b_u64_digits(v) + 1u;
    }
    if (k == WF_TOK_STR)
    {
        const uint32_t tl = tile->tok_len[i];
        return tl >= 2u ? tl : 4u;
    }
    if (k == WF_TOK_CHAR)
    {
        const uint32_t tl = tile->tok_len[i];
        return tl >= 3u ? tl : 3u;
    }
    if (k == WF_TOK_FLOAT)
    {
        const uint32_t tl = tile->tok_len[i];
        return tl >= 3u ? tl : 4u;
    }
    if (k >= WF_TOK_KW_BASE && k < WF_TOK_KW_BASE + 64u)
    {
        const uint32_t l = kw_lens[k - WF_TOK_KW_BASE];
        return l > 0u ? l : 4u;
    }
    if (k == WF_TOK_SHL_ASSIGN || k == WF_TOK_SHR_ASSIGN)
    {
        return 3u;
    }
    if (k == WF_TOK_ARROW || (k >= WF_TOK_ADD_ASSIGN && k <= WF_TOK_XOR_ASSIGN) ||
        k == WF_TOK_LOR || k == WF_TOK_LAND || k == WF_TOK_EQ || k == WF_TOK_NE ||
        k == WF_TOK_LE || k == WF_TOK_GE || k == WF_TOK_SHL || k == WF_TOK_SHR ||
        k == WF_TOK_DEC || k == WF_TOK_INC)
    {
        return 2u;
    }
    return 1u;
}

static inline uint32_t wf_v4b_span_bytes(const WfEngine* eng, const WfTile* tile, uint32_t s, uint32_t e)
{
    uint32_t total = 0u;
    uint8_t prev = 0u;
    for (uint32_t i = s; i < e; i += 1u)
    {
        const uint8_t k = tile->kind[i];
        if (i > s && wf_v4b_is_word_tok(prev) && wf_v4b_is_word_tok(k))
        {
            total += 1u;
        }
        total += wf_v4b_tok_spell_len(eng, tile, i);
        prev = k;
    }
    return total;
}

static inline void wf_v4b_push_tok(uint8_t kind, uint8_t bytes)
{
    if (g_v4b.toks_len >= g_v4b.toks_cap)
    {
        const uint32_t nc = g_v4b.toks_cap == 0u ? (1u << 19) : (g_v4b.toks_cap * 2u);
        WfV4bTok* const nb = (WfV4bTok*)realloc(g_v4b.toks, (size_t)nc * sizeof(WfV4bTok));
        if (nb == NULL) { return; }
        g_v4b.toks = nb;
        g_v4b.toks_cap = nc;
    }
    g_v4b.toks[g_v4b.toks_len++] = (WfV4bTok){ .kind = kind, .bytes = bytes };
}

static inline void wf_v4b_push_br_raw(uint8_t v)
{
    if (g_v4b.brs_len >= g_v4b.brs_cap)
    {
        const uint32_t nc = g_v4b.brs_cap == 0u ? (1u << 20) : (g_v4b.brs_cap * 2u);
        uint8_t* const nb = (uint8_t*)realloc(g_v4b.brs, (size_t)nc);
        if (nb == NULL) { return; }
        g_v4b.brs = nb;
        g_v4b.brs_cap = nc;
    }
    g_v4b.brs[g_v4b.brs_len++] = v;
}

static inline void wf_v4b_log_br(uint8_t site, bool taken)
{
    if (g_v4b.in_func && g_v4b.cur_stmt_active && g_v4b.nested_depth == 0)
    {
        wf_v4b_push_br_raw((uint8_t)((site << 1) | (taken ? 1u : 0u)));
    }
}

static inline void wf_v4b_push_stmt(const WfV4bStmt* s)
{
    if (g_v4b.stmts_len >= g_v4b.stmts_cap)
    {
        const uint32_t nc = g_v4b.stmts_cap == 0u ? (1u << 16) : (g_v4b.stmts_cap * 2u);
        WfV4bStmt* const nb = (WfV4bStmt*)realloc(g_v4b.stmts, (size_t)nc * sizeof(WfV4bStmt));
        if (nb == NULL) { return; }
        g_v4b.stmts = nb;
        g_v4b.stmts_cap = nc;
    }
    g_v4b.stmts[g_v4b.stmts_len++] = *s;
}

static inline void wf_v4b_push_func(const WfV4bFunc* fn)
{
    if (g_v4b.funcs_len >= g_v4b.funcs_cap)
    {
        const uint32_t nc = g_v4b.funcs_cap == 0u ? 4096u : (g_v4b.funcs_cap * 2u);
        WfV4bFunc* const nb = (WfV4bFunc*)realloc(g_v4b.funcs, (size_t)nc * sizeof(WfV4bFunc));
        if (nb == NULL) { return; }
        g_v4b.funcs = nb;
        g_v4b.funcs_cap = nc;
    }
    g_v4b.funcs[g_v4b.funcs_len++] = *fn;
}

static inline void wf_v4b_push_fs(const WfV4bFsItem* it)
{
    if (g_v4b.fs_len >= g_v4b.fs_cap)
    {
        const uint32_t nc = g_v4b.fs_cap == 0u ? 16384u : (g_v4b.fs_cap * 2u);
        WfV4bFsItem* const nb = (WfV4bFsItem*)realloc(g_v4b.fs_items, (size_t)nc * sizeof(WfV4bFsItem));
        if (nb == NULL) { return; }
        g_v4b.fs_items = nb;
        g_v4b.fs_cap = nc;
    }
    g_v4b.fs_items[g_v4b.fs_len++] = *it;
}

static inline void wf_v4b_push_amp_dist(uint32_t d_toks, uint32_t d_bytes, uint8_t is_param, uint8_t is_agg)
{
    if (g_v4b.amp_len >= g_v4b.amp_cap)
    {
        const uint32_t nc = g_v4b.amp_cap == 0u ? 4096u : (g_v4b.amp_cap * 2u);
        WfV4bAmpDist* const nb = (WfV4bAmpDist*)realloc(g_v4b.amp_dists, (size_t)nc * sizeof(WfV4bAmpDist));
        if (nb == NULL) { return; }
        g_v4b.amp_dists = nb;
        g_v4b.amp_cap = nc;
    }
    g_v4b.amp_dists[g_v4b.amp_len++] = (WfV4bAmpDist){
        .decl_to_amp_toks = d_toks,
        .decl_to_amp_bytes = d_bytes,
        .is_param = is_param,
        .is_agg = is_agg,
        .pad0 = 0u,
    };
}

static inline void wf_v4b_note_local_bind(uint32_t ident_id, WfBind nb)
{
    if (!g_v4b.in_func || ident_id == 0u) { return; }
    // Exact local reg or local stack check using c_wavefront_base.h helpers
    if (!(wf_bind_is_local_reg(nb) || wf_bind_is_local_stack(nb))) { return; }
    if (g_v4b.fn_locals_n < 4096u)
    {
        const uint32_t ty = wf_val_type(nb);
        const uint8_t is_agg = ((ty & BUSTER_WF_TY_ARRAY) != 0u ||
                                ((ty & BUSTER_WF_TY_STRUCT) != 0u && (ty & BUSTER_WF_TY_PTR_MASK) == 0u)) ? 1u : 0u;
        g_v4b.fn_locals[g_v4b.fn_locals_n++] = (WfV4bLocalRec){
            .ident_id = ident_id,
            .decl_pos = g_v4b.cur_stmt_p0,
            .is_param = 0u,
            .is_agg = is_agg,
        };
    }
}

static inline void wf_v4b_func_enter(
    const WfEngine* eng, const WfTile* tile, uint32_t body_start, uint32_t body_end,
    const uint32_t* param_ids, const uint32_t* param_types, uint32_t nparams)
{
    g_v4b.in_func = 1;
    g_v4b.nested_depth = 0;
    g_v4b.cur_fn_idx = g_v4b.funcs_len;
    g_v4b.cur_fn_body_start = body_start;
    g_v4b.cur_fn_body_end = body_end;
    g_v4b.cur_fn_tok_off = g_v4b.toks_len;
    g_v4b.cur_fn_max_for_toks = 0u;
    g_v4b.cur_fn_max_for_bytes = 0u;
    g_v4b.cur_stmt_p0 = body_start + 1u;
    g_v4b.cur_stmt_active = 0u;
    g_v4b.fn_locals_n = 0u;
    g_v4b.fn_nparams = nparams;

    for (uint32_t a = 0u; a < nparams && g_v4b.fn_locals_n < 4096u; a += 1u)
    {
        if (param_ids[a] != 0u)
        {
            const uint32_t pty = param_types[a];
            const uint8_t is_agg = ((pty & BUSTER_WF_TY_STRUCT) != 0u && (pty & BUSTER_WF_TY_PTR_MASK) == 0u) ? 1u : 0u;
            g_v4b.fn_locals[g_v4b.fn_locals_n++] = (WfV4bLocalRec){
                .ident_id = param_ids[a],
                .decl_pos = body_start,
                .is_param = 1u,
                .is_agg = is_agg,
            };
        }
    }

    // Record exact interior body tokens once per function
    for (uint32_t i = body_start + 1u; i < body_end; i += 1u)
    {
        const uint32_t bl = wf_v4b_tok_spell_len(eng, tile, i);
        wf_v4b_push_tok(tile->kind[i], (uint8_t)(bl < 255u ? bl : 255u));
    }
    wf_v4b_push_br_raw(0xFFu); // FUNC_BOUNDARY
}

static inline void wf_v4b_func_leave(const WfEngine* eng, const WfTile* tile, uint32_t body_start, uint32_t body_end)
{
    const uint8_t* const kinds = tile->kind;
    const uint32_t* const datas = tile->data;
    const uint32_t s = body_start + 1u;
    const uint32_t body_toks = (body_end > s) ? (body_end - s) : 0u;
    const uint32_t body_bytes = wf_v4b_span_bytes(eng, tile, s, body_end);

    uint32_t raw_amp = 0u;
    for (uint32_t i = s; i < body_end; i += 1u)
    {
        if (kinds[i] == WF_TOK_AMP) { raw_amp += 1u; }
    }

    uint32_t amp_bits = 0u;
    uint32_t unary_amp = 0u;
    uint32_t unary_pointee = 0u;
    uint32_t unary_global_fn = 0u;
    uint32_t unary_local_agg = 0u;
    uint32_t unary_local_scalar = 0u;
    uint32_t max_d_toks = 0u;
    uint32_t max_d_bytes = 0u;

    if (tile->has_amp && body_start + 2u < body_end)
    {
        const uint32_t e1 = body_end - 1u;
        const uint32_t w0 = s >> 6;
        const uint32_t w1 = e1 >> 6;
        const uint64_t m0 = ~UINT64_C(0) << (s & 63u);
        const uint64_t m1 = ~UINT64_C(0) >> (63u - (e1 & 63u));
        for (uint32_t w = w0; w <= w1; w += 1u)
        {
            uint64_t bits = tile->amp_mask[w];
            if (w == w0) { bits &= m0; }
            if (w == w1) { bits &= m1; }
            amp_bits += (uint32_t)__builtin_popcountll(bits);
            while (bits != 0u)
            {
                const uint32_t ai = (w << 6) + (uint32_t)__builtin_ctzll(bits);
                bits &= bits - 1u;
                if (ai + 1u >= body_end) { break; }
                const uint8_t pk = kinds[ai - 1u];
                const bool is_bin_amp = (pk == WF_TOK_IDENT || pk == WF_TOK_INT || pk == WF_TOK_INT64 ||
                                         pk == WF_TOK_RBRACKET || pk == WF_TOK_INC || pk == WF_TOK_DEC);
                if (is_bin_amp) { continue; }
                unary_amp += 1u;

                // Mirror exact #5278 wf_scan_addr_taken_cold logic
                uint32_t aid = 0u;
                bool is_pointee = false;
                uint32_t q = ai + 1u;
                while (q < body_end && kinds[q] == WF_TOK_LPAREN) { q += 1u; }
                if (q < body_end && kinds[q] == WF_TOK_IDENT)
                {
                    const uint32_t lp = q - (ai + 1u);
                    uint32_t r = q + 1u;
                    uint32_t closed = 0u;
                    while (closed < lp && r < body_end && kinds[r] == WF_TOK_RPAREN)
                    {
                        r += 1u;
                        closed += 1u;
                    }
                    const uint8_t rk = r < body_end ? kinds[r] : WF_TOK_EOF;
                    is_pointee = (rk == WF_TOK_ARROW || rk == WF_TOK_LBRACKET);
                    if (!is_pointee && (lp <= 1u || closed == lp || rk == WF_TOK_DOT))
                    {
                        aid = datas[q];
                    }
                }
                if (is_pointee)
                {
                    unary_pointee += 1u;
                }
                else if (aid != 0u)
                {
                    // Check if aid is a local/param of this function (latest decl with decl_pos <= ai)
                    int32_t match = -1;
                    for (uint32_t li = 0u; li < g_v4b.fn_locals_n; li += 1u)
                    {
                        if (g_v4b.fn_locals[li].ident_id == aid && g_v4b.fn_locals[li].decl_pos <= ai)
                        {
                            match = (int32_t)li;
                        }
                    }
                    if (match < 0)
                    {
                        unary_global_fn += 1u;
                    }
                    else
                    {
                        const WfV4bLocalRec* const lr = &g_v4b.fn_locals[match];
                        const uint32_t d_toks = ai - lr->decl_pos;
                        const uint32_t d_bytes = wf_v4b_span_bytes(eng, tile, lr->decl_pos, ai + 1u);
                        wf_v4b_push_amp_dist(d_toks, d_bytes, lr->is_param, lr->is_agg);
                        if (lr->is_agg)
                        {
                            unary_local_agg += 1u;
                        }
                        else
                        {
                            unary_local_scalar += 1u;
                            if (d_toks > max_d_toks) { max_d_toks = d_toks; }
                            if (d_bytes > max_d_bytes) { max_d_bytes = d_bytes; }
                        }
                    }
                }
            }
        }
    }

    uint8_t amp_cat = 0u;
    if (amp_bits == 0u) { amp_cat = 0u; }
    else if (unary_amp == 0u) { amp_cat = 1u; }
    else if (unary_local_scalar > 0u) { amp_cat = 5u; }
    else if (unary_local_agg > 0u) { amp_cat = 4u; }
    else if (unary_global_fn > 0u) { amp_cat = 3u; }
    else { amp_cat = 2u; }

    WfV4bFunc fn = {
        .tok_off = g_v4b.cur_fn_tok_off,
        .body_toks = body_toks,
        .body_bytes = body_bytes,
        .n_params = g_v4b.fn_nparams,
        .n_locals = g_v4b.fn_locals_n > g_v4b.fn_nparams ? (g_v4b.fn_locals_n - g_v4b.fn_nparams) : 0u,
        .raw_amp_cnt = raw_amp,
        .amp_mask_bits = amp_bits,
        .unary_amp_cnt = unary_amp,
        .unary_pointee_cnt = unary_pointee,
        .unary_global_fn_cnt = unary_global_fn,
        .unary_local_agg_cnt = unary_local_agg,
        .unary_local_scalar_cnt = unary_local_scalar,
        .max_decl_to_amp_toks = max_d_toks,
        .max_decl_to_amp_bytes = max_d_bytes,
        .max_for_span_toks = g_v4b.cur_fn_max_for_toks,
        .max_for_span_bytes = g_v4b.cur_fn_max_for_bytes,
        .fn_nat = eng->fn_nat,
        .amp_cat = amp_cat,
        .pad0 = 0u,
    };
    wf_v4b_push_func(&fn);
    g_v4b.in_func = 0;
    g_v4b.cur_stmt_active = 0u;
}

static inline void wf_v4b_stmt_begin(const WfEngine* eng, const WfTile* tile, uint32_t p, uint32_t body_end)
{
    if (!g_v4b.in_func || g_v4b.nested_depth != 0) { return; }
    memset(&g_v4b.cur_stmt, 0, sizeof(g_v4b.cur_stmt));
    g_v4b.cur_stmt.fn_idx = g_v4b.cur_fn_idx;
    g_v4b.cur_stmt.tok_off = g_v4b.cur_fn_tok_off + (p - (g_v4b.cur_fn_body_start + 1u));
    g_v4b.cur_stmt_p0 = p;
    g_v4b.cur_stmt_mops0 = (uint32_t)(eng->stats.total_mops + (uint64_t)eng->mop_count);
    g_v4b.cur_stmt_active = 1u;

    // Pre-statement read-only snapshot of first 64 tokens' typedef/func masks & runtime semantic flags!
    const uint8_t* const kinds = tile->kind;
    const uint32_t* const datas = tile->data;
    const WfBind* const binds = eng->binds;
    const uint32_t max_n = (body_end > p) ? ((body_end - p < 64u) ? (body_end - p) : 64u) : 0u;
    uint64_t tmask = 0u;
    uint64_t fmask = 0u;
    for (uint32_t i = 0u; i < max_n; i += 1u)
    {
        if (kinds[p + i] == WF_TOK_IDENT)
        {
            const WfBind b = binds[datas[p + i]];
            const uint32_t sk = wf_bind_sym_kind(b);
            if (sk == WF_SYM_TYPEDEF) { tmask |= (UINT64_C(1) << i); }
            else if (sk == WF_SYM_FUNC) { fmask |= (UINT64_C(1) << i); }
        }
    }
    g_v4b.cur_stmt.tdef_mask64 = tmask;
    g_v4b.cur_stmt.fn_mask64 = fmask;
    wf_v4b_push_br_raw(0xFEu); // STMT_ADVANCE
}

static inline void wf_v4b_stmt_end(const WfEngine* eng, const WfTile* tile, uint32_t p_end, uint32_t body_end, uint8_t cat, uint32_t cond_end)
{
    if (!g_v4b.in_func || !g_v4b.cur_stmt_active || g_v4b.nested_depth != 0) { return; }
    const uint32_t p0 = g_v4b.cur_stmt_p0;
    const uint32_t len = (p_end > p0) ? (p_end - p0) : 0u;
    g_v4b.cur_stmt.tok_len = len;
    g_v4b.cur_stmt.text_bytes = wf_v4b_span_bytes(eng, tile, p0, p_end);
    g_v4b.cur_stmt.cat = cat;
    g_v4b.cur_stmt.cond_tok_len = (cond_end > p0 && cond_end <= p_end) ? (cond_end - p0) : 0u;

    const uint32_t mops_now = (uint32_t)(eng->stats.total_mops + (uint64_t)eng->mop_count);
    const uint32_t dm = mops_now - g_v4b.cur_stmt_mops0;
    g_v4b.cur_stmt.mops = (uint16_t)(dm < 65535u ? dm : 65535u);

    const uint8_t* const kinds = tile->kind;
    const uint32_t* const datas = tile->data;
    const WfBind* const binds = eng->binds;

    // Check control flags for IF / WHILE / FOR
    if (cat == V4B_CAT_IF_HDR || cat == V4B_CAT_WHILE_HDR || cat == V4B_CAT_FOR_HDR)
    {
        if (len > 0u && kinds[p_end - 1u] == WF_TOK_LBRACE)
        {
            g_v4b.cur_stmt.flags |= 1u; // braced ctrl
        }
        else if (cat == V4B_CAT_IF_HDR && p_end < body_end)
        {
            const uint8_t nk = kinds[p_end];
            if (nk == WF_TOK_KW_RETURN) { g_v4b.cur_stmt.flags |= 2u; }
            else if (nk == WF_TOK_KW_GOTO) { g_v4b.cur_stmt.flags |= 4u; }
            else if (nk == WF_TOK_KW_BREAK || nk == WF_TOK_KW_CONTINUE) { g_v4b.cur_stmt.flags |= 8u; }
        }
        // For `for`, compute exact span to closing brace/semi (required rolling-window retention for step!)
        if (cat == V4B_CAT_FOR_HDR)
        {
            uint32_t span_end = p_end;
            if (len > 0u && kinds[p_end - 1u] == WF_TOK_LBRACE)
            {
                const uint8_t bd = tile->brace_depth[p_end - 1u];
                uint32_t q = p_end;
                while (q < body_end && !(kinds[q] == WF_TOK_RBRACE && tile->brace_depth[q] == (uint8_t)(bd - 1u)))
                {
                    q += 1u;
                }
                span_end = (q < body_end) ? (q + 1u) : body_end;
            }
            else
            {
                uint32_t q = p_end;
                while (q < body_end && kinds[q] != WF_TOK_SEMI) { q += 1u; }
                span_end = (q < body_end) ? (q + 1u) : body_end;
            }
            const uint32_t stoks = span_end - p0;
            const uint32_t sbytes = wf_v4b_span_bytes(eng, tile, p0, span_end);
            g_v4b.cur_stmt.ctrl_span_toks = stoks;
            g_v4b.cur_stmt.ctrl_span_bytes = sbytes;
            if (stoks > g_v4b.cur_fn_max_for_toks) { g_v4b.cur_fn_max_for_toks = stoks; }
            if (sbytes > g_v4b.cur_fn_max_for_bytes) { g_v4b.cur_fn_max_for_bytes = sbytes; }
        }
    }

    // Semantic eligibility mask over [p0, p_end) (read-only)
    uint16_t sm = 0u;
    if (len > 64u) { sm |= V4B_SEM_GT64; }
    for (uint32_t i = p0; i < p_end; i += 1u)
    {
        const uint8_t tk = kinds[i];
        if (tk == WF_TOK_FLOAT || tk == WF_TOK_KW_FLOAT || tk == WF_TOK_KW_DOUBLE) { sm |= V4B_SEM_FLOAT; }
        else if (tk == WF_TOK_INT64) { sm |= V4B_SEM_INT64_LIT; }
        else if (tk == WF_TOK_STR) { sm |= V4B_SEM_STR_LIT; }
        else if (tk == WF_TOK_LBRACKET) { sm |= V4B_SEM_SUBSCRIPT; }
        else if (tk == WF_TOK_KW_SIZEOF || tk == WF_TOK_KW_ALIGNOF) { sm |= V4B_SEM_CAST_SIZEOF; }
        else if (tk == WF_TOK_KW_VOLATILE) { sm |= V4B_SEM_VOLATILE; }
        else if (tk == WF_TOK_AMP || tk == WF_TOK_STAR)
        {
            if (i == p0 || (!wf_v4b_is_word_tok(kinds[i - 1u]) && kinds[i - 1u] != WF_TOK_RPAREN && kinds[i - 1u] != WF_TOK_RBRACKET))
            {
                sm |= V4B_SEM_DEREF_ADDR;
            }
        }
        else if (tk == WF_TOK_IDENT)
        {
            const uint32_t id = datas[i];
            const bool is_memb = (i > p0 && (kinds[i - 1u] == WF_TOK_ARROW || kinds[i - 1u] == WF_TOK_DOT));
            if (!is_memb)
            {
                const WfBind b = binds[id];
                const uint32_t sk = wf_bind_sym_kind(b);
                const uint32_t ty = wf_val_type(b);
                if (sk == WF_SYM_TYPEDEF) { sm |= V4B_SEM_TYPEDEF; }
                else if (sk == WF_SYM_GLOBAL_DATA || sk == WF_SYM_GLOBAL_RODATA || sk == WF_SYM_GLOBAL_BSS || sk == WF_SYM_TLS) { sm |= V4B_SEM_GLOBAL_OR_TLS; }
                else if (sk == WF_SYM_FUNC)
                {
                    if (i + 1u < p_end && kinds[i + 1u] == WF_TOK_LPAREN)
                    {
                        sm |= V4B_SEM_HAS_CALL;
                        if (((b >> 32) & 1u) != 0u) { sm |= V4B_SEM_CALL_COLD; }
                    }
                }
                if ((ty & BUSTER_WF_TY_FLOAT) != 0u) { sm |= V4B_SEM_FLOAT; }
                if ((ty & BUSTER_WF_TY_ARRAY) != 0u) { sm |= V4B_SEM_ARRAY_NONSCAL; }
                if ((ty & BUSTER_WF_TY_STRUCT) != 0u && (ty & BUSTER_WF_TY_PTR_MASK) == 0u) { sm |= V4B_SEM_STRUCT_BYVAL; }
                if ((eng->ident_ty_extra[id] & 16u) != 0u) { sm |= V4B_SEM_VOLATILE; }
            }
        }
    }
    if (g_v4b.cur_stmt.n_call_cold > 0u) { sm |= V4B_SEM_CALL_COLD; }
    if (g_v4b.cur_stmt.n_init_mem > 0u) { sm |= V4B_SEM_STRUCT_BYVAL; }
    g_v4b.cur_stmt.sem_mask = sm;

    wf_v4b_push_stmt(&g_v4b.cur_stmt);
    g_v4b.cur_stmt_active = 0u;
}

static inline void wf_v4b_log_fs_item(
    const WfEngine* eng, const WfTile* tile, uint32_t p0, uint32_t disambig_p, uint32_t p_end, uint8_t fs_kind)
{
    if (p_end <= p0) { return; }
    if (disambig_p < p0 || disambig_p > p_end) { disambig_p = p_end; }
    WfV4bFsItem it = {
        .disambig_toks = disambig_p - p0,
        .disambig_bytes = wf_v4b_span_bytes(eng, tile, p0, disambig_p),
        .full_toks = p_end - p0,
        .full_bytes = wf_v4b_span_bytes(eng, tile, p0, p_end),
        .fs_kind = fs_kind,
        .pad0 = 0u,
        .pad1 = 0u,
    };
    wf_v4b_push_fs(&it);
}

static void wf_v4b_dump(void)
{
    const char* const path = getenv("WF_V4B_DUMP");
    if (path == NULL || path[0] == '\0') { return; }
    FILE* const f = fopen(path, "wb");
    if (f == NULL) { perror("WF_V4B_DUMP fopen"); return; }
    WfV4bFileHeader hdr = {
        .magic = { 'V', '4', 'B', '1' },
        .n_toks = g_v4b.toks_len,
        .n_stmts = g_v4b.stmts_len,
        .n_brs = g_v4b.brs_len,
        .n_funcs = g_v4b.funcs_len,
        .n_fs_items = g_v4b.fs_len,
        .n_amp_dists = g_v4b.amp_len,
        .reserved = 0u,
    };
    (void)fwrite(&hdr, sizeof(hdr), 1u, f);
    if (hdr.n_toks) { (void)fwrite(g_v4b.toks, sizeof(WfV4bTok), hdr.n_toks, f); }
    if (hdr.n_stmts) { (void)fwrite(g_v4b.stmts, sizeof(WfV4bStmt), hdr.n_stmts, f); }
    if (hdr.n_brs) { (void)fwrite(g_v4b.brs, 1u, hdr.n_brs, f); }
    if (hdr.n_funcs) { (void)fwrite(g_v4b.funcs, sizeof(WfV4bFunc), hdr.n_funcs, f); }
    if (hdr.n_fs_items) { (void)fwrite(g_v4b.fs_items, sizeof(WfV4bFsItem), hdr.n_fs_items, f); }
    if (hdr.n_amp_dists) { (void)fwrite(g_v4b.amp_dists, sizeof(WfV4bAmpDist), hdr.n_amp_dists, f); }
    fclose(f);
}
