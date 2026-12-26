// Prints a Jolt program as C of the same shape: names, statements and nesting stay.
// It is a back end on Jolt's own C front end (lex.c, parse.c, core.c of isthisben/jolt, MIT), so types and conversions
// are Jolt's, not a second reading of the language. parse.c is patched in one place: a cast that the programmer wrote
// has op == 1.
//
//   jt2c FILE.jt [--rank] > FILE.c
//
// The C needs -fwrapv -fno-strict-aliasing where the compiler optimizes. What Jolt defines and C doesn't (a division by
// zero, a shift by the width or more) isn't spelled out: run the result under UBSan to see that it doesn't happen.
// Arrays are copied by index or memcpy only; a program that uses one by value is refused.
#include "jolt.h"
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>

static Context* C;
static int depth;

// --rank: Jolt's choice of registers for buster's -O0, without a change to buster. -O0 gives its five registers to a
// function's scalar locals in the order of their declarations. Here they are ranked by uses, each weighed by 8 for every
// loop around it (selfhost/jolt.jt, registers()), and a dead `&x` takes the ones that lose out of the running.
static bool rank;
typedef struct { Var* var; long weight; int start, end; bool chosen; } Local;
static Local locals[4096];
static int locals_count, clock_now;

typedef struct { const Var* var; char* name; } Name;
static Name* names;
static size_t names_count, names_cap;

static const char* const c_words[] = {
    "auto", "break", "case", "char", "const", "continue", "default", "do", "double", "else", "enum", "extern", "float", "for",
    "goto", "if", "inline", "int", "long", "register", "restrict", "return", "short", "signed", "sizeof", "static", "struct",
    "switch", "typedef", "union", "unsigned", "void", "volatile", "while", "bool", "str",
};

// Darwin's functions whose Linux namesakes take other structures or flags, and names C can't spell. port/darwin.c has them.
static const char* const darwin[] = {
    "open", "fstat", "stat", "lstat", "realpath", "__error", "clock_gettime_nsec_np", "CC_SHA256", "kqueue", "kevent",
    "fcntl", "signal", "_NSGetEnviron", "_NSGetExecutablePath", "posix_spawnattr_init", "posix_spawnattr_destroy",
    "posix_spawnattr_setsigdefault", "posix_spawnattr_setflags", "posix_spawn",
};

static void die(const char* text, uint32_t pos)
{
    uint32_t line = 1;
    for (uint32_t i = 0; i < pos; i += 1)
    {
        line += C->src[i] == '\n';
    }
    fprintf(stderr, "jt2c: line %u: %s\n", line, text);
    exit(1);
}

static char* keep(const char* text)
{
    size_t n = strlen(text) + 1;
    char* result = malloc(n);
    memcpy(result, text, n);
    return result;
}

static bool is_word(const char* name)
{
    bool result = false;
    for (size_t i = 0; i < sizeof c_words / sizeof *c_words; i += 1)
    {
        result |= strcmp(c_words[i], name) == 0;
    }
    return result;
}

static const char* var_name(const Var* var)
{
    const char* result = NULL;
    for (size_t i = names_count; i > 0 && !result; i -= 1)
    {
        if (names[i - 1].var == var)
        {
            result = names[i - 1].name;
        }
    }
    return result;
}

static bool mentions(const Expr* e, const char* name)
{
    bool result = false;
    if (e)
    {
        const char* own = e->var ? var_name(e->var) : NULL;
        result = (own && strcmp(own, name) == 0) || mentions(e->left, name) || mentions(e->right, name);
        for (const Expr* a = e->args; a && !result; a = a->next)
        {
            result = mentions(a, name);
        }
    }
    return result;
}

// C's scope of a local starts at its declarator, Jolt's behind the initializer: "let x = x + 1" gets another name.
static bool denied(const Var* var)
{
    bool result = false;
    for (int i = 0; rank && i < locals_count && !result; i += 1)
    {
        result = locals[i].var == var && !locals[i].chosen;
    }
    return result;
}

static const char* bind(const Var* var, const Expr* init)
{
    char text[256];
    snprintf(text, sizeof text, "%s%s%s", var->name, is_word(var->name) ? "_" : "", denied(var) ? "_m" : "");
    while (mentions(init, text))
    {
        strcat(text, "_");
    }
    if (names_count == names_cap)
    {
        names_cap = names_cap ? names_cap * 2 : 256;
        names = realloc(names, names_cap * sizeof *names);
    }
    names[names_count] = (Name){var, keep(text)};
    names_count += 1;
    return names[names_count - 1].name;
}

static void indent(void)
{
    for (int i = 0; i < depth; i += 1)
    {
        fputs("    ", stdout);
    }
}

// The type before a declarator. *stars* and brackets follow in declare().
static void base_type(const Type* t)
{
    while (t->kind == TY_ARRAY || (t->kind == TY_PTR && t->base))
    {
        t = t->base;
    }
    static const char* const text[] = {"void", "bool", "u8", "i32", "i64", "f64", "void*", "str"};
    fputs(t->kind == TY_STRUCT ? t->name : text[t->kind], stdout);
}

static void declare(const Type* t, const char* name)
{
    base_type(t);
    char stars[16] = "";
    const Type* it = t;
    if (it->kind == TY_ARRAY)
    {
        while (it->kind == TY_ARRAY)
        {
            it = it->base;
        }
    }
    while (it->kind == TY_PTR && it->base)
    {
        if (it->base->kind == TY_ARRAY)
        {
            die("a pointer to an array", 0);
        }
        strcat(stars, "*");
        it = it->base;
    }
    printf("%s%s%s", stars, *name ? " " : "", name);
    for (it = t; it->kind == TY_ARRAY; it = it->base)
    {
        printf("[%u]", it->count);
    }
}

static void string(const Expr* e)
{
    putchar('"');
    for (uint32_t i = 0; i < e->len; i += 1)
    {
        unsigned char ch = (unsigned char)e->str[i];
        if (ch == '\n')
        {
            fputs("\\n", stdout);
        }
        else if (ch == '"' || ch == '\\')
        {
            printf("\\%c", ch);
        }
        else if (ch < 32 || ch > 126)
        {
            printf("\\%03o", ch);
        }
        else
        {
            putchar(ch);
        }
    }
    putchar('"');
}

static bool is_int(const Type* t)
{
    return t->kind >= TY_U8 && t->kind <= TY_I64;
}

// C's precedence, 15 for a primary down to 3 for ||.
static int level(const Expr* e)
{
    int result = 15;
    if (e->kind == E_BINARY)
    {
        switch (e->op)
        {
            break; case TK_OR: result = 3;
            break; case TK_AND: result = 4;
            break; case '|': result = 5;
            break; case '^': result = 6;
            break; case '&': result = 7;
            break; case TK_EQ: case TK_NE: result = 8;
            break; case '<': case '>': case TK_LE: case TK_GE: result = 9;
            break; case TK_SHL: case TK_SHR: result = 10;
            break; case '+': case '-': result = 11;
            break; default: result = 12;
        }
    }
    else if (e->kind == E_UNARY || e->kind == E_CAST || e->kind == E_ADDR || e->kind == E_DEREF)
    {
        result = 14;
    }
    else if (e->kind == E_INT && e->ival < 0)
    {
        result = 14;
    }
    return result;
}

static void hide(const Var* var)
{
    if (denied(var))
    {
        printf(" if (0) { (void)&%s; }", var_name(var));
    }
}

static void expression(const Expr* e, bool wide);

static void operand(const Expr* e, int at_least, bool wide)
{
    // clang and gcc warn about these mixes, and people write the parentheses.
    bool paren = level(e) < at_least || (at_least > 3 && at_least < 8 && level(e) != at_least && level(e) < 13 && level(e) > 3 &&
                                         !(at_least == 4 && level(e) >= 8)) ||
                 (at_least == 10 && level(e) == 11);
    if (e->kind == E_CAST && !e->op)
    {
        paren = false; // expression() prints what is under an implicit conversion, with its own parentheses
        operand(e->left, at_least, wide);
        return;
    }
    if (paren)
    {
        putchar('(');
    }
    expression(e, wide);
    if (paren)
    {
        putchar(')');
    }
}

static const char* symbol(const Expr* e)
{
    static char one[2];
    const char* result = one;
    switch (e->op)
    {
        break; case TK_OR: result = "||";
        break; case TK_AND: result = "&&";
        break; case TK_EQ: result = "==";
        break; case TK_NE: result = "!=";
        break; case TK_LE: result = "<=";
        break; case TK_GE: result = ">=";
        break; case TK_SHL: result = "<<";
        break; case TK_SHR: result = ">>";
        break; default: one[0] = (char)e->op;
    }
    return result;
}

static const char* function_name(const Fn* f)
{
    static char text[4][256];
    static unsigned turn;
    char* result = text[turn++ & 3];
    const char* prefix = "";
    if (f->external)
    {
        for (size_t i = 0; i < sizeof darwin / sizeof *darwin; i += 1)
        {
            if (strcmp(darwin[i], f->name) == 0)
            {
                prefix = "darwin_";
            }
        }
    }
    else if (strcmp(f->name, "main") == 0)
    {
        prefix = "jolt_";
    }
    snprintf(result, 256, "%s%s%s", prefix, f->name, is_word(f->name) ? "_" : "");
    return result;
}

static void integer(const Expr* e, bool wide)
{
    const char* s = C->src + e->pos;
    if (e->type->kind == TY_BOOL)
    {
        printf("%d", (int)e->ival);
    }
    else if (e->type->kind == TY_PTR || e->type->kind == TY_STR)
    {
        putchar('0');
    }
    else if (*s == 's')
    {
        const char* open = strchr(s, '(');
        printf("(i64)sizeof(%.*s)", (int)(strchr(open, ')') - open - 1), open + 1);
    }
    else if (e->ival == INT64_MIN)
    {
        fputs("(-9223372036854775807L - 1)", stdout);
    }
    else if ((*s >= '0' && *s <= '9') || *s == '-')
    {
        // The literal as it is written. Jolt's literals are 64 bits wide where nothing else decides.
        const char* end = s + (*s == '-');
        while ((*end >= '0' && *end <= '9') || (*end >= 'a' && *end <= 'f') || (*end >= 'A' && *end <= 'F') || *end == 'x')
        {
            end += 1;
        }
        printf("%.*s%s", (int)(end - s), s, wide && e->type->kind == TY_I64 ? "L" : "");
    }
    else
    {
        printf("%lld%s", (long long)e->ival, wide && e->type->kind == TY_I64 ? "L" : "");
    }
}

static bool literal(const Expr* e)
{
    return e->kind == E_INT || (e->kind == E_CAST && !e->op && literal(e->left));
}

// The width C gives this expression, for u8 results that Jolt narrows.
static void binary(const Expr* e)
{
    const Expr* a = e->left;
    const Expr* b = e->right;
    int own = level(e);
    bool shift = e->op == TK_SHL || e->op == TK_SHR;
    bool logic = e->op == TK_AND || e->op == TK_OR;
    bool narrow = e->type->kind == TY_U8 && (e->op == '+' || e->op == '-' || e->op == '*' || e->op == TK_SHL);
    if (narrow)
    {
        fputs("(u8)(", stdout);
    }
    // A shift takes its left side's type, so a widened or literal one needs its width written.
    bool widen_a = is_int(a->type) && a->type->kind == TY_I64 && (shift || literal(b) || (b->kind == E_CAST && !b->op));
    if (widen_a && a->kind == E_CAST && !a->op)
    {
        fputs("(i64)", stdout);
        operand(a->left, 14, false);
    }
    else
    {
        operand(a, own, widen_a && literal(a));
    }
    printf(" %s ", symbol(e));
    operand(b, own + !logic, false);
    if (narrow)
    {
        putchar(')');
    }
}

static void call(const Expr* e)
{
    printf("%s(", function_name(e->fn));
    size_t i = 0;
    for (const Expr* a = e->args; a; a = a->next)
    {
        if (a->type->kind == TY_ARRAY)
        {
            die("an array passed by value", a->pos);
        }
        operand(a, 1, i >= e->fn->nparams);
        fputs(a->next ? ", " : "", stdout);
        i += 1;
    }
    putchar(')');
}

static void expression(const Expr* e, bool wide)
{
    switch (e->kind)
    {
        break; case E_INT: integer(e, wide);
        break; case E_FLOAT:
        {
            const char* s = C->src + e->pos;
            printf("%.*s", (int)strspn(s, "0123456789.eE+-"), s);
        }
        break; case E_STRING: string(e);
        break; case E_VAR: fputs(var_name(e->var), stdout);
        break; case E_CALL: call(e);
        break; case E_FN_ADDR: fputs(function_name(e->fn), stdout);
        break; case E_BINARY: binary(e);
        break; case E_UNARY:
        {
            bool narrow = e->type->kind == TY_U8;
            printf("%s%c", narrow ? "(u8)" : "", e->op);
            operand(e->left, 14, true);
        }
        break; case E_CAST:
        {
            if (e->op)
            {
                putchar('(');
                declare(e->type, "");
                putchar(')');
                operand(e->left, 14, false);
            }
            else
            {
                expression(e->left, wide);
            }
        }
        break; case E_FIELD:
        {
            if (e->left->kind == E_DEREF)
            {
                operand(e->left->left, 15, false);
                printf("->%s", e->field->name);
            }
            else
            {
                operand(e->left, 15, false);
                printf(".%s", e->field->name);
            }
        }
        break; case E_INDEX:
        {
            operand(e->left, 15, false);
            putchar('[');
            operand(e->right, 1, false);
            putchar(']');
        }
        break; case E_ADDR:
        {
            putchar('&');
            operand(e->left, 14, false);
        }
        break; case E_DEREF:
        {
            putchar('*');
            operand(e->left, 14, false);
        }
        break; case E_STRUCT:
        {
            printf("(%s){", e->type->name);
            for (const Expr* a = e->args; a; a = a->next)
            {
                operand(a, 1, false);
                fputs(a->next ? ", " : "", stdout);
            }
            putchar('}');
        }
    }
}

static void statement(const Stmt* s);

static const Var* hidden_first;
static size_t hidden_params;

static void body(const Stmt* s)
{
    fputs("{", stdout);
    for (const Var* v = hidden_first; hidden_params; v = v->next, hidden_params -= 1)
    {
        hide(v);
    }
    putchar('\n');
    depth += 1;
    for (const Stmt* it = s->body; it; it = it->next)
    {
        statement(it);
    }
    depth -= 1;
    indent();
    putchar('}');
}

static void local(const Var* var, const Expr* init)
{
    if (init && var->type->kind == TY_ARRAY)
    {
        die("an array copied by value", var->pos);
    }
    const char* name = bind(var, init);
    declare(var->type, name);
    if (init)
    {
        fputs(" = ", stdout);
        operand(init, 1, false);
    }
    else
    {
        fputs(var->type->kind == TY_ARRAY || var->type->kind == TY_STRUCT ? " = {0}" : " = 0", stdout);
    }
}

static void loop(const Stmt* s)
{
    const Var* i = s->init->var;
    const Var* end = s->init->next->var;
    const Expr* hi = s->init->next->expr;
    fputs("for (", stdout);
    local(i, s->init->expr);
    // Jolt reads the upper bound once. A literal or a name that can't change needs no copy.
    const Expr* bare = hi;
    while (bare->kind == E_CAST && !bare->op)
    {
        bare = bare->left;
    }
    bool stable = bare->kind == E_INT || (bare->kind == E_VAR && !bare->var->mut);
    if (stable)
    {
        printf("; %s < ", var_name(i));
        operand(hi, 10, false);
    }
    else
    {
        Var* copy = (Var*)end;
        copy->name = "end";
        const char* name = bind(copy, hi);
        printf(", %s = ", name);
        operand(hi, 1, false);
        printf("; %s < %s", var_name(i), name);
    }
    printf("; %s += 1) ", var_name(i));
    if (rank && denied(i))
    {
        hidden_first = i;
        hidden_params = 1;
    }
    body(s->body);
    putchar('\n');
}

static void branch(const Stmt* s)
{
    fputs("if (", stdout);
    operand(s->expr, 1, false);
    fputs(") ", stdout);
    body(s->body);
    if (s->other)
    {
        fputs(" else ", stdout);
        if (s->other->kind == S_IF)
        {
            branch(s->other);
        }
        else
        {
            body(s->other);
        }
    }
}

static void statement(const Stmt* s)
{
    indent();
    switch (s->kind)
    {
        break; case S_BLOCK: body(s); putchar('\n');
        break; case S_LET: local(s->var, s->expr); putchar(';'); hide(s->var); putchar('\n');
        break; case S_ASSIGN:
        {
            if (s->lhs->type->kind == TY_ARRAY)
            {
                die("an array copied by value", s->pos);
            }
            operand(s->lhs, 14, false);
            Expr op = {.op = s->op};
            printf(" %s= ", s->op == '=' ? "" : symbol(&op));
            operand(s->expr, 1, false);
            puts(";");
        }
        break; case S_EXPR: operand(s->expr, 1, false); puts(";");
        break; case S_RETURN:
        {
            fputs("return", stdout);
            if (s->expr)
            {
                putchar(' ');
                operand(s->expr, 1, false);
            }
            puts(";");
        }
        break; case S_IF: branch(s); putchar('\n');
        break; case S_WHILE:
        {
            fputs("while (", stdout);
            operand(s->expr, 1, false);
            fputs(") ", stdout);
            body(s->body);
            putchar('\n');
        }
        break; case S_FOR: loop(s);
        break; case S_BREAK: puts("break;");
        break; case S_CONTINUE: puts("continue;");
    }
}

static void signature(const Fn* f, bool names_too)
{
    if (!f->external)
    {
        fputs("static ", stdout);
    }
    declare(f->ret, "");
    printf(" %s(", function_name(f));
    size_t i = 0;
    for (const Var* v = f->vars; i < f->nparams; v = v->next, i += 1)
    {
        declare(v->type, names_too ? bind(v, NULL) : "");
        fputs(i + 1 < f->nparams ? ", " : "", stdout);
    }
    fputs(f->variadic ? ", ...)" : f->nparams ? ")" : "void)", stdout);
}

static bool scalar_local(const Var* v)
{
    return !v->addressed && v->type->kind != TY_ARRAY && v->type->kind != TY_STRUCT;
}

static void weigh(const Expr* e, long weight)
{
    if (e)
    {
        for (int i = 0; e->kind == E_VAR && i < locals_count; i += 1)
        {
            locals[i].weight += locals[i].var == e->var ? weight : 0;
        }
        weigh(e->left, weight);
        weigh(e->right, weight);
        for (const Expr* a = e->args; a; a = a->next)
        {
            weigh(a, weight);
        }
    }
}

static void add_local(Var* v)
{
    if (scalar_local(v))
    {
        locals[locals_count] = (Local){v, 0, clock_now, 0, false};
        locals_count += 1;
    }
    clock_now += 1;
}

static void close_scope(int from)
{
    for (int i = from; i < locals_count; i += 1)
    {
        locals[i].end = locals[i].end ? locals[i].end : clock_now;
    }
}

static void weigh_stmt(Stmt* s, long weight)
{
    int from = locals_count;
    for (; s; s = s->next)
    {
        bool loops = s->kind == S_FOR || s->kind == S_WHILE;
        long inner = loops && weight < 65536 ? weight * 8 : weight;
        if (s->kind == S_LET)
        {
            weigh(s->expr, weight);
            add_local(s->var);
        }
        else if (s->kind == S_FOR)
        {
            int first = locals_count;
            weigh(s->init->expr, weight);
            weigh(s->init->next->expr, weight);
            add_local(s->init->var);
            locals[first].weight += weight * 16;
            weigh_stmt(s->body, inner);
            close_scope(first);
        }
        else
        {
            weigh(s->lhs, inner);
            weigh(s->expr, inner);
            weigh_stmt(s->body, inner);
            weigh_stmt(s->other, inner);
        }
    }
    close_scope(from);
}

// Whether -O0 would give each chosen local a register: first come, five of them, the fifth not for pointers, and a
// block's are free again behind it.
static bool fits(void)
{
    bool result = true;
    for (int i = 0; i < locals_count && result; i += 1)
    {
        int held = 0;
        for (int j = 0; j < i && locals[i].chosen; j += 1)
        {
            held += locals[j].chosen && locals[j].end > locals[i].start;
        }
        TypeKind kind = locals[i].var->type->kind;
        result = !locals[i].chosen || held < 4 || (held < 5 && kind != TY_PTR && kind != TY_STR);
    }
    return result;
}

static void choose(Fn* f)
{
    locals_count = 0;
    clock_now = 0;
    size_t i = 0;
    for (Var* v = f->vars; i < f->nparams; v = v->next, i += 1)
    {
        add_local(v);
    }
    weigh_stmt(f->body->body, 1);
    close_scope(0);
    static bool seen[4096];
    memset(seen, 0, sizeof seen);
    for (int turn = 0; turn < locals_count; turn += 1)
    {
        int best = -1;
        for (int k = 0; k < locals_count; k += 1)
        {
            best = !seen[k] && (best < 0 || locals[k].weight > locals[best].weight) ? k : best;
        }
        seen[best] = true;
        locals[best].chosen = true;
        locals[best].chosen = fits();
    }
}

// Structures in the order in which C can lay them out.
typedef struct { Type* type; int state; } Record;
static Record* records;
static size_t records_count, records_cap;

static Record* record(Type* t)
{
    // A structure has no use for its count, so that holds its place here plus one.
    Record* result = t->count ? &records[t->count - 1] : NULL;
    if (!result)
    {
        if (records_count == records_cap)
        {
            records_cap = records_cap ? records_cap * 2 : 64;
            records = realloc(records, records_cap * sizeof *records);
        }
        records[records_count] = (Record){t, 0};
        result = &records[records_count];
        records_count += 1;
        t->count = (uint32_t)records_count;
    }
    return result;
}

static void collect(Type* t)
{
    while (t->kind == TY_ARRAY || (t->kind == TY_PTR && t->base))
    {
        t = t->base;
    }
    if (t->kind == TY_STRUCT)
    {
        size_t before = records_count;
        record(t);
        if (records_count != before)
        {
            for (Field* f = t->fields; f; f = f->next)
            {
                collect(f->type);
            }
        }
    }
}

static void collect_expr(Expr* e)
{
    if (e)
    {
        collect(e->type);
        collect_expr(e->left);
        collect_expr(e->right);
        for (Expr* a = e->args; a; a = a->next)
        {
            collect_expr(a);
        }
    }
}

static void collect_stmt(Stmt* s)
{
    for (; s; s = s->next)
    {
        collect_expr(s->expr);
        collect_expr(s->lhs);
        collect_stmt(s->init);
        collect_stmt(s->body);
        collect_stmt(s->other);
    }
}

static int by_position(const void* a, const void* b)
{
    uint32_t x = ((const Record*)a)->type->pos;
    uint32_t y = ((const Record*)b)->type->pos;
    return (x > y) - (x < y);
}

static void define(Type* t)
{
    while (t->kind == TY_ARRAY)
    {
        t = t->base;
    }
    if (t->kind == TY_STRUCT && !record(t)->state)
    {
        record(t)->state = 1;
        for (Field* f = t->fields; f; f = f->next)
        {
            define(f->type);
        }
        printf("struct %s\n{\n", t->name);
        for (Field* f = t->fields; f; f = f->next)
        {
            fputs("    ", stdout);
            declare(f->type, f->name);
            puts(";");
        }
        puts("};\n");
    }
}

static uint32_t order;

// Marks (reachable) each function that something names before the body of the function with this order is over.
static void mark(const Expr* e)
{
    if (e)
    {
        if (e->fn && !e->fn->external && e->fn->offset > order)
        {
            e->fn->reachable = true;
        }
        mark(e->left);
        mark(e->right);
        for (const Expr* a = e->args; a; a = a->next)
        {
            mark(a);
        }
    }
}

static void mark_stmt(const Stmt* s)
{
    for (; s; s = s->next)
    {
        mark(s->expr);
        mark(s->lhs);
        mark_stmt(s->init);
        mark_stmt(s->body);
        mark_stmt(s->other);
    }
}

int main(int argc, char** argv)
{
    static Context context;
    C = &context;
    rank = argc == 3 && strcmp(argv[2], "--rank") == 0;
    if (argc != 2 + rank)
    {
        fprintf(stderr, "usage: jt2c FILE.jt [--rank]\n");
        return 2;
    }
    FILE* file = fopen(argv[1], "rb");
    if (!file)
    {
        perror(argv[1]);
        return 1;
    }
    fseek(file, 0, SEEK_END);
    size_t size = (size_t)ftell(file);
    rewind(file);
    char* text = calloc(1, size + 1);
    if (fread(text, 1, size, file) != size)
    {
        return 1;
    }
    fclose(file);
    C->path = argv[1];
    C->src = text;
    C->src_len = size;
    if (setjmp(C->bailout))
    {
        return 1;
    }
    lex(C);
    Program* program = parse(C);

    puts("typedef _Bool bool;\ntypedef unsigned char u8;\ntypedef int i32;\ntypedef long i64;\ntypedef double f64;\ntypedef u8* str;\n");
    for (Fn* f = program->fns; f; f = f->next)
    {
        collect(f->ret);
        for (Var* v = f->vars; v; v = v->next)
        {
            collect(v->type);
        }
        if (f->body)
        {
            collect_stmt(f->body);
        }
    }
    qsort(records, records_count, sizeof *records, by_position);
    for (size_t i = 0; i < records_count; i += 1)
    {
        records[i].type->count = (uint32_t)i + 1;
    }
    for (size_t i = 0; i < records_count; i += 1)
    {
        printf("typedef struct %s %s;\n", records[i].type->name, records[i].type->name);
    }
    putchar('\n');
    size_t count = records_count;
    for (size_t i = 0; i < count; i += 1)
    {
        define(records[i].type);
    }
    for (Fn* f = program->fns; f; f = f->next)
    {
        if (f->external)
        {
            signature(f, false);
            puts(strcmp(f->name, "_setjmp") == 0 ? " __attribute__((returns_twice));" : ";");
        }
    }
    putchar('\n');
    // C needs a declaration where a function is named before its definition.
    for (Fn* f = program->fns; f; f = f->next)
    {
        f->offset = ++order;
    }
    for (Fn* f = program->fns; f; f = f->next)
    {
        order = f->offset;
        mark_stmt(f->body);
    }
    for (Fn* f = program->fns; f; f = f->next)
    {
        if (f->reachable)
        {
            signature(f, false);
            puts(";");
        }
    }
    for (Fn* f = program->fns; f; f = f->next)
    {
        if (!f->external)
        {
            putchar('\n');
            names_count = 0;
            if (rank)
            {
                choose(f);
                hidden_first = f->vars;
                hidden_params = f->nparams;
            }
            signature(f, true);
            putchar('\n');
            body(f->body);
            putchar('\n');
        }
    }
    puts("\nint main(int argc, char** argv)\n{\n    return jolt_main(argc, (str*)argv);\n}");
    return 0;
}
