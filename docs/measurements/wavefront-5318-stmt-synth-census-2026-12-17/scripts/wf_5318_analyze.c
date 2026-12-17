// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Step 0 Coverage, Streak, Predictor & LBR/IBS Cross-Reference Analyzer for buster#5318.
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define WF5318_MAGIC UINT32_C(0x38313335)
#define WF5318_VERSION UINT32_C(1)

// Token kind constants matching src/buster/compiler/c_wavefront_base.h
#define WF_TOK_EOF 0u
#define WF_TOK_IDENT 1u
#define WF_TOK_INT 2u
#define WF_TOK_STR 3u
#define WF_TOK_CHAR 4u
#define WF_TOK_INT64 5u
#define WF_TOK_FLOAT 6u
#define WF_TOK_LPAREN 16u
#define WF_TOK_RPAREN 17u
#define WF_TOK_LBRACE 18u
#define WF_TOK_RBRACE 19u
#define WF_TOK_LBRACKET 20u
#define WF_TOK_RBRACKET 21u
#define WF_TOK_SEMI 22u
#define WF_TOK_COMMA 23u
#define WF_TOK_COLON 24u
#define WF_TOK_QUESTION 25u
#define WF_TOK_DOT 26u
#define WF_TOK_ARROW 27u
#define WF_TOK_BITNOT 28u
#define WF_TOK_ASSIGN 32u
#define WF_TOK_ADD_ASSIGN 33u
#define WF_TOK_SUB_ASSIGN 34u
#define WF_TOK_MUL_ASSIGN 35u
#define WF_TOK_DIV_ASSIGN 36u
#define WF_TOK_MOD_ASSIGN 37u
#define WF_TOK_AND_ASSIGN 38u
#define WF_TOK_OR_ASSIGN 39u
#define WF_TOK_XOR_ASSIGN 40u
#define WF_TOK_SHL_ASSIGN 41u
#define WF_TOK_SHR_ASSIGN 42u
#define WF_TOK_LOR 43u
#define WF_TOK_LAND 44u
#define WF_TOK_BITOR 45u
#define WF_TOK_BITXOR 46u
#define WF_TOK_AMP 47u
#define WF_TOK_EQ 48u
#define WF_TOK_NE 49u
#define WF_TOK_LT 50u
#define WF_TOK_LE 51u
#define WF_TOK_GT 52u
#define WF_TOK_GE 53u
#define WF_TOK_SHL 54u
#define WF_TOK_SHR 55u
#define WF_TOK_PLUS 56u
#define WF_TOK_MINUS 57u
#define WF_TOK_STAR 58u
#define WF_TOK_SLASH 59u
#define WF_TOK_PERCENT 60u
#define WF_TOK_LNOT 61u
#define WF_TOK_DEC 62u
#define WF_TOK_INC 63u
#define WF_TOK_KW_VOID 65u
#define WF_TOK_KW_CHAR 66u
#define WF_TOK_KW_SHORT 67u
#define WF_TOK_KW_INT 68u
#define WF_TOK_KW_LONG 69u
#define WF_TOK_KW_UNSIGNED 70u
#define WF_TOK_KW_SIGNED 71u
#define WF_TOK_KW_STRUCT 72u
#define WF_TOK_KW_UNION 73u
#define WF_TOK_KW_ENUM 74u
#define WF_TOK_KW_TYPEDEF 75u
#define WF_TOK_KW_STATIC 76u
#define WF_TOK_KW_EXTERN 77u
#define WF_TOK_KW_CONST 78u
#define WF_TOK_KW_VOLATILE 79u
#define WF_TOK_KW_RETURN 82u
#define WF_TOK_KW_IF 83u
#define WF_TOK_KW_ELSE 84u
#define WF_TOK_KW_WHILE 85u
#define WF_TOK_KW_SIZEOF 93u
#define WF_TOK_KW_BOOL 95u
#define WF_TOK_KW_FLOAT 96u
#define WF_TOK_KW_DOUBLE 97u

#define WF5318_NORM_ATOM 1u
#define WF5318_NORM_OP_ASSIGN 33u
#define WF5318_NORM_BINOP 45u

enum
{
    CAT_EXPR_STMT = 0,
    CAT_RETURN_STMT = 1,
    CAT_LOCAL_DECL_KW = 2,
    CAT_LOCAL_DECL_TDEF = 3,
    CAT_VOID_ZERO = 4,
    CAT_EMPTY_SEMI = 5,
    CAT_IF_HDR = 6,
    CAT_WHILE_HDR = 7,
    CAT_RBRACE = 8,
    CAT_LBRACE = 9,
    CAT_LABEL = 10,
    CAT_CTRL_OTHER = 11,
    CAT_LOCAL_DECL_COLD = 12,
    CAT_COUNT = 13,
};

static const char* const g_cat_names[CAT_COUNT] = {
    "EXPR_STMT", "RETURN", "DECL_KW", "DECL_TDEF", "VOID_ZERO", "EMPTY_SEMI",
    "IF_HDR", "WHILE_HDR", "RBRACE", "LBRACE", "LABEL", "CTRL_OTHER", "DECL_COLD"
};

#define SF_STRAIGHT_LE16 (1u << 0)
#define SF_IF_LE16       (1u << 1)
#define SF_SEMI_MATCH    (1u << 2)
#define SF_IN_GT64       (1u << 3)
#define SF_STOCK_BYPASS  (1u << 4)
#define SF_CALLED_EXPR   (1u << 5)
#define SF_CALLED_COLD   (1u << 6)
#define SF_BD1           (1u << 7)

#define REJ_NOT_CAND        (UINT32_C(1) << 0)
#define REJ_LOCAL_DECL      (UINT32_C(1) << 1)
#define REJ_TYPEDEF         (UINT32_C(1) << 2)
#define REJ_GLOBAL_OR_TLS   (UINT32_C(1) << 3)
#define REJ_FLOAT           (UINT32_C(1) << 4)
#define REJ_BITFIELD        (UINT32_C(1) << 5)
#define REJ_VOLATILE        (UINT32_C(1) << 6)
#define REJ_STRUCT_BYVAL    (UINT32_C(1) << 7)
#define REJ_ARRAY_NONSCALAR (UINT32_C(1) << 8)
#define REJ_INT64_LIT       (UINT32_C(1) << 9)
#define REJ_CALL_COLD       (UINT32_C(1) << 10)
#define REJ_HAS_CALL        (UINT32_C(1) << 11)
#define REJ_PTR_ARITH       (UINT32_C(1) << 12)
#define REJ_WIDEN_NARROW    (UINT32_C(1) << 13)
#define REJ_FIELD_UNRES     (UINT32_C(1) << 14)
#define REJ_SLOW_OP         (UINT32_C(1) << 15)
#define REJ_CAST_OR_SIZEOF  (UINT32_C(1) << 16)
#define REJ_STR_LIT         (UINT32_C(1) << 17)
#define REJ_CHAR_LIT        (UINT32_C(1) << 18)
#define REJ_SUBSCRIPT       (UINT32_C(1) << 19)
#define REJ_DEREF_OR_ADDR   (UINT32_C(1) << 20)

static const char* const g_rej_names[21] = {
    "NOT_CAND", "LOCAL_DECL", "TYPEDEF", "GLOBAL_OR_TLS", "FLOAT", "BITFIELD",
    "VOLATILE", "STRUCT_BYVAL", "ARRAY_NONSCALAR", "INT64_LIT", "CALL_COLD",
    "HAS_CALL", "PTR_ARITH", "WIDEN_NARROW", "FIELD_UNRES", "SLOW_OP",
    "CAST_OR_SIZEOF", "STR_LIT", "CHAR_LIT", "SUBSCRIPT", "DEREF_OR_ADDR"
};

#define BR_SITE_COUNT 36u
#define BR_STMT_IDENT 0u
#define BR_STMT_TDEF 1u
#define BR_STMT_MICRO 2u
#define BR_STMT_RBRACE 3u
#define BR_STMT_ELSE_FR 4u
#define BR_STMT_ELSE_KW 5u
#define BR_STMT_IFWHILE 6u
#define BR_STMT_LPAREN 7u
#define BR_STMT_RETURN 8u
#define BR_EXPR_MEMB_L1 19u

static const char* const g_br_names[BR_SITE_COUNT] = {
    "STMT_IDENT:13603", "STMT_TDEF:13614", "STMT_MICRO:13618", "STMT_RBRACE:13667",
    "STMT_ELSE_FR:13684", "STMT_ELSE_KW:13684", "STMT_IFWHILE:13716", "STMT_LPAREN:13755",
    "STMT_RETURN:13767", "EXPR_IDENT:7618", "EXPR_LPAREN_CALL:7623", "EXPR_ATOM_POST:7646",
    "EXPR_INT:7649", "EXPR_UNARY:7655", "EXPR_CAST_ID:7666", "EXPR_CAST_TDEF:7666",
    "EXPR_POST_LOOP:7709", "EXPR_POST_MEMB:7714", "EXPR_ARROW_DOT:7717", "EXPR_MEMB_L1:959",
    "EXPR_RPAREN_D:7744", "EXPR_RPAREN_K:7744", "EXPR_STOP:7758", "EXPR_PUSH_LT:7760",
    "EXPR_REDUCE_LP:7781", "EXPR_OSTK_POP:7784", "EXPR_OP_KIND:7793", "EXPR_IS_ASSIGN:7805",
    "EXPR_BINOP_FAST:7853", "EXPR_SC_PUSH:7934", "EXPR_OTOP_NZ:7977", "CALL_LEAF_SEP:5598",
    "CALL_ARG_IDENT:5602", "CALL_ARG_RPAREN:5622", "CALL_DST_RAX:5691", "DECL_STAR:13373"
};

// Measured Zen 5 IBS Op % and LBR % from wavefront-5230-5250-lbr-gate-2026-12-17/partB/top30_annotated_{sqlite3,raddbg}.tsv
// Total HW FUNC_BODY mispredicts: sqlite3 = 366.35K (FB=20.409M cyc, B=73.57% IBS / 73.50% LBR);
//                                 raddbg  = 595.67K (FB=58.087M cyc, B=65.94% IBS / 63.80% LBR).
static const double g_sq_ibs_pct[BR_SITE_COUNT] = {
    7.70, 0.00, 2.14, 2.38, 0.87, 0.79, 2.54, 1.67, 1.35,
    4.13, 2.86, 3.49, 1.75, 1.03, 1.03, 0.00, 1.59, 1.27, 0.00, 0.00,
    0.95, 0.00, 2.70, 0.79, 1.19, 1.59, 1.03, 1.59, 0.00, 1.03, 0.87,
    1.43, 1.03, 1.27, 0.71, 0.00
};
static const double g_sq_lbr_pct[BR_SITE_COUNT] = {
    6.15, 0.00, 1.22, 2.20, 1.43, 1.07, 2.31, 0.92, 1.37,
    4.50, 3.09, 2.83, 1.25, 1.42, 0.85, 0.00, 1.10, 1.48, 0.00, 0.00,
    0.87, 0.00, 2.36, 1.12, 2.70, 0.99, 1.13, 1.09, 0.00, 0.84, 0.57,
    2.67, 1.45, 1.55, 0.49, 0.00
};
static const double g_rd_ibs_pct[BR_SITE_COUNT] = {
    3.62, 0.97, 0.00, 1.21, 0.00, 0.00, 1.21, 0.00, 0.00,
    3.86, 1.93, 2.42, 2.17, 0.00, 0.00, 0.97, 2.42, 0.00, 1.21, 1.21,
    0.00, 2.42, 2.42, 2.42, 2.17, 0.00, 0.97, 0.97, 1.21, 0.00, 0.97,
    1.21, 0.00, 0.00, 0.00, 1.21
};
static const double g_rd_lbr_pct[BR_SITE_COUNT] = {
    4.22, 1.37, 0.00, 1.59, 0.00, 0.00, 0.76, 0.00, 0.00,
    3.64, 2.87, 2.51, 1.10, 0.00, 0.00, 0.89, 1.15, 0.00, 1.33, 1.18,
    0.00, 1.43, 1.66, 0.92, 2.36, 0.00, 0.82, 0.77, 0.98, 0.00, 0.65,
    0.54, 0.00, 0.00, 0.00, 0.58
};

typedef struct Header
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
} Header;

typedef struct FuncRec
{
    uint32_t tu_idx;
    uint32_t body_len;
    uint32_t interior_toks;
    uint32_t tok_off;
    uint32_t stmt_start;
    uint32_t stmt_count;
    uint32_t mops;
    uint32_t pad;
} FuncRec;

typedef struct StmtRec
{
    uint32_t fn_idx;
    uint32_t tu_idx;
    uint32_t tok_off;
    uint32_t br_start;
    uint32_t reject_mask;
    uint16_t slen;
    uint16_t cond_len;
    uint16_t mops_emitted;
    uint16_t br_count;
    uint8_t stmt_cat;
    uint8_t flags;
    uint8_t k0;
    uint8_t n_expr_calls;
    uint8_t raw_kinds[16];
    uint8_t norm_kinds[16];
} StmtRec;

typedef struct DumpData
{
    const char* name;
    Header hdr;
    FuncRec* funcs;
    StmtRec* stmts;
    uint8_t* body_toks;
    uint8_t* br_evs;
} DumpData;

static bool load_dump(const char* name, const char* path, DumpData* out)
{
    memset(out, 0, sizeof(*out));
    out->name = name;
    FILE* const f = fopen(path, "rb");
    if (f == NULL) return false;
    bool ok = fread(&out->hdr, sizeof(out->hdr), 1u, f) == 1u && out->hdr.magic == WF5318_MAGIC && out->hdr.version == WF5318_VERSION;
    if (ok)
    {
        out->funcs = (FuncRec*)malloc((size_t)out->hdr.n_funcs * sizeof(FuncRec) + 1u);
        out->stmts = (StmtRec*)malloc((size_t)out->hdr.n_stmts * sizeof(StmtRec) + 1u);
        out->body_toks = (uint8_t*)malloc((size_t)out->hdr.n_body_toks + 1u);
        out->br_evs = (uint8_t*)malloc((size_t)out->hdr.n_br_evs + 1u);
        if (out->hdr.n_funcs > 0u) ok = ok && fread(out->funcs, sizeof(FuncRec), out->hdr.n_funcs, f) == out->hdr.n_funcs;
        if (ok && out->hdr.n_stmts > 0u) ok = ok && fread(out->stmts, sizeof(StmtRec), out->hdr.n_stmts, f) == out->hdr.n_stmts;
        if (ok && out->hdr.n_body_toks > 0u) ok = ok && fread(out->body_toks, 1u, out->hdr.n_body_toks, f) == out->hdr.n_body_toks;
        if (ok && out->hdr.n_br_evs > 0u) ok = ok && fread(out->br_evs, 1u, out->hdr.n_br_evs, f) == out->hdr.n_br_evs;
    }
    fclose(f);
    return ok;
}

static const char* tok_name(uint8_t k, bool normalized)
{
    if (normalized)
    {
        if (k == WF5318_NORM_ATOM) return "ATOM";
        if (k == WF5318_NORM_OP_ASSIGN) return "OP=";
        if (k == WF5318_NORM_BINOP) return "BINOP";
    }
    switch (k)
    {
        case WF_TOK_IDENT: return "ID";
        case WF_TOK_INT: return "INT";
        case WF_TOK_STR: return "STR";
        case WF_TOK_CHAR: return "CHR";
        case WF_TOK_INT64: return "I64";
        case WF_TOK_FLOAT: return "FLT";
        case WF_TOK_LPAREN: return "(";
        case WF_TOK_RPAREN: return ")";
        case WF_TOK_LBRACE: return "{";
        case WF_TOK_RBRACE: return "}";
        case WF_TOK_LBRACKET: return "[";
        case WF_TOK_RBRACKET: return "]";
        case WF_TOK_SEMI: return ";";
        case WF_TOK_COMMA: return ",";
        case WF_TOK_COLON: return ":";
        case WF_TOK_QUESTION: return "?";
        case WF_TOK_DOT: return ".";
        case WF_TOK_ARROW: return "->";
        case WF_TOK_BITNOT: return "~";
        case WF_TOK_ASSIGN: return "=";
        case WF_TOK_ADD_ASSIGN: return "+=";
        case WF_TOK_SUB_ASSIGN: return "-=";
        case WF_TOK_MUL_ASSIGN: return "*=";
        case WF_TOK_DIV_ASSIGN: return "/=";
        case WF_TOK_MOD_ASSIGN: return "%=";
        case WF_TOK_AND_ASSIGN: return "&=";
        case WF_TOK_OR_ASSIGN: return "|=";
        case WF_TOK_XOR_ASSIGN: return "^=";
        case WF_TOK_SHL_ASSIGN: return "<<=";
        case WF_TOK_SHR_ASSIGN: return ">>=";
        case WF_TOK_BITOR: return "|";
        case WF_TOK_BITXOR: return "^";
        case WF_TOK_AMP: return "&";
        case WF_TOK_EQ: return "==";
        case WF_TOK_NE: return "!=";
        case WF_TOK_LT: return "<";
        case WF_TOK_LE: return "<=";
        case WF_TOK_GT: return ">";
        case WF_TOK_GE: return ">=";
        case WF_TOK_SHL: return "<<";
        case WF_TOK_SHR: return ">>";
        case WF_TOK_PLUS: return "+";
        case WF_TOK_MINUS: return "-";
        case WF_TOK_STAR: return "*";
        case WF_TOK_SLASH: return "/";
        case WF_TOK_PERCENT: return "%";
        case WF_TOK_LNOT: return "!";
        case WF_TOK_DEC: return "--";
        case WF_TOK_INC: return "++";
        case WF_TOK_KW_VOID: return "void";
        case WF_TOK_KW_CHAR: return "char";
        case WF_TOK_KW_SHORT: return "short";
        case WF_TOK_KW_INT: return "int";
        case WF_TOK_KW_LONG: return "long";
        case WF_TOK_KW_UNSIGNED: return "unsigned";
        case WF_TOK_KW_SIGNED: return "signed";
        case WF_TOK_KW_STRUCT: return "struct";
        case WF_TOK_KW_UNION: return "union";
        case WF_TOK_KW_CONST: return "const";
        case WF_TOK_KW_VOLATILE: return "volatile";
        case WF_TOK_KW_RETURN: return "return";
        case WF_TOK_KW_IF: return "if";
        case WF_TOK_KW_WHILE: return "while";
        case WF_TOK_KW_SIZEOF: return "sizeof";
        case WF_TOK_KW_BOOL: return "_Bool";
        case WF_TOK_KW_FLOAT: return "float";
        case WF_TOK_KW_DOUBLE: return "double";
        default: return "TOK";
    }
}

static void fmt_sig(const uint8_t sig[16], bool normalized, char* buf, size_t bsz)
{
    size_t pos = 0u;
    for (uint32_t i = 0u; i < 16u && sig[i] != 0u; i += 1u)
    {
        const int n = snprintf(buf + pos, bsz - pos, "%s%s", i > 0u ? " " : "", tok_name(sig[i], normalized));
        if (n > 0 && pos + (size_t)n < bsz) pos += (size_t)n;
    }
    if (pos == 0u && bsz > 0u) buf[0] = '\0';
}

static inline uint64_t hash_sig16(const uint8_t sig[16])
{
    uint64_t lo = 0u, hi = 0u;
    memcpy(&lo, sig, 8u);
    memcpy(&hi, sig + 8u, 8u);
    uint64_t h = lo ^ (hi * UINT64_C(0x9e3779b97f4a7c15));
    h ^= h >> 30;
    h *= UINT64_C(0xbf58476d1ce4e5b9);
    h ^= h >> 27;
    h *= UINT64_C(0x94d049bb133111eb);
    return h ^ (h >> 31);
}

// Eligibility filter masks.
static const uint32_t MASK_FT_STRICT =
    REJ_NOT_CAND | REJ_LOCAL_DECL | REJ_TYPEDEF | REJ_GLOBAL_OR_TLS | REJ_FLOAT | REJ_BITFIELD |
    REJ_VOLATILE | REJ_STRUCT_BYVAL | REJ_ARRAY_NONSCALAR | REJ_INT64_LIT | REJ_CALL_COLD |
    REJ_HAS_CALL | REJ_PTR_ARITH | REJ_WIDEN_NARROW | REJ_FIELD_UNRES | REJ_SLOW_OP |
    REJ_CAST_OR_SIZEOF | REJ_STR_LIT | REJ_CHAR_LIT | REJ_SUBSCRIPT | REJ_DEREF_OR_ADDR;

static const uint32_t MASK_FT_PURE_EXPR =
    REJ_NOT_CAND | REJ_LOCAL_DECL | REJ_TYPEDEF | REJ_GLOBAL_OR_TLS | REJ_FLOAT | REJ_BITFIELD |
    REJ_VOLATILE | REJ_STRUCT_BYVAL | REJ_ARRAY_NONSCALAR | REJ_INT64_LIT | REJ_CALL_COLD |
    REJ_HAS_CALL | REJ_FIELD_UNRES | REJ_SLOW_OP |
    REJ_CAST_OR_SIZEOF | REJ_STR_LIT | REJ_CHAR_LIT | REJ_SUBSCRIPT | REJ_DEREF_OR_ADDR;

static const uint32_t MASK_FT_EXPR_CALL =
    REJ_NOT_CAND | REJ_LOCAL_DECL | REJ_TYPEDEF | REJ_GLOBAL_OR_TLS | REJ_FLOAT | REJ_BITFIELD |
    REJ_VOLATILE | REJ_STRUCT_BYVAL | REJ_ARRAY_NONSCALAR | REJ_INT64_LIT | REJ_CALL_COLD |
    REJ_FIELD_UNRES | REJ_SLOW_OP |
    REJ_CAST_OR_SIZEOF | REJ_STR_LIT | REJ_CHAR_LIT | REJ_SUBSCRIPT | REJ_DEREF_OR_ADDR;

static const uint32_t MASK_FT_WITH_KWDECL =
    REJ_NOT_CAND | REJ_TYPEDEF | REJ_GLOBAL_OR_TLS | REJ_FLOAT | REJ_BITFIELD |
    REJ_VOLATILE | REJ_STRUCT_BYVAL | REJ_ARRAY_NONSCALAR | REJ_INT64_LIT | REJ_CALL_COLD |
    REJ_FIELD_UNRES | REJ_SLOW_OP |
    REJ_CAST_OR_SIZEOF | REJ_STR_LIT | REJ_CHAR_LIT | REJ_SUBSCRIPT | REJ_DEREF_OR_ADDR;

static const uint32_t MASK_FT_PERMISSIVE =
    REJ_NOT_CAND | REJ_TYPEDEF | REJ_FLOAT | REJ_BITFIELD |
    REJ_VOLATILE | REJ_STRUCT_BYVAL | REJ_ARRAY_NONSCALAR | REJ_CALL_COLD | REJ_CAST_OR_SIZEOF;

// Family 0 exact shape matcher on norm_kinds[16].
static bool is_family0_norm(const uint8_t s[16])
{
    uint32_t len = 0u;
    while (len < 16u && s[len] != 0u) len += 1u;
    if (len < 2u || s[len - 1u] != WF_TOK_SEMI) return false;
    const uint8_t A = WF5318_NORM_ATOM;
    const uint8_t B = WF5318_NORM_BINOP;
    const uint8_t OA = WF5318_NORM_OP_ASSIGN;
    const uint8_t EQ = WF_TOK_ASSIGN;
    const uint8_t AR = WF_TOK_ARROW;
    const uint8_t DT = WF_TOK_DOT;
    const uint8_t RET = WF_TOK_KW_RETURN;
    const uint8_t INC = WF_TOK_INC;
    const uint8_t DEC = WF_TOK_DEC;
    // return ; / return ATOM ; / return ATOM -> ATOM ; / return ATOM . ATOM ; / return ATOM BINOP ATOM ;
    if (s[0] == RET)
    {
        if (len == 2u) return true;
        if (len == 3u && s[1] == A) return true;
        if (len == 5u && s[1] == A && (s[2] == AR || s[2] == DT || s[2] == B) && s[3] == A) return true;
        return false;
    }
    // ATOM ++ ; / ATOM -- ; / ++ ATOM ; / -- ATOM ;
    if (len == 3u)
    {
        if (s[0] == A && (s[1] == INC || s[1] == DEC)) return true;
        if ((s[0] == INC || s[0] == DEC) && s[1] == A) return true;
        return false;
    }
    // ATOM = ATOM ; / ATOM OP= ATOM ;
    if (len == 4u && s[0] == A && (s[1] == EQ || s[1] == OA) && s[2] == A) return true;
    // p->f++ ; / ++p->f ;
    if (len == 5u)
    {
        if (s[0] == A && (s[1] == AR || s[1] == DT) && s[2] == A && (s[3] == INC || s[3] == DEC)) return true;
        if ((s[0] == INC || s[0] == DEC) && s[1] == A && (s[2] == AR || s[2] == DT) && s[3] == A) return true;
        return false;
    }
    // ATOM = ATOM BINOP ATOM ; / ATOM = p->f ; / p->f = ATOM ; / p->f OP= ATOM ; / ATOM OP= p->f ;
    if (len == 6u)
    {
        if (s[0] == A && s[1] == EQ && s[2] == A && s[3] == B && s[4] == A) return true;
        if (s[0] == A && (s[1] == EQ || s[1] == OA) && s[2] == A && (s[3] == AR || s[3] == DT) && s[4] == A) return true;
        if (s[0] == A && (s[1] == AR || s[1] == DT) && s[2] == A && (s[3] == EQ || s[3] == OA) && s[4] == A) return true;
        return false;
    }
    // p->f = a->b ; / x = p->f BINOP ATOM ; / x = ATOM BINOP p->f ; / p->f = ATOM BINOP ATOM ;
    if (len == 8u)
    {
        if (s[0] == A && (s[1] == AR || s[1] == DT) && s[2] == A && s[3] == EQ &&
            s[4] == A && (s[5] == AR || s[5] == DT || s[5] == B) && s[6] == A) return true;
        if (s[0] == A && s[1] == EQ && s[2] == A && (s[3] == AR || s[3] == DT) && s[4] == A && s[5] == B && s[6] == A) return true;
        if (s[0] == A && s[1] == EQ && s[2] == A && s[3] == B && s[4] == A && (s[5] == AR || s[5] == DT) && s[6] == A) return true;
        return false;
    }
    return false;
}

typedef struct ShapeEntry
{
    uint8_t sig[16];
    uint64_t hash;
    uint32_t next;
    uint32_t raw_stmts;
    uint32_t raw_toks;
    uint32_t elig_stmts;
    uint32_t elig_toks;
    uint32_t bypass_stmts;
    uint32_t expr_stmts;
    uint32_t unary_binop_stmts;
    uint8_t len;
} ShapeEntry;

typedef struct ShapeTable
{
    ShapeEntry* items;
    uint32_t count;
    uint32_t cap;
    uint32_t* ht;
    uint32_t ht_cap;
} ShapeTable;

static void st_init(ShapeTable* t)
{
    memset(t, 0, sizeof(*t));
    t->ht_cap = 16384u;
    t->ht = (uint32_t*)calloc(t->ht_cap, sizeof(uint32_t));
    t->cap = 4096u;
    t->items = (ShapeEntry*)calloc(t->cap, sizeof(ShapeEntry));
}

static void st_free(ShapeTable* t)
{
    free(t->items);
    free(t->ht);
    memset(t, 0, sizeof(*t));
}

static uint32_t st_find_or_add(ShapeTable* t, const uint8_t sig[16], uint8_t len, bool create)
{
    const uint64_t h = hash_sig16(sig);
    uint32_t cur = t->ht[h & (t->ht_cap - 1u)];
    while (cur != 0u)
    {
        if (t->items[cur - 1u].hash == h && memcmp(t->items[cur - 1u].sig, sig, 16u) == 0) return cur - 1u;
        cur = t->items[cur - 1u].next;
    }
    if (!create) return UINT32_MAX;
    if (t->count * 2u >= t->ht_cap)
    {
        const uint32_t nh = t->ht_cap * 2u;
        uint32_t* const nht = (uint32_t*)calloc(nh, sizeof(uint32_t));
        for (uint32_t i = 0u; i < t->count; i += 1u)
        {
            const uint32_t b = (uint32_t)(t->items[i].hash & (nh - 1u));
            t->items[i].next = nht[b];
            nht[b] = i + 1u;
        }
        free(t->ht);
        t->ht = nht;
        t->ht_cap = nh;
    }
    if (t->count >= t->cap)
    {
        t->cap *= 2u;
        t->items = (ShapeEntry*)realloc(t->items, (size_t)t->cap * sizeof(ShapeEntry));
    }
    const uint32_t id = t->count++;
    ShapeEntry* const e = &t->items[id];
    memset(e, 0, sizeof(*e));
    memcpy(e->sig, sig, 16u);
    e->hash = h;
    e->len = len;
    const uint32_t b = (uint32_t)(h & (t->ht_cap - 1u));
    e->next = t->ht[b];
    t->ht[b] = id + 1u;
    return id;
}

static const ShapeEntry* g_sort_items;
static bool g_sort_by_elig;

static int cmp_shape_idx(const void* a, const void* b)
{
    const uint32_t ia = *(const uint32_t*)a;
    const uint32_t ib = *(const uint32_t*)b;
    const uint32_t va = g_sort_by_elig ? g_sort_items[ia].elig_toks : g_sort_items[ia].raw_toks;
    const uint32_t vb = g_sort_by_elig ? g_sort_items[ib].elig_toks : g_sort_items[ib].raw_toks;
    if (vb != va) return (vb > va) ? 1 : -1;
    const uint32_t sa = g_sort_by_elig ? g_sort_items[ia].elig_stmts : g_sort_items[ia].raw_stmts;
    const uint32_t sb = g_sort_by_elig ? g_sort_items[ib].elig_stmts : g_sort_items[ib].raw_stmts;
    if (sb != sa) return (sb > sa) ? 1 : -1;
    return memcmp(g_sort_items[ia].sig, g_sort_items[ib].sig, 16u);
}

// Check if any normalized BINOP in raw_kinds is actually in a unary position (e.g. -1, *p, &x).
static bool has_unary_binop_ambiguity(const uint8_t raw[16], uint8_t len)
{
    for (uint32_t j = 0u; j < len && j < 16u; j += 1u)
    {
        const uint8_t k = raw[j];
        if (k == WF_TOK_STAR || k == WF_TOK_AMP || k == WF_TOK_MINUS || k == WF_TOK_PLUS)
        {
            const uint8_t kp = j > 0u ? raw[j - 1u] : WF_TOK_EOF;
            if (j == 0u || (kp != WF_TOK_IDENT && kp != WF_TOK_INT && kp != WF_TOK_RPAREN && kp != WF_TOK_RBRACKET))
            {
                return true;
            }
        }
    }
    return false;
}

// Realistic 4-table TAGE-lite predictor (base 2-bit bimodal + 4 tagged geometric-history tables: 4, 12, 32, 80 bits).
#define TAGE_N_TAB 4u
#define TAGE_SIZE 1024u
#define TAGE_MASK (TAGE_SIZE - 1u)
#define BIM_SIZE 4096u
#define BIM_MASK (BIM_SIZE - 1u)

typedef struct TageEntry
{
    uint16_t tag;
    int8_t ctr; // -4..+3 (>=0 predicts taken)
    uint8_t u;  // 0..3 useful counter
} TageEntry;

typedef struct TagePred
{
    uint8_t bim[BIM_SIZE];
    TageEntry tab[TAGE_N_TAB][TAGE_SIZE];
    uint64_t ghr_lo; // bits 0..63
    uint64_t ghr_hi; // bits 64..127
    uint32_t rng;
} TagePred;

static void tage_init(TagePred* p)
{
    memset(p, 0, sizeof(*p));
    memset(p->bim, 2, sizeof(p->bim)); // weak taken
    p->rng = 0x12345678u;
}

static inline uint32_t tage_fold_ghr(const TagePred* p, uint32_t hlen, uint32_t salt)
{
    uint64_t lo = p->ghr_lo;
    uint64_t hi = p->ghr_hi;
    if (hlen < 64u)
    {
        lo &= (UINT64_C(1) << hlen) - 1u;
        hi = 0u;
    }
    else if (hlen < 128u)
    {
        hi &= (UINT64_C(1) << (hlen - 64u)) - 1u;
    }
    uint64_t x = lo ^ (hi * UINT64_C(0x9e3779b97f4a7c15)) ^ ((uint64_t)salt * UINT64_C(0xbf58476d1ce4e5b9));
    x ^= x >> 33;
    x *= UINT64_C(0xff51afd7ed558ccd);
    x ^= x >> 33;
    return (uint32_t)x;
}

static bool tage_predict_update(TagePred* p, uint32_t pc, bool taken)
{
    static const uint32_t h_lens[TAGE_N_TAB] = { 4u, 12u, 32u, 80u };
    const uint32_t bidx = (pc * 2654435761u) & BIM_MASK;
    const bool bim_pred = p->bim[bidx] >= 2u;

    uint32_t idxs[TAGE_N_TAB];
    uint16_t tags[TAGE_N_TAB];
    int prov = -1;
    int alt = -1;
    for (int t = (int)TAGE_N_TAB - 1; t >= 0; t -= 1)
    {
        const uint32_t h = tage_fold_ghr(p, h_lens[t], pc * 131u + (uint32_t)t * 17u + 1u);
        idxs[t] = (pc ^ h) & TAGE_MASK;
        tags[t] = (uint16_t)((h >> 10) & 0x3ffu);
        if (tags[t] == 0u) tags[t] = 1u;
        if (p->tab[t][idxs[t]].tag == tags[t])
        {
            if (prov < 0) prov = t;
            else if (alt < 0) alt = t;
        }
    }

    const bool alt_pred = (alt >= 0) ? (p->tab[alt][idxs[alt]].ctr >= 0) : bim_pred;
    const bool pred = (prov >= 0) ? (p->tab[prov][idxs[prov]].ctr >= 0) : bim_pred;
    const bool miss = (pred != taken);

    // Update useful bit if provider != alt.
    if (prov >= 0 && pred != alt_pred)
    {
        TageEntry* const pe = &p->tab[prov][idxs[prov]];
        if (!miss && pe->u < 3u) pe->u += 1u;
        else if (miss && pe->u > 0u) pe->u -= 1u;
    }

    // Update provider counter.
    if (prov >= 0)
    {
        TageEntry* const pe = &p->tab[prov][idxs[prov]];
        if (taken && pe->ctr < 3) pe->ctr += 1;
        else if (!taken && pe->ctr > -4) pe->ctr -= 1;
    }
    else
    {
        if (taken && p->bim[bidx] < 3u) p->bim[bidx] += 1u;
        else if (!taken && p->bim[bidx] > 0u) p->bim[bidx] -= 1u;
    }

    // Allocate on mispredict in a longer-history table.
    if (miss && prov < (int)TAGE_N_TAB - 1)
    {
        bool alloc = false;
        for (int t = prov + 1; t < (int)TAGE_N_TAB; t += 1)
        {
            TageEntry* const te = &p->tab[t][idxs[t]];
            if (te->u == 0u)
            {
                te->tag = tags[t];
                te->ctr = taken ? 0 : -1;
                te->u = 0u;
                alloc = true;
                break;
            }
        }
        if (!alloc)
        {
            for (int t = prov + 1; t < (int)TAGE_N_TAB; t += 1)
            {
                if (p->tab[t][idxs[t]].u > 0u) p->tab[t][idxs[t]].u -= 1u;
            }
        }
    }

    // Shift global history.
    p->ghr_hi = (p->ghr_hi << 1) | (p->ghr_lo >> 63);
    p->ghr_lo = (p->ghr_lo << 1) | (taken ? UINT64_C(1) : UINT64_C(0));
    return miss;
}

typedef struct BoolPredStats
{
    uint64_t n;
    uint64_t hits;
    uint64_t misses;
    uint64_t transitions;
    uint64_t misp_static;
    uint64_t misp_bimodal;
    uint64_t misp_gshare12;
    uint64_t misp_tage;
    uint64_t misp_ctx4;
    uint64_t hit_streaks[7];  // 1, 2, 3, 4, 5..8, 9..16, >16
    uint64_t miss_streaks[7];
    uint64_t hit_streak_cnt;
    uint64_t miss_streak_cnt;
} BoolPredStats;

static inline uint32_t streak_bucket(uint32_t len)
{
    if (len <= 1u) return 0u;
    if (len == 2u) return 1u;
    if (len == 3u) return 2u;
    if (len == 4u) return 3u;
    if (len <= 8u) return 4u;
    if (len <= 16u) return 5u;
    return 6u;
}

static BoolPredStats eval_bool_stream(const uint8_t* vals, const uint8_t* cats, const uint32_t* fn_ids, uint32_t n)
{
    BoolPredStats st;
    memset(&st, 0, sizeof(st));
    st.n = n;
    if (n == 0u) return st;

    uint8_t bim = 2u;
    uint8_t gsh[4096];
    memset(gsh, 2, sizeof(gsh));
    uint32_t ghr = 0u;
    TagePred tage;
    tage_init(&tage);

    // Online 4-gram context predictor keyed by previous 4 statement categories (13^4 = 28561 states).
    uint32_t* const ctx_cnt0 = (uint32_t*)calloc(28561u, sizeof(uint32_t));
    uint32_t* const ctx_cnt1 = (uint32_t*)calloc(28561u, sizeof(uint32_t));
    uint32_t c0 = 0u, c1 = 0u, c2 = 0u, c3 = 0u;

    bool cur_val = (vals[0] != 0u);
    uint32_t cur_len = 0u;
    uint32_t prev_fn = fn_ids[0];

    for (uint32_t i = 0u; i < n; i += 1u)
    {
        const bool v = (vals[i] != 0u);
        if (v) st.hits += 1u;
        else st.misses += 1u;

        // Streak tracking (reset at function boundary so streaks are strictly intra-function).
        if (fn_ids[i] != prev_fn)
        {
            if (cur_len > 0u)
            {
                if (cur_val) { st.hit_streaks[streak_bucket(cur_len)] += 1u; st.hit_streak_cnt += 1u; }
                else { st.miss_streaks[streak_bucket(cur_len)] += 1u; st.miss_streak_cnt += 1u; }
            }
            cur_val = v;
            cur_len = 1u;
            prev_fn = fn_ids[i];
            c0 = c1 = c2 = c3 = 0u;
        }
        else if (cur_len == 0u)
        {
            cur_val = v;
            cur_len = 1u;
        }
        else if (v == cur_val)
        {
            cur_len += 1u;
        }
        else
        {
            st.transitions += 1u;
            if (cur_val) { st.hit_streaks[streak_bucket(cur_len)] += 1u; st.hit_streak_cnt += 1u; }
            else { st.miss_streaks[streak_bucket(cur_len)] += 1u; st.miss_streak_cnt += 1u; }
            cur_val = v;
            cur_len = 1u;
        }

        // 2-bit bimodal
        if ((bim >= 2u) != v) st.misp_bimodal += 1u;
        if (v && bim < 3u) bim += 1u;
        else if (!v && bim > 0u) bim -= 1u;

        // 12-bit gshare
        const uint32_t gi = ghr & 4095u;
        if ((gsh[gi] >= 2u) != v) st.misp_gshare12 += 1u;
        if (v && gsh[gi] < 3u) gsh[gi] += 1u;
        else if (!v && gsh[gi] > 0u) gsh[gi] -= 1u;
        ghr = (ghr << 1) | (v ? 1u : 0u);

        // 4-table TAGE-lite
        if (tage_predict_update(&tage, 100u, v)) st.misp_tage += 1u;

        // Online 4-gram statement-cat context predictor
        const uint32_t ctx = (((c0 * 13u + c1) * 13u + c2) * 13u + c3) % 28561u;
        const bool cpred = ctx_cnt1[ctx] >= ctx_cnt0[ctx];
        if (cpred != v) st.misp_ctx4 += 1u;
        if (v) ctx_cnt1[ctx] += 1u;
        else ctx_cnt0[ctx] += 1u;
        c0 = c1; c1 = c2; c2 = c3; c3 = cats[i] % 13u;
    }
    if (cur_len > 0u)
    {
        if (cur_val) { st.hit_streaks[streak_bucket(cur_len)] += 1u; st.hit_streak_cnt += 1u; }
        else { st.miss_streaks[streak_bucket(cur_len)] += 1u; st.miss_streak_cnt += 1u; }
    }
    st.misp_static = st.hits < st.misses ? st.hits : st.misses;
    free(ctx_cnt0);
    free(ctx_cnt1);
    return st;
}

// Claude 4-gram online body-token entropy model (pairs.py style).
typedef struct Tok4gSlot
{
    uint32_t key; // 4 packed token kinds
    uint8_t used;
    uint8_t best_tok;
    uint16_t best_cnt;
    uint8_t n_ents;
    uint8_t toks[8];
    uint16_t cnts[8];
} Tok4gSlot;

static uint64_t eval_tok_4gram(const DumpData* d, const uint8_t* skip_tok)
{
    const uint32_t CAP = 1u << 18;
    const uint32_t MASK = CAP - 1u;
    Tok4gSlot* const tab = (Tok4gSlot*)calloc(CAP, sizeof(Tok4gSlot));
    uint64_t misses = 0u;
    for (uint32_t fi = 0u; fi < d->hdr.n_funcs; fi += 1u)
    {
        const FuncRec* const fn = &d->funcs[fi];
        uint32_t ctx = 0u;
        for (uint32_t j = 0u; j < fn->interior_toks; j += 1u)
        {
            const uint32_t off = fn->tok_off + j;
            const uint8_t tk = d->body_toks[off];
            if (j >= 1u && (skip_tok == NULL || skip_tok[off] == 0u))
            {
                uint32_t h = (ctx * UINT32_C(0x9e3779b1)) ^ (ctx >> 16);
                uint32_t idx = h & MASK;
                for (uint32_t p = 0u; p < 64u; p += 1u)
                {
                    if (!tab[idx].used || tab[idx].key == ctx) break;
                    idx = (idx + 1u) & MASK;
                }
                Tok4gSlot* const s = &tab[idx];
                if (!s->used)
                {
                    s->used = 1u;
                    s->key = ctx;
                    misses += 1u;
                    s->toks[0] = tk;
                    s->cnts[0] = 1u;
                    s->n_ents = 1u;
                    s->best_tok = tk;
                    s->best_cnt = 1u;
                }
                else if (s->key == ctx)
                {
                    if (s->best_tok != tk) misses += 1u;
                    bool found = false;
                    for (uint32_t e = 0u; e < s->n_ents; e += 1u)
                    {
                        if (s->toks[e] == tk)
                        {
                            if (s->cnts[e] < 65535u) s->cnts[e] += 1u;
                            if (s->cnts[e] > s->best_cnt) { s->best_cnt = s->cnts[e]; s->best_tok = tk; }
                            found = true;
                            break;
                        }
                    }
                    if (!found && s->n_ents < 8u)
                    {
                        const uint32_t e = s->n_ents++;
                        s->toks[e] = tk;
                        s->cnts[e] = 1u;
                    }
                }
                else
                {
                    misses += 1u;
                }
            }
            ctx = (ctx << 8) | (uint32_t)tk;
        }
    }
    free(tab);
    return misses;
}

typedef struct BrSimResult
{
    uint64_t exec_cnt[BR_SITE_COUNT];
    uint64_t misp_cnt[BR_SITE_COUNT];
    uint64_t total_exec;
    uint64_t total_misp;
} BrSimResult;

// Simulate 36-site branch trace with shared 4-table TAGE-lite predictor.
// If hit_stmt != NULL:
//   placement == 0 (P-Top): matched statements skip ALL logged branches EXCEPT BR_EXPR_MEMB_L1;
//                           BR_STMT_MICRO (13618) is also deleted from unmatched statements (replaced by synth).
//   placement == 1 (P-Ident): matched statements skip all branches EXCEPT BR_EXPR_MEMB_L1 and
//                             non-streak BR_STMT_IDENT; BR_STMT_MICRO is replaced by synth.
static BrSimResult sim_branch_trace(const DumpData* d, const uint8_t* hit_stmt, int placement)
{
    BrSimResult res;
    memset(&res, 0, sizeof(res));
    TagePred tage;
    tage_init(&tage);

    for (uint32_t si = 0u; si < d->hdr.n_stmts; si += 1u)
    {
        const StmtRec* const st = &d->stmts[si];
        const bool is_hit = (hit_stmt != NULL && hit_stmt[si] != 0u);
        const bool prev_hit = (hit_stmt != NULL && si > 0u && d->stmts[si - 1u].fn_idx == st->fn_idx && hit_stmt[si - 1u] != 0u);
        const uint32_t end = st->br_start + st->br_count;
        for (uint32_t bi = st->br_start; bi < end && bi < d->hdr.n_br_evs; bi += 1u)
        {
            const uint8_t ev = d->br_evs[bi];
            const uint8_t site = ev >> 1;
            const bool taken = (ev & 1u) != 0u;
            if (site >= BR_SITE_COUNT) continue;

            if (hit_stmt != NULL)
            {
                if (site == BR_STMT_MICRO) continue; // old 13618 guard replaced by synthesizer!
                if (is_hit)
                {
                    if (site == BR_EXPR_MEMB_L1)
                    {
                        // wf_member_lookup still executes!
                    }
                    else if (placement == 1 && (site == BR_STMT_IDENT || site == BR_STMT_TDEF) && !prev_hit)
                    {
                        // Under P-Ident, first statement of a hit streak still dispatched via k == IDENT and !typedef!
                    }
                    else
                    {
                        continue; // eliminated by synthesizer!
                    }
                }
            }
            res.exec_cnt[site] += 1u;
            res.total_exec += 1u;
            if (tage_predict_update(&tage, (uint32_t)site + 1u, taken))
            {
                res.misp_cnt[site] += 1u;
                res.total_misp += 1u;
            }
        }
    }
    return res;
}

typedef struct TierSpec
{
    const char* name;
    uint32_t rej_mask;
    bool include_if;
    bool family0_only;
    uint32_t top_k; // 0 = all matching
} TierSpec;

static void build_top_set(
    const DumpData* d, uint32_t rej_mask, bool include_if, bool family0_only, bool rank_by_elig,
    ShapeTable* st_out, uint32_t** order_out)
{
    st_init(st_out);
    for (uint32_t i = 0u; i < d->hdr.n_stmts; i += 1u)
    {
        const StmtRec* const s = &d->stmts[i];
        const bool is_sl = (s->flags & SF_STRAIGHT_LE16) != 0u;
        const bool is_if = include_if && (s->flags & SF_IF_LE16) != 0u;
        if (!is_sl && !is_if) continue;
        if (family0_only && (!is_sl || !is_family0_norm(s->norm_kinds))) continue;
        const uint8_t clen = is_if ? (uint8_t)s->cond_len : (uint8_t)s->slen;
        const uint32_t id = st_find_or_add(st_out, s->norm_kinds, clen, true);
        ShapeEntry* const e = &st_out->items[id];
        e->raw_stmts += 1u;
        e->raw_toks += clen;
        if ((s->reject_mask & rej_mask) == 0u)
        {
            e->elig_stmts += 1u;
            e->elig_toks += clen;
        }
        if ((s->flags & SF_STOCK_BYPASS) != 0u) e->bypass_stmts += 1u;
        if ((s->flags & SF_CALLED_EXPR) != 0u) e->expr_stmts += 1u;
        if (has_unary_binop_ambiguity(s->raw_kinds, clen)) e->unary_binop_stmts += 1u;
    }
    uint32_t* const ord = (uint32_t*)malloc((size_t)st_out->count * sizeof(uint32_t) + 1u);
    for (uint32_t i = 0u; i < st_out->count; i += 1u) ord[i] = i;
    g_sort_items = st_out->items;
    g_sort_by_elig = rank_by_elig;
    qsort(ord, st_out->count, sizeof(uint32_t), cmp_shape_idx);
    *order_out = ord;
}

static void print_corpus_report(const DumpData* d, const ShapeTable* univ_st, const uint32_t* univ_ord, const BrSimResult* stock_sim)
{
    const uint64_t int_toks = d->hdr.total_interior_toks > 0u ? d->hdr.total_interior_toks : 1u;
    printf("\n================================================================================\n");
    printf("CORPUS: %s  (TUs=%u  Funcs=%u  Stmts=%u  IntToks=%llu  FullBodyToks=%llu  Mops=%llu)\n",
           d->name, d->hdr.n_tus, d->hdr.n_funcs, d->hdr.n_stmts,
           (unsigned long long)d->hdr.total_interior_toks,
           (unsigned long long)d->hdr.total_full_body_toks,
           (unsigned long long)d->hdr.total_mops_all);
    printf("================================================================================\n");

    // 1. Category breakdown
    uint64_t cat_cnt[CAT_COUNT] = {0}, cat_tok[CAT_COUNT] = {0}, cat_mop[CAT_COUNT] = {0}, cat_expr[CAT_COUNT] = {0};
    uint64_t sl_cnt = 0u, sl_tok = 0u, sl_mop = 0u, sl_semi_ok = 0u, sl_bypass = 0u, sl_expr = 0u, sl_gt64_tok = 0u;
    uint64_t sl_nodcl_cnt = 0u, sl_nodcl_tok = 0u, sl_nodcl_expr = 0u;
    uint64_t if_le16_cnt = 0u, if_le16_tok = 0u;
    uint64_t rej_cnt[21] = {0}, rej_tok[21] = {0};
    uint64_t rej_nodcl_cnt[21] = {0}, rej_nodcl_tok[21] = {0};
    uint64_t wf_gt16_expr_tok = 0u, wf_gt16_expr_cnt = 0u;

    for (uint32_t i = 0u; i < d->hdr.n_stmts; i += 1u)
    {
        const StmtRec* const s = &d->stmts[i];
        const uint8_t c = s->stmt_cat < CAT_COUNT ? s->stmt_cat : CAT_CTRL_OTHER;
        cat_cnt[c] += 1u;
        cat_tok[c] += s->slen;
        cat_mop[c] += s->mops_emitted;
        if ((s->flags & SF_CALLED_EXPR) != 0u) cat_expr[c] += 1u;

        if ((s->flags & SF_STRAIGHT_LE16) != 0u)
        {
            sl_cnt += 1u;
            sl_tok += s->slen;
            sl_mop += s->mops_emitted;
            if ((s->flags & SF_SEMI_MATCH) != 0u) sl_semi_ok += 1u;
            if ((s->flags & SF_STOCK_BYPASS) != 0u) sl_bypass += 1u;
            if ((s->flags & SF_CALLED_EXPR) != 0u) sl_expr += 1u;
            if ((s->flags & SF_IN_GT64) != 0u) sl_gt64_tok += s->slen;
            const bool is_nodcl = (s->stmt_cat == CAT_EXPR_STMT || s->stmt_cat == CAT_RETURN_STMT);
            if (is_nodcl)
            {
                sl_nodcl_cnt += 1u;
                sl_nodcl_tok += s->slen;
                if ((s->flags & SF_CALLED_EXPR) != 0u) sl_nodcl_expr += 1u;
            }
            for (uint32_t b = 0u; b < 21u; b += 1u)
            {
                if ((s->reject_mask & (UINT32_C(1) << b)) != 0u)
                {
                    rej_cnt[b] += 1u;
                    rej_tok[b] += s->slen;
                    if (is_nodcl) { rej_nodcl_cnt[b] += 1u; rej_nodcl_tok[b] += s->slen; }
                }
            }
        }
        else if ((s->stmt_cat == CAT_EXPR_STMT || s->stmt_cat == CAT_RETURN_STMT) && s->slen > 16u)
        {
            wf_gt16_expr_cnt += 1u;
            wf_gt16_expr_tok += s->slen;
        }
        if ((s->flags & SF_IF_LE16) != 0u)
        {
            if_le16_cnt += 1u;
            if_le16_tok += s->cond_len;
        }
    }

    printf("\n[1] Statement-Loop Category Breakdown (excl. ((void)(INT)); from straight-line candidates):\n");
    printf("  %-12s %8s %7s %9s %7s %9s %8s\n", "Category", "Stmts", "%Stmts", "Toks", "%IntTok", "Mops", "ExprCall");
    for (uint32_t c = 0u; c < CAT_COUNT; c += 1u)
    {
        if (cat_cnt[c] == 0u) continue;
        printf("  %-12s %8llu %6.2f%% %9llu %6.2f%% %9llu %8llu\n",
               g_cat_names[c], (unsigned long long)cat_cnt[c], 100.0 * (double)cat_cnt[c] / (double)d->hdr.n_stmts,
               (unsigned long long)cat_tok[c], 100.0 * (double)cat_tok[c] / (double)int_toks,
               (unsigned long long)cat_mop[c], (unsigned long long)cat_expr[c]);
    }
    printf("  Straight-line <=16 (excl ((void)(INT)); & ';'): %llu stmts (%.2f%%), %llu toks (%.2f%% IntTok; %.2f%% in >64 fn), %llu mops, semi_mask_exact=%.2f%%, stock_bypass=%llu (%.1f%%), called_expr=%llu (%.1f%%)\n",
           (unsigned long long)sl_cnt, 100.0 * (double)sl_cnt / (double)d->hdr.n_stmts,
           (unsigned long long)sl_tok, 100.0 * (double)sl_tok / (double)int_toks,
           100.0 * (double)sl_gt64_tok / (double)int_toks,
           (unsigned long long)sl_mop,
           sl_cnt > 0u ? 100.0 * (double)sl_semi_ok / (double)sl_cnt : 0.0,
           (unsigned long long)sl_bypass, sl_cnt > 0u ? 100.0 * (double)sl_bypass / (double)sl_cnt : 0.0,
           (unsigned long long)sl_expr, sl_cnt > 0u ? 100.0 * (double)sl_expr / (double)sl_cnt : 0.0);
    printf("  Straight-line <=16 EXPR+RETURN only (no decls): %llu stmts, %llu toks (%.2f%% IntTok), called_expr=%llu\n",
           (unsigned long long)sl_nodcl_cnt, (unsigned long long)sl_nodcl_tok,
           100.0 * (double)sl_nodcl_tok / (double)int_toks, (unsigned long long)sl_nodcl_expr);
    printf("  EXPR+RETURN >16 tokens (not <=16):              %llu stmts, %llu toks (%.2f%% IntTok)\n",
           (unsigned long long)wf_gt16_expr_cnt, (unsigned long long)wf_gt16_expr_tok,
           100.0 * (double)wf_gt16_expr_tok / (double)int_toks);
    printf("  IF/WHILE cond headers <=16 tokens (Family 1):   %llu stmts, %llu cond_toks (%.2f%% IntTok)\n",
           (unsigned long long)if_le16_cnt, (unsigned long long)if_le16_tok,
           100.0 * (double)if_le16_tok / (double)int_toks);

    printf("\n[2] Runtime Fast-Type Rejection Reasons on Straight-Line <=16 Statements:\n");
    printf("  %-18s %8s %7s | %8s %7s (EXPR+RET only)\n", "Reason", "AllStmts", "%IntTok", "NoDclSt", "%IntTok");
    for (uint32_t b = 1u; b < 21u; b += 1u)
    {
        if (rej_cnt[b] == 0u) continue;
        printf("  %-18s %8llu %6.2f%% | %8llu %6.2f%%\n",
               g_rej_names[b], (unsigned long long)rej_cnt[b], 100.0 * (double)rej_tok[b] / (double)int_toks,
               (unsigned long long)rej_nodcl_cnt[b], 100.0 * (double)rej_nodcl_tok[b] / (double)int_toks);
    }

    // 3. Top-16 / Top-32 / Top-64 coverage table (both raw and fast-type eligible!)
    printf("\n[3] Role-Normalized 16-Byte Template Coverage (Top-16 / Top-32 / Top-64 / All, excl. ((void)(INT)); & ';'):\n");
    printf("  %-34s | %11s | %11s | %11s | %11s | %11s\n",
           "Tier (Mask)", "Top-16 %Tok", "Top-32 %Tok", "Top-64 %Tok", "All %Tok", "Univ64 %Tok");

    const struct
    {
        const char* label;
        uint32_t mask;
        bool inc_if;
        bool f0_only;
        bool raw_mode;
    } tiers[] = {
        { "RAW Straight<=16 (incl decls)",    0u,                   false, false, true },
        { "RAW Straight<=16 (expr+ret only)", REJ_LOCAL_DECL,       false, false, true },
        { "FT-Permissive (+glbl+kwdecl+ptr)", MASK_FT_PERMISSIVE,   false, false, false },
        { "FT-WithKWDecl (scalar/ptr+calls)", MASK_FT_WITH_KWDECL,  false, false, false },
        { "FT-ExprCall (no decl,+fast calls)",MASK_FT_EXPR_CALL,    false, false, false },
        { "FT-PureExpr (no decl, no calls)",  MASK_FT_PURE_EXPR,    false, false, false },
        { "FT-Strict (zero widen/ptr-arith)", MASK_FT_STRICT,       false, false, false },
        { "Family0-Exact (FT-PureExpr)",      MASK_FT_PURE_EXPR,    false, true,  false },
        { "Family0-Exact (FT-Strict)",        MASK_FT_STRICT,       false, true,  false },
        { "FT-ExprCall + IF/WHILE<=16",       MASK_FT_EXPR_CALL,    true,  false, false },
        { "FT-PureExpr + IF/WHILE<=16",       MASK_FT_PURE_EXPR,    true,  false, false },
    };

    for (uint32_t ti = 0u; ti < sizeof(tiers) / sizeof(tiers[0]); ti += 1u)
    {
        ShapeTable st;
        uint32_t* ord = NULL;
        build_top_set(d, tiers[ti].mask, tiers[ti].inc_if, tiers[ti].f0_only, !tiers[ti].raw_mode, &st, &ord);
        uint64_t t16 = 0u, t32 = 0u, t64 = 0u, tall = 0u;
        for (uint32_t r = 0u; r < st.count; r += 1u)
        {
            const ShapeEntry* const e = &st.items[ord[r]];
            const uint64_t v = tiers[ti].raw_mode ? (tiers[ti].mask == 0u ? e->raw_toks : e->elig_toks) : e->elig_toks;
            tall += v;
            if (r < 16u) t16 += v;
            if (r < 32u) t32 += v;
            if (r < 64u) t64 += v;
        }
        // Universal static Top-64 check (when univ_st provided)
        uint64_t tu64 = 0u;
        if (univ_st != NULL && !tiers[ti].inc_if && !tiers[ti].f0_only && !tiers[ti].raw_mode)
        {
            const uint32_t ulim = univ_st->count < 64u ? univ_st->count : 64u;
            for (uint32_t i = 0u; i < d->hdr.n_stmts; i += 1u)
            {
                const StmtRec* const s = &d->stmts[i];
                if ((s->flags & SF_STRAIGHT_LE16) == 0u) continue;
                if ((s->reject_mask & tiers[ti].mask) != 0u) continue;
                const uint64_t h = hash_sig16(s->norm_kinds);
                bool in_u = false;
                for (uint32_t r = 0u; r < ulim; r += 1u)
                {
                    const ShapeEntry* const ue = &univ_st->items[univ_ord[r]];
                    if (ue->hash == h && memcmp(ue->sig, s->norm_kinds, 16u) == 0) { in_u = true; break; }
                }
                if (in_u) tu64 += s->slen;
            }
        }
        printf("  %-34s | %10.2f%% | %10.2f%% | %10.2f%% | %10.2f%% | %10.2f%%\n",
               tiers[ti].label,
               100.0 * (double)t16 / (double)int_toks,
               100.0 * (double)t32 / (double)int_toks,
               100.0 * (double)t64 / (double)int_toks,
               100.0 * (double)tall / (double)int_toks,
               100.0 * (double)tu64 / (double)int_toks);
        free(ord);
        st_free(&st);
    }

    // 4. Print Top-24 normalized shapes under FT-ExprCall (showing raw vs elig vs bypass vs unary ambiguity)
    {
        ShapeTable st;
        uint32_t* ord = NULL;
        build_top_set(d, MASK_FT_EXPR_CALL, false, false, true, &st, &ord);
        printf("\n[4] Top-24 Role-Normalized Straight-Line <=16 Shapes (ranked by FT-ExprCall eligible tokens):\n");
        printf("  %3s %6s %6s %7s %7s %6s %6s %5s  %s\n",
               "Rk", "RawSt", "ElgSt", "Raw%Tk", "Elg%Tk", "Pass%", "Byp%", "Unr%", "Normalized Shape");
        const uint32_t lim = st.count < 24u ? st.count : 24u;
        for (uint32_t r = 0u; r < lim; r += 1u)
        {
            const ShapeEntry* const e = &st.items[ord[r]];
            if (e->elig_toks == 0u) break;
            char sbuf[160];
            fmt_sig(e->sig, true, sbuf, sizeof(sbuf));
            printf("  %3u %6u %6u %6.2f%% %6.2f%% %5.1f%% %5.1f%% %4.1f%%  %s\n",
                   r + 1u, e->raw_stmts, e->elig_stmts,
                   100.0 * (double)e->raw_toks / (double)int_toks,
                   100.0 * (double)e->elig_toks / (double)int_toks,
                   e->raw_stmts > 0u ? 100.0 * (double)e->elig_stmts / (double)e->raw_stmts : 0.0,
                   e->raw_stmts > 0u ? 100.0 * (double)e->bypass_stmts / (double)e->raw_stmts : 0.0,
                   e->raw_stmts > 0u ? 100.0 * (double)e->unary_binop_stmts / (double)e->raw_stmts : 0.0,
                   sbuf);
        }
        free(ord);
        st_free(&st);
    }

    // 5. Predictability, Streak-Length Distribution & Net Mispredict Delta across key configs!
    printf("\n[5] Predictability, Streak Lengths & Net Mispredict Delta (4-Table TAGE-lite + 36-Site Dynamic Trace):\n");
    printf("  Stock 36-site TAGE-lite total misp = %llu (on %llu dynamic branch execs)\n",
           (unsigned long long)stock_sim->total_misp, (unsigned long long)stock_sim->total_exec);

    const bool is_sq = (strcmp(d->name, "sqlite3") == 0);
    const bool is_rd = (strcmp(d->name, "raddbg") == 0);
    const double hw_total_misp = is_sq ? 366350.0 : (is_rd ? 595670.0 : 0.0);
    const double hw_fb_cyc_m = is_sq ? 20.409 : (is_rd ? 58.087 : 0.0);
    const double hw_bucket_b_ibs = is_sq ? 0.7357 : (is_rd ? 0.6594 : 0.0);
    const double* const hw_ibs_arr = is_sq ? g_sq_ibs_pct : (is_rd ? g_rd_ibs_pct : NULL);
    const double* const hw_lbr_arr = is_sq ? g_sq_lbr_pct : (is_rd ? g_rd_lbr_pct : NULL);

    // Claude 4-gram baseline on sqlite3 / raddbg (or all corpora!)
    const uint64_t tok4g_stock = eval_tok_4gram(d, NULL);
    printf("  Stock 4-gram body-token entropy misses = %llu (%.3f / interior tok)\n",
           (unsigned long long)tok4g_stock, (double)tok4g_stock / (double)int_toks);

    const struct
    {
        const char* name;
        uint32_t mask;
        bool inc_if;
        bool f0_only;
        bool p5245_4shp;
        uint32_t top_k;
        int placement; // 0=P-Top, 1=P-Ident (strictly k0==WF_TOK_IDENT)
    } cfgs[] = {
        { "F0-Exact(Pure)    P-Top ", MASK_FT_PURE_EXPR,   false, true,  false, 64u, 0 },
        { "F0-Exact(Strict)  P-Top ", MASK_FT_STRICT,      false, true,  false, 64u, 0 },
        { "FT-PureExpr T32   P-Top ", MASK_FT_PURE_EXPR,   false, false, false, 32u, 0 },
        { "FT-ExprCall T16   P-Top ", MASK_FT_EXPR_CALL,   false, false, false, 16u, 0 },
        { "FT-ExprCall T32   P-Top ", MASK_FT_EXPR_CALL,   false, false, false, 32u, 0 },
        { "FT-ExprCall T64   P-Top ", MASK_FT_EXPR_CALL,   false, false, false, 64u, 0 },
        { "FT-ExprCall T64   P-Idnt", MASK_FT_EXPR_CALL,   false, false, false, 64u, 1 },
        { "FT-WithKWDecl T64 P-Top ", MASK_FT_WITH_KWDECL, false, false, false, 64u, 0 },
        { "FT-ExprCall+IF64  P-Top ", MASK_FT_EXPR_CALL,   true,  false, false, 64u, 0 },
        { "FT-Permissive T64 P-Top ", MASK_FT_PERMISSIVE,  false, false, false, 64u, 0 },
        { "#5245-P3(4-shp)   P-Idnt", MASK_FT_PURE_EXPR,   false, false, true,  64u, 1 },
    };

    uint8_t* const hit_stmt = (uint8_t*)malloc(d->hdr.n_stmts + 1u);
    uint8_t* const shape_stmt = (uint8_t*)malloc(d->hdr.n_stmts + 1u);
    uint8_t* const cats = (uint8_t*)malloc(d->hdr.n_stmts + 1u);
    uint32_t* const fn_ids = (uint32_t*)malloc((size_t)d->hdr.n_stmts * sizeof(uint32_t) + 1u);
    uint8_t* const skip_tok = (uint8_t*)malloc(d->hdr.n_body_toks + 1u);

    for (uint32_t i = 0u; i < d->hdr.n_stmts; i += 1u)
    {
        cats[i] = d->stmts[i].stmt_cat;
        fn_ids[i] = d->stmts[i].fn_idx;
    }

    printf("\n  %-26s | %6s | %5s | %6s %6s %6s | %7s %7s %8s | %8s %8s | %s\n",
           "Config", "%IntTk", "Hit%", "TAGE_A", "Gsh12A", "Ctx4_A", "SimRem", "AddHit", "SimNet",
           "HW_RemK", "HW_NetK", "Streaks H(1/2/3/4/5+)");

    for (uint32_t ci = 0u; ci < sizeof(cfgs) / sizeof(cfgs[0]); ci += 1u)
    {
        ShapeTable st;
        uint32_t* ord = NULL;
        build_top_set(d, cfgs[ci].mask, cfgs[ci].inc_if, cfgs[ci].f0_only, true, &st, &ord);
        const uint32_t klim = st.count < cfgs[ci].top_k ? st.count : cfgs[ci].top_k;

        uint8_t* const in_top = (uint8_t*)calloc(st.count + 1u, 1u);
        for (uint32_t r = 0u; r < klim; r += 1u)
        {
            if (st.items[ord[r]].elig_toks > 0u) in_top[ord[r]] = 1u;
        }

        memset(hit_stmt, 0, d->hdr.n_stmts);
        memset(shape_stmt, 0, d->hdr.n_stmts);
        memset(skip_tok, 0, d->hdr.n_body_toks);
        uint64_t hit_toks = 0u;
        uint64_t shape_hits = 0u;
        uint64_t type_ok_given_shape = 0u;

        for (uint32_t i = 0u; i < d->hdr.n_stmts; i += 1u)
        {
            const StmtRec* const s = &d->stmts[i];
            if (cfgs[ci].placement == 1 &&
                (s->k0 != WF_TOK_IDENT || s->stmt_cat == CAT_LABEL || s->stmt_cat == CAT_LOCAL_DECL_TDEF))
            {
                continue;
            }
            const bool is_sl = (s->flags & SF_STRAIGHT_LE16) != 0u;
            const bool is_if = cfgs[ci].inc_if && (s->flags & SF_IF_LE16) != 0u;
            if (!is_sl && !is_if) continue;
            const uint8_t clen = is_if ? (uint8_t)s->cond_len : (uint8_t)s->slen;
            bool matched_shape = false;
            if (cfgs[ci].p5245_4shp)
            {
                const uint8_t* const nk = s->norm_kinds;
                const uint8_t A = WF5318_NORM_ATOM, EQ = WF_TOK_ASSIGN, AR = WF_TOK_ARROW, OA = WF5318_NORM_OP_ASSIGN, SM = WF_TOK_SEMI;
                matched_shape = (clen == 4u && nk[0] == A && (nk[1] == EQ || nk[1] == OA) && nk[2] == A && nk[3] == SM) ||
                                (clen == 6u && nk[0] == A && nk[1] == AR && nk[2] == A && nk[3] == EQ && nk[4] == A && nk[5] == SM) ||
                                (clen == 6u && nk[0] == A && nk[1] == EQ && nk[2] == A && nk[3] == AR && nk[4] == A && nk[5] == SM);
            }
            else
            {
                const uint32_t sid = st_find_or_add(&st, s->norm_kinds, clen, false);
                matched_shape = (sid != UINT32_MAX && in_top[sid]);
            }
            if (matched_shape)
            {
                shape_stmt[i] = 1u;
                shape_hits += 1u;
                if ((s->reject_mask & cfgs[ci].mask) == 0u)
                {
                    hit_stmt[i] = 1u;
                    type_ok_given_shape += 1u;
                    hit_toks += clen;
                    for (uint32_t j = 0u; j < clen && s->tok_off + j < d->hdr.n_body_toks; j += 1u)
                    {
                        skip_tok[s->tok_off + j] = 1u;
                    }
                }
            }
        }

        uint32_t stream_n = 0u;
        uint8_t* const s_vals = (uint8_t*)malloc(d->hdr.n_stmts + 1u);
        uint8_t* const s_cats = (uint8_t*)malloc(d->hdr.n_stmts + 1u);
        uint32_t* const s_fns = (uint32_t*)malloc((size_t)d->hdr.n_stmts * sizeof(uint32_t) + 1u);
        uint8_t* const sh_vals = (uint8_t*)malloc(d->hdr.n_stmts + 1u);
        uint8_t* const ty_vals = (uint8_t*)malloc(shape_hits + 1u);
        uint8_t* const ty_cats = (uint8_t*)malloc(shape_hits + 1u);
        uint32_t* const ty_fns = (uint32_t*)malloc((size_t)shape_hits * sizeof(uint32_t) + 1u);
        uint32_t ty_n = 0u;

        for (uint32_t i = 0u; i < d->hdr.n_stmts; i += 1u)
        {
            const StmtRec* const s = &d->stmts[i];
            if (cfgs[ci].placement == 1 &&
                (s->k0 != WF_TOK_IDENT || s->stmt_cat == CAT_LABEL || s->stmt_cat == CAT_LOCAL_DECL_TDEF))
            {
                continue;
            }
            s_vals[stream_n] = hit_stmt[i];
            sh_vals[stream_n] = shape_stmt[i];
            s_cats[stream_n] = cats[i];
            s_fns[stream_n] = fn_ids[i];
            stream_n += 1u;
            if (shape_stmt[i])
            {
                ty_vals[ty_n] = hit_stmt[i];
                ty_cats[ty_n] = cats[i];
                ty_fns[ty_n] = fn_ids[i];
                ty_n += 1u;
            }
        }

        const BoolPredStats bp = eval_bool_stream(s_vals, s_cats, s_fns, stream_n);
        const BoolPredStats bp_sh = eval_bool_stream(sh_vals, s_cats, s_fns, stream_n);
        const BoolPredStats bp_ty = eval_bool_stream(ty_vals, ty_cats, ty_fns, ty_n);
        const BrSimResult resid_sim = sim_branch_trace(d, hit_stmt, cfgs[ci].placement);
        const int64_t sim_rem = (int64_t)stock_sim->total_misp - (int64_t)resid_sim.total_misp;
        const int64_t sim_net_1br = sim_rem - (int64_t)bp.misp_tage;

        // Integrated shared-GHR TAGE simulation (synthesizer_hit placed at exact causal point in stream).
        uint64_t shared_hit_misp = 0u;
        uint64_t shared_resid_misp = 0u;
        {
            TagePred stage;
            tage_init(&stage);
            for (uint32_t si = 0u; si < d->hdr.n_stmts; si += 1u)
            {
                const StmtRec* const s = &d->stmts[si];
                const bool is_hit = (hit_stmt[si] != 0u);
                const bool prev_hit = (si > 0u && d->stmts[si - 1u].fn_idx == s->fn_idx && hit_stmt[si - 1u] != 0u);
                if (cfgs[ci].placement == 0)
                {
                    if (tage_predict_update(&stage, 200u, is_hit)) shared_hit_misp += 1u;
                }
                const uint32_t end = s->br_start + s->br_count;
                for (uint32_t bi = s->br_start; bi < end && bi < d->hdr.n_br_evs; bi += 1u)
                {
                    const uint8_t ev = d->br_evs[bi];
                    const uint8_t site = ev >> 1;
                    const bool taken = (ev & 1u) != 0u;
                    if (site >= BR_SITE_COUNT) continue;
                    if (site == BR_STMT_MICRO)
                    {
                        if (cfgs[ci].placement == 1)
                        {
                            if (tage_predict_update(&stage, 200u, is_hit)) shared_hit_misp += 1u;
                        }
                        continue;
                    }
                    if (is_hit && site != BR_EXPR_MEMB_L1 && !(cfgs[ci].placement == 1 && (site == BR_STMT_IDENT || site == BR_STMT_TDEF) && !prev_hit))
                        continue;
                    if (tage_predict_update(&stage, (uint32_t)site + 1u, taken)) shared_resid_misp += 1u;
                }
            }
        }
        const int64_t shared_net = (int64_t)stock_sim->total_misp - (int64_t)(shared_resid_misp + shared_hit_misp);

        double hw_rem_top30 = 0.0;
        double hw_top30_base = 0.0;
        if (hw_ibs_arr != NULL)
        {
            for (uint32_t s = 0u; s < BR_SITE_COUNT; s += 1u)
            {
                const double pct = 0.5 * (hw_ibs_arr[s] + hw_lbr_arr[s]) / 100.0;
                if (pct <= 0.0) continue;
                const double site_hw = hw_total_misp * pct;
                hw_top30_base += site_hw;
                if (stock_sim->misp_cnt[s] > 0u)
                {
                    const double rem_frac = (double)((int64_t)stock_sim->misp_cnt[s] - (int64_t)resid_sim.misp_cnt[s]) /
                                            (double)stock_sim->misp_cnt[s];
                    hw_rem_top30 += site_hw * rem_frac;
                }
            }
        }
        const double overall_rem_ratio = stock_sim->total_misp > 0u ? (double)sim_rem / (double)stock_sim->total_misp : 0.0;
        const double hw_bucket_b_total = hw_total_misp * hw_bucket_b_ibs;
        const double hw_non_top30_b = hw_bucket_b_total > hw_top30_base ? (hw_bucket_b_total - hw_top30_base) : 0.0;
        const double hw_rem_full_b = hw_rem_top30 + hw_non_top30_b * overall_rem_ratio;
        const double hw_net_full_b = hw_rem_full_b - (double)bp.misp_tage;

        const uint64_t hs5p = bp.hit_streaks[4] + bp.hit_streaks[5] + bp.hit_streaks[6];
        char hw_rem_buf[16], hw_net_buf[16];
        if (hw_ibs_arr != NULL)
        {
            snprintf(hw_rem_buf, sizeof(hw_rem_buf), "%7.1fK", hw_rem_full_b / 1000.0);
            snprintf(hw_net_buf, sizeof(hw_net_buf), "%7.1fK", hw_net_full_b / 1000.0);
        }
        else
        {
            snprintf(hw_rem_buf, sizeof(hw_rem_buf), "     ---");
            snprintf(hw_net_buf, sizeof(hw_net_buf), "     ---");
        }
        printf("  %-26s | %5.2f%% | %4.1f%% | %6llu %6llu %6llu | %7lld %7llu %8lld | %s %s | %llu/%llu/%llu/%llu/%llu\n",
               cfgs[ci].name,
               100.0 * (double)hit_toks / (double)int_toks,
               stream_n > 0u ? 100.0 * (double)bp.hits / (double)stream_n : 0.0,
               (unsigned long long)bp.misp_tage,
               (unsigned long long)bp.misp_gshare12,
               (unsigned long long)bp.misp_ctx4,
               (long long)sim_rem,
               (unsigned long long)bp.misp_tage,
               (long long)sim_net_1br,
               hw_rem_buf, hw_net_buf,
               (unsigned long long)bp.hit_streaks[0], (unsigned long long)bp.hit_streaks[1],
               (unsigned long long)bp.hit_streaks[2], (unsigned long long)bp.hit_streaks[3],
               (unsigned long long)hs5p);

        if ((is_sq || is_rd) && (ci == 0u || ci == 5u || ci == 6u || ci == 8u || ci == 9u || ci == 10u))
        {
            const uint64_t tok4g_resid = eval_tok_4gram(d, skip_tok);
            const int64_t tok4g_rem = (int64_t)tok4g_stock - (int64_t)tok4g_resid;
            const double mean_hs = bp.hit_streak_cnt > 0u ? (double)bp.hits / (double)bp.hit_streak_cnt : 0.0;
            const double mean_ms = bp.miss_streak_cnt > 0u ? (double)bp.misses / (double)bp.miss_streak_cnt : 0.0;
            printf("     -> detail [%s]: 2-stage shape_TAGE=%llu + type_ok_TAGE=%llu (pass=%.1f%%, sum=%llu) | sharedGHR_hit=%llu sharedGHR_net=%lld\n",
                   cfgs[ci].name,
                   (unsigned long long)bp_sh.misp_tage, (unsigned long long)bp_ty.misp_tage,
                   shape_hits > 0u ? 100.0 * (double)type_ok_given_shape / (double)shape_hits : 0.0,
                   (unsigned long long)(bp_sh.misp_tage + bp_ty.misp_tage),
                   (unsigned long long)shared_hit_misp, (long long)shared_net);
            printf("     -> streaks: mean_HIT=%.2f (cnt=%llu), mean_MISS=%.2f (cnt=%llu), transitions=%llu (%.1f%% of tested)\n",
                   mean_hs, (unsigned long long)bp.hit_streak_cnt, mean_ms, (unsigned long long)bp.miss_streak_cnt,
                   (unsigned long long)bp.transitions, stream_n > 0u ? 100.0 * (double)bp.transitions / (double)stream_n : 0.0);
            printf("     -> 4-gram tok entropy: stock=%llu, resid=%llu, removed=%lld, net_vs_TAGE=%lld\n",
                   (unsigned long long)tok4g_stock, (unsigned long long)tok4g_resid,
                   (long long)tok4g_rem, (long long)(tok4g_rem - (int64_t)bp.misp_tage));
            printf("     -> HW Bucket B (@26c/misp): top30_rem=%.1fK, fullB_rem=%.1fK, add_hit=%.1fK => net=%.1fK misp = %.2fM cyc (%.2f%% of %.2fM FUNC_BODY)\n",
                   hw_rem_top30 / 1000.0, hw_rem_full_b / 1000.0, (double)bp.misp_tage / 1000.0,
                   hw_net_full_b / 1000.0, (hw_net_full_b * 26.0) / 1e6,
                   hw_fb_cyc_m > 0.0 ? 100.0 * ((hw_net_full_b * 26.0) / 1e6) / hw_fb_cyc_m : 0.0, hw_fb_cyc_m);
        }

        if ((is_sq || is_rd) && ci == 5u)
        {
            printf("\n  [5b] Per-PC IBS/LBR Cross-Reference for %s under FT-ExprCall Top-64 (P-Top):\n", d->name);
            printf("    %-22s %6s %6s %8s | %8s %8s %7s | %7s %7s %8s\n",
                   "Branch Site", "IBS%", "LBR%", "HW_Misp", "StkExec", "ResExec", "ExecRem", "SimStk", "SimRes", "HW_Rem");
            for (uint32_t s = 0u; s < BR_SITE_COUNT; s += 1u)
            {
                const double ibs = hw_ibs_arr[s];
                const double lbr = hw_lbr_arr[s];
                if (ibs <= 0.0 && lbr <= 0.0) continue;
                const double hw_m = hw_total_misp * (0.5 * (ibs + lbr) / 100.0);
                const double exec_rem = stock_sim->exec_cnt[s] > 0u
                                            ? 100.0 * (double)(stock_sim->exec_cnt[s] - resid_sim.exec_cnt[s]) / (double)stock_sim->exec_cnt[s]
                                            : 0.0;
                const double misp_rem = stock_sim->misp_cnt[s] > 0u
                                            ? (double)((int64_t)stock_sim->misp_cnt[s] - (int64_t)resid_sim.misp_cnt[s]) / (double)stock_sim->misp_cnt[s]
                                            : 0.0;
                printf("    %-22s %5.2f%% %5.2f%% %7.1fK | %8llu %8llu %6.1f%% | %7llu %7llu %7.1fK\n",
                       g_br_names[s], ibs, lbr, hw_m / 1000.0,
                       (unsigned long long)stock_sim->exec_cnt[s], (unsigned long long)resid_sim.exec_cnt[s], exec_rem,
                       (unsigned long long)stock_sim->misp_cnt[s], (unsigned long long)resid_sim.misp_cnt[s],
                       (hw_m * misp_rem) / 1000.0);
            }
            printf("\n");
        }

        free(s_vals); free(s_cats); free(s_fns); free(sh_vals);
        free(ty_vals); free(ty_cats); free(ty_fns);
        free(in_top); free(ord); st_free(&st);
    }

    free(hit_stmt); free(shape_stmt); free(cats); free(fn_ids); free(skip_tok);
}

int main(int argc, char** argv)
{
    if (argc < 3 || ((argc - 1) & 1) != 0)
    {
        fprintf(stderr, "usage: wf_5318_analyze <name1> <dump1.bin> [<name2> <dump2.bin> ...]\n");
        return 2;
    }
    const uint32_t nc = (uint32_t)(argc - 1) / 2u;
    DumpData* const dumps = (DumpData*)calloc(nc, sizeof(DumpData));
    for (uint32_t i = 0u; i < nc; i += 1u)
    {
        if (!load_dump(argv[1u + 2u * i], argv[2u + 2u * i], &dumps[i]))
        {
            fprintf(stderr, "failed to load %s (%s)\n", argv[1u + 2u * i], argv[2u + 2u * i]);
            return 1;
        }
    }

    // Build universal static Top-64 table across ALL loaded corpora (weighted by normalized token share so sqlite3+raddbg don't drown others, or raw combined).
    ShapeTable univ;
    st_init(&univ);
    for (uint32_t ci = 0u; ci < nc; ci += 1u)
    {
        const DumpData* const d = &dumps[ci];
        for (uint32_t i = 0u; i < d->hdr.n_stmts; i += 1u)
        {
            const StmtRec* const s = &d->stmts[i];
            if ((s->flags & SF_STRAIGHT_LE16) == 0u) continue;
            if ((s->reject_mask & MASK_FT_EXPR_CALL) != 0u) continue;
            const uint32_t id = st_find_or_add(&univ, s->norm_kinds, (uint8_t)s->slen, true);
            univ.items[id].elig_stmts += 1u;
            univ.items[id].elig_toks += s->slen;
        }
    }
    uint32_t* const univ_ord = (uint32_t*)malloc((size_t)univ.count * sizeof(uint32_t) + 1u);
    for (uint32_t i = 0u; i < univ.count; i += 1u) univ_ord[i] = i;
    g_sort_items = univ.items;
    g_sort_by_elig = true;
    qsort(univ_ord, univ.count, sizeof(uint32_t), cmp_shape_idx);

    for (uint32_t ci = 0u; ci < nc; ci += 1u)
    {
        const BrSimResult stock_sim = sim_branch_trace(&dumps[ci], NULL, 0);
        print_corpus_report(&dumps[ci], &univ, univ_ord, &stock_sim);
    }

    free(univ_ord);
    st_free(&univ);
    for (uint32_t i = 0u; i < nc; i += 1u)
    {
        free(dumps[i].funcs);
        free(dumps[i].stmts);
        free(dumps[i].body_toks);
        free(dumps[i].br_evs);
    }
    free(dumps);
    return 0;
}
