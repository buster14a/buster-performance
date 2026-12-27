// Standalone printer for canonical .bbb corpus files. Parse expressions by
// splitting on the weakest top-level operator. 'test' inserts observation
// points and fuel. Neither is present in 'checked' or 'plain' output.
// The harness is a separate translation unit so all three C compilers can
// run against exactly the same caller and mock imports.
#include <ctype.h>
#include <inttypes.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum
{
    UNKNOWN,
    BYTE,
    HALF,
    WORD,
    LONG,
    SIGNED_BYTE,
    SIGNED_HALF,
    SIGNED_WORD,
    SIGNED_LONG,
    SINGLE,
    DOUBLE,
    BOOLEAN,
    STRUCTURE,
    VOID,
    SLICE,
    FIXED,
    MAX_ARGS = 8,
    MAX_TOKENS = 4194304,
    MAX_INPUT = 33554432,
    MAX_TEMP = 512
};
typedef struct Token Token;
struct Token
{
    const char* text;
    int match;
    unsigned line;
};
typedef struct Variable Variable;
struct Variable
{
    const char* name;
    int type;
    int element;
    const char* record;
    unsigned count;
    bool mut;
};
typedef struct Expr Expr;
struct Expr
{
    int op;
    int l;
    int r;
    int pred;
    int type;
    int variable;
    int nargs;
    int args[MAX_ARGS];
    int rank;
    bool may_trap;
    bool literal;
    bool convert;
    bool call;
    int signature;
};
static const char* names[] = {"", "u8", "u16", "u32", "u64", "s8", "s16", "s32", "s64", "f32", "f64", "bool", "", "void"};
static const char* basic[] = {"",          "unsigned char", "unsigned short", "unsigned int", "unsigned long long", "signed char", "short", "int",
                              "long long", "float",         "double",         "_Bool"};
static Token tok[MAX_TOKENS];
static char file[MAX_INPUT + 4], storage[2 * MAX_INPUT + 4];
static int limits[MAX_TOKENS];
static int count, pos, base, used, nvars, nargs, result;
static Expr expr[MAX_TEMP];
static Variable vars[256];
static bool test, checked;
static FILE* out;
static FILE* harness;
static FILE* dest;
static const char* source;
static const char* function;
static const char* record;
static char columns[256][64];
typedef struct Signature Signature;
struct Signature
{
    const char* name;
    int result;
    int args[8];
    int count;
};
static Signature signatures[32768];
static int nsignatures;
static int fields;
static int column_type[256];
static _Noreturn void error_at(int i, const char* msg)
{
    fprintf(stderr, "%s:%u %s: %s (%s)\n", source, i >= 0 && i < count ? tok[i].line : 0, function ? function : "", msg,
            i >= 0 && i < count ? tok[i].text : "eof");
    exit(2);
}
static void expect(bool ok, int i, const char* msg)
{
    if (!ok)
    {
        error_at(i, msg);
    }
}
static void put(const char* fmt, ...) __attribute__((format(printf, 1, 2)));
static void put(const char* fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vfprintf(dest, fmt, ap);
    va_end(ap);
}
static const char* text(int i)
{
    expect(i >= 0 && i < count + 2, i, "unexpected end");
    return tok[i].text;
}
static bool is(int i, const char* s)
{
    return i >= 0 && i < count && strcmp(s, tok[i].text) == 0;
}
static bool accept(const char* s)
{
    bool ok = is(pos, s);
    pos += ok;
    return ok;
}
static void need(const char* s)
{
    expect(accept(s), pos, s);
}
static void tokenize(void)
{
    FILE* f = fopen(source, "rb");
    if (!f)
    {
        perror(source);
        exit(2);
    }
    size_t size = fread(file, 1, MAX_INPUT, f);
    expect(feof(f) && !memchr(file, 0, size), 0, "input size or NUL");
    fclose(f);
    unsigned line = 1;
    int stack = 0;
    char* dst = storage;
    for (char* p = file; *p;)
    {
        if (isspace((unsigned char)*p))
        {
            line += *p == '\n';
            ++p;
            continue;
        }
        if (!strncmp(p, "//", 2))
        {
            while (*p && *p != '\n')
            {
                ++p;
            }
            continue;
        }
        expect(count < MAX_TOKENS, count, "tokens");
        tok[count].text = dst;
        tok[count].line = line;
        char* start = p++;
        if (isalpha(*start) || *start == '_')
        {
            while (isalnum(*p) || *p == '_')
            {
                ++p;
            }
        }
        else if (isdigit(*start))
        {
            while (isalnum(*p) || *p == '_' || (*p == '.' && p[1] != '.') || (strchr("eE", p[-1]) && (*p == '+' || *p == '-') && start[1] != 'x'))
            {
                ++p;
            }
        }
        else if (*start == '\'')
        {
            if (*p == '\\')
            {
                ++p;
            }
            expect(*p && p[1] == '\'', count, "character");
            p += 2;
        }
        else if (strchr("([{", *start))
        {
            limits[stack++] = count;
        }
        else if (strchr(")]}", *start))
        {
            expect(stack > 0, count, "brackets");
            int j = limits[--stack];
            tok[count].match = j;
            tok[j].match = count;
        }
        else if ((*start == '>' || *start == '<') && *p == *start)
        {
            ++p;
            if (*p == '=')
            {
                ++p;
            }
        }
        else if ((*p == '=' && strchr("<>=!+-*/%&^|", *start)) || (*start == '=' && *p == '>') || (*start == '.' && *p == '.'))
        {
            ++p;
        }
        memcpy(dst, start, (size_t)(p - start));
        dst += p - start;
        *dst++ = 0;
        ++count;
    }
    expect(!stack, count, "brackets");
}
static int type(int i)
{
    int t = 0;
    for (int k = BYTE; k <= BOOLEAN; ++k)
    {
        if (is(i, names[k]))
        {
            t = k;
        }
    }
    if (record && is(i, record))
    {
        t = STRUCTURE;
    }
    return t;
}
static bool floating(int t)
{
    return t == SINGLE || t == DOUBLE;
}
static bool signed_int(int t)
{
    return t >= SIGNED_BYTE && t <= SIGNED_LONG;
}
static int magnitude(int t)
{
    return signed_int(t) ? t - 4 : t;
}
static unsigned width(int t)
{
    return t == BOOLEAN ? 1 : 8u << ((t - 1) & 3);
}
static bool small(int t)
{
    return magnitude(t) <= HALF;
}
static unsigned long long number(int i)
{
    const char* s = text(i);
    unsigned long long value = 0;
    if (s[0] == '\'')
    {
        if (s[1] == '\\')
        {
            const char* codes = "nrt0q\\/";
            const char* found = strchr(codes, s[2]);
            expect(found != NULL, i, "escape");
            value = (unsigned char)"\n\r\t\0\"\\/"[found - codes];
        }
        else
        {
            value = (unsigned char)s[1];
        }
    }
    else
    {
        char tmp[64];
        int n = 0;
        for (; *s; ++s)
        {
            if (*s != '_')
            {
                expect(n < 63, i, "number");
                tmp[n++] = *s;
            }
        }
        tmp[n] = 0;
        int radix = 10;
        if (tmp[0] == '0')
        {
            if (tmp[1] == 'x')
            {
                radix = 16;
            }
            else if (tmp[1] == 'b')
            {
                radix = 2;
            }
            else if (tmp[1] == 'o')
            {
                radix = 8;
            }
        }
        char* end;
        value = strtoull(tmp + (radix == 10 ? 0 : 2), &end, radix);
        expect(!*end, i, "integer");
    }
    return value;
}
static int variable(int i)
{
    int j = nvars - 1;
    while (j >= 0 && !is(i, vars[j].name))
    {
        --j;
    }
    expect(j >= 0, i, "name");
    return j;
}
static int binding(void)
{
    expect(nvars < 256, pos, "variables");
    int id = nvars++;
    Variable* v = &vars[id];
    *v = (Variable){.name = text(pos++)};
    if (accept(":"))
    {
        v->mut = accept("mut");
        if (accept("["))
        {
            if (accept(".."))
            {
                need("u32");
                v->type = SLICE;
            }
            else
            {
                v->count = (unsigned)number(pos++);
                v->type = FIXED;
            }
            need("]");
            v->element = type(pos++);
        }
        else
        {
            v->type = type(pos++);
        }
        v->record = record;
        expect(v->type && (v->type != SLICE || v->element), pos - 1, "type");
    }
    return id;
}
static void print_binding(int id)
{
    Variable* v = &vars[id];
    if (v->type == SLICE)
    {
        put("Slice_%s %s", v->element == STRUCTURE ? v->record : names[v->element], v->name);
    }
    else if (v->type == STRUCTURE)
    {
        put("%s %s%s", v->record, id < nargs ? "*" : "", v->name);
    }
    else if (v->type == FIXED)
    {
        put("%s %s[%u]", names[v->element], v->name, v->count);
    }
    else
    {
        put("%s %s", names[v->type], v->name);
    }
}
static int precedence(int i)
{
    int rank = 0;
    if (is(i, "or") || is(i, "and"))
    {
        rank = 1;
    }
    else if (is(i, "==") || is(i, "!=") || is(i, "<=") || is(i, ">=") || is(i, "<") || is(i, ">"))
    {
        rank = 2;
    }
    else if (is(i, "+") || is(i, "-") || is(i, "|") || is(i, "^"))
    {
        rank = 3;
    }
    else if (is(i, "*") || is(i, "/") || is(i, "%") || is(i, "<<") || is(i, ">>") || is(i, "&"))
    {
        rank = 4;
    }
    return rank;
}
static int find(int start, int end, const char* delim)
{
    int j = start;
    while (j < end && !is(j, delim))
    {
        if (tok[j].match > j)
        {
            j = tok[j].match;
        }
        ++j;
    }
    return j;
}
static int make(int op)
{
    expect(used + 1 < MAX_TEMP, op, "nodes");
    int n = ++used;
    expr[n] = (Expr){.op = op, .variable = -1};
    return n;
}
static int parse(int start, int end, unsigned depth)
{
    while (start < end && is(start, "(") && tok[start].match == end - 1)
    {
        ++start;
        --end;
    }
    expect(start < end && depth < 96, start, "expression");
    int n = make(start);
    Expr* v = &expr[n];
    int op = -1, weakest = 10;
    bool unary = true;
    for (int i = start; i < end; ++i)
    {
        if (is(i, "if"))
        {
            break;
        }
        int rank = precedence(i);
        if (rank && !unary && rank <= weakest)
        {
            op = i;
            weakest = rank;
        }
        unary = rank || is(i, "!") || is(i, "~");
        if (tok[i].match > i)
        {
            i = tok[i].match;
            unary = false;
        }
    }
    if (op >= 0)
    {
        v->op = op;
        v->l = parse(start, op, depth + 1);
        v->r = parse(op + 1, end, depth + 1);
        v->rank = weakest;
        v->type = weakest < 3 ? BOOLEAN : expr[v->l].type ? expr[v->l].type : expr[v->r].type;
    }
    else if (is(start, "if"))
    {
        int close = tok[start + 1].match;
        int alternatives = 0, alt = close + 1;
        for (; alt < end; ++alt)
        {
            if (is(alt, "if"))
            {
                ++alternatives;
            }
            if (is(alt, "else") && !alternatives--)
            {
                break;
            }
            if (tok[alt].match > alt)
            {
                alt = tok[alt].match;
            }
        }
        v->pred = parse(start + 2, close, depth + 1);
        v->l = parse(close + 1, alt, depth + 1);
        v->r = parse(alt + 1, end, depth + 1);
        v->type = expr[v->l].type ? expr[v->l].type : expr[v->r].type;
    }
    else if (is(start, "-") || is(start, "~") || is(start, "!"))
    {
        v->l = parse(start + 1, end, depth + 1);
        v->type = is(start, "!") ? BOOLEAN : expr[v->l].type;
    }
    else if (is(end - 2, ".") && end - start >= 3)
    {
        v->op = end - 2;
        v->l = parse(start, end - 2, depth + 1);
        v->type = WORD;
        for (int j = 0; j < fields; ++j)
        {
            if (is(end - 1, columns[j]))
            {
                v->type = column_type[j];
            }
        }
    }
    else if (is(end - 1, "]"))
    {
        v->op = tok[end - 1].match;
        v->l = parse(start, v->op, depth + 1);
        v->r = parse(v->op + 1, end - 1, depth + 1);
        int id = expr[v->l].variable;
        expect(id >= 0, start, "subscript");
        v->type = vars[id].element;
        v->may_trap = checked;
    }
    else if (is(start + 1, "(") && tok[start + 1].match == end - 1)
    {
        int conversion = type(start);
        if (conversion)
        {
            v->convert = true;
            v->type = conversion;
            v->l = parse(start + 2, end - 1, depth + 1);
        }
        else
        {
            v->call = true;
            int k = nsignatures;
            while (k && !is(start, signatures[k].name))
            {
                --k;
            }
            expect(k > 0, start, "callee");
            v->signature = k;
            v->type = signatures[k].result;
            v->may_trap = !strncmp(text(start), "b_", 2);
            for (int j = start + 2; j < end - 1;)
            {
                int stop = find(j, end - 1, ",");
                expect(v->nargs < 8, j, "arity");
                v->args[v->nargs++] = parse(j, stop, depth + 1);
                j = stop + 1;
            }
            expect(v->nargs == signatures[k].count, start, "arguments");
        }
    }
    else
    {
        expect(start + 1 == end, start, "primary");
        if (is(start, "true") || is(start, "false"))
        {
            v->type = BOOLEAN;
            v->literal = true;
        }
        else if (isdigit(*text(start)) || *text(start) == '\'')
        {
            v->literal = true;
        }
        else
        {
            v->variable = variable(start);
            v->type = vars[v->variable].type;
        }
    }
    return n;
}
static void resolve(int n, int context)
{
    Expr* e = &expr[n];
    int i = e->op;
    if (!e->type)
    {
        e->type = context ? context : SIGNED_WORD;
        if (!context && e->literal && strpbrk(text(i), ".eE") && !strchr(text(i), 'x') && *text(i) != '\'')
        {
            e->type = SINGLE;
        }
    }
    if (e->rank == 2)
    {
        int t = expr[e->l].type ? expr[e->l].type : expr[e->r].type;
        resolve(e->l, t);
        resolve(e->r, expr[e->l].type);
    }
    else if (e->convert)
    {
        resolve(e->l, expr[e->l].literal && e->type != BOOLEAN ? e->type : 0);
    }
    else if (is(i, "[") || is(i, "."))
    {
        resolve(e->l, 0);
        if (e->r)
        {
            resolve(e->r, WORD);
        }
    }
    else
    {
        if (e->pred)
        {
            resolve(e->pred, BOOLEAN);
        }
        if (e->l)
        {
            resolve(e->l, e->type);
        }
        if (e->r)
        {
            resolve(e->r, e->type);
        }
    }
    for (int j = 0; j < e->nargs; ++j)
    {
        resolve(e->args[j], signatures[e->signature].args[j]);
        e->may_trap |= expr[e->args[j]].may_trap;
    }
    e->may_trap |= expr[e->l].may_trap || expr[e->r].may_trap || expr[e->pred].may_trap || ((is(i, "/") || is(i, "%")) && !floating(e->type));
}
static int value(int start, int end, int t)
{
    int n = parse(start, end, 0);
    resolve(n, t);
    return n;
}

static void emit(int n);
static void failure(int i)
{
    if (test)
    {
        put("l0_fail(%d)", i - base + 1);
    }
    else
    {
        put("__builtin_trap()");
    }
}
static void constant(int i, int t)
{
    if (t == BOOLEAN)
    {
        put("%d", is(i, "true"));
    }
    else if (floating(t))
    {
        if (strpbrk(text(i), ".eE") && !strchr(text(i), 'x'))
        {
            put("%s%s", text(i), t == SINGLE ? "f" : "");
        }
        else
        {
            put("(%s)%lluULL", names[t], number(i));
        }
    }
    else
    {
        uint64_t x = number(i) & (UINT64_MAX >> (64 - width(t)));
        bool neg = signed_int(t) && (x >> (width(t) - 1));
        if (neg)
        {
            put("(%s)", names[t]);
        }
        put("%" PRIu64 "%s", x, neg || t == LONG ? "ULL" : t == SIGNED_LONG ? "LL" : t == WORD ? "u" : "");
    }
}
static bool known(int n)
{
    return expr[n].literal && expr[n].type != BOOLEAN && !floating(expr[n].type);
}
static void checked_index(int n)
{
    Expr* v = &expr[n];
    int var = expr[v->l].variable;
    const char* name = vars[var].name;
    bool fixed = vars[var].type == FIXED;
    put("%s%s[", name, fixed ? "" : ".ptr");
    if (checked && !(fixed && known(v->r) && number(expr[v->r].op) < vars[var].count))
    {
        bool temporary = !expr[v->r].literal && expr[v->r].variable < 0;
        if (temporary)
        {
            put("({u32 index%d=", n);
            emit(v->r);
            put("; if(index%d>=", n);
        }
        else
        {
            put("(");
            emit(v->r);
            put("<");
        }
        if (fixed)
        {
            put("%uu", vars[var].count);
        }
        else
        {
            put("%s.count", name);
        }
        if (temporary)
        {
            put(") ");
            failure(v->op);
            put("; index%d;})", n);
        }
        else
        {
            put("?");
            emit(v->r);
            put(":(");
            failure(v->op);
            put(",0u))");
        }
    }
    else
    {
        emit(v->r);
    }
    put("]");
}
static int c_order(const char* op)
{
    int order = 10;
    if (!strcmp(op, "or"))
    {
        order = 1;
    }
    else if (!strcmp(op, "and"))
    {
        order = 2;
    }
    else if (!strcmp(op, "|"))
    {
        order = 3;
    }
    else if (!strcmp(op, "^"))
    {
        order = 4;
    }
    else if (!strcmp(op, "&"))
    {
        order = 5;
    }
    else if (!strcmp(op, "==") || !strcmp(op, "!="))
    {
        order = 6;
    }
    else if (!strcmp(op, "<<") || !strcmp(op, ">>"))
    {
        order = 8;
    }
    else if (*op == '<' || *op == '>')
    {
        order = 7;
    }
    else if (*op == '+' || *op == '-')
    {
        order = 9;
    }
    return order;
}
static void operand(int n, int order, bool right)
{
    Expr* v = &expr[n];
    int suborder = v->rank ? c_order(text(v->op)) : 12;
    bool wrap = v->pred || suborder < order + (int)right || (v->rank && suborder != order && (order <= 8 || suborder <= 8));
    if (wrap)
    {
        put("(");
    }
    emit(n);
    if (wrap)
    {
        put(")");
    }
}
static void pair(int n, const char* op)
{
    Expr* v = &expr[n];
    int t = expr[v->l].type;
    const char* ty = names[t];
    int u = magnitude(t);
    const char* promoted = names[small(t) ? WORD : u];
    int order = c_order(op);
    char c = *op;
    bool division = (c == '/' || c == '%') && !floating(t);
    bool shift = order == 8;
    bool right = shift && c == '>';
    bool sign = signed_int(t);
    // Bitwise operations on two equally extended operands are already
    // representable in their original type.
    bool arithmetic = order >= 8;
    bool convert_left = (sign && (order == 9 || c == '*' || (shift && !right))) || (small(t) && (c == '*' || (shift && !right)));
    bool narrow = arithmetic && (small(t) || convert_left);
    bool constant_right = known(v->r);
    uint64_t divisor = constant_right ? number(expr[v->r].op) : 0;
    uint64_t maximum = UINT64_MAX >> (64 - width(t));
    divisor &= maximum;
    bool check_shift = shift && (!constant_right || divisor >= width(t));
    bool check_div = division && (!constant_right || !divisor || (sign && divisor == maximum));
    bool sequence = check_shift || check_div || (order > 2 && expr[v->l].may_trap && expr[v->r].may_trap);
    if (sequence)
    {
        put("({%s left%d=", ty, n);
        emit(v->l);
        put("; %s right%d=", ty, n);
        emit(v->r);
        put("; ");
        if (check_div)
        {
            put("if(!right%d) ", n);
            failure(v->op);
            put("; ");
        }
    }
    if (narrow)
    {
        put("(%s)(", ty);
    }
    if (check_div && sign)
    {
        put("right%d==-1?", n);
        if (c == '/')
        {
            put("(%s)(0u-(%s)left%d)", ty, promoted, n);
        }
        else
        {
            put("0");
        }
        put(":");
    }
    if (check_shift)
    {
        put("(%s)right%d>=%uu?", names[u], n, width(t));
        if (sign && right)
        {
            put("(left%d<0?-1:0)", n);
        }
        else
        {
            put("0");
        }
        put(":");
    }
    if (convert_left)
    {
        put("(%s)", promoted);
    }
    if (sequence)
    {
        put("left%d", n);
    }
    else
    {
        operand(v->l, convert_left ? 11 : order, false);
    }
    put(" %s ", order == 1 ? "||" : order == 2 ? "&&" : op);
    if (convert_left && sign && !shift)
    {
        put("(%s)", promoted);
    }
    if (sequence)
    {
        put("right%d", n);
    }
    else
    {
        operand(v->r, convert_left && sign ? 11 : order, true);
    }
    if (narrow)
    {
        put(")");
    }
    if (sequence)
    {
        put(";})");
    }
}
static void invocation(int n)
{
    Expr* v = &expr[n];
    int traps = 0;
    for (int k = 0; k < v->nargs; ++k)
    {
        traps += expr[v->args[k]].may_trap;
    }
    if (traps > 1)
    {
        put("({");
        for (int k = 0; k < v->nargs; ++k)
        {
            put("%s a%d_%d=", names[signatures[v->signature].args[k]], n, k);
            emit(v->args[k]);
            put("; ");
        }
    }
    put("%s(", text(v->op));
    for (int k = 0; k < v->nargs; ++k)
    {
        if (k)
        {
            put(", ");
        }
        if (traps > 1)
        {
            put("a%d_%d", n, k);
        }
        else
        {
            emit(v->args[k]);
        }
    }
    put(")");
    if (traps > 1)
    {
        put(";})");
    }
}
static void emit(int n)
{
    Expr* v = &expr[n];
    int i = v->op;
    if (v->literal)
    {
        constant(i, v->type);
    }
    else if (v->variable >= 0)
    {
        put("%s", text(i));
    }
    else if (v->rank)
    {
        pair(n, text(i));
    }
    else if (v->pred)
    {
        operand(v->pred, 1, false);
        put(" ? ");
        operand(v->l, 1, false);
        put(" : ");
        operand(v->r, 1, false);
    }
    else if (v->convert)
    {
        put("(%s)", names[v->type]);
        operand(v->l, 11, false);
    }
    else if (v->call)
    {
        invocation(n);
    }
    else if (is(i, "["))
    {
        checked_index(n);
    }
    else if (is(i, "."))
    {
        int id = expr[v->l].variable;
        if (id >= 0 && vars[id].type == FIXED)
        {
            put("%uu", vars[id].count);
        }
        else
        {
            if (id >= 0 && vars[id].type == SLICE)
            {
                put("(u32)");
            }
            emit(v->l);
            put("%s%s", id >= 0 && id < nargs && vars[id].type == STRUCTURE ? "->" : ".", text(i + 1));
        }
    }
    else
    {
        bool minus = is(i, "-") && !floating(v->type);
        bool narrow = small(v->type) || (minus && signed_int(v->type));
        if (narrow)
        {
            put("(%s)(", names[v->type]);
        }
        if (minus)
        {
            put("-(%s)", names[small(v->type) ? WORD : magnitude(v->type)]);
        }
        else
        {
            put("%s", text(i));
        }
        operand(v->l, 11, false);
        if (narrow)
        {
            put(")");
        }
    }
}
static void assign(int start, int end)
{
    int j = start + 1;
    while (j < end && !strchr(text(j), '='))
    {
        if (tok[j].match > j)
        {
            j = tok[j].match;
        }
        ++j;
    }
    if (j == end)
    {
        emit(value(start, end, 0));
        put(";\n");
    }
    else
    {
        int l = value(start, j, 0);
        int t = expr[l].type;
        int r = value(j + 1, end, t);
        bool compound = !is(j, "=");
        char op[4] = {0};
        size_t len = strlen(text(j));
        expect(len <= 3, j, "assignment");
        memcpy(op, text(j), len - 1);
        int pair_id = make(j);
        expr[pair_id].l = l;
        expr[pair_id].r = r;
        expr[pair_id].type = t;
        bool direct =
            !compound || ((t == WORD || t == LONG) && (strchr("+-*&|^", op[0]) || (strchr("<>", op[0]) && known(r) && number(expr[r].op) < width(t))));
        bool sequence = expr[r].may_trap && expr[l].may_trap;
        if (sequence)
        {
            put("{ %s rhs=", names[t]);
            emit(r);
            put("; ");
            expr[r] = (Expr){.op = count, .type = t, .variable = 0};
        }
        if (!direct && expr[l].variable < 0)
        {
            if (!sequence)
            {
                put("{ ");
            }
            put("%s* ref=&", names[t]);
            emit(l);
            put("; *ref=");
            expr[l] = (Expr){.op = count + 1, .type = t, .variable = 0};
            pair(pair_id, op);
            put("; }\n");
            sequence = false;
        }
        else
        {
            emit(l);
            if (direct)
            {
                put(" %s ", text(j));
                emit(r);
            }
            else
            {
                put(" = ");
                pair(pair_id, op);
            }
            put(";");
            if (sequence)
            {
                put(" }");
            }
            put("\n");
        }
    }
}
static void block(unsigned depth);
static void statement(unsigned depth)
{
    used = 0;
    int start = pos;
    if (is(pos, "if") || is(pos, "loop") || is(pos, "switch"))
    {
        ++pos;
        int end = tok[pos].match;
        bool loop = is(start, "loop");
        bool cases = is(start, "switch");
        put("%s (", loop ? "while" : text(start));
        emit(value(pos + 1, end, cases ? 0 : BOOLEAN));
        put(") {\n");
        pos = end + 1;
        need("{");
        if (loop && test)
        {
            put("l0_tick();\n");
        }
        if (cases)
        {
            while (!accept("}"))
            {
                if (accept("else"))
                {
                    put("default: ");
                }
                else
                {
                    do
                    {
                        put("case %s: ", text(pos++));
                    } while (accept(","));
                }
                need("=>");
                need("{");
                put("{\n");
                block(depth + 1);
                put("break; }\n");
                accept(",");
            }
        }
        else
        {
            block(depth + 1);
        }
        put("}\n");
        if (accept("else"))
        {
            put("else ");
            if (is(pos, "if"))
            {
                expect(depth < 128, pos, "nest");
                statement(depth + 1);
            }
            else
            {
                need("{");
                put("{\n");
                block(depth + 1);
                put("}\n");
            }
        }
    }
    else
    {
        int end = find(pos, count, ";");
        if (accept("data"))
        {
            int id = binding();
            need("=");
            int rhs = 0;
            if (!accept("zero"))
            {
                rhs = value(pos, end, vars[id].type);
                vars[id].type = expr[rhs].type;
            }
            print_binding(id);
            put(" = ");
            if (rhs)
            {
                emit(rhs);
            }
            else
            {
                put("{0}");
            }
            put(";\n");
        }
        else if (accept("return"))
        {
            put("return");
            if (pos != end)
            {
                put(" ");
                emit(value(pos, end, result));
            }
            put(";\n");
        }
        else if (accept("continue") || accept("break"))
        {
            put("%s;\n", text(start));
        }
        else
        {
            assign(pos, end);
        }
        pos = end;
        need(";");
    }
}
static void block(unsigned depth)
{
    expect(depth < 128, pos, "nesting");
    while (!accept("}"))
    {
        statement(depth);
    }
}

static void prelude(void)
{
    for (int t = BYTE; t <= BOOLEAN; ++t)
    {
        put("typedef %s %s;\n", basic[t], names[t]);
    }
    for (int t = BYTE; t <= SIGNED_LONG; ++t)
    {
        put("typedef struct { %s* ptr; u64 count; } Slice_%s;\n", names[t], names[t]);
    }
}
static void table(void)
{
    record = text(pos++);
    need("=");
    need("struct");
    need("{");
    fields = 0;
    while (!accept("}"))
    {
        expect(fields < 256 && strlen(text(pos)) < 64, pos, "fields");
        strcpy(columns[fields], text(pos++));
        need(":");
        column_type[fields++] = type(pos++);
        need(",");
    }
    for (int k = 0; k < 1 + (harness != NULL); ++k)
    {
        dest = k ? harness : out;
        put("typedef struct {");
        for (int j = 0; j < fields; ++j)
        {
            put("%s %s; ", names[column_type[j]], columns[j]);
        }
        put("} %s;\ntypedef struct { %s* ptr; u64 count; } Slice_%s;\n", record, record, record);
    }
    dest = out;
}
static void prototype(void)
{
    put("%s %s(", names[result], function);
    if (!nargs)
    {
        put("void");
    }
    for (int i = 0; i < nargs; ++i)
    {
        if (i)
        {
            put(", ");
        }
        print_binding(i);
    }
    put(")");
}
static void stand_in(void)
{
    uint32_t hash = 2166136261u;
    for (const char* p = function; *p; ++p)
    {
        hash = (hash ^ (unsigned char)*p) * 16777619u;
    }
    put(" {\nu32 x=%uu;\n", hash);
    for (int i = 0; i < nargs; ++i)
    {
        put("x=(x ^ %s)*16777619u;\n", vars[i].name);
    }
    put("return (x^(x>>16))&15;\n}\n");
}
static void mock(void)
{
    if (!strncmp(function, "bits_", 5))
    {
        const char* op = function + 5;
        int width = strstr(op, "64") ? 64 : 32;
        if (!strncmp(op, "low", 3))
        {
            put(" { n&=255; return n>=%d?x:x&(((%s)1<<n)-1); }\n", width, names[result]);
        }
        else
        {
            const char* builtin = !strncmp(op, "pop", 3) ? "popcount" : !strncmp(op, "ctz", 3) ? "ctz" : "clz";
            put(" { return x?__builtin_%s%s(x):%d; }\n", builtin, width == 64 ? "ll" : "", *builtin == 'p' ? 0 : width);
        }
    }
    else
    {
        stand_in();
    }
}
static void caller(void)
{
    put(";\nstatic void run_%s(unsigned seed) {\n", function);
    put("unsigned offset=0;\n");
    for (int j = 0; j < nargs; ++j)
    {
        Variable* v = &vars[j];
        int t = v->type;
        if (t == STRUCTURE || t == SLICE)
        {
            const char* type_name = t == STRUCTURE || v->element == STRUCTURE ? record : names[v->element];
            put("while(offset%%_Alignof(%s)) data[offset++]=0;\n", type_name);
            if (t == STRUCTURE)
            {
                put("%s *p%d=(%s*)memory(offset,1,sizeof(%s),0,seed);\n", type_name, j, type_name, type_name);
                for (int k = 0; k < fields; ++k)
                {
                    if (column_type[k] == BOOLEAN)
                    {
                        put("data[offset+__builtin_offsetof(%s,%s)]&=1;\n", record, columns[k]);
                    }
                }
            }
            else
            {
                put("Slice_%s p%d={memory(offset,seed==2?0:16,sizeof(%s),%u,seed),seed==2?0:16};\n", type_name, j, type_name,
                    v->element == STRUCTURE ? 0u : width(v->element) / 8u);
            }
            if (t == SLICE && v->element == STRUCTURE)
            {
                for (int k = 0; k < fields; ++k)
                {
                    if (column_type[k] == BOOLEAN)
                    {
                        put("for(unsigned n=0;n<p%d.count;n++)data[offset+n*sizeof(%s)+__builtin_offsetof(%s,%s)]&=1;\n", j, record, record, columns[k]);
                    }
                }
            }
            put("offset+=sizeof(%s)*%s;\n", type_name, t == STRUCTURE ? "1" : "(seed==2?0:16)");
        }
        else if (floating(t))
        {
            put("%s p%d=(%s)((double)(s32)bits(seed,%d)/1024.0);\n", names[t], j, names[t], j);
        }
        else
        {
            put("%s p%d=(%s)bits(seed,%d);\n", names[t], j, names[t], j);
        }
        if (t != STRUCTURE && t != SLICE && t != BOOLEAN)
        {
            int row = floating(t) ? 4 + t - SINGLE : magnitude(t) - 1;
            put("if(boundary)memcpy(&p%d,&input[%d][%s],sizeof(p%d));\n", j, row, j ? "seed%EDGE" : "seed/EDGE", j);
        }
    }
    put("remaining=2048; fault=0; raw=0; if(!setjmp(env)){\n");
    if (result != VOID)
    {
        put("%s value=", names[result]);
    }
    put("%s(", function);
    for (int j = 0; j < nargs; ++j)
    {
        put("%sp%d", j ? "," : "", j);
    }
    put(");\n");
    if (result != VOID)
    {
        put("memcpy(&raw,&value,sizeof(value));\n");
    }
    put("}\nreport(\"%s\",seed,offset);\n}\n", function);
}
static const char* run[32768];
static unsigned runs;
static void code(void)
{
    function = text(pos++);
    bool pure = accept("[");
    if (pure)
    {
        need("pure");
        need("]");
    }
    need(":");
    need("fn");
    need("(");
    nvars = 0;
    if (!accept(")"))
    {
        do
        {
            expect(nvars < 8, pos, "parameters");
            binding();
        } while (accept(","));
        need(")");
    }
    nargs = nvars;
    result = type(pos);
    if (result)
    {
        ++pos;
    }
    else
    {
        result = VOID;
    }
    expect(nsignatures < 32767, pos, "signatures");
    Signature* sig = &signatures[++nsignatures];
    sig->name = function;
    sig->result = result;
    sig->count = nargs;
    for (int j = 0; j < nargs; ++j)
    {
        sig->args[j] = vars[j].type;
    }
    prototype();
    if (harness)
    {
        dest = harness;
        prototype();
        if (pure)
        {
            mock();
        }
        else
        {
            caller();
            expect(runs < 32768, pos, "functions");
            run[runs++] = function;
        }
        dest = out;
    }
    if (pure)
    {
        need(";");
        put(";\n");
    }
    else
    {
        need("{");
        base = pos;
        put(" {\n");
        block(0);
        put("}\n");
    }
}
int main(int argc, char** argv)
{
    if (argc < 4 || argc > 5)
    {
        fprintf(stderr, "usage: to plain|checked|test input.bbb output.c [harness.c]\n");
        exit(2);
    }
    source = argv[2];
    test = !strcmp(argv[1], "test");
    checked = test || !strcmp(argv[1], "checked");
    expect(checked || !strcmp(argv[1], "plain"), 0, "mode");
    tokenize();
    expect(count < MAX_TOKENS - 2, count, "tokens");
    tok[count].text = "rhs";
    tok[count + 1].text = "*ref";
    if (argc == 5)
    {
        harness = fopen(argv[4], "w");
        expect(harness != NULL, 0, "harness");
        dest = harness;
        prelude();
        put("#include \"driver.h\"\n");
    }
    out = fopen(argv[3], "w");
    expect(out != NULL, 0, "C output");
    dest = out;
    prelude();
    if (test)
    {
        put("void l0_fail(u32);\nvoid l0_tick(void);\n");
    }
    while (pos < count)
    {
        if (accept("type"))
        {
            table();
        }
        else
        {
            need("code");
            code();
        }
    }
    if (harness)
    {
        dest = harness;
        put("int main(int argc,char** argv){complete_only=argc==3; boundary=argc>=2&&!strcmp(argv[1],\"edges\"); unsigned "
            "cases=boundary?EDGE*EDGE:argc>=2?(unsigned)atoi(argv[1]):8;\n");
        for (unsigned j = 0; j < runs; ++j)
        {
            put("for(unsigned i=0;i<cases;i++) if(selected(\"%s\",i)) run_%s(i);\n", run[j], run[j]);
        }
        put("return 0;}\n");
        expect(!fclose(harness), 0, "harness write");
    }
    expect(!fclose(out), 0, "C write");
    return 0;
}
