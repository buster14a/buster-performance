// Standalone C analyzer for buster14a/buster#5484 Census V4-B.
// Reads binary V4B1 trace produced by buster-wf-v4b-census and outputs:
//   Part 1: Parameterized multi-token SIMD idiom coverage (64-tok structural masks, 50 shapes, Top-8/16/32)
//   Part 2: Exact empirical Shannon entropy (H0, H1, H2, H4 plug-in + Miller-Madow + prequential)
//           BEFORE and AFTER 64-tok AVX-512 structural pre-classifier descriptor D,
//           plus 39-site TAGE-lite simulation for Bucket B branch-miss reducibility proof
//   Part 3: Syntactic lookahead CDF (bytes & tokens) in FUNC_BODY & FILE_SCOPE + amp_mask feasibility
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Mirror WfTokKind constants from c_wavefront_base.h
enum
{
    TOK_EOF = 0, TOK_IDENT = 1, TOK_INT = 2, TOK_STR = 3, TOK_CHAR = 4, TOK_INT64 = 5, TOK_FLOAT = 6,
    TOK_LPAREN = 16, TOK_RPAREN = 17, TOK_LBRACE = 18, TOK_RBRACE = 19,
    TOK_LBRACKET = 20, TOK_RBRACKET = 21, TOK_SEMI = 22, TOK_COMMA = 23,
    TOK_COLON = 24, TOK_QUESTION = 25, TOK_DOT = 26, TOK_ARROW = 27, TOK_BITNOT = 28,
    TOK_ASSIGN = 32, TOK_ADD_ASSIGN = 33, TOK_SUB_ASSIGN = 34, TOK_MUL_ASSIGN = 35,
    TOK_DIV_ASSIGN = 36, TOK_MOD_ASSIGN = 37, TOK_AND_ASSIGN = 38, TOK_OR_ASSIGN = 39,
    TOK_XOR_ASSIGN = 40, TOK_SHL_ASSIGN = 41, TOK_SHR_ASSIGN = 42,
    TOK_LOR = 43, TOK_LAND = 44, TOK_BITOR = 45, TOK_BITXOR = 46, TOK_AMP = 47,
    TOK_EQ = 48, TOK_NE = 49, TOK_LT = 50, TOK_LE = 51, TOK_GT = 52, TOK_GE = 53,
    TOK_SHL = 54, TOK_SHR = 55, TOK_PLUS = 56, TOK_MINUS = 57, TOK_STAR = 58, TOK_SLASH = 59, TOK_PERCENT = 60,
    TOK_LNOT = 61, TOK_DEC = 62, TOK_INC = 63,
    TOK_KW_VOID = 65, TOK_KW_RETURN = 82, TOK_KW_IF = 83, TOK_KW_ELSE = 84,
    TOK_KW_WHILE = 85, TOK_KW_FOR = 86, TOK_KW_DO = 87, TOK_KW_BREAK = 88,
    TOK_KW_CONTINUE = 89, TOK_KW_SWITCH = 90, TOK_KW_CASE = 91, TOK_KW_DEFAULT = 92,
    TOK_KW_SIZEOF = 93, TOK_KW_GOTO = 94, TOK_KW_BOOL = 95, TOK_KW_FLOAT = 96, TOK_KW_DOUBLE = 97,
    TOK_KW_ALIGNOF = 100, TOK_KW_INT128 = 106, TOK_KW_TYPEOF = 111
};

enum
{
    V4B_CAT_EXPR = 0, V4B_CAT_RETURN = 1, V4B_CAT_DECL_KW = 2, V4B_CAT_DECL_TDEF = 3,
    V4B_CAT_IF_HDR = 4, V4B_CAT_WHILE_HDR = 5, V4B_CAT_FOR_HDR = 6, V4B_CAT_SWITCH_HDR = 7,
    V4B_CAT_CASE_DEFAULT = 8, V4B_CAT_BRK_CONT_GOTO = 9, V4B_CAT_LABEL = 10,
    V4B_CAT_RBRACE = 11, V4B_CAT_LBRACE = 12, V4B_CAT_VOID_ZERO = 13, V4B_CAT_EMPTY_SEMI = 14,
    V4B_CAT_CTRL_OTHER = 15,
};

#define V4B_BR_SITE_COUNT 39u

static const char* const g_br_names[V4B_BR_SITE_COUNT] = {
    "STMT_IDENT", "STMT_TDEF", "STMT_MICRO", "STMT_RBRACE", "STMT_ELSE_FR",
    "STMT_ELSE_KW", "STMT_IFWHILE", "STMT_IF_LBRACE", "STMT_LPAREN", "STMT_RETURN",
    "STMT_DECL_KW", "EXPR_IDENT", "EXPR_LPAREN_CALL", "EXPR_ATOM_POST", "EXPR_INT",
    "EXPR_UNARY", "EXPR_CAST_ID", "EXPR_CAST_TDEF", "EXPR_POST_LOOP", "EXPR_POST_MEMB",
    "EXPR_ARROW_DOT", "EXPR_MEMB_L1", "EXPR_RPAREN_D", "EXPR_RPAREN_K", "EXPR_STOP",
    "EXPR_PUSH_LT", "EXPR_REDUCE_LP", "EXPR_OSTK_POP", "EXPR_OP_KIND", "EXPR_IS_ASSIGN",
    "EXPR_BINOP_FAST", "EXPR_SC_PUSH", "EXPR_OTOP_NZ", "CALL_LEAF_SEP", "CALL_ARG_IDENT",
    "CALL_ARG_RPAREN", "DECL_STAR", "COND_CC", "CALL_REG_LOOP"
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

typedef struct WfV4bTok { uint8_t kind; uint8_t bytes; } WfV4bTok;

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
    uint8_t amp_cat;
    uint16_t pad0;
} WfV4bFunc;

typedef struct WfV4bFsItem
{
    uint32_t disambig_toks;
    uint32_t disambig_bytes;
    uint32_t full_toks;
    uint32_t full_bytes;
    uint8_t fs_kind;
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

typedef struct WfV4bFileHeader
{
    char magic[4];
    uint32_t n_toks;
    uint32_t n_stmts;
    uint32_t n_brs;
    uint32_t n_funcs;
    uint32_t n_fs_items;
    uint32_t n_amp_dists;
    uint32_t reserved;
} WfV4bFileHeader;

// 49 clean parameterized multi-token idiom shapes + fallback
enum
{
    SH_ASSIGN_LOC_LEAF = 0,
    SH_ASSIGN_LOC_1OP,
    SH_ASSIGN_LOC_2OP,
    SH_ASSIGN_LOC_CALL,
    SH_ASSIGN_LOC_CAST,
    SH_ASSIGN_LOC_OPEQ_LEAF,
    SH_ASSIGN_LOC_OPEQ_OPCALL,
    SH_ASSIGN_MEMB1_LEAF,
    SH_ASSIGN_MEMB1_OP,
    SH_ASSIGN_MEMB1_CALL,
    SH_ASSIGN_MEMB1_OPEQ,
    SH_ASSIGN_MEMBCH_LEAF,
    SH_ASSIGN_MEMBCH_OPCALL,
    SH_ASSIGN_IDX1_LEAF,
    SH_ASSIGN_IDX1_OPCALL,
    SH_ASSIGN_IDXMEMB_LEAF,
    SH_ASSIGN_IDXMEMB_OPCALL,
    SH_ASSIGN_DEREF_SIMPLE,
    SH_INCDEC_STMT,
    SH_IF_SIMPLE_BRACE,
    SH_IF_SIMPLE_RET,
    SH_IF_SIMPLE_GOTO,
    SH_IF_SIMPLE_BRKCONT,
    SH_IF_SIMPLE_UNBRACED,
    SH_IF_CALL_OR_ASSIGN,
    SH_FOR_CANON_COUNT,
    SH_FOR_SIMPLE_GEN,
    SH_WHILE_SIMPLE,
    SH_RET_VOID,
    SH_RET_LEAF,
    SH_RET_OP,
    SH_RET_CALL,
    SH_SWITCH_SIMPLE,
    SH_CASE_DEFAULT,
    SH_BRK_CONT_GOTO_LBL,
    SH_CALL_STMT_SIMPLE,
    SH_DECL_INIT_LEAF,
    SH_DECL_INIT_OP,
    SH_DECL_INIT_CALL,
    SH_DECL_INIT_ZERO,
    SH_DECL_NOINIT,
    // Structural trivial (excluded from "idiom" numerator, tracked for 100% reconciliation)
    SH_BRACES,
    SH_VOID0_EMPTY,
    // Non-idiom complex tail
    SH_COMPLEX_ASSIGN,
    SH_COMPLEX_CALL_STMT,
    SH_COMPLEX_CTRL_HDR,
    SH_COMPLEX_RET,
    SH_COMPLEX_DECL,
    SH_COMPLEX_OTHER,
    SH_COUNT
};

static const char* const g_shape_names[SH_COUNT] = {
    "ASSIGN_LOC_LEAF", "ASSIGN_LOC_1OP", "ASSIGN_LOC_2OP", "ASSIGN_LOC_CALL", "ASSIGN_LOC_CAST",
    "ASSIGN_LOC_OPEQ_LEAF", "ASSIGN_LOC_OPEQ_OPCALL",
    "ASSIGN_MEMB1_LEAF", "ASSIGN_MEMB1_OP", "ASSIGN_MEMB1_CALL", "ASSIGN_MEMB1_OPEQ",
    "ASSIGN_MEMBCH_LEAF", "ASSIGN_MEMBCH_OPCALL",
    "ASSIGN_IDX1_LEAF", "ASSIGN_IDX1_OPCALL", "ASSIGN_IDXMEMB_LEAF", "ASSIGN_IDXMEMB_OPCALL",
    "ASSIGN_DEREF_SIMPLE", "INCDEC_STMT",
    "IF_SIMPLE_BRACE", "IF_SIMPLE_RET", "IF_SIMPLE_GOTO", "IF_SIMPLE_BRKCONT", "IF_SIMPLE_UNBRACED", "IF_CALL_OR_ASSIGN",
    "FOR_CANON_COUNT", "FOR_SIMPLE_GEN", "WHILE_SIMPLE",
    "RET_VOID", "RET_LEAF", "RET_OP", "RET_CALL",
    "SWITCH_SIMPLE", "CASE_DEFAULT", "BRK_CONT_GOTO_LBL",
    "CALL_STMT_SIMPLE",
    "DECL_INIT_LEAF", "DECL_INIT_OP", "DECL_INIT_CALL", "DECL_INIT_ZERO", "DECL_NOINIT",
    "BRACES", "VOID0_EMPTY",
    "COMPLEX_ASSIGN", "COMPLEX_CALL_STMT", "COMPLEX_CTRL_HDR", "COMPLEX_RET", "COMPLEX_DECL", "COMPLEX_OTHER"
};

static const char* const g_shape_family[SH_COUNT] = {
    "1_Assign_Local", "1_Assign_Local", "1_Assign_Local", "1_Assign_Local", "1_Assign_Local",
    "1_Assign_Local", "1_Assign_Local",
    "1_Assign_Member", "1_Assign_Member", "1_Assign_Member", "1_Assign_Member",
    "1_Assign_MembChain", "1_Assign_MembChain",
    "1_Assign_Index", "1_Assign_Index", "1_Assign_IndexMemb", "1_Assign_IndexMemb",
    "1_Assign_Deref", "1_IncDec",
    "2_If_Braced", "2_If_Jump", "2_If_Jump", "2_If_Jump", "2_If_Unbraced", "2_If_CallAssign",
    "2_For_Simple", "2_For_Simple", "2_While_Simple",
    "2_Return_Simple", "2_Return_Simple", "2_Return_Simple", "2_Return_Simple",
    "2_Switch_Case_Jump", "2_Switch_Case_Jump", "2_Switch_Case_Jump",
    "3_Direct_Call_Stmt",
    "3_Local_Decl_Init", "3_Local_Decl_Init", "3_Local_Decl_Init", "3_Local_Decl_Init", "3_Local_Decl_NoInit",
    "4_Braces_Struct", "4_Void0_Empty",
    "5_Complex_Fallback", "5_Complex_Fallback", "5_Complex_Fallback", "5_Complex_Fallback", "5_Complex_Fallback", "5_Complex_Fallback"
};

static inline bool is_basic_opeq(uint8_t k)
{
    return (k == TOK_ADD_ASSIGN || k == TOK_SUB_ASSIGN || k == TOK_OR_ASSIGN || k == TOK_AND_ASSIGN);
}
static inline bool is_any_opeq(uint8_t k)
{
    return (k >= TOK_ADD_ASSIGN && k <= TOK_SHR_ASSIGN);
}
static inline bool is_cmp_op(uint8_t k)
{
    return (k >= TOK_EQ && k <= TOK_GE);
}
static inline bool is_binop(uint8_t k)
{
    return (k >= TOK_LOR && k <= TOK_PERCENT);
}
static inline bool is_unary_tok(uint8_t k)
{
    return (k == TOK_MINUS || k == TOK_PLUS || k == TOK_LNOT || k == TOK_BITNOT ||
            k == TOK_AMP || k == TOK_STAR || k == TOK_INC || k == TOK_DEC);
}
static inline bool is_lit_tok(uint8_t k)
{
    return (k == TOK_INT || k == TOK_INT64 || k == TOK_CHAR || k == TOK_FLOAT || k == TOK_STR);
}
static inline bool is_type_kw(uint8_t k)
{
    return ((k >= 65 && k <= 81) || (k >= 95 && k <= 99) || k == 106 || k == 107 || k == 108 || k == 109);
}

// Forward declarations for clean recursive-descent syntactic recognizers (bounded to <= 64 tokens)
static bool parse_simple_leaf(const WfV4bTok* t, uint32_t s, uint32_t e, uint32_t* out_p, int depth);

// Lval kinds: 0=none, 1=local, 2=memb1, 3=memb_chain, 4=idx1, 5=idx_memb, 6=deref
static int parse_lval(const WfV4bTok* t, uint32_t s, uint32_t e, uint32_t* out_p, int depth)
{
    if (s >= e || depth > 3) { return 0; }
    uint32_t p = s;
    if (t[p].kind == TOK_STAR)
    {
        p += 1u;
        if (p < e && t[p].kind == TOK_IDENT)
        {
            *out_p = p + 1u;
            return 6;
        }
        if (p < e && t[p].kind == TOK_LPAREN)
        {
            uint32_t q = p + 1u;
            if (parse_simple_leaf(t, q, e, &q, depth + 1))
            {
                if (q < e && is_binop(t[q].kind))
                {
                    q += 1u;
                    if (!parse_simple_leaf(t, q, e, &q, depth + 1)) { return 0; }
                }
                if (q < e && t[q].kind == TOK_RPAREN)
                {
                    *out_p = q + 1u;
                    return 6;
                }
            }
        }
        return 0;
    }
    if (t[p].kind != TOK_IDENT) { return 0; }
    p += 1u;
    int n_memb = 0;
    int n_idx = 0;
    while (p < e)
    {
        if ((t[p].kind == TOK_ARROW || t[p].kind == TOK_DOT) && p + 1u < e && t[p + 1u].kind == TOK_IDENT)
        {
            n_memb += 1;
            p += 2u;
        }
        else if (t[p].kind == TOK_LBRACKET)
        {
            uint32_t q = p + 1u;
            if (!parse_simple_leaf(t, q, e, &q, depth + 1)) { break; }
            if (q < e && is_binop(t[q].kind))
            {
                q += 1u;
                if (!parse_simple_leaf(t, q, e, &q, depth + 1)) { break; }
            }
            if (q >= e || t[q].kind != TOK_RBRACKET) { break; }
            n_idx += 1;
            p = q + 1u;
        }
        else
        {
            break;
        }
    }
    *out_p = p;
    if (n_idx == 0 && n_memb == 0) { return 1; }
    if (n_idx == 0 && n_memb == 1) { return 2; }
    if (n_idx == 0 && n_memb >= 2) { return 3; }
    if (n_idx >= 1 && n_memb == 0) { return 4; }
    return 5; // idx + memb
}

static bool parse_simple_leaf(const WfV4bTok* t, uint32_t s, uint32_t e, uint32_t* out_p, int depth)
{
    if (s >= e || depth > 4) { return false; }
    uint32_t p = s;
    // Allow up to 2 unary prefix ops (e.g., !p, -1, &p->f, *p)
    int un = 0;
    while (p < e && un < 2 && is_unary_tok(t[p].kind))
    {
        p += 1u;
        un += 1;
    }
    if (p >= e) { return false; }
    if (t[p].kind == TOK_LPAREN)
    {
        uint32_t q = p + 1u;
        if (parse_simple_leaf(t, q, e, &q, depth + 1))
        {
            if (q < e && t[q].kind == TOK_RPAREN)
            {
                p = q + 1u;
                // Allow postfix ->/. after (leaf)
                while (p + 1u < e && (t[p].kind == TOK_ARROW || t[p].kind == TOK_DOT) && t[p + 1u].kind == TOK_IDENT)
                {
                    p += 2u;
                }
                *out_p = p;
                return true;
            }
        }
        return false;
    }
    if (is_lit_tok(t[p].kind))
    {
        *out_p = p + 1u;
        return true;
    }
    if (t[p].kind == TOK_IDENT)
    {
        // Note: if followed immediately by `(`, it's a call, NOT a plain leaf!
        if (p + 1u < e && t[p + 1u].kind == TOK_LPAREN) { return false; }
        uint32_t q = p;
        if (parse_lval(t, p, e, &q, depth + 1) != 0)
        {
            // Optional postfix ++/--
            if (q < e && (t[q].kind == TOK_INC || t[q].kind == TOK_DEC)) { q += 1u; }
            *out_p = q;
            return true;
        }
    }
    if (t[p].kind == TOK_KW_SIZEOF && p + 1u < e)
    {
        if (t[p + 1u].kind == TOK_LPAREN)
        {
            uint32_t q = p + 2u;
            int pd = 1;
            while (q < e && pd > 0 && q - p <= 8u)
            {
                if (t[q].kind == TOK_LPAREN) { pd += 1; }
                else if (t[q].kind == TOK_RPAREN) { pd -= 1; }
                q += 1u;
            }
            if (pd == 0) { *out_p = q; return true; }
        }
        else if (t[p + 1u].kind == TOK_IDENT)
        {
            *out_p = p + 2u;
            return true;
        }
    }
    return false;
}

static bool parse_simple_call(const WfV4bTok* t, uint32_t s, uint32_t e, uint32_t* out_p, int* out_nargs)
{
    if (s + 2u >= e || t[s].kind != TOK_IDENT || t[s + 1u].kind != TOK_LPAREN) { return false; }
    uint32_t p = s + 2u;
    int nargs = 0;
    if (p < e && t[p].kind == TOK_RPAREN)
    {
        *out_p = p + 1u;
        if (out_nargs) { *out_nargs = 0; }
        return true;
    }
    while (p < e && nargs < 8)
    {
        uint32_t q = p;
        if (!parse_simple_leaf(t, q, e, &q, 0)) { return false; }
        // Allow up to 1 binop inside a simple call arg (e.g., `n + 1`, `p->x & 7`)
        if (q < e && is_binop(t[q].kind))
        {
            q += 1u;
            if (!parse_simple_leaf(t, q, e, &q, 0)) { return false; }
        }
        nargs += 1;
        p = q;
        if (p < e && t[p].kind == TOK_COMMA) { p += 1u; continue; }
        if (p < e && t[p].kind == TOK_RPAREN)
        {
            *out_p = p + 1u;
            if (out_nargs) { *out_nargs = nargs; }
            return true;
        }
        return false;
    }
    return false;
}

// RHS class: 0=complex, 1=leaf, 2=1op, 3=2op, 4=call, 5=cast_leaf
static int parse_simple_rhs(const WfV4bTok* t, uint32_t s, uint32_t e, uint64_t tdef_mask64, uint32_t stmt_p0)
{
    if (s >= e) { return 0; }
    // Check cast + leaf: `( T [*] ) simple_leaf`
    if (t[s].kind == TOK_LPAREN && s + 3u < e)
    {
        const uint32_t rel1 = (s + 1u) - stmt_p0;
        const bool is_t = is_type_kw(t[s + 1u].kind) || (rel1 < 64u && ((tdef_mask64 >> rel1) & 1u) != 0u);
        if (is_t)
        {
            uint32_t q = s + 2u;
            while (q < e && (is_type_kw(t[q].kind) || t[q].kind == TOK_STAR)) { q += 1u; }
            if (q < e && t[q].kind == TOK_RPAREN)
            {
                uint32_t r = q + 1u;
                if (parse_simple_leaf(t, r, e, &r, 0) && r == e) { return 5; }
            }
        }
    }
    // Check direct call: `f(simple_args)` (exact full RHS)
    uint32_t p = s;
    if (parse_simple_call(t, s, e, &p, NULL) && p == e)
    {
        return 4;
    }
    // Check leaf [op leaf [op leaf]]
    p = s;
    if (parse_simple_leaf(t, p, e, &p, 0))
    {
        if (p == e) { return 1; }
        if (p < e && is_binop(t[p].kind))
        {
            p += 1u;
            if (parse_simple_leaf(t, p, e, &p, 0))
            {
                if (p == e) { return 2; }
                if (p < e && is_binop(t[p].kind))
                {
                    p += 1u;
                    if (parse_simple_leaf(t, p, e, &p, 0) && p == e) { return 3; }
                }
            }
        }
    }
    // Also allow parenthesized `(leaf op leaf)` [op leaf]
    if (t[s].kind == TOK_LPAREN && t[e - 1u].kind == TOK_RPAREN && e - s >= 5u)
    {
        int inner = parse_simple_rhs(t, s + 1u, e - 1u, tdef_mask64, stmt_p0);
        if (inner == 1 || inner == 2) { return inner; }
    }
    return 0;
}

// Cond atom: leaf | leaf cmp leaf | (leaf op leaf) cmp leaf
static bool parse_cond_atom(const WfV4bTok* t, uint32_t s, uint32_t e, uint32_t* out_p)
{
    uint32_t p = s;
    if (p < e && t[p].kind == TOK_LPAREN)
    {
        // Try `(leaf op leaf) [cmp leaf]`
        uint32_t q = p + 1u;
        if (parse_simple_leaf(t, q, e, &q, 0) && q < e && is_binop(t[q].kind))
        {
            q += 1u;
            if (parse_simple_leaf(t, q, e, &q, 0) && q < e && t[q].kind == TOK_RPAREN)
            {
                q += 1u;
                if (q < e && is_cmp_op(t[q].kind))
                {
                    q += 1u;
                    if (parse_simple_leaf(t, q, e, &q, 0)) { *out_p = q; return true; }
                    return false;
                }
                *out_p = q;
                return true;
            }
        }
    }
    if (!parse_simple_leaf(t, p, e, &p, 0)) { return false; }
    if (p < e && is_cmp_op(t[p].kind))
    {
        p += 1u;
        if (!parse_simple_leaf(t, p, e, &p, 0)) { return false; }
    }
    else if (p < e && is_binop(t[p].kind) && !is_cmp_op(t[p].kind) && t[p].kind != TOK_LAND && t[p].kind != TOK_LOR)
    {
        // e.g. `a & MASK` or `a + b < n`
        p += 1u;
        if (!parse_simple_leaf(t, p, e, &p, 0)) { return false; }
        if (p < e && is_cmp_op(t[p].kind))
        {
            p += 1u;
            if (!parse_simple_leaf(t, p, e, &p, 0)) { return false; }
        }
    }
    *out_p = p;
    return true;
}

// 0=complex, 1=simple_cond (1..2 cond_atoms), 2=call_or_assign_cond
static int parse_simple_cond(const WfV4bTok* t, uint32_t s, uint32_t e, uint64_t tdef_mask64, uint32_t stmt_p0)
{
    if (s >= e) { return 0; }
    // Strip outer parens
    while (e - s >= 2u && t[s].kind == TOK_LPAREN && t[e - 1u].kind == TOK_RPAREN)
    {
        int pd = 0;
        bool wraps = true;
        for (uint32_t i = s; i + 1u < e; i += 1u)
        {
            if (t[i].kind == TOK_LPAREN) { pd += 1; }
            else if (t[i].kind == TOK_RPAREN) { pd -= 1; }
            if (pd == 0) { wraps = false; break; }
        }
        if (!wraps) { break; }
        s += 1u;
        e -= 1u;
    }
    uint32_t p = s;
    if (parse_cond_atom(t, p, e, &p))
    {
        if (p == e) { return 1; }
        if (p < e && (t[p].kind == TOK_LAND || t[p].kind == TOK_LOR))
        {
            p += 1u;
            if (parse_cond_atom(t, p, e, &p) && p == e) { return 1; }
        }
    }
    // Check `f(simple_args) [cmp leaf]` or `!f(simple_args)`
    p = s;
    if (p < e && t[p].kind == TOK_LNOT) { p += 1u; }
    if (parse_simple_call(t, p, e, &p, NULL))
    {
        if (p == e) { return 2; }
        if (p < e && is_cmp_op(t[p].kind))
        {
            p += 1u;
            if (parse_simple_leaf(t, p, e, &p, 0) && p == e) { return 2; }
        }
    }
    // Check `(lval = simple_rhs) [cmp leaf]`
    if (t[s].kind == TOK_LPAREN)
    {
        uint32_t rp = s + 1u;
        int pd = 1;
        while (rp < e && pd > 0)
        {
            if (t[rp].kind == TOK_LPAREN) { pd += 1; }
            else if (t[rp].kind == TOK_RPAREN) { pd -= 1; }
            if (pd > 0) { rp += 1u; }
        }
        if (pd == 0 && rp > s + 2u)
        {
            uint32_t lv_end = s + 1u;
            if (parse_lval(t, s + 1u, rp, &lv_end, 0) != 0 && lv_end < rp && t[lv_end].kind == TOK_ASSIGN)
            {
                if (parse_simple_rhs(t, lv_end + 1u, rp, tdef_mask64, stmt_p0) != 0)
                {
                    uint32_t q = rp + 1u;
                    if (q == e) { return 2; }
                    if (q < e && is_cmp_op(t[q].kind))
                    {
                        q += 1u;
                        if (parse_simple_leaf(t, q, e, &q, 0) && q == e) { return 2; }
                    }
                }
            }
        }
    }
    return 0;
}


enum {
    CX_GT64 = 0,
    CX_BRACE_COMPLIT,
    CX_NESTED_CALL,
    CX_TERN_COMMA,
    CX_CAST_EXPR,
    CX_MULTI_OP,
    CX_INDIR_DEREF,
    CX_OTHER,
    CX_COUNT
};
static const char* const g_cx_names[CX_COUNT] = {
    "0_gt64_tokens",
    "1_complit_or_brace_init",
    "2_nested_or_expr_call",
    "3_ternary_or_comma",
    "4_cast_in_expr_or_arg",
    "5_multi_op_chain_ge3",
    "6_indirect_call_or_deref",
    "7_other_complex"
};

static uint8_t classify_complex_reason(const WfV4bTok* toks, const WfV4bStmt* st)
{
    const uint32_t s = st->tok_off;
    const uint32_t len = st->tok_len;
    if (len > 64u) { return CX_GT64; }
    bool has_brace = false, has_tern = false, has_comma_ctrl = false, has_cast = false, has_indir = false;
    uint32_t n_calls = 0u, n_binops = 0u;
    const uint32_t e = s + len;
    const uint32_t body_e = (e > s && toks[e - 1u].kind == TOK_LBRACE &&
                             (st->cat == V4B_CAT_IF_HDR || st->cat == V4B_CAT_WHILE_HDR ||
                              st->cat == V4B_CAT_FOR_HDR || st->cat == V4B_CAT_SWITCH_HDR)) ? (e - 1u) : e;
    for (uint32_t i = s; i < body_e; i += 1u)
    {
        const uint8_t k = toks[i].kind;
        if (k == TOK_LBRACE || k == TOK_RBRACE) { has_brace = true; }
        if (k == TOK_QUESTION) { has_tern = true; }
        if (k == TOK_COMMA && (st->cat == V4B_CAT_FOR_HDR || st->cat == V4B_CAT_IF_HDR || st->cat == V4B_CAT_WHILE_HDR)) { has_comma_ctrl = true; }
        if (is_binop(k)) { n_binops += 1u; }
        if (k == TOK_IDENT && i + 1u < body_e && toks[i + 1u].kind == TOK_LPAREN)
        {
            const uint32_t rel = i - s;
            const bool is_td = (rel < 64u) && (((st->tdef_mask64 >> rel) & 1u) != 0u);
            const bool is_memb = (i > s && (toks[i - 1u].kind == TOK_ARROW || toks[i - 1u].kind == TOK_DOT));
            if (!is_td && !is_memb) { n_calls += 1u; }
            if (is_memb) { has_indir = true; }
        }
        if ((k == TOK_RPAREN || k == TOK_RBRACKET) && i + 1u < body_e && toks[i + 1u].kind == TOK_LPAREN)
        {
            has_indir = true;
        }
        if (k == TOK_LPAREN && i + 1u < body_e)
        {
            const uint8_t k1 = toks[i + 1u].kind;
            const uint32_t rel1 = (i + 1u) - s;
            if (is_type_kw(k1) || (rel1 < 64u && (((st->tdef_mask64 >> rel1) & 1u) != 0u))) { has_cast = true; }
        }
    }
    if (has_brace) { return CX_BRACE_COMPLIT; }
    if (n_calls >= 2u || (n_calls == 1u && (st->cat == V4B_CAT_IF_HDR || st->cat == V4B_CAT_WHILE_HDR || st->cat == V4B_CAT_FOR_HDR || n_binops >= 2u))) { return CX_NESTED_CALL; }
    if (has_tern || has_comma_ctrl) { return CX_TERN_COMMA; }
    if (has_cast) { return CX_CAST_EXPR; }
    if (n_binops >= 3u) { return CX_MULTI_OP; }
    if (has_indir) { return CX_INDIR_DEREF; }
    return CX_OTHER;
}

static void classify_stmt_v4b(
    const WfV4bTok* toks, const WfV4bStmt* st, uint8_t* out_shape, uint16_t* out_desc)
{
    const uint32_t s = st->tok_off;
    const uint32_t len = st->tok_len;
    const uint32_t e = s + len;
    const uint32_t wlen = len < 64u ? len : 64u;

    // 1. Compute 64-token branchless AVX-512 structural masks over [s, s + wlen)
    uint64_t m_semi = 0, m_assign = 0, m_opeq = 0, m_lp = 0, m_rp = 0;
    uint64_t m_arr = 0, m_dot = 0, m_lbr = 0, m_cmp = 0, m_kw = 0, m_id = 0, m_binop = 0;
    for (uint32_t i = 0u; i < wlen; i += 1u)
    {
        const uint8_t k = toks[s + i].kind;
        const uint64_t bit = UINT64_C(1) << i;
        if (k == TOK_SEMI) { m_semi |= bit; }
        if (k == TOK_ASSIGN) { m_assign |= bit; }
        if (is_any_opeq(k)) { m_opeq |= bit; }
        if (k == TOK_LPAREN) { m_lp |= bit; }
        if (k == TOK_RPAREN) { m_rp |= bit; }
        if (k == TOK_ARROW) { m_arr |= bit; }
        if (k == TOK_DOT) { m_dot |= bit; }
        if (k == TOK_LBRACKET) { m_lbr |= bit; }
        if (is_cmp_op(k)) { m_cmp |= bit; }
        if (k >= 65u) { m_kw |= bit; }
        if (k == TOK_IDENT) { m_id |= bit; }
        if (is_binop(k)) { m_binop |= bit; }
    }
    (void)m_semi; (void)m_rp; (void)m_cmp; (void)m_binop;
    const uint64_t m_call = (m_id & ~st->tdef_mask64) & (m_lp >> 1) & ~((m_arr | m_dot) << 1);
    // Cast hint: `(` followed by type_kw or typedef-ident
    uint64_t m_cast = 0u;
    for (uint32_t i = 0u; i + 1u < wlen; i += 1u)
    {
        if (toks[s + i].kind == TOK_LPAREN)
        {
            const uint8_t k1 = toks[s + i + 1u].kind;
            if (is_type_kw(k1) || (((st->tdef_mask64 >> (i + 1u)) & 1u) != 0u))
            {
                m_cast |= UINT64_C(1) << i;
            }
        }
    }
    const uint32_t has_call = (m_call != 0u) ? 1u : 0u;
    const uint32_t has_memb = ((m_arr | m_dot) != 0u) ? 1u : 0u;
    const uint32_t has_idx = (m_lbr != 0u) ? 1u : 0u;
    const uint32_t has_cast = (m_cast != 0u) ? 1u : 0u;

    uint8_t shape = SH_COMPLEX_OTHER;
    uint32_t d_scls = 15u;
    uint32_t d_rhs = 0u;

    if (st->cat == V4B_CAT_RBRACE || st->cat == V4B_CAT_LBRACE)
    {
        shape = SH_BRACES; d_scls = 15u; d_rhs = 0u;
    }
    else if (st->cat == V4B_CAT_VOID_ZERO || st->cat == V4B_CAT_EMPTY_SEMI)
    {
        shape = SH_VOID0_EMPTY; d_scls = 15u; d_rhs = 0u;
    }
    else if (st->cat == V4B_CAT_CASE_DEFAULT)
    {
        shape = SH_CASE_DEFAULT; d_scls = 14u; d_rhs = 1u;
    }
    else if (st->cat == V4B_CAT_BRK_CONT_GOTO || st->cat == V4B_CAT_LABEL)
    {
        shape = SH_BRK_CONT_GOTO_LBL; d_scls = 14u; d_rhs = 0u;
    }
    else if (st->cat == V4B_CAT_SWITCH_HDR)
    {
        d_scls = 14u;
        if (len <= 64u && len >= 4u && toks[s + 1u].kind == TOK_LPAREN)
        {
            uint32_t ce = e;
            if (ce > s && toks[ce - 1u].kind == TOK_LBRACE) { ce -= 1u; }
            if (ce > s && toks[ce - 1u].kind == TOK_RPAREN) { ce -= 1u; }
            int rc = parse_simple_rhs(toks, s + 2u, ce, st->tdef_mask64, s);
            if (rc == 1 || rc == 2) { shape = SH_SWITCH_SIMPLE; d_rhs = (uint32_t)rc; }
            else { shape = SH_COMPLEX_CTRL_HDR; d_rhs = 7u; }
        }
        else { shape = SH_COMPLEX_CTRL_HDR; d_rhs = 7u; }
    }
    else if (st->cat == V4B_CAT_IF_HDR)
    {
        const uint32_t ce = (st->cond_tok_len >= 3u) ? (s + st->cond_tok_len - 1u) : ((e > s && toks[e - 1u].kind == TOK_LBRACE) ? e - 2u : e - 1u);
        const bool is_braced = (st->flags & 1u) != 0u;
        const bool is_ret = (st->flags & 2u) != 0u;
        const bool is_goto = (st->flags & 4u) != 0u;
        const bool is_bc = (st->flags & 8u) != 0u;
        d_scls = is_braced ? 6u : ((is_ret || is_goto || is_bc) ? 7u : 8u);
        int cc = (len <= 64u && ce > s + 2u && toks[s + 1u].kind == TOK_LPAREN) ? parse_simple_cond(toks, s + 2u, ce, st->tdef_mask64, s) : 0;
        if (cc == 1)
        {
            d_rhs = 6u;
            if (is_braced) { shape = SH_IF_SIMPLE_BRACE; }
            else if (is_ret) { shape = SH_IF_SIMPLE_RET; }
            else if (is_goto) { shape = SH_IF_SIMPLE_GOTO; }
            else if (is_bc) { shape = SH_IF_SIMPLE_BRKCONT; }
            else { shape = SH_IF_SIMPLE_UNBRACED; }
        }
        else if (cc == 2)
        {
            d_rhs = 4u;
            shape = SH_IF_CALL_OR_ASSIGN;
        }
        else
        {
            d_rhs = 7u;
            shape = SH_COMPLEX_CTRL_HDR;
        }
    }
    else if (st->cat == V4B_CAT_WHILE_HDR)
    {
        d_scls = 9u;
        const uint32_t ce = (st->cond_tok_len >= 3u) ? (s + st->cond_tok_len - 1u) : ((e > s && toks[e - 1u].kind == TOK_LBRACE) ? e - 2u : e - 1u);
        int cc = (len <= 64u && ce > s + 2u && toks[s + 1u].kind == TOK_LPAREN) ? parse_simple_cond(toks, s + 2u, ce, st->tdef_mask64, s) : 0;
        if (cc == 1 || cc == 2) { shape = SH_WHILE_SIMPLE; d_rhs = (cc == 1) ? 6u : 4u; }
        else { shape = SH_COMPLEX_CTRL_HDR; d_rhs = 7u; }
    }
    else if (st->cat == V4B_CAT_FOR_HDR)
    {
        d_scls = 10u;
        if (len <= 64u && len >= 6u && toks[s + 1u].kind == TOK_LPAREN)
        {
            uint32_t end_p = e;
            if (end_p > s && toks[end_p - 1u].kind == TOK_LBRACE) { end_p -= 1u; }
            if (end_p > s && toks[end_p - 1u].kind == TOK_RPAREN) { end_p -= 1u; }
            uint32_t s1 = 0u, s2 = 0u;
            for (uint32_t i = s + 2u; i < end_p; i += 1u)
            {
                if (toks[i].kind == TOK_SEMI)
                {
                    if (s1 == 0u) { s1 = i; }
                    else if (s2 == 0u) { s2 = i; break; }
                }
            }
            if (s1 > 0u && s2 > s1)
            {
                // Canonical counted: `(i=0 | T i=0) ; i < n ; (i++ | ++i | i+=k)`
                bool init_ok = (s1 == s + 2u);
                bool init_canon = false;
                if (!init_ok)
                {
                    uint32_t q = s + 2u;
                    while (q < s1 && (is_type_kw(toks[q].kind) || ((q - s < 64u) && ((st->tdef_mask64 >> (q - s)) & 1u)) || toks[q].kind == TOK_STAR)) { q += 1u; }
                    uint32_t lv_e = q;
                    int lvk = parse_lval(toks, q, s1, &lv_e, 0);
                    if (lvk >= 1 && lvk <= 2 && lv_e < s1 && toks[lv_e].kind == TOK_ASSIGN)
                    {
                        int rc = parse_simple_rhs(toks, lv_e + 1u, s1, st->tdef_mask64, s);
                        if (rc >= 1 && rc <= 3) { init_ok = true; init_canon = (lvk == 1 && rc == 1); }
                    }
                }
                bool cond_ok = (s2 == s1 + 1u) || (parse_simple_cond(toks, s1 + 1u, s2, st->tdef_mask64, s) == 1);
                bool step_ok = (end_p == s2 + 1u);
                bool step_canon = false;
                if (!step_ok)
                {
                    uint32_t q = s2 + 1u;
                    if (end_p - q == 2u && ((toks[q].kind == TOK_IDENT && (toks[q + 1u].kind == TOK_INC || toks[q + 1u].kind == TOK_DEC)) ||
                                            ((toks[q].kind == TOK_INC || toks[q].kind == TOK_DEC) && toks[q + 1u].kind == TOK_IDENT)))
                    {
                        step_ok = true; step_canon = true;
                    }
                    else
                    {
                        uint32_t lv_e = q;
                        int lvk = parse_lval(toks, q, end_p, &lv_e, 0);
                        if (lvk != 0 && lv_e < end_p)
                        {
                            if (toks[lv_e].kind == TOK_INC || toks[lv_e].kind == TOK_DEC) { step_ok = (lv_e + 1u == end_p); step_canon = step_ok; }
                            else if ((toks[lv_e].kind == TOK_ASSIGN || is_any_opeq(toks[lv_e].kind)) &&
                                     parse_simple_rhs(toks, lv_e + 1u, end_p, st->tdef_mask64, s) >= 1)
                            {
                                step_ok = true;
                                if (is_basic_opeq(toks[lv_e].kind)) { step_canon = true; }
                            }
                        }
                    }
                }
                if (init_ok && cond_ok && step_ok)
                {
                    shape = (init_canon && step_canon) ? SH_FOR_CANON_COUNT : SH_FOR_SIMPLE_GEN;
                    d_rhs = 6u;
                }
                else { shape = SH_COMPLEX_CTRL_HDR; d_rhs = 7u; }
            }
            else { shape = SH_COMPLEX_CTRL_HDR; d_rhs = 7u; }
        }
        else { shape = SH_COMPLEX_CTRL_HDR; d_rhs = 7u; }
    }
    else if (st->cat == V4B_CAT_RETURN)
    {
        d_scls = 11u;
        uint32_t end_e = (e > s && toks[e - 1u].kind == TOK_SEMI) ? (e - 1u) : e;
        if (end_e <= s + 1u) { shape = SH_RET_VOID; d_rhs = 0u; }
        else if (len <= 64u)
        {
            int rc = parse_simple_rhs(toks, s + 1u, end_e, st->tdef_mask64, s);
            if (rc == 1 || rc == 5) { shape = SH_RET_LEAF; d_rhs = 1u; }
            else if (rc == 2 || rc == 3) { shape = SH_RET_OP; d_rhs = (uint32_t)rc; }
            else if (rc == 4) { shape = SH_RET_CALL; d_rhs = 4u; }
            else { shape = SH_COMPLEX_RET; d_rhs = 7u; }
        }
        else { shape = SH_COMPLEX_RET; d_rhs = 7u; }
    }
    else if (st->cat == V4B_CAT_DECL_KW || st->cat == V4B_CAT_DECL_TDEF)
    {
        uint32_t end_e = (e > s && toks[e - 1u].kind == TOK_SEMI) ? (e - 1u) : e;
        uint32_t q = s;
        // Skip type specifiers & pointer stars
        while (q < end_e && (is_type_kw(toks[q].kind) || toks[q].kind == TOK_STAR ||
                             (q - s < 64u && ((st->tdef_mask64 >> (q - s)) & 1u) != 0u)))
        {
            if ((toks[q].kind == 72 || toks[q].kind == 73 || toks[q].kind == 74) && q + 1u < end_e && toks[q + 1u].kind == TOK_IDENT)
            {
                q += 2u; // struct/union/enum Tag
                continue;
            }
            q += 1u;
        }
        if (q < end_e && toks[q].kind == TOK_IDENT)
        {
            q += 1u;
            // Optional array dim `[const]`
            if (q + 2u < end_e && toks[q].kind == TOK_LBRACKET)
            {
                uint32_t r = q + 1u;
                while (r < end_e && toks[r].kind != TOK_RBRACKET && r - q <= 6u) { r += 1u; }
                if (r < end_e && toks[r].kind == TOK_RBRACKET) { q = r + 1u; }
            }
            if (q == end_e)
            {
                shape = SH_DECL_NOINIT; d_scls = 13u; d_rhs = 0u;
            }
            else if (toks[q].kind == TOK_COMMA)
            {
                // Multi-decl without init? Check if no `=` anywhere
                if (m_assign == 0u && len <= 64u) { shape = SH_DECL_NOINIT; d_scls = 13u; d_rhs = 0u; }
                else { shape = SH_COMPLEX_DECL; d_scls = 12u; d_rhs = 7u; }
            }
            else if (toks[q].kind == TOK_ASSIGN)
            {
                d_scls = 12u;
                uint32_t is = q + 1u;
                if (end_e - is >= 2u && toks[is].kind == TOK_LBRACE && toks[end_e - 1u].kind == TOK_RBRACE &&
                    (end_e - is == 2u || (end_e - is == 3u && toks[is + 1u].kind == TOK_INT)))
                {
                    shape = SH_DECL_INIT_ZERO; d_rhs = 5u;
                }
                else if (len <= 64u)
                {
                    int rc = parse_simple_rhs(toks, is, end_e, st->tdef_mask64, s);
                    if (rc == 1 || rc == 5) { shape = SH_DECL_INIT_LEAF; d_rhs = 1u; }
                    else if (rc == 2 || rc == 3) { shape = SH_DECL_INIT_OP; d_rhs = (uint32_t)rc; }
                    else if (rc == 4) { shape = SH_DECL_INIT_CALL; d_rhs = 4u; }
                    else { shape = SH_COMPLEX_DECL; d_rhs = 7u; }
                }
                else { shape = SH_COMPLEX_DECL; d_rhs = 7u; }
            }
            else { shape = SH_COMPLEX_DECL; d_scls = 12u; d_rhs = 7u; }
        }
        else { shape = SH_COMPLEX_DECL; d_scls = 12u; d_rhs = 7u; }
    }
    else if (st->cat == V4B_CAT_EXPR)
    {
        uint32_t end_e = (e > s && toks[e - 1u].kind == TOK_SEMI) ? (e - 1u) : e;
        // 1. Direct call statement `f(simple_args);`
        uint32_t cp = s;
        if (len <= 64u && parse_simple_call(toks, s, end_e, &cp, NULL) && cp == end_e)
        {
            shape = SH_CALL_STMT_SIMPLE; d_scls = 4u; d_rhs = 4u;
        }
        else if (s + 2u < end_e && toks[s].kind == TOK_IDENT && toks[s + 1u].kind == TOK_LPAREN && toks[end_e - 1u].kind == TOK_RPAREN)
        {
            shape = SH_COMPLEX_CALL_STMT; d_scls = 4u; d_rhs = 7u;
        }
        else
        {
            // 2. Prefix/postfix ++/-- statement
            uint32_t lv_e = s;
            if (len <= 64u && end_e > s + 1u && (toks[s].kind == TOK_INC || toks[s].kind == TOK_DEC))
            {
                if (parse_lval(toks, s + 1u, end_e, &lv_e, 0) != 0 && lv_e == end_e)
                {
                    shape = SH_INCDEC_STMT; d_scls = 5u; d_rhs = 1u;
                }
            }
            if (shape == SH_COMPLEX_OTHER && len <= 64u)
            {
                lv_e = s;
                int lvk = parse_lval(toks, s, end_e, &lv_e, 0);
                if (lvk != 0 && lv_e < end_e)
                {
                    const uint8_t op = toks[lv_e].kind;
                    if ((op == TOK_INC || op == TOK_DEC) && lv_e + 1u == end_e)
                    {
                        shape = SH_INCDEC_STMT; d_scls = 5u; d_rhs = 1u;
                    }
                    else if (op == TOK_ASSIGN || is_basic_opeq(op) || is_any_opeq(op))
                    {
                        const bool is_eq = (op == TOK_ASSIGN);
                        const bool is_bop = is_basic_opeq(op);
                        d_scls = (lvk == 1) ? 0u : ((lvk == 2 || lvk == 3) ? 1u : ((lvk == 4 || lvk == 5) ? 2u : 3u));
                        int rc = parse_simple_rhs(toks, lv_e + 1u, end_e, st->tdef_mask64, s);
                        if (rc != 0 && (is_eq || is_bop))
                        {
                            d_rhs = (rc == 5) ? 1u : (uint32_t)rc;
                            if (lvk == 1)
                            {
                                if (is_eq)
                                {
                                    if (rc == 1) { shape = SH_ASSIGN_LOC_LEAF; }
                                    else if (rc == 2) { shape = SH_ASSIGN_LOC_1OP; }
                                    else if (rc == 3) { shape = SH_ASSIGN_LOC_2OP; }
                                    else if (rc == 4) { shape = SH_ASSIGN_LOC_CALL; }
                                    else { shape = SH_ASSIGN_LOC_CAST; }
                                }
                                else { shape = (rc == 1 || rc == 5) ? SH_ASSIGN_LOC_OPEQ_LEAF : SH_ASSIGN_LOC_OPEQ_OPCALL; }
                            }
                            else if (lvk == 2)
                            {
                                if (is_eq)
                                {
                                    if (rc == 1 || rc == 5) { shape = SH_ASSIGN_MEMB1_LEAF; }
                                    else if (rc == 2 || rc == 3) { shape = SH_ASSIGN_MEMB1_OP; }
                                    else { shape = SH_ASSIGN_MEMB1_CALL; }
                                }
                                else { shape = SH_ASSIGN_MEMB1_OPEQ; }
                            }
                            else if (lvk == 3)
                            {
                                shape = (rc == 1 || rc == 5) ? SH_ASSIGN_MEMBCH_LEAF : SH_ASSIGN_MEMBCH_OPCALL;
                            }
                            else if (lvk == 4)
                            {
                                shape = (rc == 1 || rc == 5) ? SH_ASSIGN_IDX1_LEAF : SH_ASSIGN_IDX1_OPCALL;
                            }
                            else if (lvk == 5)
                            {
                                shape = (rc == 1 || rc == 5) ? SH_ASSIGN_IDXMEMB_LEAF : SH_ASSIGN_IDXMEMB_OPCALL;
                            }
                            else
                            {
                                shape = SH_ASSIGN_DEREF_SIMPLE;
                            }
                        }
                        else { shape = SH_COMPLEX_ASSIGN; d_rhs = 7u; }
                    }
                    else if ((m_assign | m_opeq) != 0u) { shape = SH_COMPLEX_ASSIGN; d_scls = 3u; d_rhs = 7u; }
                }
                else if ((m_assign | m_opeq) != 0u) { shape = SH_COMPLEX_ASSIGN; d_scls = 3u; d_rhs = 7u; }
            }
            else if (shape == SH_COMPLEX_OTHER)
            {
                if ((m_assign | m_opeq) != 0u) { shape = SH_COMPLEX_ASSIGN; d_scls = 3u; d_rhs = 7u; }
                else if (m_call != 0u) { shape = SH_COMPLEX_CALL_STMT; d_scls = 4u; d_rhs = 7u; }
            }
        }
    }
    (void)m_kw;
    *out_shape = shape;
    *out_desc = (uint16_t)((d_scls & 15u) | ((d_rhs & 7u) << 4) | (has_call << 7) | (has_memb << 8) | (has_idx << 9) | (has_cast << 10));
}

// =========================================================================
// Exact hash-table n-gram Shannon entropy (plug-in + Miller-Madow + online)
// =========================================================================
static inline uint64_t hash64(uint64_t x)
{
    x ^= x >> 33;
    x *= UINT64_C(0xff51afd7ed558ccd);
    x ^= x >> 33;
    x *= UINT64_C(0xc4ceb9fe1a85ec53);
    x ^= x >> 33;
    return x;
}

typedef struct CntEntry { uint64_t key; uint32_t cnt; uint32_t used; } CntEntry;

typedef struct CntTable
{
    CntEntry* tab;
    uint32_t mask;
    uint32_t size;
    uint64_t distinct;
    uint64_t total;
} CntTable;

static void ct_init(CntTable* ct, uint32_t bits)
{
    ct->size = 1u << bits;
    ct->mask = ct->size - 1u;
    ct->tab = (CntEntry*)calloc(ct->size, sizeof(CntEntry));
    ct->distinct = 0u;
    ct->total = 0u;
}
static void ct_free(CntTable* ct) { free(ct->tab); ct->tab = NULL; }

static uint32_t ct_inc(CntTable* ct, uint64_t key)
{
    uint32_t idx = (uint32_t)(hash64(key) & ct->mask);
    for (;;)
    {
        CntEntry* const e = &ct->tab[idx];
        if (!e->used)
        {
            e->used = 1u;
            e->key = key;
            e->cnt = 1u;
            ct->distinct += 1u;
            ct->total += 1u;
            return 1u;
        }
        if (e->key == key)
        {
            e->cnt += 1u;
            ct->total += 1u;
            return e->cnt;
        }
        idx = (idx + 1u) & ct->mask;
    }
}

static uint32_t ct_get(const CntTable* ct, uint64_t key)
{
    uint32_t idx = (uint32_t)(hash64(key) & ct->mask);
    for (;;)
    {
        const CntEntry* const e = &ct->tab[idx];
        if (!e->used) { return 0u; }
        if (e->key == key) { return e->cnt; }
        idx = (idx + 1u) & ct->mask;
    }
}

// Compute exact plug-in conditional entropy H(X | ctx) = H(ctx, X) - H(ctx),
// Miller-Madow bias correction (+ (K_joint - K_ctx)/(2 N ln 2)), and online KT prequential cross-entropy!
static void compute_cond_entropy(
    const CntTable* joint, const CntTable* ctx, double* out_h_plugin, double* out_h_mm)
{
    const double N = (double)joint->total;
    if (N <= 0.0) { *out_h_plugin = 0.0; *out_h_mm = 0.0; return; }
    double sum_j = 0.0;
    for (uint32_t i = 0u; i < joint->size; i += 1u)
    {
        if (joint->tab[i].used)
        {
            const double c = (double)joint->tab[i].cnt;
            sum_j += c * log2(c);
        }
    }
    double h_joint = log2(N) - sum_j / N;
    double h_ctx = 0.0;
    uint64_t k_ctx = 1u;
    if (ctx != NULL)
    {
        double sum_c = 0.0;
        for (uint32_t i = 0u; i < ctx->size; i += 1u)
        {
            if (ctx->tab[i].used)
            {
                const double c = (double)ctx->tab[i].cnt;
                sum_c += c * log2(c);
            }
        }
        h_ctx = log2((double)ctx->total) - sum_c / (double)ctx->total;
        k_ctx = ctx->distinct;
    }
    const double hp = h_joint - h_ctx;
    // Miller-Madow conditional correction: each observed context c adds (K_c - 1)/(2 N ln 2); sum_c (K_c - 1) = K_joint - K_ctx!
    const double mm_add = (joint->distinct > k_ctx) ? ((double)(joint->distinct - k_ctx) / (2.0 * N * log(2.0))) : 0.0;
    *out_h_plugin = hp > 0.0 ? hp : 0.0;
    *out_h_mm = hp + mm_add;
}

// =========================================================================
// 4-table TAGE-lite simulator (for binary branch streams & multi-way dispatch)
// =========================================================================
typedef struct TageBinSlot { uint16_t tag; int8_t ctr; uint8_t u; } TageBinSlot;
#define TAGE_B_BASE 4096u
#define TAGE_B_TSZ  2048u
#define TAGE_B_NT   4u

typedef struct TageBin
{
    int8_t base[TAGE_B_BASE];
    TageBinSlot tbl[TAGE_B_NT][TAGE_B_TSZ];
    uint64_t ghr_lo;
    uint64_t ghr_hi;
} TageBin;

static void tage_bin_init(TageBin* tg)
{
    memset(tg, 0, sizeof(*tg));
    for (uint32_t i = 0u; i < TAGE_B_BASE; i += 1u) { tg->base[i] = 0; }
}

static bool tage_bin_step(TageBin* tg, uint32_t pc_id, bool taken)
{
    static const uint32_t hlen[TAGE_B_NT] = { 4u, 12u, 32u, 80u };
    const uint32_t bidx = (uint32_t)(hash64((uint64_t)pc_id) & (TAGE_B_BASE - 1u));
    int prov = -1;
    bool pred = tg->base[bidx] >= 0;
    uint32_t idxs[TAGE_B_NT];
    uint16_t tags[TAGE_B_NT];

    for (uint32_t t = 0u; t < TAGE_B_NT; t += 1u)
    {
        uint64_t h = 0u;
        if (hlen[t] <= 64u)
        {
            const uint64_t m = hlen[t] == 64u ? ~UINT64_C(0) : ((UINT64_C(1) << hlen[t]) - 1u);
            h = tg->ghr_lo & m;
        }
        else
        {
            const uint64_t mhi = (UINT64_C(1) << (hlen[t] - 64u)) - 1u;
            h = tg->ghr_lo ^ (hash64(tg->ghr_hi & mhi));
        }
        const uint64_t hh = hash64(h ^ ((uint64_t)pc_id * UINT64_C(0x9e3779b97f4a7c15)) ^ ((uint64_t)t << 48));
        idxs[t] = (uint32_t)(hh & (TAGE_B_TSZ - 1u));
        tags[t] = (uint16_t)((hh >> 16) & 0xfffu) | 1u;
        if (tg->tbl[t][idxs[t]].tag == tags[t])
        {
            prov = (int)t;
            pred = tg->tbl[t][idxs[t]].ctr >= 0;
        }
    }
    const bool misp = (pred != taken);
    if (prov < 0)
    {
        if (taken) { if (tg->base[bidx] < 1) { tg->base[bidx] += 1; } }
        else       { if (tg->base[bidx] > -2) { tg->base[bidx] -= 1; } }
    }
    else
    {
        TageBinSlot* const s = &tg->tbl[prov][idxs[prov]];
        if (taken) { if (s->ctr < 3) { s->ctr += 1; } }
        else       { if (s->ctr > -4) { s->ctr -= 1; } }
        if (!misp && s->u < 3u) { s->u += 1u; }
    }
    if (misp)
    {
        for (uint32_t t = (uint32_t)(prov + 1); t < TAGE_B_NT; t += 1u)
        {
            TageBinSlot* const ns = &tg->tbl[t][idxs[t]];
            if (ns->u == 0u)
            {
                ns->tag = tags[t];
                ns->ctr = taken ? 0 : -1;
                ns->u = 0u;
                break;
            }
            ns->u -= 1u;
        }
    }
    tg->ghr_hi = (tg->ghr_hi << 1) | (tg->ghr_lo >> 63);
    tg->ghr_lo = (tg->ghr_lo << 1) | (taken ? 1u : 0u);
    return misp;
}

// Multi-way indirect branch (ITTAGE-lite) predictor for `switch(descriptor)` or `switch(shape)`
typedef struct IttSlot { uint32_t tag; uint16_t pred; uint8_t conf; } IttSlot;
#define ITT_NT 6u
#define ITT_SZ 16384u
static IttSlot g_itt[ITT_NT][ITT_SZ];

static uint64_t sim_ittage_seq(const uint16_t* seq, uint32_t n)
{
    static const uint32_t lens[ITT_NT] = { 0u, 1u, 2u, 3u, 5u, 8u };
    memset(g_itt, 0, sizeof(g_itt));
    uint64_t misses = 0u;
    uint64_t hist[8] = {0};
    for (uint32_t i = 0u; i < n; i += 1u)
    {
        const uint16_t c = seq[i];
        uint32_t idxs[ITT_NT];
        uint32_t tags[ITT_NT];
        int prov = 0;
        uint16_t pred = 0u;
        for (uint32_t t = 0u; t < ITT_NT; t += 1u)
        {
            uint64_t h = (uint64_t)t * UINT64_C(0x9e3779b97f4a7c15);
            for (uint32_t k = 0u; k < lens[t]; k += 1u)
            {
                h = hash64(h ^ hist[k]);
            }
            idxs[t] = (uint32_t)(h & (ITT_SZ - 1u));
            tags[t] = (uint32_t)((h >> 16) & 0xffffu) | 1u;
            const IttSlot* const s = &g_itt[t][idxs[t]];
            if (t == 0u || (s->tag == tags[t] && s->conf >= 1u))
            {
                prov = (int)t;
                pred = s->pred;
            }
        }
        if (pred != c) { misses += 1u; }
        IttSlot* const ps = &g_itt[prov][idxs[prov]];
        if (ps->pred == c) { if (ps->conf < 7u) { ps->conf += 1u; } }
        else
        {
            if (ps->conf > 0u) { ps->conf -= 1u; }
            if (ps->conf == 0u) { ps->pred = c; ps->conf = 1u; }
            for (uint32_t t = (uint32_t)prov + 1u; t < ITT_NT; t += 1u)
            {
                IttSlot* const ns = &g_itt[t][idxs[t]];
                if (ns->tag == 0u || ns->conf <= 1u)
                {
                    ns->tag = tags[t];
                    ns->pred = c;
                    ns->conf = 1u;
                    break;
                }
            }
        }
        for (int k = 7; k >= 1; k -= 1) { hist[k] = hist[k - 1]; }
        hist[0] = (uint64_t)c + 1u;
    }
    return misses;
}

static int cmp_u32(const void* a, const void* b)
{
    const uint32_t x = *(const uint32_t*)a, y = *(const uint32_t*)b;
    return (x > y) - (x < y);
}

static void print_cdf_bytes_toks(
    FILE* f, const char* label, const uint32_t* bytes, const uint32_t* toks, const uint32_t* weight_toks, uint32_t n)
{
    if (n == 0u) { fprintf(f, "CDF\t%s\tn=0\n", label); return; }
    uint64_t b_cnt[5] = {0}, b_wt[5] = {0};
    uint64_t t_cnt[8] = {0}, t_wt[8] = {0};
    uint64_t tot_w = 0u;
    for (uint32_t i = 0u; i < n; i += 1u)
    {
        const uint32_t b = bytes[i];
        const uint32_t tk = toks[i];
        const uint32_t w = weight_toks ? weight_toks[i] : 1u;
        tot_w += w;
        const int bi = (b <= 64u) ? 0 : (b <= 128u) ? 1 : (b <= 256u) ? 2 : (b <= 1024u) ? 3 : 4;
        for (int j = bi; j < 4; j += 1) { b_cnt[j] += 1u; b_wt[j] += w; }
        if (bi == 4) { b_cnt[4] += 1u; b_wt[4] += w; }
        const int ti = (tk <= 8u) ? 0 : (tk <= 16u) ? 1 : (tk <= 32u) ? 2 : (tk <= 64u) ? 3 :
                       (tk <= 128u) ? 4 : (tk <= 256u) ? 5 : (tk <= 1024u) ? 6 : 7;
        for (int j = ti; j < 7; j += 1) { t_cnt[j] += 1u; t_wt[j] += w; }
        if (ti == 7) { t_cnt[7] += 1u; t_wt[7] += w; }
    }
    uint32_t* sb = (uint32_t*)malloc((size_t)n * sizeof(uint32_t));
    uint32_t* st = (uint32_t*)malloc((size_t)n * sizeof(uint32_t));
    memcpy(sb, bytes, (size_t)n * sizeof(uint32_t));
    memcpy(st, toks, (size_t)n * sizeof(uint32_t));
    qsort(sb, n, sizeof(uint32_t), cmp_u32);
    qsort(st, n, sizeof(uint32_t), cmp_u32);
    const double dn = (double)n;
    const double dw = tot_w > 0u ? (double)tot_w : 1.0;
    fprintf(f, "CDF_BYTES_CNT\t%s\tn=%u\tle64=%.2f%%\tle128=%.2f%%\tle256=%.2f%%\tle1024=%.2f%%\tgt1024=%.2f%%\tp50=%u\tp90=%u\tp95=%u\tp99=%u\tp999=%u\tmax=%u\n",
            label, n, 100.0 * b_cnt[0] / dn, 100.0 * b_cnt[1] / dn, 100.0 * b_cnt[2] / dn,
            100.0 * b_cnt[3] / dn, 100.0 * b_cnt[4] / dn,
            sb[n / 2u], sb[(uint64_t)n * 90u / 100u], sb[(uint64_t)n * 95u / 100u],
            sb[(uint64_t)n * 99u / 100u], sb[(uint64_t)n * 999u / 1000u], sb[n - 1u]);
    if (weight_toks)
    {
        fprintf(f, "CDF_BYTES_TOKWT\t%s\tw=%llu\tle64=%.2f%%\tle128=%.2f%%\tle256=%.2f%%\tle1024=%.2f%%\tgt1024=%.2f%%\n",
                label, (unsigned long long)tot_w, 100.0 * b_wt[0] / dw, 100.0 * b_wt[1] / dw,
                100.0 * b_wt[2] / dw, 100.0 * b_wt[3] / dw, 100.0 * b_wt[4] / dw);
    }
    fprintf(f, "CDF_TOKS_CNT\t%s\tn=%u\tle8=%.2f%%\tle16=%.2f%%\tle32=%.2f%%\tle64=%.2f%%\tle128=%.2f%%\tle256=%.2f%%\tle1024=%.2f%%\tgt1024=%.2f%%\tp50=%u\tp90=%u\tp99=%u\tmax=%u\n",
            label, n, 100.0 * t_cnt[0] / dn, 100.0 * t_cnt[1] / dn, 100.0 * t_cnt[2] / dn, 100.0 * t_cnt[3] / dn,
            100.0 * t_cnt[4] / dn, 100.0 * t_cnt[5] / dn, 100.0 * t_cnt[6] / dn, 100.0 * t_cnt[7] / dn,
            st[n / 2u], st[(uint64_t)n * 90u / 100u], st[(uint64_t)n * 99u / 100u], st[n - 1u]);
    if (weight_toks)
    {
        fprintf(f, "CDF_TOKS_TOKWT\t%s\tw=%llu\tle8=%.2f%%\tle16=%.2f%%\tle32=%.2f%%\tle64=%.2f%%\tle128=%.2f%%\tle256=%.2f%%\tle1024=%.2f%%\tgt1024=%.2f%%\n",
                label, (unsigned long long)tot_w, 100.0 * t_wt[0] / dw, 100.0 * t_wt[1] / dw, 100.0 * t_wt[2] / dw,
                100.0 * t_wt[3] / dw, 100.0 * t_wt[4] / dw, 100.0 * t_wt[5] / dw, 100.0 * t_wt[6] / dw, 100.0 * t_wt[7] / dw);
    }
    free(sb);
    free(st);
}

int main(int argc, char** argv)
{
    if (argc < 4)
    {
        fprintf(stderr, "usage: %s <corpus> <input.v4b> <out_prefix>\n", argv[0]);
        return 2;
    }
    const char* const corpus = argv[1];
    const char* const in_path = argv[2];
    const char* const out_pfx = argv[3];

    FILE* const fin = fopen(in_path, "rb");
    if (!fin) { perror("fopen in"); return 1; }
    WfV4bFileHeader hdr;
    if (fread(&hdr, sizeof(hdr), 1u, fin) != 1u || memcmp(hdr.magic, "V4B1", 4u) != 0)
    {
        fprintf(stderr, "invalid V4B1 file: %s\n", in_path);
        return 1;
    }
    WfV4bTok* const toks = (WfV4bTok*)malloc((size_t)(hdr.n_toks + 1u) * sizeof(WfV4bTok));
    WfV4bStmt* const stmts = (WfV4bStmt*)malloc((size_t)(hdr.n_stmts + 1u) * sizeof(WfV4bStmt));
    uint8_t* const brs = (uint8_t*)malloc((size_t)(hdr.n_brs + 1u));
    WfV4bFunc* const funcs = (WfV4bFunc*)malloc((size_t)(hdr.n_funcs + 1u) * sizeof(WfV4bFunc));
    WfV4bFsItem* const fs_items = (WfV4bFsItem*)malloc((size_t)(hdr.n_fs_items + 1u) * sizeof(WfV4bFsItem));
    WfV4bAmpDist* const amp_dists = (WfV4bAmpDist*)malloc((size_t)(hdr.n_amp_dists + 1u) * sizeof(WfV4bAmpDist));
    if (hdr.n_toks) { (void)fread(toks, sizeof(WfV4bTok), hdr.n_toks, fin); }
    if (hdr.n_stmts) { (void)fread(stmts, sizeof(WfV4bStmt), hdr.n_stmts, fin); }
    if (hdr.n_brs) { (void)fread(brs, 1u, hdr.n_brs, fin); }
    if (hdr.n_funcs) { (void)fread(funcs, sizeof(WfV4bFunc), hdr.n_funcs, fin); }
    if (hdr.n_fs_items) { (void)fread(fs_items, sizeof(WfV4bFsItem), hdr.n_fs_items, fin); }
    if (hdr.n_amp_dists) { (void)fread(amp_dists, sizeof(WfV4bAmpDist), hdr.n_amp_dists, fin); }
    fclose(fin);

    // Classify every statement -> shape + packed 11-bit AVX-512 descriptor D + fast-type eligibility
    uint8_t* const st_shape = (uint8_t*)malloc((size_t)(hdr.n_stmts + 1u));
    uint16_t* const st_desc = (uint16_t*)malloc((size_t)(hdr.n_stmts + 1u) * sizeof(uint16_t));
    uint8_t* const st_ft_ok = (uint8_t*)malloc((size_t)(hdr.n_stmts + 1u));
    uint16_t* const st_tok_desc = (uint16_t*)calloc((size_t)(hdr.n_toks + 1u), sizeof(uint16_t));
    uint8_t* const st_tok_shape = (uint8_t*)calloc((size_t)(hdr.n_toks + 1u), sizeof(uint8_t));

    // Fast-type eligibility mask: rejects FLOAT, VOLATILE, STRUCT_BYVAL, ARRAY_NONSCAL, CALL_COLD, GT64
    const uint16_t FT_REJECT_STRICT = V4B_SEM_FLOAT | V4B_SEM_VOLATILE | V4B_SEM_STRUCT_BYVAL |
                                      V4B_SEM_ARRAY_NONSCAL | V4B_SEM_CALL_COLD | V4B_SEM_GT64;

    uint64_t sh_stmts[SH_COUNT] = {0}, sh_toks[SH_COUNT] = {0}, sh_ft_toks[SH_COUNT] = {0};
    uint64_t sh_mops[SH_COUNT] = {0}, sh_eval[SH_COUNT] = {0}, sh_atoms[SH_COUNT] = {0};
    uint64_t sh_post[SH_COUNT] = {0}, sh_infix[SH_COUNT] = {0};
    uint64_t sh_chot[SH_COUNT] = {0}, sh_creg[SH_COUNT] = {0}, sh_ccold[SH_COUNT] = {0};
    uint64_t sh_cond[SH_COUNT] = {0}, sh_decl[SH_COUNT] = {0}, sh_imem[SH_COUNT] = {0};
    uint64_t sh_ctrl[SH_COUNT] = {0}, sh_cexpr[SH_COUNT] = {0}, sh_bypass[SH_COUNT] = {0};
    uint64_t total_stmt_toks = 0u;
    uint64_t cx_stmts[CX_COUNT] = {0}, cx_toks[CX_COUNT] = {0};

    for (uint32_t i = 0u; i < hdr.n_stmts; i += 1u)
    {
        const WfV4bStmt* const st = &stmts[i];
        classify_stmt_v4b(toks, st, &st_shape[i], &st_desc[i]);
        const uint8_t sh = st_shape[i];
        const bool is_idiom = (sh < SH_BRACES);
        const bool ft_ok = is_idiom && ((st->sem_mask & FT_REJECT_STRICT) == 0u);
        st_ft_ok[i] = ft_ok ? 1u : 0u;

        sh_stmts[sh] += 1u;
        sh_toks[sh] += st->tok_len;
        if (ft_ok) { sh_ft_toks[sh] += st->tok_len; }
        sh_mops[sh] += st->mops;
        sh_eval[sh] += st->n_eval_expr;
        sh_atoms[sh] += st->n_atoms;
        sh_post[sh] += st->n_postfix;
        sh_infix[sh] += st->n_infix;
        sh_chot[sh] += st->n_call_hot;
        sh_creg[sh] += st->n_call_reg_warm;
        sh_ccold[sh] += st->n_call_cold;
        sh_cond[sh] += st->n_cond;
        sh_decl[sh] += st->n_decl_warm;
        sh_imem[sh] += st->n_init_mem;
        sh_ctrl[sh] += st->n_ctrl_warm;
        sh_cexpr[sh] += st->n_cold_expr;
        if (st->flags & 16u) { sh_bypass[sh] += 1u; }
        if (sh >= SH_COMPLEX_ASSIGN)
        {
            const uint8_t cr = classify_complex_reason(toks, st);
            cx_stmts[cr] += 1u;
            cx_toks[cr] += st->tok_len;
        }
        total_stmt_toks += st->tok_len;

        const uint32_t te = (st->tok_off + st->tok_len <= hdr.n_toks) ? (st->tok_off + st->tok_len) : hdr.n_toks;
        for (uint32_t ti = st->tok_off; ti < te; ti += 1u)
        {
            st_tok_desc[ti] = st_desc[i];
            st_tok_shape[ti] = sh;
        }
    }

    // Also measure FUSED `if (simple_cond) return/goto/break/continue;` tokens (where next stmt is the jump arm)
    uint64_t fused_if_jump_stmts = 0u, fused_if_jump_toks = 0u;
    for (uint32_t i = 0u; i + 1u < hdr.n_stmts; i += 1u)
    {
        const uint8_t sh = st_shape[i];
        if ((sh == SH_IF_SIMPLE_RET || sh == SH_IF_SIMPLE_GOTO || sh == SH_IF_SIMPLE_BRKCONT) &&
            stmts[i + 1u].fn_idx == stmts[i].fn_idx)
        {
            const uint8_t nsh = st_shape[i + 1u];
            if (nsh == SH_RET_VOID || nsh == SH_RET_LEAF || nsh == SH_RET_OP || nsh == SH_RET_CALL || nsh == SH_BRK_CONT_GOTO_LBL)
            {
                fused_if_jump_stmts += 1u;
                fused_if_jump_toks += stmts[i].tok_len + stmts[i + 1u].tok_len;
            }
        }
    }

    // =========================================================================
    // Dynamic 39-site TAGE-lite branch trace attribution (per shape & per site)
    // =========================================================================
    static uint64_t site_exec[V4B_BR_SITE_COUNT];
    static uint64_t site_misp[V4B_BR_SITE_COUNT];
    static uint64_t sh_site_exec[SH_COUNT][V4B_BR_SITE_COUNT];
    static uint64_t sh_site_misp[SH_COUNT][V4B_BR_SITE_COUNT];
    static uint64_t sh_ft_site_misp[SH_COUNT][V4B_BR_SITE_COUNT];
    memset(site_exec, 0, sizeof(site_exec));
    memset(site_misp, 0, sizeof(site_misp));
    memset(sh_site_exec, 0, sizeof(sh_site_exec));
    memset(sh_site_misp, 0, sizeof(sh_site_misp));
    memset(sh_ft_site_misp, 0, sizeof(sh_ft_site_misp));

    TageBin* const tg = (TageBin*)malloc(sizeof(TageBin));
    tage_bin_init(tg);
    int64_t cur_si = -1;
    for (uint32_t i = 0u; i < hdr.n_brs; i += 1u)
    {
        const uint8_t ev = brs[i];
        if (ev == 0xFEu) { cur_si += 1; continue; }
        if (ev == 0xFFu) { continue; }
        const uint32_t site = ev >> 1;
        const bool taken = (ev & 1u) != 0u;
        if (site >= V4B_BR_SITE_COUNT) { continue; }
        const bool misp = tage_bin_step(tg, site, taken);
        site_exec[site] += 1u;
        if (misp) { site_misp[site] += 1u; }
        if (cur_si >= 0 && (uint32_t)cur_si < hdr.n_stmts)
        {
            const uint8_t sh = st_shape[cur_si];
            sh_site_exec[sh][site] += 1u;
            if (misp)
            {
                sh_site_misp[sh][site] += 1u;
                if (st_ft_ok[cur_si]) { sh_ft_site_misp[sh][site] += 1u; }
            }
        }
    }

    // Rank idiom shapes (0 .. SH_BRACES-1 = 41 parameterized idiom shapes) by token share
    uint8_t rank_ids[SH_BRACES];
    for (uint32_t i = 0u; i < SH_BRACES; i += 1u) { rank_ids[i] = (uint8_t)i; }
    for (uint32_t i = 0u; i < SH_BRACES; i += 1u)
    {
        for (uint32_t j = i + 1u; j < SH_BRACES; j += 1u)
        {
            if (sh_toks[rank_ids[j]] > sh_toks[rank_ids[i]])
            {
                const uint8_t tmp = rank_ids[i]; rank_ids[i] = rank_ids[j]; rank_ids[j] = tmp;
            }
        }
    }

    // Simulate guard / dispatch TAGE costs for Top-8, Top-16, Top-32, All-41 (syntactic & fast-type) + ITTAGE(D) + ITTAGE(Shape)
    uint64_t guard_misp_syn[4] = {0}, guard_misp_ft[4] = {0}, guard_2stg_misp[4] = {0};
    uint64_t streak1_syn[4] = {0}, streak_cnt_syn[4] = {0}, hit_stmts_syn[4] = {0};
    uint64_t ittage_tier_syn[4] = {0}, ittage_tier_ft[4] = {0};
    uint64_t ittage_hit_syn[4] = {0}, ittage_hit_ft[4] = {0};
    uint16_t* const tier_seq = (uint16_t*)malloc((size_t)(hdr.n_stmts + 1u) * sizeof(uint16_t));
    const uint32_t k_tiers[4] = { 8u, 16u, 32u, SH_BRACES };
    for (uint32_t ti = 0u; ti < 4u; ti += 1u)
    {
        bool in_tier[SH_COUNT] = {false};
        for (uint32_t r = 0u; r < k_tiers[ti]; r += 1u) { in_tier[rank_ids[r]] = true; }
        // Syntactic guard stream
        tage_bin_init(tg);
        uint32_t run = 0u;
        for (uint32_t i = 0u; i < hdr.n_stmts; i += 1u)
        {
            const bool hit = in_tier[st_shape[i]];
            if (tage_bin_step(tg, 100u + ti, hit)) { guard_misp_syn[ti] += 1u; }
            if (hit) { hit_stmts_syn[ti] += 1u; run += 1u; }
            else if (run > 0u) { streak_cnt_syn[ti] += 1u; if (run == 1u) { streak1_syn[ti] += 1u; } run = 0u; }
        }
        if (run > 0u) { streak_cnt_syn[ti] += 1u; if (run == 1u) { streak1_syn[ti] += 1u; } }
        // Fast-type single guard stream
        tage_bin_init(tg);
        for (uint32_t i = 0u; i < hdr.n_stmts; i += 1u)
        {
            const bool hit = in_tier[st_shape[i]] && (st_ft_ok[i] != 0u);
            if (tage_bin_step(tg, 200u + ti, hit)) { guard_misp_ft[ti] += 1u; }
        }
        // 2-stage guard (shape hit -> type ok)
        tage_bin_init(tg);
        for (uint32_t i = 0u; i < hdr.n_stmts; i += 1u)
        {
            const bool sh_hit = in_tier[st_shape[i]];
            if (tage_bin_step(tg, 300u + ti, sh_hit)) { guard_2stg_misp[ti] += 1u; }
            if (sh_hit)
            {
                if (tage_bin_step(tg, 400u + ti, st_ft_ok[i] != 0u)) { guard_2stg_misp[ti] += 1u; }
            }
        }
        uint32_t hn = 0u;
        for (uint32_t i = 0u; i < hdr.n_stmts; i += 1u)
        {
            tier_seq[i] = in_tier[st_shape[i]] ? (uint16_t)st_shape[i] : 0xFFu;
        }
        ittage_tier_syn[ti] = sim_ittage_seq(tier_seq, hdr.n_stmts);
        hn = 0u;
        for (uint32_t i = 0u; i < hdr.n_stmts; i += 1u)
        {
            if (in_tier[st_shape[i]]) { tier_seq[hn++] = (uint16_t)st_shape[i]; }
        }
        ittage_hit_syn[ti] = sim_ittage_seq(tier_seq, hn);
        for (uint32_t i = 0u; i < hdr.n_stmts; i += 1u)
        {
            tier_seq[i] = (in_tier[st_shape[i]] && st_ft_ok[i]) ? (uint16_t)st_shape[i] : 0xFFu;
        }
        ittage_tier_ft[ti] = sim_ittage_seq(tier_seq, hdr.n_stmts);
        hn = 0u;
        for (uint32_t i = 0u; i < hdr.n_stmts; i += 1u)
        {
            if (in_tier[st_shape[i]] && st_ft_ok[i]) { tier_seq[hn++] = (uint16_t)st_shape[i]; }
        }
        ittage_hit_ft[ti] = sim_ittage_seq(tier_seq, hn);
    }
    free(tier_seq);

    uint16_t* const shape_seq16 = (uint16_t*)malloc((size_t)(hdr.n_stmts + 1u) * sizeof(uint16_t));
    uint16_t* const scls_seq16 = (uint16_t*)malloc((size_t)(hdr.n_stmts + 1u) * sizeof(uint16_t));
    for (uint32_t i = 0u; i < hdr.n_stmts; i += 1u)
    {
        shape_seq16[i] = st_shape[i];
        scls_seq16[i] = st_desc[i] & 15u;
    }
    const uint64_t ittage_desc_misp = sim_ittage_seq(st_desc, hdr.n_stmts);
    const uint64_t ittage_shape_misp = sim_ittage_seq(shape_seq16, hdr.n_stmts);
    const uint64_t ittage_scls_misp = sim_ittage_seq(scls_seq16, hdr.n_stmts);

    // =========================================================================
    // PART 2: Exact Empirical Shannon Entropy (H0, H1, H2, H4) Raw vs Given D & Shape
    // =========================================================================
    CntTable j0, j1, j2, j4, c1, c2, c4;
    CntTable dj0, dj1, dj2, dj4, dc0, dc1, dc2, dc4; // conditioned on 11-bit packed AVX-512 descriptor D
    CntTable sj0, sj1, sj2, sc0, sc1, sc2;           // conditioned on 49-way parameterized shape S
    CntTable d_u0, d_u1, d_u2, d_u4, d_c1, d_c2, d_c4; // entropy of D sequence itself (bits/stmt)!
    CntTable s_u0, s_u1, s_u2, s_c1, s_c2;             // entropy of Shape sequence itself!

    ct_init(&j0, 10u); ct_init(&j1, 16u); ct_init(&j2, 20u); ct_init(&j4, 22u);
    ct_init(&c1, 10u); ct_init(&c2, 16u); ct_init(&c4, 22u);
    ct_init(&dj0, 18u); ct_init(&dj1, 21u); ct_init(&dj2, 22u); ct_init(&dj4, 23u);
    ct_init(&dc0, 14u); ct_init(&dc1, 18u); ct_init(&dc2, 21u); ct_init(&dc4, 23u);
    ct_init(&sj0, 16u); ct_init(&sj1, 20u); ct_init(&sj2, 22u);
    ct_init(&sc0, 10u); ct_init(&sc1, 16u); ct_init(&sc2, 20u);
    ct_init(&d_u0, 14u); ct_init(&d_u1, 18u); ct_init(&d_u2, 20u); ct_init(&d_u4, 21u);
    ct_init(&d_c1, 14u); ct_init(&d_c2, 18u); ct_init(&d_c4, 20u);
    ct_init(&s_u0, 10u); ct_init(&s_u1, 14u); ct_init(&s_u2, 18u);
    ct_init(&s_c1, 10u); ct_init(&s_c2, 14u);

    // Online prequential 4-gram predictor miss rate & cross-entropy (within function boundaries!)
    CntTable p4_ctx, p4_jnt;
    ct_init(&p4_ctx, 21u);
    ct_init(&p4_jnt, 22u);
    // Also online 4-gram top-1 predictor (hashes context -> best next token)
    uint64_t online_4g_toks = 0u, online_4g_misses = 0u;
    double online_4g_bits = 0.0;

    // 1. Token transition entropies strictly inside each function body
    for (uint32_t fi = 0u; fi < hdr.n_funcs; fi += 1u)
    {
        const uint32_t off = funcs[fi].tok_off;
        const uint32_t n = funcs[fi].body_toks;
        uint64_t h1 = 0u, h2 = 0u, h4 = 0u;
        for (uint32_t i = 0u; i < n; i += 1u)
        {
            const uint32_t ti = off + i;
            const uint64_t x = toks[ti].kind;
            const uint64_t d = st_tok_desc[ti];
            const uint64_t sh = st_tok_shape[ti];

            ct_inc(&j0, x + 1u);
            ct_inc(&dc0, d + 1u);
            ct_inc(&dj0, ((d + 1u) << 8) | x);
            ct_inc(&sc0, sh + 1u);
            ct_inc(&sj0, ((sh + 1u) << 8) | x);

            if (i >= 1u)
            {
                ct_inc(&c1, h1);
                ct_inc(&j1, (h1 << 8) | x);
                const uint64_t dk1 = ((d + 1u) << 8) | h1;
                ct_inc(&dc1, dk1);
                ct_inc(&dj1, (dk1 << 8) | x);
                const uint64_t sk1 = ((sh + 1u) << 8) | h1;
                ct_inc(&sc1, sk1);
                ct_inc(&sj1, (sk1 << 8) | x);
            }
            if (i >= 2u)
            {
                ct_inc(&c2, h2);
                ct_inc(&j2, (h2 << 8) | x);
                const uint64_t dk2 = ((d + 1u) << 16) | h2;
                ct_inc(&dc2, dk2);
                ct_inc(&dj2, (dk2 << 8) | x);
                const uint64_t sk2 = ((sh + 1u) << 16) | h2;
                ct_inc(&sc2, sk2);
                ct_inc(&sj2, (sk2 << 8) | x);
            }
            if (i >= 4u)
            {
                ct_inc(&c4, h4);
                ct_inc(&j4, (h4 << 8) | x);
                const uint64_t dk4 = ((d + 1u) << 32) | h4;
                ct_inc(&dc4, dk4);
                ct_inc(&dj4, (dk4 << 8) | x);

                // Online prequential KT cross-entropy (alphabet V=128)
                const uint32_t c_prev = ct_get(&p4_ctx, h4);
                const uint32_t j_prev = ct_get(&p4_jnt, (h4 << 8) | x);
                online_4g_bits += -log2(((double)j_prev + 0.5) / ((double)c_prev + 64.0));
                online_4g_toks += 1u;
                ct_inc(&p4_ctx, h4);
                ct_inc(&p4_jnt, (h4 << 8) | x);
            }
            h1 = x;
            h2 = ((h2 << 8) | x) & 0xffffu;
            h4 = ((h4 << 8) | x) & 0xffffffffu;
        }
    }

    // Online 4-gram top-1 token predictor (reproducing Claude's 4-gram body-token miss benchmark)
    typedef struct Pred4Slot { uint64_t key; uint8_t best; uint8_t used; } Pred4Slot;
    const uint32_t P4_SZ = 1u << 20;
    const uint32_t P4_MASK = P4_SZ - 1u;
    Pred4Slot* const p4 = (Pred4Slot*)calloc(P4_SZ, sizeof(Pred4Slot));
    for (uint32_t fi = 0u; fi < hdr.n_funcs; fi += 1u)
    {
        const uint32_t off = funcs[fi].tok_off;
        const uint32_t n = funcs[fi].body_toks;
        uint64_t h4 = 0u;
        for (uint32_t i = 0u; i < n; i += 1u)
        {
            const uint8_t x = toks[off + i].kind;
            if (i >= 4u)
            {
                const uint32_t idx = (uint32_t)(hash64(h4) & P4_MASK);
                if (!p4[idx].used || p4[idx].key != h4 || p4[idx].best != x)
                {
                    online_4g_misses += 1u;
                }
                p4[idx].used = 1u;
                p4[idx].key = h4;
                p4[idx].best = x;
            }
            h4 = ((h4 << 8) | (uint64_t)x) & 0xffffffffu;
        }
    }
    free(p4);

    // 2. Descriptor sequence D_t & Shape sequence S_t entropies (within function boundaries!)
    uint32_t prev_fn = UINT32_MAX;
    uint32_t fn_st_idx = 0u;
    uint64_t dh1 = 0u, dh2 = 0u, dh4 = 0u;
    uint64_t sh1 = 0u, sh2 = 0u;
    for (uint32_t i = 0u; i < hdr.n_stmts; i += 1u)
    {
        if (stmts[i].fn_idx != prev_fn) { prev_fn = stmts[i].fn_idx; fn_st_idx = 0u; dh1 = dh2 = dh4 = sh1 = sh2 = 0u; }
        const uint64_t d = st_desc[i];
        const uint64_t sh = st_shape[i];
        ct_inc(&d_u0, d + 1u);
        ct_inc(&s_u0, sh + 1u);
        if (fn_st_idx >= 1u)
        {
            ct_inc(&d_c1, dh1); ct_inc(&d_u1, (dh1 << 12) | d);
            ct_inc(&s_c1, sh1); ct_inc(&s_u1, (sh1 << 8) | sh);
        }
        if (fn_st_idx >= 2u)
        {
            ct_inc(&d_c2, dh2); ct_inc(&d_u2, (dh2 << 12) | d);
            ct_inc(&s_c2, sh2); ct_inc(&s_u2, (sh2 << 8) | sh);
        }
        if (fn_st_idx >= 4u)
        {
            ct_inc(&d_c4, dh4); ct_inc(&d_u4, (dh4 << 12) | d);
        }
        dh1 = d;
        dh2 = ((dh2 << 12) | d) & 0xffffffu;
        dh4 = ((dh4 << 12) | d) & UINT64_C(0xffffffffffff);
        sh1 = sh;
        sh2 = ((sh2 << 8) | sh) & 0xffffu;
        fn_st_idx += 1u;
    }

    double h0, h0_mm, h1, h1_mm, h2, h2_mm, h4, h4_mm;
    double hd0, hd0_mm, hd1, hd1_mm, hd2, hd2_mm, hd4, hd4_mm;
    double hs0, hs0_mm, hs1, hs1_mm, hs2, hs2_mm;
    double d_h0, d_h0_mm, d_h1, d_h1_mm, d_h2, d_h2_mm, d_h4, d_h4_mm;
    double s_h0, s_h0_mm, s_h1, s_h1_mm, s_h2, s_h2_mm;
    compute_cond_entropy(&j0, NULL, &h0, &h0_mm);
    compute_cond_entropy(&j1, &c1, &h1, &h1_mm);
    compute_cond_entropy(&j2, &c2, &h2, &h2_mm);
    compute_cond_entropy(&j4, &c4, &h4, &h4_mm);
    compute_cond_entropy(&dj0, &dc0, &hd0, &hd0_mm);
    compute_cond_entropy(&dj1, &dc1, &hd1, &hd1_mm);
    compute_cond_entropy(&dj2, &dc2, &hd2, &hd2_mm);
    compute_cond_entropy(&dj4, &dc4, &hd4, &hd4_mm);
    compute_cond_entropy(&sj0, &sc0, &hs0, &hs0_mm);
    compute_cond_entropy(&sj1, &sc1, &hs1, &hs1_mm);
    compute_cond_entropy(&sj2, &sc2, &hs2, &hs2_mm);
    compute_cond_entropy(&d_u0, NULL, &d_h0, &d_h0_mm);
    compute_cond_entropy(&d_u1, &d_c1, &d_h1, &d_h1_mm);
    compute_cond_entropy(&d_u2, &d_c2, &d_h2, &d_h2_mm);
    compute_cond_entropy(&d_u4, &d_c4, &d_h4, &d_h4_mm);
    compute_cond_entropy(&s_u0, NULL, &s_h0, &s_h0_mm);
    compute_cond_entropy(&s_u1, &s_c1, &s_h1, &s_h1_mm);
    compute_cond_entropy(&s_u2, &s_c2, &s_h2, &s_h2_mm);

    // =========================================================================
    // Write structured TSV outputs: <out_pfx>_summary.txt, _shapes.tsv, _sites.tsv
    // =========================================================================
    char path[1024];
    snprintf(path, sizeof(path), "%s_shapes.tsv", out_pfx);
    FILE* fsh = fopen(path, "w");
    fprintf(fsh, "shape_id\tname\tfamily\tstmts\ttoks\ttok_pct\tft_toks\tft_tok_pct\tmops\teval_expr\tatoms\tpostfix\tinfix\tcall_hot\tcall_reg\tcall_cold\tcond\tdecl_warm\tinit_mem\tctrl_warm\tcold_expr\tbypass_stmts\ttage_misp_all\ttage_misp_ft\ttage_misp_outer\ttage_misp_interior\n");
    for (uint32_t sh = 0u; sh < SH_COUNT; sh += 1u)
    {
        uint64_t ma = 0u, mf = 0u, mout = 0u, mint = 0u;
        for (uint32_t s = 0u; s < V4B_BR_SITE_COUNT; s += 1u)
        {
            ma += sh_site_misp[sh][s];
            mf += sh_ft_site_misp[sh][s];
            if (s <= 10u) { mout += sh_site_misp[sh][s]; }
            else { mint += sh_site_misp[sh][s]; }
        }
        fprintf(fsh, "%u\t%s\t%s\t%llu\t%llu\t%.4f\t%llu\t%.4f\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\n",
                sh, g_shape_names[sh], g_shape_family[sh],
                (unsigned long long)sh_stmts[sh], (unsigned long long)sh_toks[sh],
                100.0 * (double)sh_toks[sh] / (double)(total_stmt_toks ? total_stmt_toks : 1u),
                (unsigned long long)sh_ft_toks[sh],
                100.0 * (double)sh_ft_toks[sh] / (double)(total_stmt_toks ? total_stmt_toks : 1u),
                (unsigned long long)sh_mops[sh], (unsigned long long)sh_eval[sh], (unsigned long long)sh_atoms[sh],
                (unsigned long long)sh_post[sh], (unsigned long long)sh_infix[sh], (unsigned long long)sh_chot[sh],
                (unsigned long long)sh_creg[sh], (unsigned long long)sh_ccold[sh], (unsigned long long)sh_cond[sh],
                (unsigned long long)sh_decl[sh], (unsigned long long)sh_imem[sh], (unsigned long long)sh_ctrl[sh],
                (unsigned long long)sh_cexpr[sh], (unsigned long long)sh_bypass[sh],
                (unsigned long long)ma, (unsigned long long)mf, (unsigned long long)mout, (unsigned long long)mint);
    }
    fclose(fsh);

    // Per-site x shape TAGE mispredict breakdown (for exact hardware IBS/LBR scaling!)
    snprintf(path, sizeof(path), "%s_sites.tsv", out_pfx);
    FILE* fsi = fopen(path, "w");
    fprintf(fsi, "site_id\tsite_name\texec\ttage_misp\ttop8_syn_misp\ttop16_syn_misp\ttop32_syn_misp\tall41_syn_misp\ttop8_ft_misp\ttop16_ft_misp\ttop32_ft_misp\tall41_ft_misp\n");
    for (uint32_t s = 0u; s < V4B_BR_SITE_COUNT; s += 1u)
    {
        uint64_t tsyn[4] = {0}, tft[4] = {0};
        for (uint32_t ti = 0u; ti < 4u; ti += 1u)
        {
            for (uint32_t r = 0u; r < k_tiers[ti]; r += 1u)
            {
                tsyn[ti] += sh_site_misp[rank_ids[r]][s];
                tft[ti] += sh_ft_site_misp[rank_ids[r]][s];
            }
        }
        fprintf(fsi, "%u\t%s\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\n",
                s, g_br_names[s], (unsigned long long)site_exec[s], (unsigned long long)site_misp[s],
                (unsigned long long)tsyn[0], (unsigned long long)tsyn[1], (unsigned long long)tsyn[2], (unsigned long long)tsyn[3],
                (unsigned long long)tft[0], (unsigned long long)tft[1], (unsigned long long)tft[2], (unsigned long long)tft[3]);
    }
    fclose(fsi);

    // Main summary file (Parts 1, 2, 3)
    snprintf(path, sizeof(path), "%s_summary.txt", out_pfx);
    FILE* fout = fopen(path, "w");
    const double avg_toks_per_stmt = hdr.n_stmts ? ((double)total_stmt_toks / (double)hdr.n_stmts) : 0.0;
    fprintf(fout, "CORPUS\t%s\tfuncs=%u\tstmts=%u\tbody_toks=%u\tstmt_toks=%llu\tavg_toks_per_stmt=%.3f\tbr_events=%u\tfs_items=%u\tamp_dists=%u\n",
            corpus, hdr.n_funcs, hdr.n_stmts, hdr.n_toks, (unsigned long long)total_stmt_toks,
            avg_toks_per_stmt, hdr.n_brs, hdr.n_fs_items, hdr.n_amp_dists);

    // Part 1 cumulative Top-8 / Top-16 / Top-32 / All-41
    fprintf(fout, "\n=== PART1_CUMULATIVE_TIERS ===\n");
    uint64_t tot_tage_misp = 0u, tot_tage_outer = 0u, tot_tage_inner = 0u;
    for (uint32_t s = 0u; s < V4B_BR_SITE_COUNT; s += 1u)
    {
        tot_tage_misp += site_misp[s];
        if (s <= 10u) { tot_tage_outer += site_misp[s]; }
        else { tot_tage_inner += site_misp[s]; }
    }
    fprintf(fout, "TAGE_39SITE_TOTAL\tmisp=%llu\touter_11=%llu\tinner_28=%llu\tittage_desc=%llu\tittage_shape=%llu\tittage_scls16=%llu\n",
            (unsigned long long)tot_tage_misp, (unsigned long long)tot_tage_outer, (unsigned long long)tot_tage_inner,
            (unsigned long long)ittage_desc_misp, (unsigned long long)ittage_shape_misp, (unsigned long long)ittage_scls_misp);
    fprintf(fout, "FUSED_IF_JUMP\tstmts=%llu\ttoks=%llu\ttok_pct=%.2f%%\n",
            (unsigned long long)fused_if_jump_stmts, (unsigned long long)fused_if_jump_toks,
            100.0 * (double)fused_if_jump_toks / (double)(total_stmt_toks ? total_stmt_toks : 1u));
    const char* const tnames[4] = { "Top-8", "Top-16", "Top-32", "All-41" };
    for (uint32_t ti = 0u; ti < 4u; ti += 1u)
    {
        uint64_t ct_syn = 0u, ct_ft = 0u, cm_syn = 0u, cm_ft = 0u, cm_syn_in = 0u, cm_ft_in = 0u; (void)cm_ft_in;
        for (uint32_t r = 0u; r < k_tiers[ti]; r += 1u)
        {
            const uint8_t sh = rank_ids[r];
            ct_syn += sh_toks[sh];
            ct_ft += sh_ft_toks[sh];
            for (uint32_t s = 0u; s < V4B_BR_SITE_COUNT; s += 1u)
            {
                cm_syn += sh_site_misp[sh][s];
                cm_ft += sh_ft_site_misp[sh][s];
                if (s > 10u) { cm_syn_in += sh_site_misp[sh][s]; cm_ft_in += sh_ft_site_misp[sh][s]; }
            }
        }
        const double mean_hit = streak_cnt_syn[ti] ? ((double)hit_stmts_syn[ti] / (double)streak_cnt_syn[ti]) : 0.0;
        const double s1_pct = streak_cnt_syn[ti] ? (100.0 * (double)streak1_syn[ti] / (double)streak_cnt_syn[ti]) : 0.0;
        fprintf(fout, "TIER\t%s\tsyn_tok_pct=%.2f%%\tft_tok_pct=%.2f%%\t"
                "tage_gross_syn=%llu(%.2f%%)\ttage_inner_syn=%llu(%.2f%%)\tguard_syn=%llu\tnet_syn_all=%lld(%.2f%%)\tnet_syn_in=%lld(%.2f%%)\t"
                "tage_gross_ft=%llu(%.2f%%)\tguard_ft=%llu\tguard_2stg=%llu\tnet_ft_all=%lld(%.2f%%)\t"
                "ittage_syn=%llu\tittage_ft=%llu\tittage_hit_syn=%llu\tittage_hit_ft=%llu\tmean_hit=%.2f\tlen1=%.1f%%\n",
                tnames[ti],
                100.0 * (double)ct_syn / (double)(total_stmt_toks ? total_stmt_toks : 1u),
                100.0 * (double)ct_ft / (double)(total_stmt_toks ? total_stmt_toks : 1u),
                (unsigned long long)cm_syn, 100.0 * (double)cm_syn / (double)(tot_tage_misp ? tot_tage_misp : 1u),
                (unsigned long long)cm_syn_in, 100.0 * (double)cm_syn_in / (double)(tot_tage_misp ? tot_tage_misp : 1u),
                (unsigned long long)guard_misp_syn[ti],
                (long long)cm_syn - (long long)guard_misp_syn[ti],
                100.0 * ((double)cm_syn - (double)guard_misp_syn[ti]) / (double)(tot_tage_misp ? tot_tage_misp : 1u),
                (long long)cm_syn_in - (long long)guard_misp_syn[ti],
                100.0 * ((double)cm_syn_in - (double)guard_misp_syn[ti]) / (double)(tot_tage_misp ? tot_tage_misp : 1u),
                (unsigned long long)cm_ft, 100.0 * (double)cm_ft / (double)(tot_tage_misp ? tot_tage_misp : 1u),
                (unsigned long long)guard_misp_ft[ti], (unsigned long long)guard_2stg_misp[ti],
                (long long)cm_ft - (long long)guard_misp_ft[ti],
                100.0 * ((double)cm_ft - (double)guard_misp_ft[ti]) / (double)(tot_tage_misp ? tot_tage_misp : 1u),
                (unsigned long long)ittage_tier_syn[ti], (unsigned long long)ittage_tier_ft[ti],
                (unsigned long long)ittage_hit_syn[ti], (unsigned long long)ittage_hit_ft[ti],
                mean_hit, s1_pct);
    }

    fprintf(fout, "\n=== PART1B_COMPLEX_FALLBACK_ANATOMY ===\n");
    for (uint32_t ci = 0u; ci < CX_COUNT; ci += 1u)
    {
        fprintf(fout, "COMPLEX_CAUSE\t%s\tstmts=%llu\ttoks=%llu\ttok_pct=%.2f%%\n",
                g_cx_names[ci], (unsigned long long)cx_stmts[ci], (unsigned long long)cx_toks[ci],
                100.0 * (double)cx_toks[ci] / (double)(total_stmt_toks ? total_stmt_toks : 1u));
    }

    // Part 2 Shannon entropy table
    fprintf(fout, "\n=== PART2_SHANNON_ENTROPY ===\n");
    fprintf(fout, "RAW_TOKEN_ENTROPY\tH0=%.4f(mm=%.4f)\tH1=%.4f(mm=%.4f)\tH2=%.4f(mm=%.4f)\tH4=%.4f(mm=%.4f)\t"
            "online_4g_xent=%.4f\tonline_4g_miss_per_tok=%.4f\tK_j1=%llu\tK_j2=%llu\tK_j4=%llu\n",
            h0, h0_mm, h1, h1_mm, h2, h2_mm, h4, h4_mm,
            online_4g_toks ? (online_4g_bits / (double)online_4g_toks) : 0.0,
            online_4g_toks ? ((double)online_4g_misses / (double)online_4g_toks) : 0.0,
            (unsigned long long)j1.distinct, (unsigned long long)j2.distinct, (unsigned long long)j4.distinct);
    fprintf(fout, "COND_GIVEN_AVX512_DESC_PER_TOK\tH0_D=%.4f(mm=%.4f)\tH1_D=%.4f(mm=%.4f)\tH2_D=%.4f(mm=%.4f)\tH4_D=%.4f(mm=%.4f)\t"
            "MI_H1=%.4f(%.1f%%)\tMI_H2=%.4f(%.1f%%)\tMI_H4=%.4f(%.1f%%)\n",
            hd0, hd0_mm, hd1, hd1_mm, hd2, hd2_mm, hd4, hd4_mm,
            h1 - hd1, h1 > 0.0 ? 100.0 * (h1 - hd1) / h1 : 0.0,
            h2 - hd2, h2 > 0.0 ? 100.0 * (h2 - hd2) / h2 : 0.0,
            h4 - hd4, h4 > 0.0 ? 100.0 * (h4 - hd4) / h4 : 0.0);
    fprintf(fout, "COND_GIVEN_AVX512_DESC_PER_STMT\tH0_D=%.4f\tH1_D=%.4f\tH2_D=%.4f\tH4_D=%.4f\traw_H1_stmt=%.4f\traw_H2_stmt=%.4f\traw_H4_stmt=%.4f\n",
            hd0 * avg_toks_per_stmt, hd1 * avg_toks_per_stmt, hd2 * avg_toks_per_stmt, hd4 * avg_toks_per_stmt,
            h1 * avg_toks_per_stmt, h2 * avg_toks_per_stmt, h4 * avg_toks_per_stmt);
    fprintf(fout, "COND_GIVEN_49SHAPE_PER_TOK\tH0_S=%.4f(mm=%.4f)\tH1_S=%.4f(mm=%.4f)\tH2_S=%.4f(mm=%.4f)\tMI_H1=%.4f(%.1f%%)\tMI_H2=%.4f(%.1f%%)\n",
            hs0, hs0_mm, hs1, hs1_mm, hs2, hs2_mm,
            h1 - hs1, h1 > 0.0 ? 100.0 * (h1 - hs1) / h1 : 0.0,
            h2 - hs2, h2 > 0.0 ? 100.0 * (h2 - hs2) / h2 : 0.0);
    fprintf(fout, "DESCRIPTOR_DISPATCH_ENTROPY\tdistinct_D=%llu\tH0_stmt=%.4f\tH1_stmt=%.4f(mm=%.4f)\tH2_stmt=%.4f(mm=%.4f)\tH4_stmt=%.4f(mm=%.4f)\t"
            "H0_tok=%.4f\tH1_tok=%.4f\tH2_tok=%.4f\tittage_miss_rate=%.4f\n",
            (unsigned long long)d_u0.distinct, d_h0, d_h1, d_h1_mm, d_h2, d_h2_mm, d_h4, d_h4_mm,
            avg_toks_per_stmt > 0.0 ? d_h0 / avg_toks_per_stmt : 0.0,
            avg_toks_per_stmt > 0.0 ? d_h1 / avg_toks_per_stmt : 0.0,
            avg_toks_per_stmt > 0.0 ? d_h2 / avg_toks_per_stmt : 0.0,
            hdr.n_stmts ? ((double)ittage_desc_misp / (double)hdr.n_stmts) : 0.0);
    fprintf(fout, "SHAPE49_DISPATCH_ENTROPY\tdistinct_S=%llu\tH0_stmt=%.4f\tH1_stmt=%.4f(mm=%.4f)\tH2_stmt=%.4f(mm=%.4f)\tittage_miss_rate=%.4f\n",
            (unsigned long long)s_u0.distinct, s_h0, s_h1, s_h1_mm, s_h2, s_h2_mm,
            hdr.n_stmts ? ((double)ittage_shape_misp / (double)hdr.n_stmts) : 0.0);

    // Part 3: Streaming Lookahead CDFs & amp_mask Pre-Scan Feasibility
    fprintf(fout, "\n=== PART3_STREAMING_LOOKAHEAD_AND_AMP_MASK ===\n");
    // 3a. FUNC_BODY statements
    uint32_t* const st_b = (uint32_t*)malloc((size_t)(hdr.n_stmts + 1u) * sizeof(uint32_t));
    uint32_t* const st_t = (uint32_t*)malloc((size_t)(hdr.n_stmts + 1u) * sizeof(uint32_t));
    uint32_t* const for_b = (uint32_t*)malloc((size_t)(hdr.n_stmts + 1u) * sizeof(uint32_t));
    uint32_t* const for_t = (uint32_t*)malloc((size_t)(hdr.n_stmts + 1u) * sizeof(uint32_t));
    uint32_t n_for = 0u;
    for (uint32_t i = 0u; i < hdr.n_stmts; i += 1u)
    {
        st_b[i] = stmts[i].text_bytes;
        st_t[i] = stmts[i].tok_len;
        if (stmts[i].cat == V4B_CAT_FOR_HDR && stmts[i].ctrl_span_toks > 0u)
        {
            for_b[n_for] = stmts[i].ctrl_span_bytes;
            for_t[n_for] = stmts[i].ctrl_span_toks;
            n_for += 1u;
        }
    }
    print_cdf_bytes_toks(fout, "FUNC_BODY_STMT", st_b, st_t, st_t, hdr.n_stmts);
    print_cdf_bytes_toks(fout, "FUNC_BODY_FOR_STEP_SPAN", for_b, for_t, NULL, n_for);

    // 3b. Whole function body sizes
    uint32_t* const fn_b = (uint32_t*)malloc((size_t)(hdr.n_funcs + 1u) * sizeof(uint32_t));
    uint32_t* const fn_t = (uint32_t*)malloc((size_t)(hdr.n_funcs + 1u) * sizeof(uint32_t));
    for (uint32_t i = 0u; i < hdr.n_funcs; i += 1u)
    {
        fn_b[i] = funcs[i].body_bytes;
        fn_t[i] = funcs[i].body_toks;
    }
    print_cdf_bytes_toks(fout, "WHOLE_FUNC_BODY", fn_b, fn_t, fn_t, hdr.n_funcs);

    // 3c. FILE_SCOPE disambiguation & full non-fn item spans
    uint32_t* const fsd_b = (uint32_t*)malloc((size_t)(hdr.n_fs_items + 1u) * sizeof(uint32_t));
    uint32_t* const fsd_t = (uint32_t*)malloc((size_t)(hdr.n_fs_items + 1u) * sizeof(uint32_t));
    uint32_t* const fsnf_b = (uint32_t*)malloc((size_t)(hdr.n_fs_items + 1u) * sizeof(uint32_t));
    uint32_t* const fsnf_t = (uint32_t*)malloc((size_t)(hdr.n_fs_items + 1u) * sizeof(uint32_t));
    uint32_t* const fsall_b = (uint32_t*)malloc((size_t)(hdr.n_fs_items + 1u) * sizeof(uint32_t));
    uint32_t* const fsall_t = (uint32_t*)malloc((size_t)(hdr.n_fs_items + 1u) * sizeof(uint32_t));
    uint32_t n_fsnf = 0u;
    for (uint32_t i = 0u; i < hdr.n_fs_items; i += 1u)
    {
        fsd_b[i] = fs_items[i].disambig_bytes;
        fsd_t[i] = fs_items[i].disambig_toks;
        fsall_b[i] = fs_items[i].full_bytes;
        fsall_t[i] = fs_items[i].full_toks;
        if (fs_items[i].fs_kind != 3u)
        {
            fsnf_b[n_fsnf] = fs_items[i].full_bytes;
            fsnf_t[n_fsnf] = fs_items[i].full_toks;
            n_fsnf += 1u;
        }
    }
    print_cdf_bytes_toks(fout, "FILE_SCOPE_DISAMBIG", fsd_b, fsd_t, fsd_t, hdr.n_fs_items);
    print_cdf_bytes_toks(fout, "FILE_SCOPE_NON_FN_FULL", fsnf_b, fsnf_t, fsnf_t, n_fsnf);
    print_cdf_bytes_toks(fout, "FILE_SCOPE_ALL_FULL", fsall_b, fsall_t, fsall_t, hdr.n_fs_items);

    // 3d. amp_mask function & token breakdown + decl-to-amp distance CDF
    uint64_t amp_fn_cnt[6] = {0}, amp_tok_cnt[6] = {0};
    uint64_t tot_fn_toks = 0u;
    uint64_t sum_raw_amp = 0u, sum_mask_bits = 0u, sum_un_amp = 0u, sum_un_pt = 0u, sum_un_gf = 0u, sum_un_agg = 0u, sum_un_sc = 0u;
    for (uint32_t i = 0u; i < hdr.n_funcs; i += 1u)
    {
        const WfV4bFunc* const fn = &funcs[i];
        const uint8_t c = fn->amp_cat < 6u ? fn->amp_cat : 5u;
        amp_fn_cnt[c] += 1u;
        amp_tok_cnt[c] += fn->body_toks;
        tot_fn_toks += fn->body_toks;
        sum_raw_amp += fn->raw_amp_cnt;
        sum_mask_bits += fn->amp_mask_bits;
        sum_un_amp += fn->unary_amp_cnt;
        sum_un_pt += fn->unary_pointee_cnt;
        sum_un_gf += fn->unary_global_fn_cnt;
        sum_un_agg += fn->unary_local_agg_cnt;
        sum_un_sc += fn->unary_local_scalar_cnt;
    }
    static const char* const ac_names[6] = {
        "0_amp_mask_eq_0", "1_bin_amp_only", "2_pointee_only_5278",
        "3_global_or_fn_only", "4_local_struct_arr_only", "5_true_local_scalar_ptr"
    };
    for (int c = 0; c < 6; c += 1)
    {
        fprintf(fout, "AMP_CAT\t%s\tfuncs=%llu(%.2f%%)\ttoks=%llu(%.2f%%)\n",
                ac_names[c], (unsigned long long)amp_fn_cnt[c],
                hdr.n_funcs ? 100.0 * (double)amp_fn_cnt[c] / (double)hdr.n_funcs : 0.0,
                (unsigned long long)amp_tok_cnt[c],
                tot_fn_toks ? 100.0 * (double)amp_tok_cnt[c] / (double)tot_fn_toks : 0.0);
    }
    fprintf(fout, "AMP_OCCURRENCES\traw_amp=%llu\tamp_mask_bits=%llu\tunary_amp=%llu\tpointee_5278=%llu(%.1f%%)\tglobal_fn=%llu(%.1f%%)\tlocal_agg=%llu(%.1f%%)\ttrue_local_scalar=%llu(%.1f%%)\n",
            (unsigned long long)sum_raw_amp, (unsigned long long)sum_mask_bits, (unsigned long long)sum_un_amp,
            (unsigned long long)sum_un_pt, sum_un_amp ? 100.0 * sum_un_pt / sum_un_amp : 0.0,
            (unsigned long long)sum_un_gf, sum_un_amp ? 100.0 * sum_un_gf / sum_un_amp : 0.0,
            (unsigned long long)sum_un_agg, sum_un_amp ? 100.0 * sum_un_agg / sum_un_amp : 0.0,
            (unsigned long long)sum_un_sc, sum_un_amp ? 100.0 * sum_un_sc / sum_un_amp : 0.0);

    uint32_t* const ad_sb = (uint32_t*)malloc((size_t)(hdr.n_amp_dists + 1u) * sizeof(uint32_t));
    uint32_t* const ad_st = (uint32_t*)malloc((size_t)(hdr.n_amp_dists + 1u) * sizeof(uint32_t));
    uint32_t n_ad_sc = 0u;
    for (uint32_t i = 0u; i < hdr.n_amp_dists; i += 1u)
    {
        if (amp_dists[i].is_agg == 0u)
        {
            ad_sb[n_ad_sc] = amp_dists[i].decl_to_amp_bytes;
            ad_st[n_ad_sc] = amp_dists[i].decl_to_amp_toks;
            n_ad_sc += 1u;
        }
    }
    print_cdf_bytes_toks(fout, "DECL_TO_TRUE_LOCAL_AMP", ad_sb, ad_st, NULL, n_ad_sc);

    fclose(fout);
    printf("ANALYZED %s: funcs=%u stmts=%u body_toks=%u H1=%.3f H2=%.3f H4=%.3f H1|D=%.3f H2|D=%.3f H(D)=%.3f/stmt amp0=%.1f%% true_loc_sc=%.1f%%\n",
           corpus, hdr.n_funcs, hdr.n_stmts, hdr.n_toks, h1, h2, h4, hd1, hd2, d_h0,
           hdr.n_funcs ? 100.0 * amp_fn_cnt[0] / hdr.n_funcs : 0.0,
           hdr.n_funcs ? 100.0 * amp_fn_cnt[5] / hdr.n_funcs : 0.0);

    // Cleanup
    ct_free(&j0); ct_free(&j1); ct_free(&j2); ct_free(&j4);
    ct_free(&c1); ct_free(&c2); ct_free(&c4);
    ct_free(&dj0); ct_free(&dj1); ct_free(&dj2); ct_free(&dj4);
    ct_free(&dc0); ct_free(&dc1); ct_free(&dc2); ct_free(&dc4);
    ct_free(&sj0); ct_free(&sj1); ct_free(&sj2);
    ct_free(&sc0); ct_free(&sc1); ct_free(&sc2);
    ct_free(&d_u0); ct_free(&d_u1); ct_free(&d_u2); ct_free(&d_u4);
    ct_free(&d_c1); ct_free(&d_c2); ct_free(&d_c4);
    ct_free(&s_u0); ct_free(&s_u1); ct_free(&s_u2);
    ct_free(&s_c1); ct_free(&s_c2);
    ct_free(&p4_ctx); ct_free(&p4_jnt);
    free(toks); free(stmts); free(brs); free(funcs); free(fs_items); free(amp_dists);
    free(st_shape); free(st_desc); free(st_ft_ok); free(st_tok_desc); free(st_tok_shape);
    free(shape_seq16); free(scls_seq16); free(tg);
    free(st_b); free(st_t); free(for_b); free(for_t); free(fn_b); free(fn_t);
    free(fsd_b); free(fsd_t); free(fsnf_b); free(fsnf_t); free(fsall_b); free(fsall_t);
    free(ad_sb); free(ad_st);
    return 0;
}
