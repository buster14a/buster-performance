// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Step 0 Coverage, Streak & Mispredict Census Probe for buster#5318.
// Compiled ONLY with -DBUSTER_WF_5318_CENSUS into a disposable probe binary;
// zero mutation of WfEngine state -> 100% byte-identical .o outputs to stock main.
#ifndef BUSTER_C_WAVEFRONT_5318_CENSUS_H
#define BUSTER_C_WAVEFRONT_5318_CENSUS_H

#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define WF5318_MAGIC UINT32_C(0x38313335)
#define WF5318_VERSION UINT32_C(1)

// Role-normalized canonical token codes (collision-free with enum WfTokKind).
#define WF5318_NORM_ATOM      ((uint8_t)WF_TOK_IDENT)      // 1: IDENT | INT
#define WF5318_NORM_OP_ASSIGN ((uint8_t)WF_TOK_ADD_ASSIGN) // 33: += -= &= |= ^=
#define WF5318_NORM_BINOP     ((uint8_t)WF_TOK_BITOR)      // 45: | ^ & == != < <= > >= << >> + - *

enum WfC5318StmtCat
{
    WF5318_CAT_EXPR_STMT = 0,
    WF5318_CAT_RETURN_STMT = 1,
    WF5318_CAT_LOCAL_DECL_KW = 2,
    WF5318_CAT_LOCAL_DECL_TDEF = 3,
    WF5318_CAT_VOID_ZERO = 4,
    WF5318_CAT_EMPTY_SEMI = 5,
    WF5318_CAT_IF_HDR = 6,
    WF5318_CAT_WHILE_HDR = 7,
    WF5318_CAT_RBRACE = 8,
    WF5318_CAT_LBRACE = 9,
    WF5318_CAT_LABEL = 10,
    WF5318_CAT_CTRL_OTHER = 11,
    WF5318_CAT_LOCAL_DECL_COLD = 12,
};

#define WF5318_SF_STRAIGHT_LE16    (1u << 0)
#define WF5318_SF_IF_LE16          (1u << 1)
#define WF5318_SF_SEMI_MATCH       (1u << 2)
#define WF5318_SF_IN_GT64          (1u << 3)
#define WF5318_SF_STOCK_BYPASS     (1u << 4)
#define WF5318_SF_CALLED_EXPR      (1u << 5)
#define WF5318_SF_CALLED_COLD      (1u << 6)
#define WF5318_SF_BD1              (1u << 7)

// Runtime fast-type eligibility rejection bits (0 == fully eligible).
#define WF5318_REJ_NOT_CAND        (UINT32_C(1) << 0)
#define WF5318_REJ_LOCAL_DECL      (UINT32_C(1) << 1)
#define WF5318_REJ_TYPEDEF         (UINT32_C(1) << 2)
#define WF5318_REJ_GLOBAL_OR_TLS   (UINT32_C(1) << 3)
#define WF5318_REJ_FLOAT           (UINT32_C(1) << 4)
#define WF5318_REJ_BITFIELD        (UINT32_C(1) << 5)
#define WF5318_REJ_VOLATILE        (UINT32_C(1) << 6)
#define WF5318_REJ_STRUCT_BYVAL    (UINT32_C(1) << 7)
#define WF5318_REJ_ARRAY_NONSCALAR (UINT32_C(1) << 8)
#define WF5318_REJ_INT64_LIT       (UINT32_C(1) << 9)
#define WF5318_REJ_CALL_COLD       (UINT32_C(1) << 10)
#define WF5318_REJ_HAS_CALL        (UINT32_C(1) << 11)
#define WF5318_REJ_PTR_ARITH       (UINT32_C(1) << 12)
#define WF5318_REJ_WIDEN_NARROW    (UINT32_C(1) << 13)
#define WF5318_REJ_FIELD_UNRES     (UINT32_C(1) << 14)
#define WF5318_REJ_SLOW_OP         (UINT32_C(1) << 15)
#define WF5318_REJ_CAST_OR_SIZEOF  (UINT32_C(1) << 16)
#define WF5318_REJ_STR_LIT         (UINT32_C(1) << 17)
#define WF5318_REJ_CHAR_LIT        (UINT32_C(1) << 18)
#define WF5318_REJ_SUBSCRIPT       (UINT32_C(1) << 19)
#define WF5318_REJ_DEREF_OR_ADDR   (UINT32_C(1) << 20)

enum WfC5318BrSite
{
    WF5318_BR_STMT_IDENT = 0,       // c_wavefront_lower.c:13603 k == WF_TOK_IDENT
    WF5318_BR_STMT_TDEF = 1,        // c_wavefront_lower.c:13614 sym_kind == TYPEDEF
    WF5318_BR_STMT_MICRO = 2,       // c_wavefront_lower.c:13618 k1 == ASSIGN && kinds[p+3] == SEMI
    WF5318_BR_STMT_RBRACE = 3,      // c_wavefront_lower.c:13667 k == WF_TOK_RBRACE
    WF5318_BR_STMT_ELSE_FR = 4,     // c_wavefront_lower.c:13684 fr.kind == 1
    WF5318_BR_STMT_ELSE_KW = 5,     // c_wavefront_lower.c:13684 kinds[p] == WF_TOK_KW_ELSE
    WF5318_BR_STMT_IFWHILE = 6,     // c_wavefront_lower.c:13716 k == IF || k == WHILE
    WF5318_BR_STMT_LPAREN = 7,      // c_wavefront_lower.c:13755 k == WF_TOK_LPAREN
    WF5318_BR_STMT_RETURN = 8,      // c_wavefront_lower.c:13767 k == WF_TOK_KW_RETURN
    WF5318_BR_EXPR_IDENT = 9,       // c_wavefront_lower.c:7618  k == WF_TOK_IDENT
    WF5318_BR_EXPR_LPAREN_CALL = 10,// c_wavefront_lower.c:7623  k1 == WF_TOK_LPAREN
    WF5318_BR_EXPR_ATOM_POST = 11,  // c_wavefront_lower.c:7646  (role[k1] & POSTFIX) == 0
    WF5318_BR_EXPR_INT = 12,        // c_wavefront_lower.c:7649  k == WF_TOK_INT
    WF5318_BR_EXPR_UNARY = 13,      // c_wavefront_lower.c:7655  (role[k] & UNARY) != 0
    WF5318_BR_EXPR_CAST_ID = 14,    // c_wavefront_lower.c:7666  k1 == IDENT
    WF5318_BR_EXPR_CAST_TDEF = 15,  // c_wavefront_lower.c:7666  after_tdef && typedef
    WF5318_BR_EXPR_POST_LOOP = 16,  // c_wavefront_lower.c:7709  while (role[kinds[p]] & POSTFIX)
    WF5318_BR_EXPR_POST_MEMB = 17,  // c_wavefront_lower.c:7714  pk == ARROW || pk == DOT
    WF5318_BR_EXPR_ARROW_DOT = 18,  // c_wavefront_lower.c:7717  pk == ARROW
    WF5318_BR_EXPR_MEMB_L1 = 19,    // c_wavefront_lower.c:959   c->full_key == fkey (NOT eliminated by synth)
    WF5318_BR_EXPR_RPAREN_D = 20,   // c_wavefront_lower.c:7744  d_osp >= 0x01000000
    WF5318_BR_EXPR_RPAREN_K = 21,   // c_wavefront_lower.c:7744/7753 ik == WF_TOK_RPAREN
    WF5318_BR_EXPR_STOP = 22,       // c_wavefront_lower.c:7758  (push_op | otop) == 0
    WF5318_BR_EXPR_PUSH_LT = 23,    // c_wavefront_lower.c:7760  push_op < 0x100000
    WF5318_BR_EXPR_REDUCE_LP = 24,  // c_wavefront_lower.c:7781  while (otop > thresh)
    WF5318_BR_EXPR_OSTK_POP = 25,   // c_wavefront_lower.c:7784  (d_osp & 0x3f) != 0
    WF5318_BR_EXPR_OP_KIND = 26,    // c_wavefront_lower.c:7793  (op_packed & 0x180) == 0
    WF5318_BR_EXPR_IS_ASSIGN = 27,  // c_wavefront_lower.c:7805  tok == WF_TOK_ASSIGN
    WF5318_BR_EXPR_BINOP_FAST = 28, // c_wavefront_lower.c:7853  fast binop check
    WF5318_BR_EXPR_SC_PUSH = 29,    // c_wavefront_lower.c:7934  (push_op & 0x80) != 0
    WF5318_BR_EXPR_OTOP_NZ = 30,    // c_wavefront_lower.c:7977  otop != 0
    WF5318_BR_CALL_LEAF_SEP = 31,   // c_wavefront_lower.c:5598  ak1 is , or )
    WF5318_BR_CALL_ARG_IDENT = 32,  // c_wavefront_lower.c:5602  ak == WF_TOK_IDENT
    WF5318_BR_CALL_ARG_RPAREN = 33, // c_wavefront_lower.c:5622  ak1 == WF_TOK_RPAREN
    WF5318_BR_CALL_DST_RAX = 34,    // c_wavefront_lower.c:5691  call_dst != WF_REG_RAX
    WF5318_BR_DECL_STAR = 35,       // c_wavefront_lower.c:13373 pk == WF_TOK_STAR
    WF5318_BR_SITE_COUNT = 36,
};

typedef struct WfC5318Header
{
    uint32_t magic;
    uint32_t version;
    uint32_t n_tus;
    uint32_t n_funcs;
    uint32_t n_stmts;
    uint32_t n_body_toks;
    uint32_t n_br_evs;
    uint32_t pad;
    uint64_t total_interior_toks;
    uint64_t total_full_body_toks;
    uint64_t total_mops_all;
} WfC5318Header;

typedef struct WfC5318Func
{
    uint32_t tu_idx;
    uint32_t body_len;      // body_end - body_start + 1 (incl. { })
    uint32_t interior_toks; // body_end - (body_start + 1)
    uint32_t tok_off;       // offset into body_toks[]
    uint32_t stmt_start;
    uint32_t stmt_count;
    uint32_t mops;
    uint32_t pad;
} WfC5318Func;

typedef struct WfC5318Stmt
{
    uint32_t fn_idx;
    uint32_t tu_idx;
    uint32_t tok_off;       // offset into body_toks[] (relative to corpus)
    uint32_t br_start;
    uint32_t reject_mask;
    uint16_t slen;          // consumed tokens p1 - p0
    uint16_t cond_len;      // for IF/WHILE, tokens from if/while through ')' inclusive
    uint16_t mops_emitted;
    uint16_t br_count;
    uint8_t stmt_cat;
    uint8_t flags;
    uint8_t k0;
    uint8_t n_expr_calls;
    uint8_t raw_kinds[16];
    uint8_t norm_kinds[16];
} WfC5318Stmt;
_Static_assert(sizeof(WfC5318Stmt) == 64u, "WfC5318Stmt must be 64 bytes");

typedef struct WfC5318Frame
{
    uint32_t fn_idx;
    uint32_t body_start_p;   // tile token index of first interior token
    uint32_t fn_tok_off;     // corpus body_toks offset of body_start_p
    uint32_t active_stmt;    // UINT32_MAX when none
    uint32_t p0;
    uint32_t br_start;
    uint64_t mops_before;
    uint32_t fn_ret_type;
    uint8_t snap_len;
    uint8_t stmt_cat;
    uint8_t flags;
    uint8_t n_expr_calls;
    WfBind snap_binds[16];
} WfC5318Frame;

typedef struct WfC5318State
{
    bool enabled;
    uint32_t cur_tu_idx;
    uint32_t depth;
    WfC5318Frame stack[16];

    WfC5318Func* funcs;
    uint32_t func_count;
    uint32_t func_cap;

    WfC5318Stmt* stmts;
    uint32_t stmt_count;
    uint32_t stmt_cap;

    uint8_t* body_toks;
    uint32_t body_tok_count;
    uint32_t body_tok_cap;

    uint8_t* br_evs;
    uint32_t br_ev_count;
    uint32_t br_ev_cap;

    uint64_t total_interior_toks;
    uint64_t total_full_body_toks;
    uint64_t total_mops_all;

    // Probe-side volatile identifier bitmap (reset per TU; marks any ident declared with volatile).
    uint8_t volatile_ident[BUSTER_WF_MAX_IDENTS];
} WfC5318State;

static WfC5318State g_c5318;

static inline uint8_t wf_c5318_norm_kind(uint8_t k)
{
    uint8_t out = k;
    if (k == WF_TOK_IDENT || k == WF_TOK_INT)
    {
        out = WF5318_NORM_ATOM;
    }
    else if (k >= WF_TOK_BITOR && k <= WF_TOK_STAR)
    {
        out = WF5318_NORM_BINOP;
    }
    else if (k == WF_TOK_ADD_ASSIGN || k == WF_TOK_SUB_ASSIGN ||
             k == WF_TOK_AND_ASSIGN || k == WF_TOK_OR_ASSIGN || k == WF_TOK_XOR_ASSIGN)
    {
        out = WF5318_NORM_OP_ASSIGN;
    }
    return out;
}

static inline bool wf_c5318_is_cf_tok(uint8_t k)
{
    return k == WF_TOK_KW_IF || k == WF_TOK_KW_ELSE || k == WF_TOK_KW_WHILE ||
           k == WF_TOK_KW_FOR || k == WF_TOK_KW_DO || k == WF_TOK_KW_SWITCH ||
           k == WF_TOK_KW_GOTO || k == WF_TOK_LAND || k == WF_TOK_LOR ||
           k == WF_TOK_QUESTION || k == WF_TOK_KW_CASE || k == WF_TOK_KW_DEFAULT ||
           k == WF_TOK_KW_BREAK || k == WF_TOK_KW_CONTINUE || k == WF_TOK_KW_ASM;
}

static void wf_c5318_log_br(uint8_t site, bool taken)
{
    if (!g_c5318.enabled || g_c5318.depth == 0u) return;
    if (g_c5318.br_ev_count >= g_c5318.br_ev_cap)
    {
        const uint32_t nc = g_c5318.br_ev_cap == 0u ? (1u << 20) : (g_c5318.br_ev_cap * 2u);
        g_c5318.br_evs = (uint8_t*)realloc(g_c5318.br_evs, nc);
        g_c5318.br_ev_cap = nc;
    }
    g_c5318.br_evs[g_c5318.br_ev_count++] = (uint8_t)((site << 1) | (taken ? 1u : 0u));
}

static void wf_c5318_mark_expr_call(void)
{
    if (!g_c5318.enabled || g_c5318.depth == 0u) return;
    WfC5318Frame* const fr = &g_c5318.stack[g_c5318.depth - 1u];
    fr->flags |= WF5318_SF_CALLED_EXPR;
    if (fr->n_expr_calls < 255u) fr->n_expr_calls += 1u;
}

static void wf_c5318_mark_cold_call(void)
{
    if (!g_c5318.enabled || g_c5318.depth == 0u) return;
    g_c5318.stack[g_c5318.depth - 1u].flags |= WF5318_SF_CALLED_COLD;
}

static void wf_c5318_mark_stock_bypass(void)
{
    if (!g_c5318.enabled || g_c5318.depth == 0u) return;
    g_c5318.stack[g_c5318.depth - 1u].flags |= WF5318_SF_STOCK_BYPASS;
}

static void wf_c5318_mark_volatile_id(uint32_t id)
{
    if (!g_c5318.enabled) return;
    if (id < BUSTER_WF_MAX_IDENTS) g_c5318.volatile_ident[id] = 1u;
}

static void wf_c5318_begin_tu(uint32_t tu_idx)
{
    if (!g_c5318.enabled) return;
    g_c5318.cur_tu_idx = tu_idx;
    memset(g_c5318.volatile_ident, 0, sizeof(g_c5318.volatile_ident));
}

// Read-only struct member lookup (zero mutation of eng->member_l1 or lazy structs).
static bool wf_c5318_lookup_member_ro(const WfEngine* eng, uint32_t struct_id, uint32_t field_id, uint32_t* out_ty)
{
    bool found = false;
    const uint32_t fkey = ((struct_id & 0x1fffu) << 19) | (field_id & 0x7ffffu);
    const uint32_t h = fkey * UINT32_C(0x9e3779b1);
    const WfMemberCache* const c = eng->member_l1 + (h >> (32u - BUSTER_WF_MEMB_L1_SHIFT));
    if (c->full_key == fkey)
    {
        *out_ty = wf_val_type(c->packed_val);
        found = true;
    }
    else
    {
        uint32_t idx = h >> (32u - BUSTER_WF_MEMB_SHIFT);
        for (uint32_t p = 0u; p < 128u && !found; p += 1u)
        {
            const WfMemberSet* const set = eng->members + idx;
            bool has_zero = false;
            for (uint32_t w = 0u; w < 4u; w += 1u)
            {
                if (set->full_key[w] == fkey)
                {
                    *out_ty = set->field_type[w];
                    found = true;
                    break;
                }
                if (set->full_key[w] == 0u) has_zero = true;
            }
            if (!found && has_zero) break;
            idx = (idx + 1u) & BUSTER_WF_MEMB_MASK;
        }
    }
    return found;
}

static void wf_c5318_func_enter(const WfEngine* eng, const WfTile* tile, uint32_t body_start, uint32_t body_end)
{
    if (!g_c5318.enabled) return;
    const uint32_t interior = (body_end > body_start + 1u) ? (body_end - (body_start + 1u)) : 0u;
    const uint32_t full_len = (body_end >= body_start) ? (body_end - body_start + 1u) : 0u;

    if (g_c5318.func_count >= g_c5318.func_cap)
    {
        const uint32_t nc = g_c5318.func_cap == 0u ? 4096u : (g_c5318.func_cap * 2u);
        g_c5318.funcs = (WfC5318Func*)realloc(g_c5318.funcs, (size_t)nc * sizeof(WfC5318Func));
        g_c5318.func_cap = nc;
    }
    if (g_c5318.body_tok_count + interior > g_c5318.body_tok_cap)
    {
        uint32_t nc = g_c5318.body_tok_cap == 0u ? (1u << 20) : g_c5318.body_tok_cap;
        while (nc < g_c5318.body_tok_count + interior) nc *= 2u;
        g_c5318.body_toks = (uint8_t*)realloc(g_c5318.body_toks, nc);
        g_c5318.body_tok_cap = nc;
    }

    const uint32_t fn_idx = g_c5318.func_count++;
    const uint32_t tok_off = g_c5318.body_tok_count;
    if (interior > 0u)
    {
        memcpy(g_c5318.body_toks + tok_off, tile->kind + body_start + 1u, interior);
        g_c5318.body_tok_count += interior;
    }

    g_c5318.funcs[fn_idx] = (WfC5318Func){
        .tu_idx = g_c5318.cur_tu_idx,
        .body_len = full_len,
        .interior_toks = interior,
        .tok_off = tok_off,
        .stmt_start = g_c5318.stmt_count,
        .stmt_count = 0u,
        .mops = (uint32_t)(eng->stats.total_mops + eng->mop_count),
        .pad = 0u,
    };
    g_c5318.total_interior_toks += interior;
    g_c5318.total_full_body_toks += full_len;

    if (g_c5318.depth < 16u)
    {
        WfC5318Frame* const fr = &g_c5318.stack[g_c5318.depth++];
        memset(fr, 0, sizeof(*fr));
        fr->fn_idx = fn_idx;
        fr->body_start_p = body_start + 1u;
        fr->fn_tok_off = tok_off;
        fr->active_stmt = UINT32_MAX;
        fr->fn_ret_type = eng->fn_ret_type;
    }
}

static void wf_c5318_func_leave(const WfEngine* eng)
{
    if (!g_c5318.enabled || g_c5318.depth == 0u) return;
    WfC5318Frame* const fr = &g_c5318.stack[--g_c5318.depth];
    WfC5318Func* const fn = &g_c5318.funcs[fr->fn_idx];
    const uint64_t mops_now = eng->stats.total_mops + eng->mop_count;
    fn->mops = (uint32_t)(mops_now - (uint64_t)fn->mops);
    fn->stmt_count = g_c5318.stmt_count - fn->stmt_start;
    g_c5318.total_mops_all += fn->mops;
}

// Nested ({ ... }) body recursion guard: push/pop frame without creating a fake top-level function.
static void wf_c5318_nested_body_enter(void)
{
    if (!g_c5318.enabled) return;
    if (g_c5318.depth < 16u)
    {
        WfC5318Frame* const fr = &g_c5318.stack[g_c5318.depth++];
        memset(fr, 0, sizeof(*fr));
        fr->fn_idx = UINT32_MAX;
        fr->active_stmt = UINT32_MAX;
    }
}

static void wf_c5318_nested_body_leave(void)
{
    if (!g_c5318.enabled || g_c5318.depth == 0u) return;
    g_c5318.depth -= 1u;
}

static void wf_c5318_stmt_begin(const WfEngine* eng, const WfTile* tile, uint32_t p, uint32_t body_end)
{
    if (!g_c5318.enabled || g_c5318.depth == 0u) return;
    WfC5318Frame* const fr = &g_c5318.stack[g_c5318.depth - 1u];
    if (fr->fn_idx == UINT32_MAX) return; // inside ({...}) stmt-expr, keep events attributed to outer stmt!
    fr->p0 = p;
    fr->br_start = g_c5318.br_ev_count;
    fr->mops_before = eng->stats.total_mops + eng->mop_count;
    fr->flags = (tile->brace_depth[p] == 1u ? WF5318_SF_BD1 : 0u) |
                (g_c5318.funcs[fr->fn_idx].body_len > 64u ? WF5318_SF_IN_GT64 : 0u);
    fr->n_expr_calls = 0u;
    fr->stmt_cat = WF5318_CAT_EXPR_STMT;
    fr->fn_ret_type = eng->fn_ret_type;

    const uint32_t avail = (body_end > p) ? (body_end - p) : 0u;
    const uint32_t sl = avail < 16u ? avail : 16u;
    fr->snap_len = (uint8_t)sl;
    const uint8_t* const kinds = tile->kind;
    const uint32_t* const datas = tile->data;
    for (uint32_t j = 0u; j < sl; j += 1u)
    {
        if (kinds[p + j] == WF_TOK_IDENT)
        {
            const uint32_t id = datas[p + j];
            fr->snap_binds[j] = id < BUSTER_WF_MAX_IDENTS ? eng->binds[id] : 0u;
        }
        else
        {
            fr->snap_binds[j] = 0u;
        }
    }
}

static inline uint32_t wf_c5318_check_scalar_ptr_ty(uint32_t ty)
{
    uint32_t rej = 0u;
    if (wf_ty_is_bitfield(ty)) rej |= WF5318_REJ_BITFIELD;
    else if (wf_ty_is_float(ty) || wf_ty_is_ldouble(ty)) rej |= WF5318_REJ_FLOAT;
    else if ((ty & BUSTER_WF_TY_STRUCT) != 0u && (ty & BUSTER_WF_TY_PTR_MASK) == 0u) rej |= WF5318_REJ_STRUCT_BYVAL;
    else
    {
        const uint32_t rm = (ty & BUSTER_WF_TY_PTR_MASK) != 0u ? BUSTER_WF_TY_ARRAY : ~7u;
        if ((ty & rm) != 0u) rej |= WF5318_REJ_ARRAY_NONSCALAR;
    }
    return rej;
}

// Compute exact runtime fast-type eligibility for a candidate slice [p0, p0 + len).
static uint32_t wf_c5318_eval_fast_elig(
    const WfEngine* eng, const WfTile* tile, const WfC5318Frame* fr,
    uint32_t p0, uint32_t len, uint8_t stmt_cat)
{
    uint32_t rej = 0u;
    const uint8_t* const kinds = tile->kind;
    const uint32_t* const datas = tile->data;

    if (stmt_cat == WF5318_CAT_LOCAL_DECL_KW || stmt_cat == WF5318_CAT_LOCAL_DECL_TDEF ||
        stmt_cat == WF5318_CAT_LOCAL_DECL_COLD)
    {
        rej |= WF5318_REJ_LOCAL_DECL;
    }

    // Track per-position resolved operand type and value flags for binop/assign/return checks.
    uint32_t pos_ty[16];
    uint8_t pos_flags[16]; // bit0=valid_val, bit1=is_lval, bit2=is_imm, bit3=is_reg
    memset(pos_ty, 0, sizeof(pos_ty));
    memset(pos_flags, 0, sizeof(pos_flags));

    // Identify local decl variable position (skip pre-decl binding check on the declared var name).
    uint32_t decl_var_pos = 255u;
    if (stmt_cat == WF5318_CAT_LOCAL_DECL_KW)
    {
        for (uint32_t j = 0u; j < len; j += 1u)
        {
            if (kinds[p0 + j] == WF_TOK_IDENT)
            {
                decl_var_pos = j;
                break;
            }
        }
    }
    else if (stmt_cat == WF5318_CAT_LOCAL_DECL_TDEF)
    {
        // First IDENT is typedef; next IDENT (past optional * / const / volatile) is declared var.
        for (uint32_t j = 1u; j < len; j += 1u)
        {
            if (kinds[p0 + j] == WF_TOK_IDENT)
            {
                decl_var_pos = j;
                break;
            }
        }
    }

    for (uint32_t j = 0u; j < len; j += 1u)
    {
        const uint8_t k = kinds[p0 + j];
        const uint8_t kn = (j + 1u < len) ? kinds[p0 + j + 1u] : WF_TOK_EOF;
        const uint8_t kp = (j > 0u) ? kinds[p0 + j - 1u] : WF_TOK_EOF;

        if (k == WF_TOK_FLOAT || k == WF_TOK_KW_FLOAT || k == WF_TOK_KW_DOUBLE)
        {
            rej |= WF5318_REJ_FLOAT;
        }
        else if (k == WF_TOK_INT64)
        {
            rej |= WF5318_REJ_INT64_LIT;
        }
        else if (k == WF_TOK_STR)
        {
            rej |= WF5318_REJ_STR_LIT;
        }
        else if (k == WF_TOK_CHAR)
        {
            rej |= WF5318_REJ_CHAR_LIT;
            pos_ty[j] = 2u;
            pos_flags[j] = 1u | 4u;
        }
        else if (k == WF_TOK_KW_VOLATILE)
        {
            rej |= WF5318_REJ_VOLATILE;
        }
        else if (k == WF_TOK_KW_STRUCT || k == WF_TOK_KW_UNION)
        {
            rej |= WF5318_REJ_STRUCT_BYVAL;
        }
        else if (k == WF_TOK_KW_INT128 || k == WF_TOK_KW_BOOL || k == WF_TOK_KW_COMPLEX)
        {
            rej |= WF5318_REJ_ARRAY_NONSCALAR;
        }
        else if (k == WF_TOK_KW_SIZEOF || k == WF_TOK_KW_ALIGNOF || k == WF_TOK_KW_GENERIC ||
                 k == WF_TOK_KW_TYPEOF || k >= WF_TOK_KW_BUILTIN_VA_START ||
                 (stmt_cat != WF5318_CAT_LOCAL_DECL_KW && k >= WF_TOK_KW_VOID && k <= WF_TOK_KW_RESTRICT))
        {
            rej |= WF5318_REJ_CAST_OR_SIZEOF;
        }
        else if (k == WF_TOK_SLASH || k == WF_TOK_PERCENT ||
                 k == WF_TOK_MUL_ASSIGN || k == WF_TOK_DIV_ASSIGN || k == WF_TOK_MOD_ASSIGN ||
                 k == WF_TOK_SHL_ASSIGN || k == WF_TOK_SHR_ASSIGN)
        {
            rej |= WF5318_REJ_SLOW_OP;
        }
        else if (k == WF_TOK_LBRACKET)
        {
            rej |= WF5318_REJ_SUBSCRIPT;
        }
        else if (k == WF_TOK_INT)
        {
            pos_ty[j] = 2u;
            pos_flags[j] = 1u | 4u; // valid + imm
        }
        else if (k == WF_TOK_IDENT)
        {
            const uint32_t id = datas[p0 + j];
            if (j > 0u && (kp == WF_TOK_ARROW || kp == WF_TOK_DOT))
            {
                // Struct/union member field lookup using base expression at j-2.
                if (j >= 2u && (pos_flags[j - 2u] & 1u) != 0u)
                {
                    const uint32_t bty = pos_ty[j - 2u];
                    const bool base_ok = (kp == WF_TOK_ARROW)
                                             ? ((bty & BUSTER_WF_TY_PTR_MASK) != 0u && (bty & BUSTER_WF_TY_STRUCT) != 0u &&
                                                (bty & BUSTER_WF_TY_ARRAY) == 0u)
                                             : ((bty & BUSTER_WF_TY_STRUCT) != 0u && (bty & BUSTER_WF_TY_PTR_MASK) == 0u);
                    uint32_t fty = 0u;
                    if (base_ok && wf_c5318_lookup_member_ro(eng, (bty & BUSTER_WF_TY_SID_MASK) >> BUSTER_WF_TY_ID_SHIFT, id, &fty))
                    {
                        pos_ty[j] = fty;
                        pos_flags[j] = 1u | 2u; // valid + lval
                        if (kn == WF_TOK_LPAREN)
                        {
                            rej |= WF5318_REJ_HAS_CALL | WF5318_REJ_CALL_COLD;
                        }
                        else if (kn != WF_TOK_ARROW && kn != WF_TOK_DOT)
                        {
                            rej |= wf_c5318_check_scalar_ptr_ty(fty);
                        }
                    }
                    else
                    {
                        rej |= WF5318_REJ_FIELD_UNRES;
                    }
                }
                else
                {
                    rej |= WF5318_REJ_FIELD_UNRES;
                }
            }
            else if (j == decl_var_pos)
            {
                // Declared local variable in `int x = ...;`: check post-decl live bind!
                const WfBind nb = id < BUSTER_WF_MAX_IDENTS ? eng->binds[id] : 0u;
                const uint32_t ty = wf_val_type(nb);
                pos_ty[j] = ty;
                pos_flags[j] = wf_bind_is_fast(nb) ? (1u | (wf_val_is_lval(nb) ? 2u : 8u)) : 0u;
                rej |= wf_c5318_check_scalar_ptr_ty(ty);
            }
            else
            {
                const WfBind b = j < fr->snap_len ? fr->snap_binds[j] : 0u;
                const uint32_t bk = wf_bind_sym_kind(b);
                if (id < BUSTER_WF_MAX_IDENTS && g_c5318.volatile_ident[id] != 0u)
                {
                    rej |= WF5318_REJ_VOLATILE;
                }
                if (bk == WF_SYM_TYPEDEF)
                {
                    rej |= WF5318_REJ_TYPEDEF;
                }
                else if (kn == WF_TOK_LPAREN)
                {
                    rej |= WF5318_REJ_HAS_CALL;
                    if (bk == WF_SYM_FUNC)
                    {
                        const uint32_t rty = wf_val_type(b);
                        const bool needs_full = ((b >> 32) & 1u) != 0u;
                        if (needs_full) rej |= WF5318_REJ_CALL_COLD;
                        if (wf_ty_is_float(rty) || wf_ty_is_ldouble(rty)) rej |= WF5318_REJ_FLOAT | WF5318_REJ_CALL_COLD;
                        else if ((rty & BUSTER_WF_TY_STRUCT) != 0u && (rty & BUSTER_WF_TY_PTR_MASK) == 0u)
                            rej |= WF5318_REJ_STRUCT_BYVAL | WF5318_REJ_CALL_COLD;
                        else if (wf_ty_is_i128(rty)) rej |= WF5318_REJ_ARRAY_NONSCALAR | WF5318_REJ_CALL_COLD;
                        pos_ty[j] = rty;
                        pos_flags[j] = 1u | 8u;
                    }
                    else
                    {
                        rej |= WF5318_REJ_CALL_COLD;
                        if (!wf_bind_is_fast(b)) rej |= WF5318_REJ_GLOBAL_OR_TLS;
                    }
                }
                else
                {
                    if (!wf_bind_is_fast(b))
                    {
                        rej |= WF5318_REJ_GLOBAL_OR_TLS;
                    }
                    const uint32_t ty = wf_val_type(b);
                    pos_ty[j] = ty;
                    pos_flags[j] = 1u | (wf_val_is_lval(b) ? 2u : 0u) | (wf_val_is_imm(b) ? 4u : 0u) |
                                   ((!wf_val_is_lval(b) && !wf_val_is_imm(b)) ? 8u : 0u);
                    if (kn != WF_TOK_ARROW && kn != WF_TOK_DOT)
                    {
                        rej |= wf_c5318_check_scalar_ptr_ty(ty);
                    }
                }
            }
        }
        else if (k == WF_TOK_STAR || k == WF_TOK_AMP)
        {
            // Detect unary *p or &x (not binary a * b / a & b).
            const bool is_unary = (j == 0u) || (kp != WF_TOK_IDENT && kp != WF_TOK_INT && kp != WF_TOK_RPAREN && kp != WF_TOK_RBRACKET);
            if (is_unary && stmt_cat != WF5318_CAT_LOCAL_DECL_KW)
            {
                rej |= WF5318_REJ_DEREF_OR_ADDR;
            }
        }
    }

    // Check operator-level fast rules (pointer arithmetic, widening/narrowing, shifts, return type).
    if (stmt_cat == WF5318_CAT_RETURN_STMT && len > 2u)
    {
        const uint32_t fty = fr->fn_ret_type;
        if ((fty & BUSTER_WF_TY_VOID) == 0u || (fty & BUSTER_WF_TY_PTR_MASK) != 0u)
        {
            rej |= wf_c5318_check_scalar_ptr_ty(fty);
            if (len == 3u && (pos_flags[1] & 1u) != 0u)
            {
                const uint32_t fsz = wf_ty_size_log2(fty);
                const uint32_t rsz = wf_ty_size_log2(pos_ty[1]);
                if (fsz == 3u && rsz < 3u && (pos_flags[1] & 4u) == 0u) rej |= WF5318_REJ_WIDEN_NARROW;
            }
            else if (len == 5u && (kinds[p0 + 2u] == WF_TOK_ARROW || kinds[p0 + 2u] == WF_TOK_DOT) &&
                     (pos_flags[3] & 1u) != 0u)
            {
                const uint32_t fsz = wf_ty_size_log2(fty);
                const uint32_t rsz = wf_ty_size_log2(pos_ty[3]);
                if (fsz == 3u && rsz < 3u) rej |= WF5318_REJ_WIDEN_NARROW;
            }
        }
    }

    // Check assignment / op-assign / binop / inc-dec fast rules on resolved operands.
    for (uint32_t j = 0u; j < len; j += 1u)
    {
        const uint8_t k = kinds[p0 + j];
        if (k == WF_TOK_ASSIGN && j >= 1u && j + 1u < len && (pos_flags[j - 1u] & 1u) != 0u)
        {
            const uint32_t lty = pos_ty[j - 1u];
            const uint32_t lsz = wf_ty_size_log2(lty);
            const bool l_is_reg = (pos_flags[j - 1u] & 8u) != 0u;
            if (l_is_reg && lsz < 2u) rej |= WF5318_REJ_WIDEN_NARROW;
            // Simple single-atom (`= atom ;`) or member (`= p->f ;`) RHS widen check.
            if (j + 3u == len && (pos_flags[j + 1u] & 1u) != 0u)
            {
                const uint32_t rsz = wf_ty_size_log2(pos_ty[j + 1u]);
                const bool r_imm = (pos_flags[j + 1u] & 4u) != 0u;
                if (lsz == 3u && rsz < 3u && !r_imm) rej |= WF5318_REJ_WIDEN_NARROW;
            }
            else if (j + 5u == len && (kinds[p0 + j + 2u] == WF_TOK_ARROW || kinds[p0 + j + 2u] == WF_TOK_DOT) &&
                     (pos_flags[j + 3u] & 1u) != 0u)
            {
                const uint32_t rsz = wf_ty_size_log2(pos_ty[j + 3u]);
                if (lsz == 3u && rsz < 3u) rej |= WF5318_REJ_WIDEN_NARROW;
            }
        }
        else if (k == WF_TOK_ADD_ASSIGN || k == WF_TOK_SUB_ASSIGN ||
                 k == WF_TOK_AND_ASSIGN || k == WF_TOK_OR_ASSIGN || k == WF_TOK_XOR_ASSIGN)
        {
            if (j >= 1u && (pos_flags[j - 1u] & 1u) != 0u)
            {
                const uint32_t lty = pos_ty[j - 1u];
                if ((lty & BUSTER_WF_TY_PTR_MASK) != 0u) rej |= WF5318_REJ_PTR_ARITH;
                const uint32_t lsz = wf_ty_size_log2(lty);
                if (lsz < 2u) rej |= WF5318_REJ_WIDEN_NARROW;
            }
        }
        else if (k == WF_TOK_INC || k == WF_TOK_DEC)
        {
            const uint32_t op_pos = (j > 0u && (pos_flags[j - 1u] & 1u) != 0u) ? (j - 1u)
                                                                               : ((j + 1u < len && (pos_flags[j + 1u] & 1u) != 0u) ? (j + 1u) : 255u);
            if (op_pos != 255u)
            {
                const uint32_t oty = pos_ty[op_pos];
                if ((oty & BUSTER_WF_TY_PTR_MASK) != 0u) rej |= WF5318_REJ_PTR_ARITH;
                if (wf_ty_size_log2(oty) < 2u) rej |= WF5318_REJ_WIDEN_NARROW;
            }
        }
        else if (k >= WF_TOK_BITOR && k <= WF_TOK_STAR && j >= 1u && j + 1u < len)
        {
            // Binary operator check (skip unary + - * &).
            const uint8_t kp = kinds[p0 + j - 1u];
            const bool is_bin = (kp == WF_TOK_IDENT || kp == WF_TOK_INT || kp == WF_TOK_RPAREN || kp == WF_TOK_RBRACKET);
            uint32_t rpos = j + 1u;
            if (j + 3u < len && (kinds[p0 + j + 2u] == WF_TOK_ARROW || kinds[p0 + j + 2u] == WF_TOK_DOT)) rpos = j + 3u;
            if (is_bin && (pos_flags[j - 1u] & 1u) != 0u && (pos_flags[rpos] & 1u) != 0u)
            {
                const uint32_t lty = pos_ty[j - 1u];
                const uint32_t rty = pos_ty[rpos];
                const bool is_cmp = (k >= WF_TOK_EQ && k <= WF_TOK_GE);
                if (!is_cmp && (((lty | rty) & BUSTER_WF_TY_PTR_MASK) != 0u)) rej |= WF5318_REJ_PTR_ARITH;
                const uint32_t l_eff = (lty & BUSTER_WF_TY_PTR_MASK) != 0u ? 7u : ((lty & 3u) < 2u ? 2u : (lty & 7u));
                const uint32_t r_eff = (rty & BUSTER_WF_TY_PTR_MASK) != 0u ? 7u : ((rty & 3u) < 2u ? 2u : (rty & 7u));
                const bool r_imm = (pos_flags[rpos] & 4u) != 0u;
                if (((l_eff ^ r_eff) & 1u) != 0u && !((l_eff & 1u) != 0u && r_imm)) rej |= WF5318_REJ_WIDEN_NARROW;
                if ((k == WF_TOK_SHL || k == WF_TOK_SHR) && !r_imm) rej |= WF5318_REJ_WIDEN_NARROW;
            }
        }
    }

    return rej;
}

static void wf_c5318_stmt_end(
    const WfEngine* eng, const WfTile* tile, uint32_t p1, uint32_t body_end,
    uint8_t stmt_cat, uint32_t cond_end_p)
{
    if (!g_c5318.enabled || g_c5318.depth == 0u) return;
    WfC5318Frame* const fr = &g_c5318.stack[g_c5318.depth - 1u];
    if (fr->fn_idx == UINT32_MAX) return;

    const uint32_t p0 = fr->p0;
    const uint32_t slen = (p1 >= p0) ? (p1 - p0) : 0u;
    const uint8_t* const kinds = tile->kind;

    if (g_c5318.stmt_count >= g_c5318.stmt_cap)
    {
        const uint32_t nc = g_c5318.stmt_cap == 0u ? 32768u : (g_c5318.stmt_cap * 2u);
        g_c5318.stmts = (WfC5318Stmt*)realloc(g_c5318.stmts, (size_t)nc * sizeof(WfC5318Stmt));
        g_c5318.stmt_cap = nc;
    }

    WfC5318Stmt st;
    memset(&st, 0, sizeof(st));
    st.fn_idx = fr->fn_idx;
    st.tu_idx = g_c5318.cur_tu_idx;
    st.tok_off = fr->fn_tok_off + (p0 >= fr->body_start_p ? (p0 - fr->body_start_p) : 0u);
    st.br_start = fr->br_start;
    const uint32_t brc = g_c5318.br_ev_count - fr->br_start;
    st.br_count = (uint16_t)(brc > 65535u ? 65535u : brc);
    st.slen = (uint16_t)(slen > 65535u ? 65535u : slen);
    const uint64_t mops_now = eng->stats.total_mops + eng->mop_count;
    const uint64_t dm = (mops_now >= fr->mops_before) ? (mops_now - fr->mops_before) : 0u;
    st.mops_emitted = (uint16_t)(dm > 65535u ? 65535u : dm);
    st.stmt_cat = stmt_cat;
    st.flags = fr->flags;
    st.k0 = (p0 < body_end) ? kinds[p0] : 0u;
    st.n_expr_calls = fr->n_expr_calls;

    // Check semi_mask exactness (self-contained bit-scan matching wf_next_bit).
    uint32_t semi = body_end;
    {
        uint32_t w = p0 >> 6;
        const uint32_t w_end = (body_end + 63u) >> 6;
        uint64_t bits = tile->semi_mask[w] & (~UINT64_C(0) << (p0 & 63u));
        while (bits == 0u && w + 1u < w_end)
        {
            w += 1u;
            bits = tile->semi_mask[w];
        }
        if (bits != 0u)
        {
            const uint32_t pos = (w << 6) + (uint32_t)__builtin_ctzll(bits);
            if (pos < body_end) semi = pos;
        }
    }
    if (semi < body_end && semi + 1u == p1)
    {
        st.flags |= WF5318_SF_SEMI_MATCH;
    }

    uint32_t cand_len = 0u;
    if (stmt_cat == WF5318_CAT_IF_HDR || stmt_cat == WF5318_CAT_WHILE_HDR)
    {
        const uint32_t clen = (cond_end_p > p0) ? (cond_end_p - p0) : 0u;
        st.cond_len = (uint16_t)(clen > 65535u ? 65535u : clen);
        if (clen >= 4u && clen <= 16u && kinds[p0 + 1u] == WF_TOK_LPAREN && kinds[cond_end_p - 1u] == WF_TOK_RPAREN)
        {
            bool ok = true;
            for (uint32_t j = 2u; j + 1u < clen; j += 1u)
            {
                const uint8_t kj = kinds[p0 + j];
                if (kj == WF_TOK_LBRACE || kj == WF_TOK_RBRACE || wf_c5318_is_cf_tok(kj))
                {
                    ok = false;
                    break;
                }
            }
            if (ok)
            {
                st.flags |= WF5318_SF_IF_LE16;
                cand_len = clen;
            }
        }
    }
    else if (stmt_cat == WF5318_CAT_EXPR_STMT || stmt_cat == WF5318_CAT_RETURN_STMT ||
             stmt_cat == WF5318_CAT_LOCAL_DECL_KW || stmt_cat == WF5318_CAT_LOCAL_DECL_TDEF ||
             stmt_cat == WF5318_CAT_LOCAL_DECL_COLD)
    {
        if (slen >= 2u && slen <= 16u && kinds[p1 - 1u] == WF_TOK_SEMI)
        {
            bool ok = true;
            for (uint32_t j = 0u; j < slen; j += 1u)
            {
                const uint8_t kj = kinds[p0 + j];
                if (kj == WF_TOK_LBRACE || kj == WF_TOK_RBRACE || wf_c5318_is_cf_tok(kj))
                {
                    ok = false;
                    break;
                }
            }
            if (ok)
            {
                st.flags |= WF5318_SF_STRAIGHT_LE16;
                cand_len = slen;
            }
        }
    }

    if (cand_len > 0u)
    {
        for (uint32_t j = 0u; j < cand_len && j < 16u; j += 1u)
        {
            const uint8_t kj = kinds[p0 + j];
            st.raw_kinds[j] = kj;
            st.norm_kinds[j] = wf_c5318_norm_kind(kj);
        }
        st.reject_mask = wf_c5318_eval_fast_elig(eng, tile, fr, p0, cand_len, stmt_cat);
    }
    else
    {
        st.reject_mask = WF5318_REJ_NOT_CAND;
    }

    g_c5318.stmts[g_c5318.stmt_count++] = st;
}

static bool wf_c5318_write_dump(const char* path, uint32_t n_tus)
{
    FILE* const f = fopen(path, "wb");
    if (f == NULL) return false;
    const WfC5318Header hdr = {
        .magic = WF5318_MAGIC,
        .version = WF5318_VERSION,
        .n_tus = n_tus,
        .n_funcs = g_c5318.func_count,
        .n_stmts = g_c5318.stmt_count,
        .n_body_toks = g_c5318.body_tok_count,
        .n_br_evs = g_c5318.br_ev_count,
        .pad = 0u,
        .total_interior_toks = g_c5318.total_interior_toks,
        .total_full_body_toks = g_c5318.total_full_body_toks,
        .total_mops_all = g_c5318.total_mops_all,
    };
    bool ok = fwrite(&hdr, sizeof(hdr), 1u, f) == 1u;
    if (ok && hdr.n_funcs > 0u) ok = fwrite(g_c5318.funcs, sizeof(WfC5318Func), hdr.n_funcs, f) == hdr.n_funcs;
    if (ok && hdr.n_stmts > 0u) ok = fwrite(g_c5318.stmts, sizeof(WfC5318Stmt), hdr.n_stmts, f) == hdr.n_stmts;
    if (ok && hdr.n_body_toks > 0u) ok = fwrite(g_c5318.body_toks, 1u, hdr.n_body_toks, f) == hdr.n_body_toks;
    if (ok && hdr.n_br_evs > 0u) ok = fwrite(g_c5318.br_evs, 1u, hdr.n_br_evs, f) == hdr.n_br_evs;
    fclose(f);
    return ok;
}

#endif // BUSTER_C_WAVEFRONT_5318_CENSUS_H
