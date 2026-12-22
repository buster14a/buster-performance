// Census of a function-body token trace: a scalar recursive-descent reference parse that reports what a data-parallel
// lowering would have to handle (node kinds, tree heights, operator extents, identifier roles, per-function constructs).
// usage: census TRACE.wfr
#include "wfr.h"
#include <setjmp.h>

typedef enum NodeKind
{
    N_NONE,
    N_LOCAL,
    N_GLOBAL,
    N_FUNC,
    N_ENUM,
    N_UNDECL,
    N_INT,
    N_STR,
    N_FLT,
    N_ADD,   // + -
    N_BITOP, // & | ^
    N_MUL,
    N_DIV, // / %
    N_SHIFT,
    N_CMP,
    N_LAND,
    N_LOR,
    N_COND,
    N_COMMA,
    N_ASG,
    N_CASG,
    N_NEG,
    N_BNOT,
    N_LNOT,
    N_UPLUS,
    N_DEREF,
    N_ADDR,
    N_PREINC,
    N_POSTINC,
    N_CAST,
    N_SIZEOF_T,
    N_SIZEOF_E,
    N_DOT,
    N_ARROW,
    N_INDEX,
    N_CALL,
    N_CALLIND,
    N_BUILTIN,
    N_STMTEXPR,
    N_COMPLIT,
    N_GENERIC,
    N_VAARG,
    N_OFFSETOF,
    N_KINDS
} NodeKind;

static const char* const node_names[N_KINDS] = {
    "none", "local", "global", "func", "enum", "undecl", "int", "str", "flt", "add", "bitop", "mul", "div", "shift", "cmp",
    "land", "lor", "cond", "comma", "asg", "casg", "neg", "bnot", "lnot", "uplus", "deref", "addr", "preinc", "postinc", "cast",
    "sizeof_t", "sizeof_e", "dot", "arrow", "index", "call", "callind", "builtin", "stmtexpr", "complit", "generic", "vaarg", "offsetof"};

typedef enum Feature
{
    F_IF,
    F_WHILE,
    F_FOR,
    F_DO,
    F_SWITCH,
    F_GOTO,
    F_BREAK,
    F_RETURN,
    F_DECL_INIT,
    F_DECL_ARRAY,
    F_DECL_LIST_INIT,
    F_DECL_STATIC,
    F_DECL_TYPE,
    F_DECL_FNPTR,
    F_DECL_STRUCT,
    F_DUPLOCAL,
    F_LAND,
    F_COND,
    F_COMMA,
    F_ASG_NESTED,
    F_CASG,
    F_INCDEC,
    F_CAST,
    F_SIZEOF,
    F_INDEX,
    F_DEREF,
    F_ADDR,
    F_CALL_NEST,
    F_CALL_IND,
    F_CALL_MANY,
    F_BUILTIN,
    F_STMTEXPR,
    F_COMPLIT,
    F_GENERIC,
    F_FLOAT,
    F_DIV,
    F_SHIFTV,
    F_ASM,
    F_ATTR,
    F_VARIADIC,
    F_SRET,
    F_STR,
    F_PARSEFAIL,
    F_COUNT
} Feature;

static const char* const feat_names[F_COUNT] = {
    "if", "while", "for", "do", "switch", "goto", "break", "return", "decl_init", "decl_array", "decl_list_init", "decl_static",
    "decl_type", "decl_fnptr", "decl_struct", "duplocal", "land/lor", "cond", "comma", "asg_nested", "casg", "incdec", "cast", "sizeof",
    "index", "deref", "addr", "call_nested", "call_indirect", "call>6", "builtin", "stmtexpr", "complit", "generic", "float", "div",
    "shift_var", "asm", "attr", "variadic", "sret", "str", "parsefail"};

typedef struct Ctx
{
    const RecTok* t;
    uint32_t n;
    uint32_t p;
    uint64_t feats;
    uint32_t depth; // expression nesting for assignment detection
    jmp_buf fail;
    const char* why;
} Ctx;

static uint8_t* g_kind; // global symbol kind by ident id
static uint32_t* g_ty;
static uint8_t* l_kind; // 1 = local in the current function, 2 = local typedef
static uint32_t* l_list;
static uint32_t l_count;

typedef enum OpClass
{
    O_END, O_BIN, O_CASG, O_SCPUSH, O_SCRED, O_QPUSH, O_CPUSH, O_TRED, O_NEG, O_LNOT, O_DEREF, O_ADDR, O_CAST, O_INCDEC,
    O_MEMBER, O_INDEX, O_ARG, O_CALL, O_GLOBAL, O_STR, O_FLT, O_SIZEOF, O_DIV, O_SHIFT, O_IF, O_ELSE, O_CLOSE, O_WHILE, O_WCOND, O_FOR1, O_FOR2,
    O_FOR3, O_DO, O_DOCOND, O_SWITCH, O_CASE, O_BREAK, O_RETURN, O_GOTO, O_LABEL, O_DECL, O_RARE, O_INDEXO, O_COUNT
} OpClass;
static uint8_t* g_ops;
static uint32_t g_nops;
static uint32_t g_ops_cap;
static uint64_t c_ops[O_COUNT];
static void op(OpClass o)
{
    if (g_nops == g_ops_cap)
    {
        g_ops_cap = g_ops_cap * 2u + 65536u;
        g_ops = realloc(g_ops, g_ops_cap);
    }
    g_ops[g_nops++] = (uint8_t)o;
    c_ops[o] += 1u;
}

static uint64_t c_node[N_KINDS];
static uint64_t c_height[N_KINDS][33];
static uint64_t c_hsum[33];
static uint64_t c_ext[12];
static uint64_t c_ext_kind[4][12];
static uint64_t c_leafops[4]; // binary operators by number of leaf children
static uint64_t c_args[9];
static uint64_t c_nonleaf_args[6];
static uint64_t c_tok_role[16];
static uint64_t c_stmt[16];
static uint64_t c_maxh_expr[33];
static uint64_t c_fail_why;
static uint64_t c_decl_shape[8];
static uint64_t c_decls;
static uint64_t c_tokens_in_expr;

static void fail(Ctx* c, const char* why)
{
    c->why = why;
    longjmp(c->fail, 1);
}

static uint8_t kd(const Ctx* c, uint32_t p)
{
    return p < c->n ? c->t[p].kind : 0u;
}

static bool is_type_kw(uint8_t k)
{
    return (k >= K_FLOAT128 && k <= K_RESTRICT) || k == K_BOOL || k == K_FLOAT || k == K_DOUBLE || k == K_AUTO || k == K_REGISTER ||
           k == K_INT128 || k == K_COMPLEX || k == K_NORETURN || k == K_TLS || k == K_ALIGNAS || k == K_TYPEOF;
}

static bool is_typedef(const Ctx* c, uint32_t p)
{
    const uint32_t id = c->t[p].data;
    return c->t[p].kind == T_IDENT && (l_kind[id] == 2u || (l_kind[id] == 0u && g_kind[id] == SYM_TYPEDEF));
}

static bool starts_type(const Ctx* c, uint32_t p)
{
    const uint8_t k = kd(c, p);
    return is_type_kw(k) || (k == K_ATTR) || (k == K_EXT) || (k == T_IDENT && is_typedef(c, p));
}

static void bucket_ext(uint32_t cls, uint32_t d)
{
    const uint32_t b = d <= 2u ? 0u : d <= 4u ? 1u : d <= 8u ? 2u : d <= 16u ? 3u : d <= 32u ? 4u : d <= 48u ? 5u : d <= 64u ? 6u : d <= 96u ? 7u : d <= 128u ? 8u : d <= 256u ? 9u : d <= 1024u ? 10u : 11u;
    c_ext[b] += 1u;
    c_ext_kind[cls][b] += 1u;
}

static uint32_t node(NodeKind k, uint32_t h)
{
    static const uint8_t map[N_KINDS] = {
        [N_GLOBAL] = O_GLOBAL, [N_UNDECL] = O_RARE, [N_STR] = O_STR, [N_FLT] = O_FLT, [N_ADD] = O_BIN, [N_BITOP] = O_BIN, [N_MUL] = O_BIN, [N_DIV] = O_DIV, [N_SHIFT] = O_SHIFT,
        [N_CMP] = O_BIN, [N_LAND] = O_SCRED, [N_LOR] = O_SCRED, [N_COND] = O_TRED, [N_ASG] = O_BIN, [N_CASG] = O_CASG, [N_NEG] = O_NEG, [N_BNOT] = O_NEG, [N_LNOT] = O_LNOT,
        [N_UPLUS] = O_NEG, [N_DEREF] = O_DEREF, [N_ADDR] = O_ADDR, [N_PREINC] = O_INCDEC, [N_POSTINC] = O_INCDEC, [N_CAST] = O_CAST, [N_SIZEOF_T] = O_SIZEOF, [N_SIZEOF_E] = O_SIZEOF,
        [N_DOT] = O_MEMBER, [N_ARROW] = O_MEMBER, [N_INDEX] = O_INDEX, [N_CALL] = O_CALL, [N_CALLIND] = O_RARE, [N_BUILTIN] = O_RARE, [N_STMTEXPR] = O_RARE, [N_COMPLIT] = O_RARE,
        [N_GENERIC] = O_RARE, [N_VAARG] = O_RARE, [N_OFFSETOF] = O_SIZEOF};
    if (map[k] != 0u)
    {
        op((OpClass)map[k]);
    }
    c_node[k] += 1u;
    c_height[k][h > 32u ? 32u : h] += 1u;
    return h;
}

static uint32_t umax(uint32_t a, uint32_t b)
{
    return a > b ? a : b;
}

static uint32_t parse_expr(Ctx* c, uint32_t minp);
static void parse_stmt(Ctx* c);
static void parse_block(Ctx* c);

static void skip_balanced(Ctx* c, uint8_t open, uint8_t close)
{
    uint32_t d = 0u;
    do
    {
        const uint8_t k = kd(c, c->p);
        if (c->p >= c->n)
        {
            fail(c, "unbalanced");
        }
        d += k == open;
        d -= k == close;
        c->p += 1u;
    } while (d != 0u);
}

static void skip_attrs(Ctx* c)
{
    while (kd(c, c->p) == K_ATTR || kd(c, c->p) == K_EXT || (kd(c, c->p) == K_ASM && kd(c, c->p + 1u) == T_LP))
    {
        const uint8_t k = kd(c, c->p);
        c->p += 1u;
        if (k != K_EXT)
        {
            c->feats |= UINT64_C(1) << F_ATTR;
            skip_balanced(c, T_LP, T_RP);
        }
    }
}

// Declaration specifiers; returns true when the type is a struct/union by value written with a keyword or a type body.
static void parse_specs(Ctx* c, bool* is_static, bool* is_typedef_decl)
{
    bool seen = false;
    for (;;)
    {
        skip_attrs(c);
        const uint8_t k = kd(c, c->p);
        if (k == K_STRUCT || k == K_UNION || k == K_ENUM)
        {
            c->p += 1u;
            skip_attrs(c);
            if (kd(c, c->p) == T_IDENT)
            {
                c->p += 1u;
            }
            if (kd(c, c->p) == T_LB)
            {
                c->feats |= UINT64_C(1) << F_DECL_TYPE;
                skip_balanced(c, T_LB, T_RB);
            }
            seen = true;
        }
        else if (k == K_TYPEOF || k == K_ALIGNAS)
        {
            c->p += 1u;
            skip_balanced(c, T_LP, T_RP);
            c->feats |= UINT64_C(1) << F_DECL_TYPE;
            seen = seen || k == K_TYPEOF;
        }
        else if (is_type_kw(k))
        {
            *is_static = *is_static || k == K_STATIC || k == K_EXTERN;
            *is_typedef_decl = *is_typedef_decl || k == K_TYPEDEF;
            seen = seen || !(k == K_STATIC || k == K_EXTERN || k == K_TYPEDEF || k == K_CONST || k == K_VOLATILE || k == K_INLINE || k == K_RESTRICT || k == K_REGISTER || k == K_NORETURN || k == K_TLS);
            c->p += 1u;
        }
        else if (k == T_IDENT && !seen && is_typedef(c, c->p))
        {
            c->p += 1u;
            seen = true;
        }
        else
        {
            break;
        }
    }
}

// An abstract or named declarator; returns the declared identifier's token position + 1, or 0.
static uint32_t parse_declarator(Ctx* c, uint32_t* stars, bool* arr, bool* fn)
{
    uint32_t name = 0u;
    while (kd(c, c->p) == T_STAR || kd(c, c->p) == K_CONST || kd(c, c->p) == K_VOLATILE || kd(c, c->p) == K_RESTRICT || kd(c, c->p) == K_ATTR || kd(c, c->p) == K_EXT)
    {
        if (kd(c, c->p) == K_ATTR || kd(c, c->p) == K_EXT)
        {
            skip_attrs(c);
        }
        else
        {
            *stars += kd(c, c->p) == T_STAR;
            c->p += 1u;
        }
    }
    if (kd(c, c->p) == T_IDENT)
    {
        name = c->p + 1u;
        c->p += 1u;
    }
    else if (kd(c, c->p) == T_LP && (kd(c, c->p + 1u) == T_STAR || kd(c, c->p + 1u) == T_LP))
    {
        c->p += 1u;
        name = parse_declarator(c, stars, arr, fn);
        if (kd(c, c->p) != T_RP)
        {
            fail(c, "declarator paren");
        }
        c->p += 1u;
        *fn = true;
    }
    for (;;)
    {
        const uint8_t k = kd(c, c->p);
        if (k == T_LK)
        {
            *arr = true;
            skip_balanced(c, T_LK, T_RK);
        }
        else if (k == T_LP)
        {
            *fn = true;
            skip_balanced(c, T_LP, T_RP);
        }
        else if (k == K_ATTR || k == K_ASM)
        {
            skip_attrs(c);
        }
        else
        {
            break;
        }
    }
    return name;
}

static void parse_type_name(Ctx* c)
{
    bool st = false;
    bool td = false;
    bool arr = false;
    bool fn = false;
    uint32_t stars = 0u;
    parse_specs(c, &st, &td);
    parse_declarator(c, &stars, &arr, &fn);
}

static void parse_init_list(Ctx* c)
{
    // At '{': a braced initializer with designators.
    c->p += 1u;
    while (kd(c, c->p) != T_RB)
    {
        if (c->p >= c->n)
        {
            fail(c, "init list");
        }
        bool desig = false;
        while (kd(c, c->p) == T_DOT || kd(c, c->p) == T_LK)
        {
            desig = true;
            if (kd(c, c->p) == T_DOT)
            {
                c->p += 2u;
            }
            else
            {
                skip_balanced(c, T_LK, T_RK);
            }
        }
        if (desig && kd(c, c->p) == T_ASG)
        {
            c->p += 1u;
        }
        if (kd(c, c->p) == T_LB)
        {
            parse_init_list(c);
        }
        else
        {
            (void)parse_expr(c, 2u);
        }
        if (kd(c, c->p) == T_COMMA)
        {
            c->p += 1u;
        }
        else if (kd(c, c->p) != T_RB)
        {
            fail(c, "init list sep");
        }
    }
    c->p += 1u;
}

static uint32_t parse_unary(Ctx* c);

static uint32_t parse_postfix(Ctx* c, uint32_t h, NodeKind base)
{
    NodeKind last = base;
    for (;;)
    {
        const uint8_t k = kd(c, c->p);
        if (k == T_DOT || k == T_ARROW)
        {
            if (kd(c, c->p + 1u) != T_IDENT)
            {
                fail(c, "member name");
            }
            c_tok_role[1] += 1u;
            c->p += 2u;
            h = node(k == T_DOT ? N_DOT : N_ARROW, h + 1u);
            last = N_DOT;
        }
        else if (k == T_LK)
        {
            c->p += 1u;
            const uint32_t h2 = parse_expr(c, 1u);
            if (kd(c, c->p) != T_RK)
            {
                fail(c, "index close");
            }
            c->p += 1u;
            c->feats |= UINT64_C(1) << F_INDEX;
            h = node(N_INDEX, umax(h, h2) + 1u);
            last = N_INDEX;
        }
        else if (k == T_LP)
        {
            c->p += 1u;
            uint32_t na = 0u;
            uint32_t nonleaf = 0u;
            uint32_t hm = h;
            while (kd(c, c->p) != T_RP)
            {
                const uint32_t ha = parse_expr(c, 2u);
                if (ha != 0u)
                {
                    op(O_ARG);
                }
                hm = umax(hm, ha);
                nonleaf += ha > 0u;
                na += 1u;
                if (kd(c, c->p) == T_COMMA)
                {
                    c->p += 1u;
                }
                else if (kd(c, c->p) != T_RP)
                {
                    fail(c, "call args");
                }
            }
            c->p += 1u;
            const bool direct = last == N_FUNC;
            c->feats |= direct ? 0u : UINT64_C(1) << F_CALL_IND;
            c->feats |= na > 6u ? UINT64_C(1) << F_CALL_MANY : 0u;
            c->feats |= nonleaf > 1u ? UINT64_C(1) << F_CALL_NEST : 0u;
            c_args[na > 8u ? 8u : na] += 1u;
            c_nonleaf_args[nonleaf > 5u ? 5u : nonleaf] += 1u;
            h = node(direct ? N_CALL : N_CALLIND, hm + 1u);
            last = N_CALL;
        }
        else if (k == T_INC || k == T_DEC)
        {
            c->p += 1u;
            c->feats |= UINT64_C(1) << F_INCDEC;
            h = node(N_POSTINC, h + 1u);
            last = N_POSTINC;
        }
        else
        {
            break;
        }
    }
    return h;
}

static uint32_t parse_primary(Ctx* c)
{
    const uint8_t k = kd(c, c->p);
    uint32_t h = 0u;
    NodeKind nk = N_INT;
    if (k == T_IDENT)
    {
        const uint32_t id = c->t[c->p].data;
        const uint8_t gk = g_kind[id];
        nk = l_kind[id] == 1u ? N_LOCAL : gk == SYM_FUNC ? N_FUNC : gk == SYM_ENUM ? N_ENUM : gk == SYM_NONE ? N_UNDECL : gk == SYM_TYPEDEF ? N_NONE : N_GLOBAL;
        if (nk == N_NONE)
        {
            fail(c, "typedef as value");
        }
        c->p += 1u;
        h = node(nk, 0u);
        c_tok_role[0] += 1u;
    }
    else if (k == T_INT || k == T_INT64 || k == T_CHAR || k == T_SPELL)
    {
        c->p += 1u;
        h = node(N_INT, 0u);
    }
    else if (k == T_STR)
    {
        while (kd(c, c->p) == T_STR)
        {
            c->p += 1u;
        }
        c->feats |= UINT64_C(1) << F_STR;
        h = node(N_STR, 0u);
        nk = N_STR;
    }
    else if (k == T_FLOAT)
    {
        c->p += 1u;
        c->feats |= UINT64_C(1) << F_FLOAT;
        h = node(N_FLT, 0u);
        nk = N_FLT;
    }
    else if (k == T_LP)
    {
        if (kd(c, c->p + 1u) == T_LB)
        {
            c->p += 1u;
            c->feats |= UINT64_C(1) << F_STMTEXPR;
            parse_block(c);
            if (kd(c, c->p) != T_RP)
            {
                fail(c, "stmt expr close");
            }
            c->p += 1u;
            h = node(N_STMTEXPR, 1u);
            nk = N_STMTEXPR;
        }
        else
        {
            const uint32_t open = c->p;
            c->p += 1u;
            h = parse_expr(c, 1u);
            if (kd(c, c->p) != T_RP)
            {
                fail(c, "group close");
            }
            bucket_ext(3u, c->p - open);
            c->p += 1u;
            nk = N_COMMA;
            c_tok_role[2] += 2u;
        }
    }
    else if (k == K_VA_ARG || k == K_OFFSETOF)
    {
        c->p += 2u;
        c->feats |= UINT64_C(1) << F_BUILTIN;
        if (k == K_VA_ARG)
        {
            (void)parse_expr(c, 2u);
            if (kd(c, c->p) != T_COMMA)
            {
                fail(c, "va_arg");
            }
            c->p += 1u;
            parse_type_name(c);
            if (kd(c, c->p) != T_RP)
            {
                fail(c, "va_arg close");
            }
            c->p += 1u;
            h = node(N_VAARG, 1u);
            nk = N_VAARG;
        }
        else
        {
            c->p -= 1u;
            skip_balanced(c, T_LP, T_RP);
            h = node(N_OFFSETOF, 0u);
            nk = N_INT;
        }
    }
    else if (k >= K_VA_START && k <= K_BUILTIN_LAST && kd(c, c->p + 1u) == T_LP)
    {
        c->p += 2u;
        c->feats |= UINT64_C(1) << F_BUILTIN;
        while (kd(c, c->p) != T_RP)
        {
            h = umax(h, parse_expr(c, 2u));
            if (kd(c, c->p) == T_COMMA)
            {
                c->p += 1u;
            }
            else if (kd(c, c->p) != T_RP)
            {
                fail(c, "builtin args");
            }
        }
        c->p += 1u;
        h = node(N_BUILTIN, h + 1u);
        nk = N_BUILTIN;
    }
    else if (k == K_GENERIC)
    {
        c->p += 1u;
        skip_balanced(c, T_LP, T_RP);
        c->feats |= UINT64_C(1) << F_GENERIC;
        h = node(N_GENERIC, 1u);
        nk = N_GENERIC;
    }
    else if (k == K_EXT)
    {
        c->p += 1u;
        h = parse_primary(c);
        return h;
    }
    else
    {
        fail(c, "primary");
    }
    return parse_postfix(c, h, nk);
}

static uint32_t parse_unary(Ctx* c)
{
    const uint8_t k = kd(c, c->p);
    const uint32_t at = c->p;
    uint32_t h;
    if (k == T_MINUS || k == T_PLUS || k == T_NOT || k == T_TILDE || k == T_STAR || k == T_AMP || k == T_INC || k == T_DEC)
    {
        c->p += 1u;
        h = parse_unary(c);
        bucket_ext(0u, c->p - at);
        const NodeKind nk = k == T_MINUS ? N_NEG : k == T_PLUS ? N_UPLUS : k == T_NOT ? N_LNOT : k == T_TILDE ? N_BNOT : k == T_STAR ? N_DEREF : k == T_AMP ? N_ADDR : N_PREINC;
        c->feats |= nk == N_DEREF ? UINT64_C(1) << F_DEREF : nk == N_ADDR ? UINT64_C(1) << F_ADDR : nk == N_PREINC ? UINT64_C(1) << F_INCDEC : 0u;
        h = node(nk, h + 1u);
    }
    else if (k == K_SIZEOF || k == K_ALIGNOF)
    {
        c->p += 1u;
        c->feats |= UINT64_C(1) << F_SIZEOF;
        if (kd(c, c->p) == T_LP && starts_type(c, c->p + 1u))
        {
            c->p += 1u;
            parse_type_name(c);
            if (kd(c, c->p) != T_RP)
            {
                fail(c, "sizeof close");
            }
            c->p += 1u;
            h = node(N_SIZEOF_T, 0u);
        }
        else
        {
            h = parse_unary(c);
            h = node(N_SIZEOF_E, h + 1u);
        }
    }
    else if (k == T_LP && starts_type(c, c->p + 1u))
    {
        const uint32_t open = c->p;
        c->p += 1u;
        parse_type_name(c);
        if (kd(c, c->p) != T_RP)
        {
            fail(c, "cast close");
        }
        c->p += 1u;
        if (kd(c, c->p) == T_LB)
        {
            c->feats |= UINT64_C(1) << F_COMPLIT;
            parse_init_list(c);
            h = node(N_COMPLIT, 1u);
            h = parse_postfix(c, h, N_COMPLIT);
        }
        else
        {
            c_tok_role[3] += c->p - open;
            h = parse_unary(c);
            bucket_ext(1u, c->p - open);
            c->feats |= UINT64_C(1) << F_CAST;
            h = node(N_CAST, h + 1u);
        }
    }
    else
    {
        h = parse_primary(c);
    }
    return h;
}

static uint32_t prec_of(uint8_t k)
{
    static const uint8_t prec[64] = {
        [T_COMMA] = 1, [T_ASG] = 2, [T_ASG + 1] = 2, [T_ASG + 2] = 2, [T_ASG + 3] = 2, [T_ASG + 4] = 2, [T_ASG + 5] = 2, [T_ASG + 6] = 2, [T_ASG + 7] = 2, [T_ASG + 8] = 2, [T_ASG + 9] = 2, [T_SHRA] = 2, [T_QUEST] = 3, [T_LOR] = 4, [T_LAND] = 5, [T_BOR] = 6, [T_BXOR] = 7, [T_AMP] = 8, [T_EQ] = 9, [T_NE] = 9, [T_LT] = 10, [T_LE] = 10, [T_GT] = 10, [T_GE] = 10, [T_SHL] = 11, [T_SHR] = 11, [T_PLUS] = 12, [T_MINUS] = 12, [T_STAR] = 13, [T_SLASH] = 13, [T_PCT] = 13};
    return k < 64u ? prec[k] : 0u;
}

static uint32_t parse_expr(Ctx* c, uint32_t minp)
{
    uint32_t h = parse_unary(c);
    for (;;)
    {
        const uint8_t k = kd(c, c->p);
        const uint32_t pr = prec_of(k);
        if (pr == 0u || pr < minp)
        {
            break;
        }
        const uint32_t at = c->p;
        c->p += 1u;
        if (k == T_QUEST)
        {
            c->feats |= UINT64_C(1) << F_COND;
            op(O_QPUSH);
            uint32_t h1 = 0u;
            if (kd(c, c->p) != T_COLON)
            {
                h1 = parse_expr(c, 1u);
            }
            if (kd(c, c->p) != T_COLON)
            {
                fail(c, "cond colon");
            }
            op(O_CPUSH);
            c->p += 1u;
            const uint32_t h2 = parse_expr(c, 3u);
            bucket_ext(2u, c->p - at);
            h = node(N_COND, umax(h, umax(h1, h2)) + 1u);
        }
        else
        {
            const uint32_t hl = h;
            if (pr == 4u || pr == 5u)
            {
                op(O_SCPUSH);
            }
            const uint32_t hr = parse_expr(c, pr == 2u ? 2u : pr + 1u);
            bucket_ext(2u, c->p - at);
            NodeKind nk;
            switch (pr)
            {
            case 1:
                nk = N_COMMA;
                c->feats |= UINT64_C(1) << F_COMMA;
                break;
            case 2:
                nk = k == T_ASG ? N_ASG : N_CASG;
                c->feats |= k == T_ASG ? 0u : UINT64_C(1) << F_CASG;
                break;
            case 4:
                nk = N_LOR;
                c->feats |= UINT64_C(1) << F_LAND;
                break;
            case 5:
                nk = N_LAND;
                c->feats |= UINT64_C(1) << F_LAND;
                break;
            case 6:
            case 7:
            case 8:
                nk = N_BITOP;
                break;
            case 9:
            case 10:
                nk = N_CMP;
                break;
            case 11:
                nk = N_SHIFT;
                c->feats |= hr != 0u ? UINT64_C(1) << F_SHIFTV : 0u;
                break;
            case 12:
                nk = N_ADD;
                break;
            default:
                nk = k == T_STAR ? N_MUL : N_DIV;
                c->feats |= k == T_STAR ? 0u : UINT64_C(1) << F_DIV;
                break;
            }
            if (pr > 5u || pr == 2u)
            {
                c_leafops[(hl == 0u ? 2u : 0u) + (hr == 0u ? 1u : 0u)] += 1u;
            }
            h = node(nk, umax(hl, hr) + 1u);
        }
    }
    return h;
}

static void full_expr(Ctx* c)
{
    const uint32_t s = c->p;
    const uint32_t h = parse_expr(c, 1u);
    c_maxh_expr[h > 32u ? 32u : h] += 1u;
    c_tokens_in_expr += c->p - s;
}

static void expect(Ctx* c, uint8_t k, const char* why)
{
    if (kd(c, c->p) != k)
    {
        fail(c, why);
    }
    c->p += 1u;
}

static void parse_decl(Ctx* c)
{
    bool st = false;
    bool td = false;
    c_decls += 1u;
    c_stmt[8] += 1u;
    parse_specs(c, &st, &td);
    c->feats |= st ? UINT64_C(1) << F_DECL_STATIC : 0u;
    c->feats |= td ? UINT64_C(1) << F_DECL_TYPE : 0u;
    while (kd(c, c->p) != T_SEMI)
    {
        uint32_t stars = 0u;
        bool arr = false;
        bool fn = false;
        const uint32_t name = parse_declarator(c, &stars, &arr, &fn);
        if (name == 0u)
        {
            fail(c, "declarator name");
        }
        const uint32_t id = c->t[name - 1u].data;
        if (l_kind[id] != 0u)
        {
            c->feats |= UINT64_C(1) << F_DUPLOCAL;
        }
        else
        {
            l_list[l_count++] = id;
        }
        l_kind[id] = td ? 2u : 1u;
        op(O_DECL);
        c->feats |= arr ? UINT64_C(1) << F_DECL_ARRAY : 0u;
        c->feats |= fn ? UINT64_C(1) << F_DECL_FNPTR : 0u;
        c_decl_shape[(stars > 2u ? 2u : stars) + (arr ? 3u : 0u)] += 1u;
        if (kd(c, c->p) == T_ASG)
        {
            c->p += 1u;
            c->feats |= UINT64_C(1) << F_DECL_INIT;
            if (kd(c, c->p) == T_LB)
            {
                c->feats |= UINT64_C(1) << F_DECL_LIST_INIT;
                parse_init_list(c);
            }
            else
            {
                const uint32_t h = parse_expr(c, 2u);
                op(O_BIN);
                c_maxh_expr[h > 32u ? 32u : h] += 1u;
            }
        }
        if (kd(c, c->p) == T_COMMA)
        {
            c->p += 1u;
        }
        else if (kd(c, c->p) != T_SEMI)
        {
            fail(c, "decl sep");
        }
    }
    c->p += 1u;
}

static void parse_stmt(Ctx* c)
{
    const uint8_t k = kd(c, c->p);
    if (k == T_LB)
    {
        parse_block(c);
    }
    else if (k == T_SEMI)
    {
        c->p += 1u;
        c_stmt[0] += 1u;
    }
    else if (k == K_IF)
    {
        c->p += 1u;
        c->feats |= UINT64_C(1) << F_IF;
        c_stmt[1] += 1u;
        expect(c, T_LP, "if (");
        full_expr(c);
        expect(c, T_RP, "if )");
        op(O_IF);
        parse_stmt(c);
        if (kd(c, c->p) == K_ELSE)
        {
            c->p += 1u;
            c_stmt[2] += 1u;
            op(O_ELSE);
            parse_stmt(c);
        }
        op(O_CLOSE);
    }
    else if (k == K_WHILE)
    {
        c->p += 1u;
        c->feats |= UINT64_C(1) << F_WHILE;
        c_stmt[3] += 1u;
        op(O_WHILE);
        expect(c, T_LP, "while (");
        full_expr(c);
        expect(c, T_RP, "while )");
        op(O_WCOND);
        parse_stmt(c);
        op(O_CLOSE);
    }
    else if (k == K_DO)
    {
        c->p += 1u;
        c->feats |= UINT64_C(1) << F_DO;
        c_stmt[4] += 1u;
        op(O_DO);
        parse_stmt(c);
        expect(c, K_WHILE, "do while");
        expect(c, T_LP, "do (");
        full_expr(c);
        expect(c, T_RP, "do )");
        op(O_DOCOND);
        expect(c, T_SEMI, "do ;");
    }
    else if (k == K_FOR)
    {
        c->p += 1u;
        c->feats |= UINT64_C(1) << F_FOR;
        c_stmt[5] += 1u;
        expect(c, T_LP, "for (");
        if (starts_type(c, c->p))
        {
            parse_decl(c);
        }
        else
        {
            if (kd(c, c->p) != T_SEMI)
            {
                full_expr(c);
            }
            expect(c, T_SEMI, "for ;");
        }
        op(O_FOR1);
        if (kd(c, c->p) != T_SEMI)
        {
            full_expr(c);
        }
        expect(c, T_SEMI, "for ;;");
        op(O_FOR2);
        if (kd(c, c->p) != T_RP)
        {
            full_expr(c);
        }
        expect(c, T_RP, "for )");
        op(O_FOR3);
        parse_stmt(c);
        op(O_CLOSE);
    }
    else if (k == K_SWITCH)
    {
        c->p += 1u;
        c->feats |= UINT64_C(1) << F_SWITCH;
        c_stmt[6] += 1u;
        expect(c, T_LP, "switch (");
        full_expr(c);
        expect(c, T_RP, "switch )");
        op(O_SWITCH);
        parse_stmt(c);
        op(O_CLOSE);
    }
    else if (k == K_CASE)
    {
        c->p += 1u;
        (void)parse_expr(c, 2u);
        expect(c, T_COLON, "case :");
        op(O_CASE);
        c_stmt[7] += 1u;
        parse_stmt(c);
    }
    else if (k == K_DEFAULT)
    {
        c->p += 1u;
        expect(c, T_COLON, "default :");
        op(O_CASE);
        c_stmt[7] += 1u;
        parse_stmt(c);
    }
    else if (k == K_BREAK || k == K_CONTINUE)
    {
        c->p += 1u;
        c->feats |= UINT64_C(1) << F_BREAK;
        c_stmt[9] += 1u;
        op(O_BREAK);
        expect(c, T_SEMI, "break ;");
    }
    else if (k == K_RETURN)
    {
        c->p += 1u;
        c->feats |= UINT64_C(1) << F_RETURN;
        c_stmt[10] += 1u;
        if (kd(c, c->p) != T_SEMI)
        {
            full_expr(c);
        }
        expect(c, T_SEMI, "return ;");
        op(O_RETURN);
    }
    else if (k == K_GOTO)
    {
        c->feats |= UINT64_C(1) << F_GOTO;
        c_stmt[11] += 1u;
        op(O_GOTO);
        c->p += 1u;
        if (kd(c, c->p) == T_STAR)
        {
            c->p += 1u;
            full_expr(c);
        }
        else
        {
            c->p += 1u;
        }
        expect(c, T_SEMI, "goto ;");
    }
    else if (k == K_ASM)
    {
        c->feats |= UINT64_C(1) << F_ASM;
        while (kd(c, c->p) != T_SEMI && c->p < c->n)
        {
            c->p += 1u;
        }
        c->p += 1u;
    }
    else if (k == K_SASSERT)
    {
        c->p += 1u;
        skip_balanced(c, T_LP, T_RP);
        expect(c, T_SEMI, "static_assert ;");
    }
    else if (k == T_IDENT && kd(c, c->p + 1u) == T_COLON)
    {
        c->p += 2u;
        c_stmt[12] += 1u;
        op(O_LABEL);
        c->feats |= UINT64_C(1) << F_GOTO;
        skip_attrs(c);
        if (kd(c, c->p) != T_RB)
        {
            parse_stmt(c);
        }
    }
    else if (starts_type(c, c->p) && !(k == K_EXT && kd(c, c->p + 1u) == T_LP) && !(k == K_ATTR && kd(c, c->p) == T_SEMI))
    {
        parse_decl(c);
    }
    else
    {
        c_stmt[13] += 1u;
        full_expr(c);
        expect(c, T_SEMI, "expr ;");
    }
}

static void parse_block(Ctx* c)
{
    expect(c, T_LB, "block");
    while (kd(c, c->p) != T_RB)
    {
        if (c->p >= c->n)
        {
            fail(c, "block end");
        }
        parse_stmt(c);
    }
    c->p += 1u;
}

int main(int argc, char** argv)
{
    if (argc < 2)
    {
        return 2;
    }
    const Rec r = rec_load(argv[1]);
    const uint32_t nid = r.h->n_idents + 1024u;
    g_kind = calloc(nid, 1u);
    g_ty = calloc(nid, 4u);
    l_kind = calloc(nid, 1u);
    l_list = calloc(nid, 4u);
    uint64_t feat_toks[F_COUNT] = {0};
    uint64_t feat_fns[F_COUNT] = {0};
    uint64_t total_toks = 0u;
    uint64_t fails = 0u;
    uint64_t fail_toks = 0u;
    uint64_t* const fn_feats = calloc(r.h->n_funcs, 8u);
    uint64_t kind_hist[256] = {0};
    uint32_t sym = 0u;
    uint32_t cur = UINT32_MAX;
    uint32_t sym_begin = 0u;
    for (uint32_t f = 0u; f < r.h->n_funcs; f += 1u)
    {
        const RecFunc* const fn = rec_func(&r, f);
        if (fn->unit_id != cur)
        {
            for (uint32_t s = sym_begin; s < sym; s += 1u)
            {
                g_kind[r.syms[s].ident_id] = 0u;
            }
            cur = fn->unit_id;
            while (sym < r.h->n_syms && r.syms[sym].unit_id < cur)
            {
                sym += 1u;
            }
            sym_begin = sym;
            while (sym < r.h->n_syms && r.syms[sym].unit_id == cur)
            {
                g_kind[r.syms[sym].ident_id] = r.syms[sym].kind;
                g_ty[r.syms[sym].ident_id] = r.syms[sym].ty;
                sym += 1u;
            }
        }
        for (uint32_t i = 0u; i < l_count; i += 1u)
        {
            l_kind[l_list[i]] = 0u;
        }
        l_count = 0u;
        for (uint32_t a = 0u; a < fn->nparams; a += 1u)
        {
            const uint32_t id = fn->p[a];
            if (id != 0u && l_kind[id] == 0u)
            {
                l_kind[id] = 1u;
                l_list[l_count++] = id;
            }
        }
        Ctx c = {0};
        c.t = r.toks + fn->tok_start;
        c.n = fn->tok_count;
        total_toks += c.n;
        for (uint32_t i = 0u; i < c.n; i += 1u)
        {
            kind_hist[c.t[i].kind] += 1u;
        }
        c.feats |= (fn->flags & 1u) != 0u ? UINT64_C(1) << F_VARIADIC : 0u;
        c.feats |= (fn->flags & 2u) != 0u ? UINT64_C(1) << F_SRET : 0u;
        if (setjmp(c.fail) == 0)
        {
            while (c.p < c.n)
            {
                if (kd(&c, c.p) == T_RB)
                {
                    fail(&c, "stray }");
                }
                parse_stmt(&c);
            }
        }
        else
        {
            fails += 1u;
            fail_toks += c.n;
            c.feats |= UINT64_C(1) << F_PARSEFAIL;
            if (c_fail_why < 12u)
            {
                c_fail_why += 1u;
                printf("parse fail: fn %u (%u toks) at %u: %s; kinds", f, c.n, c.p, c.why);
                for (uint32_t q = c.p >= 6u ? c.p - 6u : 0u; q < c.p + 6u && q < c.n; q += 1u)
                {
                    printf(" %s%u", q == c.p ? "*" : "", c.t[q].kind);
                }
                printf("\n");
            }
        }
        op(O_END);
        fn_feats[f] = c.feats;
        for (uint32_t i = 0u; i < F_COUNT; i += 1u)
        {
            if ((c.feats >> i & 1u) != 0u)
            {
                feat_toks[i] += c.n;
                feat_fns[i] += 1u;
            }
        }
    }
    if (argc > 2)
    {
        FILE* const o = fopen(argv[2], "wb");
        fwrite(g_ops, 1u, g_nops, o);
        fclose(o);
        static const char* const on[O_COUNT] = {"END", "BIN", "CASG", "SCPUSH", "SCRED", "QPUSH", "CPUSH", "TRED", "NEG", "LNOT", "DEREF", "ADDR", "CAST", "INCDEC", "MEMBER", "INDEX", "ARG", "CALL", "GLOBAL", "STR", "FLT", "SIZEOF", "DIV", "SHIFT", "IF", "ELSE", "CLOSE", "WHILE", "WCOND", "FOR1", "FOR2", "FOR3", "DO", "DOCOND", "SWITCH", "CASE", "BREAK", "RETURN", "GOTO", "LABEL", "DECL", "RARE", "INDEXO"};
        printf("executor ops %u = %.3f per token:", g_nops, (double)g_nops / (double)total_toks);
        for (uint32_t i = 0u; i < O_COUNT; i += 1u)
        {
            printf(" %s %lu", on[i], c_ops[i]);
        }
        printf("\n");
    }
    printf("functions %u tokens %lu parse-fail functions %lu tokens %lu\n", r.h->n_funcs, total_toks, fails, fail_toks);
    printf("-- token kinds (per 1000 tokens)\n");
    for (uint32_t k = 0u; k < 160u; k += 1u)
    {
        if (kind_hist[k] * 2000u >= total_toks)
        {
            printf(" %u:%.1f", k, 1000.0 * (double)kind_hist[k] / (double)total_toks);
        }
    }
    printf("\n-- nodes: total and per 1000 tokens; heights 0..8, 9-16, 17+\n");
    uint64_t nodes = 0u;
    for (uint32_t k = 1u; k < N_KINDS; k += 1u)
    {
        nodes += c_node[k];
    }
    printf("nodes %lu = %.3f per token\n", nodes, (double)nodes / (double)total_toks);
    for (uint32_t k = 1u; k < N_KINDS; k += 1u)
    {
        if (c_node[k] != 0u)
        {
            printf("  %-9s %8lu %6.1f |", node_names[k], c_node[k], 1000.0 * (double)c_node[k] / (double)total_toks);
            uint64_t hi = 0u;
            uint64_t vhi = 0u;
            for (uint32_t h = 0u; h <= 32u; h += 1u)
            {
                c_hsum[h] += c_height[k][h];
                if (h <= 8u)
                {
                    printf(" %lu", c_height[k][h]);
                }
                else if (h <= 16u)
                {
                    hi += c_height[k][h];
                }
                else
                {
                    vhi += c_height[k][h];
                }
            }
            printf(" | %lu %lu\n", hi, vhi);
        }
    }
    printf("heights:");
    for (uint32_t h = 0u; h <= 32u; h += 1u)
    {
        printf(" %lu", c_hsum[h]);
    }
    printf("\nmax height of full expressions:");
    for (uint32_t h = 0u; h <= 32u; h += 1u)
    {
        printf(" %lu", c_maxh_expr[h]);
    }
    printf("\nextents <=2,4,8,16,32,48,64,96,128,256,1024,more: all");
    for (uint32_t b = 0u; b < 12u; b += 1u)
    {
        printf(" %lu", c_ext[b]);
    }
    static const char* const ext_names[4] = {"prefix", "cast", "binary", "group"};
    for (uint32_t k = 0u; k < 4u; k += 1u)
    {
        printf("\n   %s", ext_names[k]);
        for (uint32_t b = 0u; b < 12u; b += 1u)
        {
            printf(" %lu", c_ext_kind[k][b]);
        }
    }
    printf("\nbinary/assign operands: neither leaf %lu, right leaf %lu, left leaf %lu, both %lu\n", c_leafops[0], c_leafops[1], c_leafops[2], c_leafops[3]);
    printf("call args 0..8+:");
    for (uint32_t i = 0u; i < 9u; i += 1u)
    {
        printf(" %lu", c_args[i]);
    }
    printf("; non-leaf args 0..5+:");
    for (uint32_t i = 0u; i < 6u; i += 1u)
    {
        printf(" %lu", c_nonleaf_args[i]);
    }
    printf("\nroles: ident leaves %lu, member names %lu, group parens %lu, cast tokens %lu; tokens in full exprs %lu\n", c_tok_role[0], c_tok_role[1], c_tok_role[2], c_tok_role[3], c_tokens_in_expr);
    printf("statements: empty %lu if %lu else %lu while %lu do %lu for %lu switch %lu case %lu decl %lu break/cont %lu return %lu goto %lu label %lu expr %lu\n", c_stmt[0], c_stmt[1], c_stmt[2], c_stmt[3], c_stmt[4], c_stmt[5], c_stmt[6], c_stmt[7], c_stmt[8], c_stmt[9], c_stmt[10], c_stmt[11], c_stmt[12], c_stmt[13]);
    printf("declarators: T x %lu, T *x %lu, T **x %lu, T x[] %lu, T *x[] %lu, T **x[] %lu\n", c_decl_shape[0], c_decl_shape[1], c_decl_shape[2], c_decl_shape[3], c_decl_shape[4], c_decl_shape[5]);
    printf("-- features: functions, share of tokens in functions that use it\n");
    for (uint32_t i = 0u; i < F_COUNT; i += 1u)
    {
        printf("  %-14s %6lu %5.1f%%\n", feat_names[i], feat_fns[i], 100.0 * (double)feat_toks[i] / (double)total_toks);
    }
    // Greedy order: start from everything supported and report the cost of dropping one feature alone.
    printf("-- tokens lost if only this feature is unsupported\n");
    for (uint32_t i = 0u; i < F_COUNT; i += 1u)
    {
        uint64_t only = 0u;
        for (uint32_t f = 0u; f < r.h->n_funcs; f += 1u)
        {
            only += fn_feats[f] == (UINT64_C(1) << i) ? 0u : (fn_feats[f] >> i & 1u) != 0u ? rec_func(&r, f)->tok_count : 0u;
        }
        (void)only;
    }
    const uint64_t rare = (UINT64_C(1) << F_STMTEXPR) | (UINT64_C(1) << F_GENERIC) | (UINT64_C(1) << F_ASM) | (UINT64_C(1) << F_PARSEFAIL) | (UINT64_C(1) << F_DECL_TYPE) | (UINT64_C(1) << F_VARIADIC) | (UINT64_C(1) << F_SRET);
    const uint64_t mid = rare | (UINT64_C(1) << F_BUILTIN) | (UINT64_C(1) << F_COMPLIT) | (UINT64_C(1) << F_DECL_LIST_INIT) | (UINT64_C(1) << F_DECL_STATIC) | (UINT64_C(1) << F_DECL_FNPTR) | (UINT64_C(1) << F_FLOAT) | (UINT64_C(1) << F_CALL_MANY);
    const uint64_t more = mid | (UINT64_C(1) << F_SWITCH) | (UINT64_C(1) << F_GOTO) | (UINT64_C(1) << F_DECL_ARRAY) | (UINT64_C(1) << F_DUPLOCAL);
    const uint64_t sets[3] = {rare, mid, more};
    static const char* const set_names[3] = {"without rare", "without rare+builtin/complit/list-init/static/fnptr/float/call>6", "also without switch/goto/array/duplocal"};
    for (uint32_t s = 0u; s < 3u; s += 1u)
    {
        uint64_t ok = 0u;
        uint64_t okf = 0u;
        for (uint32_t f = 0u; f < r.h->n_funcs; f += 1u)
        {
            ok += (fn_feats[f] & sets[s]) == 0u ? rec_func(&r, f)->tok_count : 0u;
            okf += (fn_feats[f] & sets[s]) == 0u;
        }
        printf("coverage %s: %.1f%% of tokens, %lu functions\n", set_names[s], 100.0 * (double)ok / (double)total_toks, okf);
    }
    return 0;
}
