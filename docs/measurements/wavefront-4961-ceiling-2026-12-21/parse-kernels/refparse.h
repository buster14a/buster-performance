// Scalar recursive-descent reference for the data-parallel parse: emits (class, token) in postfix order.
#include "wfr.h"
#include <setjmp.h>

typedef struct RefNode
{
    uint32_t tok;
    uint8_t cls;
} RefNode;

typedef struct Ref
{
    const uint8_t* k;
    const uint32_t* d;
    uint32_t n;
    uint32_t p;
    const uint64_t* binds;
    uint8_t* ltd; // local typedef names
    RefNode* out;
    uint32_t count;
    bool rare; // a construct the parse hands over
    jmp_buf fail;
    const char* why;
} Ref;

static void ref_fail(Ref* c, const char* why)
{
    c->why = why;
    longjmp(c->fail, 1);
}

static uint8_t rk(const Ref* c, uint32_t p)
{
    return p < c->n ? c->k[p] : 0u;
}

static void remit(Ref* c, uint32_t cls, uint32_t tok)
{
    c->out[c->count++] = (RefNode){ .tok = tok, .cls = (uint8_t)cls };
}

static bool ref_type_kw(uint8_t k)
{
    return (k >= 64u && k <= 81u) || (k >= 95u && k <= 99u) || (k >= 106u && k <= 111u);
}

static bool ref_typedef(const Ref* c, uint32_t p)
{
    return rk(c, p) == T_IDENT && ((c->binds[c->d[p]] & 0x8fu) == 7u);
}

static bool ref_type_start(const Ref* c, uint32_t p)
{
    const uint8_t k = rk(c, p);
    return ref_type_kw(k) || k == K_ATTR || k == K_EXT || ref_typedef(c, p);
}

static void ref_expect(Ref* c, uint8_t k, const char* why)
{
    if (rk(c, c->p) != k)
    {
        ref_fail(c, why);
    }
    c->p += 1u;
}

static void ref_balanced(Ref* c, uint8_t open, uint8_t close)
{
    uint32_t d = 0u;
    do
    {
        if (c->p >= c->n)
        {
            ref_fail(c, "unbalanced");
        }
        const uint8_t k = rk(c, c->p);
        d += k == open;
        d -= k == close;
        c->p += 1u;
    } while (d != 0u);
}

static void ref_attrs(Ref* c)
{
    while (rk(c, c->p) == K_ATTR || rk(c, c->p) == K_EXT || (rk(c, c->p) == K_ASM && rk(c, c->p + 1u) == T_LP))
    {
        const uint8_t k = rk(c, c->p);
        c->rare = true;
        c->p += 1u;
        if (k != K_EXT)
        {
            ref_balanced(c, T_LP, T_RP);
        }
    }
}

static void ref_specs(Ref* c)
{
    bool seen = false;
    for (;;)
    {
        ref_attrs(c);
        const uint8_t k = rk(c, c->p);
        if (k == K_STRUCT || k == K_UNION || k == K_ENUM)
        {
            c->p += 1u;
            ref_attrs(c);
            c->p += rk(c, c->p) == T_IDENT;
            if (rk(c, c->p) == T_LB)
            {
                c->rare = true;
                ref_balanced(c, T_LB, T_RB);
            }
            seen = true;
        }
        else if (k == K_TYPEOF || k == K_ALIGNAS)
        {
            c->rare = true;
            c->p += 1u;
            ref_balanced(c, T_LP, T_RP);
            seen = seen || k == K_TYPEOF;
        }
        else if (ref_type_kw(k))
        {
            c->rare = c->rare || k == K_TYPEDEF;
            seen = seen || !(k == K_STATIC || k == K_EXTERN || k == K_TYPEDEF || k == K_CONST || k == K_VOLATILE || k == K_INLINE || k == K_RESTRICT || k == K_REGISTER || k == K_NORETURN || k == K_TLS);
            c->p += 1u;
        }
        else if (k == T_IDENT && !seen && ref_typedef(c, c->p))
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

static uint32_t ref_declarator(Ref* c, bool* arr)
{
    uint32_t name = UINT32_MAX;
    while (rk(c, c->p) == T_STAR || rk(c, c->p) == K_CONST || rk(c, c->p) == K_VOLATILE || rk(c, c->p) == K_RESTRICT || rk(c, c->p) == K_ATTR || rk(c, c->p) == K_EXT)
    {
        if (rk(c, c->p) == K_ATTR || rk(c, c->p) == K_EXT)
        {
            ref_attrs(c);
        }
        else
        {
            c->p += 1u;
        }
    }
    if (rk(c, c->p) == T_IDENT)
    {
        name = c->p;
        c->p += 1u;
    }
    else if (rk(c, c->p) == T_LP && (rk(c, c->p + 1u) == T_STAR || rk(c, c->p + 1u) == T_LP))
    {
        c->rare = true;
        c->p += 1u;
        name = ref_declarator(c, arr);
        ref_expect(c, T_RP, "declarator )");
    }
    for (;;)
    {
        const uint8_t k = rk(c, c->p);
        if (k == T_LK)
        {
            *arr = true;
            ref_balanced(c, T_LK, T_RK);
        }
        else if (k == T_LP)
        {
            c->rare = true;
            ref_balanced(c, T_LP, T_RP);
        }
        else if (k == K_ATTR || k == K_ASM)
        {
            ref_attrs(c);
        }
        else
        {
            break;
        }
    }
    return name;
}

static void ref_type_name(Ref* c)
{
    bool arr = false;
    ref_specs(c);
    (void)ref_declarator(c, &arr);
}

static void ref_expr(Ref* c, uint32_t minp);
static void ref_stmt(Ref* c);
static void ref_block(Ref* c);

static void ref_postfix(Ref* c)
{
    for (;;)
    {
        const uint8_t k = rk(c, c->p);
        if (k == T_DOT || k == T_ARROW)
        {
            if (rk(c, c->p + 1u) != T_IDENT)
            {
                ref_fail(c, "member");
            }
            remit(c, k == T_DOT ? C_DOT : C_ARROW, c->p + 1u);
            c->p += 2u;
        }
        else if (k == T_LK)
        {
            c->p += 1u;
            ref_expr(c, 1u);
            remit(c, C_INDEX, c->p);
            ref_expect(c, T_RK, "index ]");
        }
        else if (k == T_LP)
        {
            c->p += 1u;
            while (rk(c, c->p) != T_RP)
            {
                ref_expr(c, 2u);
                if (rk(c, c->p) == T_COMMA)
                {
                    remit(c, C_ARG, c->p);
                    c->p += 1u;
                }
                else if (rk(c, c->p) != T_RP)
                {
                    ref_fail(c, "call )");
                }
            }
            remit(c, C_CALL, c->p);
            c->p += 1u;
        }
        else if (k == T_INC || k == T_DEC)
        {
            remit(c, k == T_INC ? C_PINC : C_PDEC, c->p);
            c->p += 1u;
        }
        else
        {
            break;
        }
    }
}

static void ref_primary(Ref* c)
{
    const uint8_t k = rk(c, c->p);
    if (k == T_IDENT)
    {
        if (ref_typedef(c, c->p))
        {
            ref_fail(c, "typedef value");
        }
        remit(c, C_ID, c->p);
        c->p += 1u;
    }
    else if (k == T_INT || k == T_CHAR)
    {
        remit(c, C_INT, c->p);
        c->p += 1u;
    }
    else if (k == T_INT64)
    {
        remit(c, C_I64, c->p);
        c->p += 1u;
    }
    else if (k == T_FLOAT)
    {
        remit(c, C_FLT, c->p);
        c->p += 1u;
    }
    else if (k == T_STR)
    {
        remit(c, C_STR, c->p);
        while (rk(c, c->p) == T_STR)
        {
            c->p += 1u;
        }
    }
    else if (k == T_LP && rk(c, c->p + 1u) != T_LB)
    {
        c->p += 1u;
        ref_expr(c, 1u);
        ref_expect(c, T_RP, "group )");
    }
    else
    {
        ref_fail(c, "primary");
    }
    ref_postfix(c);
}

static void ref_unary(Ref* c)
{
    const uint8_t k = rk(c, c->p);
    const uint32_t at = c->p;
    if (k == T_MINUS || k == T_PLUS || k == T_NOT || k == T_TILDE || k == T_STAR || k == T_AMP || k == T_INC || k == T_DEC)
    {
        c->p += 1u;
        ref_unary(c);
        remit(c, k == T_MINUS ? C_NEG : k == T_PLUS ? C_UPLUS : k == T_NOT ? C_LNOT : k == T_TILDE ? C_BNOT : k == T_STAR ? C_DEREF : k == T_AMP ? C_ADDR : k == T_INC ? C_PREINC : C_PREDEC, at);
    }
    else if (k == K_SIZEOF)
    {
        c->p += 1u;
        if (rk(c, c->p) == T_LP && ref_type_start(c, c->p + 1u))
        {
            c->p += 1u;
            ref_type_name(c);
            remit(c, C_SIZET, c->p);
            ref_expect(c, T_RP, "sizeof )");
        }
        else
        {
            ref_unary(c);
            remit(c, C_SIZEOF, at);
        }
    }
    else if (k == T_LP && ref_type_start(c, c->p + 1u))
    {
        c->p += 1u;
        ref_type_name(c);
        const uint32_t close = c->p;
        ref_expect(c, T_RP, "cast )");
        if (rk(c, c->p) == T_LB)
        {
            ref_fail(c, "compound literal");
        }
        ref_unary(c);
        remit(c, C_CAST, close);
    }
    else
    {
        ref_primary(c);
    }
}

static uint32_t ref_prec(uint8_t k)
{
    uint32_t r = 0u;
    if (k == T_COMMA)
    {
        r = 1u;
    }
    else if (k >= T_ASG && k <= T_SHRA)
    {
        r = 2u;
    }
    else if (k == T_QUEST)
    {
        r = 3u;
    }
    else if (k >= T_LOR && k <= T_PCT)
    {
        static const uint8_t t[18] = {4, 5, 6, 7, 8, 9, 9, 10, 10, 10, 10, 11, 11, 12, 12, 13, 13, 13};
        r = t[k - T_LOR];
    }
    return r;
}

static void ref_expr(Ref* c, uint32_t minp)
{
    ref_unary(c);
    for (;;)
    {
        const uint8_t k = rk(c, c->p);
        const uint32_t pr = ref_prec(k);
        const uint32_t at = c->p;
        if (pr == 0u || pr < minp)
        {
            break;
        }
        c->p += 1u;
        if (k == T_QUEST)
        {
            remit(c, C_QPUSH, at);
            if (rk(c, c->p) == T_COLON)
            {
                ref_fail(c, "elvis");
            }
            ref_expr(c, 1u);
            const uint32_t colon = c->p;
            remit(c, C_CPUSH, colon);
            ref_expect(c, T_COLON, "?:");
            ref_expr(c, 3u);
            remit(c, C_TRED, colon);
        }
        else
        {
            if (k == T_LAND || k == T_LOR)
            {
                remit(c, k == T_LAND ? C_ANDPUSH : C_ORPUSH, at);
            }
            const bool right = pr == 2u || pr == 4u || pr == 5u;
            ref_expr(c, right ? pr : pr + 1u);
            if (k != T_COMMA)
            {
                remit(c, k == T_ASG ? C_ASG : k <= T_SHRA ? C_CASG : k == T_LOR ? C_ORRED : k == T_LAND ? C_ANDRED : k <= T_AMP ? C_ALU : k <= T_GE ? C_CMP : k <= T_SHR ? C_SHIFT : k <= T_STAR ? C_ALU : C_DIV, at);
            }
        }
    }
}

static void ref_decl(Ref* c)
{
    ref_specs(c);
    while (rk(c, c->p) != T_SEMI)
    {
        bool arr = false;
        const uint32_t name = ref_declarator(c, &arr);
        if (name == UINT32_MAX)
        {
            ref_fail(c, "declarator");
        }
        if (rk(c, c->p) == T_ASG)
        {
            const uint32_t eq = c->p;
            c->p += 1u;
            if (rk(c, c->p) == T_LB)
            {
                ref_fail(c, "init list");
            }
            if (!arr)
            {
                remit(c, C_DNAME, name);
            }
            ref_expr(c, 2u);
            remit(c, C_INIT, eq);
        }
        if (rk(c, c->p) == T_COMMA)
        {
            c->p += 1u;
        }
        else if (rk(c, c->p) != T_SEMI)
        {
            ref_fail(c, "decl ;");
        }
    }
    c->p += 1u;
}

static void ref_stmt(Ref* c)
{
    const uint8_t k = rk(c, c->p);
    const uint32_t at = c->p;
    if (k == T_LB)
    {
        ref_block(c);
    }
    else if (k == T_SEMI)
    {
        c->p += 1u;
    }
    else if (k == K_IF || k == K_WHILE || k == K_SWITCH)
    {
        c->p += 1u;
        ref_expect(c, T_LP, "ctl (");
        ref_expr(c, 1u);
        remit(c, C_COND, c->p);
        ref_expect(c, T_RP, "ctl )");
        ref_stmt(c);
        if (k == K_IF && rk(c, c->p) == K_ELSE)
        {
            c->p += 1u;
            ref_stmt(c);
        }
    }
    else if (k == K_DO)
    {
        c->p += 1u;
        ref_stmt(c);
        ref_expect(c, K_WHILE, "do while");
        ref_expect(c, T_LP, "do (");
        ref_expr(c, 1u);
        remit(c, C_COND, c->p);
        ref_expect(c, T_RP, "do )");
        ref_expect(c, T_SEMI, "do ;");
    }
    else if (k == K_FOR)
    {
        c->p += 1u;
        ref_expect(c, T_LP, "for (");
        if (ref_type_start(c, c->p))
        {
            ref_decl(c);
        }
        else
        {
            if (rk(c, c->p) != T_SEMI)
            {
                ref_expr(c, 1u);
            }
            ref_expect(c, T_SEMI, "for ;");
        }
        if (rk(c, c->p) != T_SEMI)
        {
            ref_expr(c, 1u);
        }
        ref_expect(c, T_SEMI, "for ;;");
        if (rk(c, c->p) != T_RP)
        {
            ref_expr(c, 1u);
        }
        remit(c, C_COND, c->p);
        ref_expect(c, T_RP, "for )");
        ref_stmt(c);
    }
    else if (k == K_CASE)
    {
        c->p += 1u;
        ref_expr(c, 2u);
        ref_expect(c, T_COLON, "case :");
        ref_stmt(c);
    }
    else if (k == K_DEFAULT)
    {
        c->p += 1u;
        ref_expect(c, T_COLON, "default :");
        ref_stmt(c);
    }
    else if (k == K_BREAK || k == K_CONTINUE)
    {
        c->p += 1u;
        ref_expect(c, T_SEMI, "break ;");
    }
    else if (k == K_RETURN)
    {
        c->p += 1u;
        if (rk(c, c->p) != T_SEMI)
        {
            ref_expr(c, 1u);
            remit(c, C_RETURN, at);
        }
        ref_expect(c, T_SEMI, "return ;");
    }
    else if (k == K_GOTO)
    {
        if (rk(c, c->p + 1u) != T_IDENT)
        {
            ref_fail(c, "computed goto");
        }
        c->p += 2u;
        ref_expect(c, T_SEMI, "goto ;");
    }
    else if (k == T_IDENT && rk(c, c->p + 1u) == T_COLON)
    {
        c->p += 2u;
        if (rk(c, c->p) != T_RB)
        {
            ref_stmt(c);
        }
    }
    else if (ref_type_start(c, c->p))
    {
        ref_decl(c);
    }
    else
    {
        ref_expr(c, 1u);
        ref_expect(c, T_SEMI, "expr ;");
    }
}

static void ref_block(Ref* c)
{
    ref_expect(c, T_LB, "{");
    while (rk(c, c->p) != T_RB)
    {
        if (c->p >= c->n)
        {
            ref_fail(c, "}");
        }
        ref_stmt(c);
    }
    c->p += 1u;
}
