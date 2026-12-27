// Independent, deliberately plain interpreter for the differential corpus.
// Read the text here. Do not include the translators, kernels, or their tables.
// parse_value -> type_expression -> evaluate, with a separate statement tape.
// Expression recursion is bounded by the statement width, block depth by 128.
#include <ctype.h>
#include <errno.h>
#include <inttypes.h>
#include <math.h>
#include <setjmp.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "inputs.h"
#include "native.h"

static FILE* cases;

static bool boundary;

enum
{
    VOID,
    U8,
    S8,
    U16,
    S16,
    U32,
    S32,
    U64,
    S64,
    F32,
    F64,
    BOOL,
    RECORD,
    SLICE = 65536,
    ARRAY = 131072,
    KIND = 65535,
    TOKEN_LIMIT = 65536,
    MAX_FIELDS = 262144,
    HEAP = 1048576,
    MAX_NAMES = 256,
    MAX_NODES = 65536,
    LIMIT = 128
};
typedef struct Token Token;
struct Token
{
    char text[64];
    unsigned line;
};
typedef struct Field Field;
struct Field
{
    char name[64];
    int type;
    unsigned offset;
};
typedef struct Record Record;
struct Record
{
    char name[64];
    unsigned start;
    unsigned end;
    unsigned size;
    unsigned alignment;
};
typedef struct Binding Binding;
struct Binding
{
    char name[64];
    int type;
    unsigned length;
    bool writable;
    bool visible;
    unsigned depth;
    uint64_t value;
};
typedef struct Import Import;
struct Import
{
    char name[64];
    int result;
    int args[8];
    unsigned count;
};
typedef struct Value Value;
struct Value
{
    int token;
    int type;
    int lhs;
    int rhs;
    int extra;
    int link;
    uint64_t bits;
};
typedef struct Step Step;
struct Step
{
    int where;
    int left;
    int right;
    int dest;
};
static const char* const primitive[] = {"", "u8", "s8", "u16", "s16", "u32", "s32", "u64", "s64", "f32", "f64", "bool"};
static Token top_tokens[TOKEN_LIMIT];
static Token* tokens = top_tokens;
static int at, begin, end, node_count, step_count, parameters, variables, result_type;
static unsigned depth, nfield, nrecord, nimport;
static unsigned char heap[HEAP];
static Binding top_names[MAX_NAMES];
static Binding* names = top_names;
static Record records[32768];
static Field fields[MAX_FIELDS];
static Import imports[32768];
static Value top_nodes[MAX_NODES];
static Value* nodes = top_nodes;
static Step top_tape[TOKEN_LIMIT];
static Step* tape = top_tape;
static char current[64];
static jmp_buf handler;
static unsigned trap, fuel;
static const char* source_name;

static _Noreturn void reject(int i, const char* reason)
{
    if (i < 0 || i > end)
    {
        i = end;
    }
    fprintf(stderr, "%s:%u %s +%d '%s': %s\n", source_name, tokens[i].line, current, i - begin, tokens[i].text, reason);
    exit(2);
}
static void require(bool ok, int i, const char* reason)
{
    if (!ok)
    {
        reject(i, reason);
    }
}
static const char* word(int i)
{
    require(i >= 0 && i < end, i, "unexpected end");
    return tokens[i].text;
}
static bool is(int i, const char* s)
{
    return i >= 0 && i < end && !strcmp(tokens[i].text, s);
}
static bool take(const char* s)
{
    bool match = is(at, s);
    at += match;
    return match;
}
static void need(const char* s)
{
    if (!take(s))
    {
        reject(at, s);
    }
}
static bool letter(int c)
{
    return isalpha(c) || c == '_';
}
static unsigned escape(const unsigned char** cursor)
{
    const unsigned char* p = *cursor;
    unsigned c = *p++;
    if (c == '\\')
    {
        const char* keys = "qntr0\\/";
        const char* values = "\"\n\t\r\0\\/";
        const char* place = strchr(keys, *p);
        if (*p == 'x' || *p == 'u')
        {
            bool unicode = *p++ == 'u';
            if (unicode)
            {
                require(*p++ == '{', end, "unicode escape");
            }
            unsigned count = 0;
            c = 0;
            while (isxdigit(*p) && count < (unicode ? 6u : 2u))
            {
                c = c * 16 + (isdigit(*p) ? *p - '0' : tolower(*p) - 'a' + 10);
                ++count;
                ++p;
            }
            require(unicode ? count && *p++ == '}' && c <= 0x10ffff && !(c >= 0xd800 && c <= 0xdfff) : count == 2, end, "bad escape");
        }
        else
        {
            require(*p && place, end, "escape");
            c = (unsigned char)values[place - keys];
            ++p;
        }
    }
    else
    {
        require(c >= 32 && c < 127 && c != '"', end, "bad character");
    }
    *cursor = p;
    return c;
}
// Buffer holds one declaration or function, followed by four zero sentinels.
static void tokenize(const unsigned char* p, unsigned line)
{
    const unsigned char* start = p;
    unsigned semi = 0;
    at = begin = end = 0;
    while (*p)
    {
        require(end < TOKEN_LIMIT - 1, end, "long function");
        tokens[end].line = line;
        tokens[end].text[0] = 0;
        if (*p == '\n')
        {
            ++line;
            ++p;
        }
        else if (*p == ' ' || *p == '\r' || *p == '\t')
        {
            ++p;
        }
        else if (p[0] == '/' && p[1] == '/' && (p == start || isspace(p[-1])))
        {
            while (*p && *p != '\n')
            {
                ++p;
            }
        }
        else
        {
            const unsigned char* q = p++;
            if (letter(*q))
            {
                while (letter(*p) || isdigit(*p))
                {
                    ++p;
                }
            }
            else if (isdigit(*q))
            {
                bool decimal = *q != '0' || !strchr("bBoOxX", *p);
                while (letter(*p) || isdigit(*p) || (*p == '.' && p[1] != '.') || (decimal && (p[-1] == 'e' || p[-1] == 'E') && (*p == '+' || *p == '-')))
                {
                    ++p;
                }
            }
            else if (*q == '\'')
            {
                escape(&p);
                require(*p++ == '\'', end, "character");
            }
            else
            {
                require(strchr("()[]{}.,;:+-*/%|&^!~<>@=", *q) != NULL, end, "character outside corpus");
                if (*q == ';')
                {
                    require(semi != line, end, "two statements on line");
                    semi = line;
                }
                if ((*p == *q && strchr(".<>", *q)) || (*p == '=' && strchr("<>=!+-*/%|^&", *q)) || (*q == '=' && *p == '>'))
                {
                    if (*p++ == *q && (*q == '<' || *q == '>') && *p == '=')
                    {
                        ++p;
                    }
                }
            }
            require(p - q <= 63, end, "token too long");
            memcpy(tokens[end].text, q, (size_t)(p - q));
            tokens[end++].text[p - q] = 0;
        }
    }
    tokens[end].line = line;
    tokens[end].text[0] = 0;
}
static int type_id(const char* s)
{
    int t = 0;
    for (int i = 1; i < RECORD; ++i)
    {
        if (!strcmp(primitive[i], s))
        {
            t = i;
        }
    }
    for (unsigned i = 0; !t && i < nrecord; ++i)
    {
        if (!strcmp(records[i].name, s))
        {
            t = (int)i + RECORD;
        }
    }
    return t;
}
static bool real(int t)
{
    return t == F32 || t == F64;
}
static bool negative_type(int t)
{
    return t >= S8 && t <= S64 && !(t & 1);
}
static unsigned size_of(int t)
{
    unsigned bytes = 0;
    if (t & SLICE)
    {
        bytes = 16;
    }
    else if (t >= RECORD && t < RECORD + (int)nrecord)
    {
        bytes = records[t - RECORD].size;
    }
    else if (t == BOOL)
    {
        bytes = 1;
    }
    else if (real(t))
    {
        bytes = t == F32 ? 4 : 8;
    }
    else if (t >= U8 && t <= S64)
    {
        bytes = 1u << ((t - 1) / 2);
    }
    else
    {
        reject(at, "scalar or record required");
    }
    return bytes;
}
static uint64_t mask_of(int t)
{
    return UINT64_MAX >> (64u - size_of(t) * 8u);
}
static int64_t signed_value(uint64_t a, int t)
{
    uint64_t sign = UINT64_C(1) << (size_of(t) * 8 - 1);
    return (int64_t)((a ^ sign) - sign);
}
static double as_float(uint64_t v, int t)
{
    double x;
    if (t == F32)
    {
        float y;
        memcpy(&y, &v, 4);
        x = y;
    }
    else
    {
        memcpy(&x, &v, 8);
    }
    return x;
}
static uint64_t packed(double x, int t)
{
    uint64_t v = 0;
    if (t == F32)
    {
        float y = (float)x;
        memcpy(&v, &y, 4);
    }
    else
    {
        memcpy(&v, &x, 8);
    }
    return v;
}
static uint64_t convert(uint64_t v, int from, int to)
{
    uint64_t bits = v;
    if (negative_type(from))
    {
        bits = (uint64_t)signed_value(v, from);
    }
    if (real(to))
    {
        double x;
        if (real(from))
        {
            x = as_float(v, from);
        }
        else if (negative_type(from))
        {
            x = (double)(int64_t)bits;
        }
        else
        {
            x = (double)bits;
        }
        bits = packed(x, to);
    }
    else if (to == BOOL)
    {
        bits = real(from) ? as_float(v, from) != 0 : v != 0;
    }
    else if (real(from))
    {
        reject(at, "float to integer outside reference domain");
    }
    else
    {
        bits &= mask_of(to);
    }
    return bits;
}
static _Noreturn void fail_at(int i)
{
    trap = (unsigned)(i - begin + 1);
    longjmp(handler, 1);
}
static int level(int i)
{
    int p = 0;
    if (is(i, "or") || is(i, "and"))
    {
        p = 1;
    }
    else if (is(i, "==") || is(i, "!=") || is(i, "<") || is(i, ">") || is(i, "<=") || is(i, ">="))
    {
        p = 2;
    }
    else if (is(i, "+") || is(i, "-") || is(i, "|") || is(i, "^"))
    {
        p = 3;
    }
    else if (is(i, "*") || is(i, "/") || is(i, "%") || is(i, "<<") || is(i, ">>") || is(i, "&"))
    {
        p = 4;
    }
    return p;
}
static uint64_t calculate(int i, int t, uint64_t a, uint64_t b)
{
    char op = word(i)[0];
    unsigned width = size_of(t) * 8;
    bool sign = negative_type(t);
    uint64_t m = mask_of(t);
    int64_t x = signed_value(a, t), y = signed_value(b, t);
    uint64_t value = 0;
    bool less = sign ? x < y : a < b;
    bool equal = a == b;
    if (real(t))
    {
        double l = as_float(a, t), r = as_float(b, t);
        less = l < r;
        equal = l == r;
        if (level(i) == 2)
        {
            value = is(i, "<") ? less : is(i, "==") ? equal : is(i, "!=") ? l != r : is(i, "<=") ? l <= r : is(i, ">=") ? l >= r : l > r;
        }
        else
        {
            require(strchr("+-*/", op) != NULL, i, "floating operator");
            if (t == F32)
            {
                float f = (float)l, g = (float)r;
                value = packed(op == '+' ? f + g : op == '-' ? f - g : op == '*' ? f * g : f / g, t);
            }
            else
            {
                value = packed(op == '+' ? l + r : op == '-' ? l - r : op == '*' ? l * r : l / r, t);
            }
        }
    }
    else if (level(i) == 2)
    {
        value = is(i, "<") ? less : is(i, "==") ? equal : is(i, "!=") ? !equal : is(i, "<=") ? (less || equal) : is(i, ">=") ? !less : (!less && !equal);
    }
    else
    {
        switch (op)
        {
            case '+':
                value = a + b;
                break;
            case '-':
                value = a - b;
                break;
            case '*':
                value = a * b;
                break;
            case '&':
                value = a & b;
                break;
            case '^':
                value = a ^ b;
                break;
            case '|':
                value = a | b;
                break;
            case 'a':
                value = a && b;
                break;
            case 'o':
                value = a || b;
                break;
            case '<':
                value = b >= width ? 0 : a << b;
                break;
            case '>':
                if (sign)
                {
                    value = (uint64_t)(x >> (b >= width ? width - 1 : b));
                }
                else
                {
                    value = b >= width ? 0 : a >> b;
                }
                break;
            case '/':
            case '%':
                if (!b)
                {
                    fail_at(i);
                }
                if (sign)
                {
                    __int128 q = (__int128)x / y;
                    value = (uint64_t)(op == '/' ? q : (__int128)x - q * y);
                }
                else
                {
                    value = op == '/' ? a / b : a % b;
                }
                break;
            default:
                reject(i, "unexpected operator");
        }
    }
    return value & m;
}
static uint64_t number(int i, int t)
{
    const char* s = word(i);
    uint64_t value = 0;
    if (s[0] == '\'')
    {
        const unsigned char* p = (const unsigned char*)s + 1;
        value = escape(&p);
    }
    else
    {
        char digits[64];
        unsigned n = 0;
        while (*s)
        {
            if (*s != '_')
            {
                digits[n++] = *s;
            }
            else
            {
                require(n && isxdigit(digits[n - 1]) && isxdigit(s[1]), i, "digit separator");
            }
            ++s;
        }
        digits[n] = 0;
        char* rest;
        int base = 10;
        s = digits;
        if (n >= 2 && s[0] == '0')
        {
            int prefix = tolower(s[1]);
            base = prefix == 'x' ? 16 : prefix == 'b' ? 2 : prefix == 'o' ? 8 : 10;
            if (base != 10)
            {
                s += 2;
            }
        }
        errno = 0;
        if (real(t) && base == 10)
        {
            value = packed(t == F32 ? strtof(s, &rest) : strtod(s, &rest), t);
        }
        else
        {
            value = strtoull(s, &rest, base);
        }
        require(rest != s && !*rest && errno != ERANGE, i, "literal");
    }
    return value & mask_of(t);
}
static int parse_type(unsigned* count)
{
    int flags = 0;
    if (take("["))
    {
        if (take(".."))
        {
            need("u32");
            flags = SLICE;
        }
        else
        {
            require(count != NULL, at, "array");
            *count = (unsigned)number(at++, U32);
            require(*count > 0 && *count <= HEAP, at - 1, "array bound");
            flags = ARRAY;
        }
        need("]");
    }
    int t = type_id(word(at));
    require(t != 0, at, "unknown type");
    ++at;
    return flags | t;
}
static int bind(int i, int type, unsigned length, bool writable)
{
    for (int j = 0; j < variables; ++j)
    {
        require(strcmp(word(i), names[j].name) != 0, i, "duplicate binding");
    }
    require(variables < MAX_NAMES, i, "too many variables");
    Binding* v = &names[variables];
    *v = (Binding){.type = type, .length = length, .writable = writable, .visible = true, .depth = depth};
    strcpy(v->name, word(i));
    int slot = variables++;
    return slot;
}
static int resolve(int i)
{
    int j = 0;
    while (j < variables && strcmp(names[j].name, word(i)))
    {
        ++j;
    }
    require(j < variables && names[j].visible, i, "unknown binding");
    return j;
}
static int new_value(int i, int t, int l, int r)
{
    require(node_count + 1 < MAX_NODES, i, "expression storage");
    int n = ++node_count;
    nodes[n] = (Value){.token = i, .type = t, .lhs = l, .rhs = r};
    return n;
}
static int parse_value(int precedence, unsigned nest);
static int type_expression(int n, int wanted);
static int typed(int n, int wanted)
{
    int t = type_expression(n, wanted);
    require(!wanted || t == wanted, nodes[n].token, "type mismatch");
    return t;
}
static bool literal(int i)
{
    return isdigit(word(i)[0]) || word(i)[0] == '\'';
}
static int primary(unsigned nest)
{
    int i = at++, n = 0;
    require(nest <= 64, i, "expression depth");
    const char* s = word(i);
    if (is(i, "("))
    {
        n = parse_value(1, nest + 1);
        need(")");
    }
    else if (is(i, "-") || is(i, "!") || is(i, "~"))
    {
        n = new_value(i, 0, primary(nest + 1), 0);
    }
    else if (is(i, "if"))
    {
        need("(");
        int pred = parse_value(1, nest + 1);
        need(")");
        int yes = parse_value(1, nest + 1);
        need("else");
        int no = parse_value(1, nest + 1);
        n = new_value(i, 0, yes, no);
        nodes[n].extra = pred;
    }
    else if (literal(i))
    {
        n = new_value(i, 0, 0, 0);
    }
    else if (is(i, "true") || is(i, "false"))
    {
        n = new_value(i, BOOL, 0, 0);
        nodes[n].bits = is(i, "true");
    }
    else if (take("("))
    {
        int conversion = type_id(s);
        if (conversion)
        {
            n = new_value(i, conversion, parse_value(1, nest + 1), 0);
            need(")");
            require(conversion < RECORD, i, "record conversion");
        }
        else
        {
            unsigned k = 0;
            while (k < nimport && strcmp(s, imports[k].name))
            {
                ++k;
            }
            require(k < nimport, i, "missing declaration");
            Import* f = &imports[k];
            n = new_value(i, f->result, 0, 0);
            nodes[n].extra = (int)k;
            int* tail = &nodes[n].lhs;
            for (unsigned j = 0; j < f->count; ++j)
            {
                if (j)
                {
                    need(",");
                }
                int arg = parse_value(1, nest + 1);
                typed(arg, f->args[j]);
                *tail = arg;
                tail = &nodes[arg].link;
            }
            need(")");
        }
    }
    else
    {
        int slot = resolve(i);
        n = new_value(i, names[slot].type, 0, 0);
        nodes[n].extra = slot;
        while (is(at, "[") || is(at, "."))
        {
            int op = at++;
            int t = nodes[n].type;
            if (is(op, "["))
            {
                require(t & (SLICE | ARRAY), op, "index on scalar");
                int index = parse_value(1, nest + 1);
                typed(index, U32);
                need("]");
                n = new_value(op, t & KIND, n, index);
            }
            else if (t & (SLICE | ARRAY))
            {
                need("count");
                n = new_value(op, U32, n, 0);
                nodes[n].extra = -1;
            }
            else
            {
                require(t >= RECORD, op, "field on scalar");
                Record* r = &records[t - RECORD];
                unsigned f = r->start;
                while (f < r->end && strcmp(fields[f].name, word(at)))
                {
                    ++f;
                }
                require(f < r->end, at, "unknown field");
                ++at;
                n = new_value(op, fields[f].type, n, 0);
                nodes[n].extra = (int)f;
            }
        }
    }
    return n;
}
static int parse_value(int precedence, unsigned nest)
{
    int root = primary(nest);
    int prev = 0;
    while (level(at) >= precedence)
    {
        int i = at++, rank = level(i);
        if (rank == 2)
        {
            require(level(prev) != 2 || prev == 0, i, "chained comparison");
        }
        if (rank == 1 && prev && level(prev) == 1)
        {
            require(is(prev, word(i)), i, "mixed logical operators");
        }
        int right = parse_value(rank + 1, nest + 1);
        root = new_value(i, 0, root, right);
        prev = i;
    }
    return root;
}
// Find a type witness before adapting untyped literal subtrees.
static int witness(int n)
{
    Value* v = &nodes[n];
    int t = v->type;
    if (!t)
    {
        int i = v->token;
        if (is(i, "!") || level(i) == 2 || level(i) == 1)
        {
            t = BOOL;
        }
        else if (v->lhs)
        {
            t = witness(v->lhs);
            if (!t && v->rhs)
            {
                t = witness(v->rhs);
            }
        }
    }
    return t;
}
static int type_expression(int n, int wanted)
{
    Value* v = &nodes[n];
    int i = v->token;
    if (!v->type && literal(i))
    {
        const char* s = word(i);
        bool decimal = strpbrk(s, ".eE") && !strpbrk(s, "xX") && s[0] != '\'';
        v->type = wanted ? wanted : decimal ? F32 : S32;
        require(v->type < RECORD && v->type != BOOL && (!decimal || real(v->type)), i, "literal type");
        v->bits = number(i, v->type);
    }
    else if (!v->type)
    {
        bool cmp = level(i) == 2, logic = level(i) == 1 || is(i, "!");
        int t = logic ? BOOL : witness(v->lhs);
        if (!t && v->rhs)
        {
            t = witness(v->rhs);
        }
        if (!t && !cmp)
        {
            t = wanted;
        }
        t = typed(v->lhs, t);
        if (v->rhs)
        {
            typed(v->rhs, t);
        }
        if (v->extra)
        {
            typed(v->extra, BOOL);
        }
        require(t && t < RECORD, i, "scalar operator");
        if (!is(i, "if"))
        {
            require(!real(t) || cmp || is(i, "+") || is(i, "-") || is(i, "*") || is(i, "/"), i, "float operator");
            require(t != BOOL || is(i, "==") || is(i, "!=") || logic || is(i, "|") || is(i, "^") || is(i, "&"), i, "bool operator");
        }
        v->type = cmp ? BOOL : t;
    }
    else if (v->lhs && type_id(word(i)))
    {
        int t = typed(v->lhs, literal(nodes[v->lhs].token) && v->type != BOOL ? v->type : 0);
        require(t && t < RECORD, i, "conversion");
    }
    return v->type;
}

static int instruction(int where, int left, int right, int dest)
{
    require(step_count < TOKEN_LIMIT, at, "tape storage");
    tape[step_count] = (Step){where, left, right, dest};
    int pc = step_count++;
    return pc;
}
static void block(int loop);
static void close_scope(void)
{
    for (int k = 0; k < variables; ++k)
    {
        if (names[k].depth == depth)
        {
            names[k].visible = false;
        }
    }
    --depth;
}
static void statement(int loop)
{
    int i = at;
    if (take("if") || take("loop"))
    {
        need("(");
        int pred = parse_value(1, 1);
        typed(pred, BOOL);
        need(")");
        int branch = instruction(i, 0, pred, 0);
        bool repeats = is(i, "loop");
        block(repeats ? branch : loop);
        if (repeats)
        {
            instruction(i, 0, 0, branch);
        }
        else if (take("else"))
        {
            int after = instruction(i, 0, 0, 0);
            tape[branch].dest = step_count;
            if (is(at, "if"))
            {
                require(++depth <= LIMIT, i, "nesting");
                statement(loop);
                --depth;
            }
            else
            {
                block(loop);
            }
            branch = after;
        }
        tape[branch].dest = step_count;
    }
    else if (take("switch"))
    {
        need("(");
        int test = parse_value(1, 1);
        int t = typed(test, 0);
        require(t >= U8 && t <= S64, i, "switch type");
        need(")");
        need("{");
        int tail = -1;
        int first_case = step_count;
        bool fallback = false;
        while (!take("}"))
        {
            require(!fallback, at, "else must be last");
            fallback = take("else");
            int branch = -1;
            if (!fallback)
            {
                int entry = -1;
                do
                {
                    int cond = parse_value(1, 1);
                    typed(cond, t);
                    require(literal(nodes[cond].token), at, "case literal");
                    for (int j = first_case; j < step_count; ++j)
                    {
                        if (tape[j].where == i && tape[j].left)
                        {
                            require(nodes[tape[j].right].bits != nodes[cond].bits, nodes[cond].token, "duplicate case");
                        }
                    }
                    entry = instruction(i, test, cond, entry);
                } while (take(","));
                branch = instruction(i, 0, 0, 0);
                while (entry >= 0)
                {
                    int next = tape[entry].dest;
                    tape[entry].dest = step_count;
                    entry = next;
                }
            }
            need("=>");
            block(loop);
            tail = instruction(i, 0, 0, tail);
            if (branch >= 0)
            {
                tape[branch].dest = step_count;
            }
            take(",");
        }
        require(fallback, i, "nonexhaustive switch");
        while (tail >= 0)
        {
            int next = tape[tail].dest;
            tape[tail].dest = step_count;
            tail = next;
        }
    }
    else if (take("break") || take("continue"))
    {
        require(loop >= 0, i, "loop control");
        instruction(i, 0, 0, loop);
        need(";");
    }
    else if (take("return"))
    {
        int value = 0;
        if (!is(at, ";"))
        {
            value = parse_value(1, 1);
            typed(value, result_type);
        }
        require((value != 0) == (result_type != 0), i, "return type");
        instruction(i, 0, value, 0);
        need(";");
    }
    else if (take("data"))
    {
        int id = at++;
        unsigned length = 0;
        int t = take(":") ? parse_type(&length) : 0;
        need("=");
        int rhs = 0;
        if (take("zero"))
        {
            require(t != 0, i, "untyped zero");
        }
        else
        {
            rhs = parse_value(1, 1);
            t = typed(rhs, t);
            require(t > 0 && t < RECORD, i, "initializer");
        }
        int slot = bind(id, t, length, true);
        instruction(i, slot, rhs, 0);
        need(";");
    }
    else
    {
        int lhs = primary(1);
        if (is(at, ";"))
        {
            require(is(i + 1, "("), i, "call required");
            typed(lhs, 0);
            instruction(i, 0, lhs, 0);
        }
        else
        {
            int op = at++;
            size_t len = strlen(word(op));
            require(is(op, "=") || (len > 1 && word(op)[len - 1] == '=' && strchr("+-*/%&|^<>", word(op)[0])), op, "assignment");
            require(names[resolve(i)].writable, i, "read only");
            int t = nodes[lhs].type;
            require(t && t < RECORD && !(is(nodes[lhs].token, ".") && nodes[lhs].extra == -1), i, "not writable");
            if (len > 1)
            {
                require(!real(t) || strchr("+-*/", word(op)[0]), op, "float operator");
                require(t != BOOL || strchr("&|^", word(op)[0]), op, "bool operator");
            }
            int rhs = parse_value(1, 1);
            typed(rhs, t);
            instruction(op, lhs, rhs, 0);
        }
        need(";");
    }
}
static void block(int loop)
{
    need("{");
    require(++depth <= LIMIT, at, "nesting");
    while (!take("}"))
    {
        statement(loop);
    }
    close_scope();
}
static uint64_t evaluate(int n);
static void* address(int n)
{
    Value* v = &nodes[n];
    int i = v->token;
    void* ptr;
    if (is(i, "["))
    {
        Binding* base = &names[nodes[v->lhs].extra];
        uint64_t index = evaluate(v->rhs);
        if (index >= base->length)
        {
            fail_at(i);
        }
        ptr = heap + base->value + index * size_of(v->type);
    }
    else if (is(i, "."))
    {
        require(v->extra >= 0, i, "slice length is immutable");
        ptr = (unsigned char*)address(v->lhs) + fields[v->extra].offset;
    }
    else
    {
        Binding* b = &names[v->extra];
        if (b->type >= RECORD)
        {
            ptr = heap + b->value;
        }
        else
        {
            ptr = &b->value;
        }
    }
    return ptr;
}
static uint64_t read_value(void* location, int t)
{
    uint64_t v = 0;
    require(t > 0 && t < RECORD, at, "scalar expected");
    memcpy(&v, location, size_of(t));
    return v;
}
// Save only the tape and scalar bindings for callable definitions. No
// recursion: the module can only call a function defined earlier.
typedef struct Frame Frame;
struct Frame
{
    Token* words;
    Binding* values;
    Value* expressions;
    Step* program;
    int start;
    int limit;
    int steps;
    int slots;
};
static Frame saved[32768];
static unsigned level_count;

static Frame active(void)
{
    Frame frame = {tokens, names, nodes, tape, begin, end, step_count, variables};
    return frame;
}
static void enter(Frame f)
{
    tokens = f.words;
    names = f.values;
    nodes = f.expressions;
    tape = f.program;
    begin = f.start;
    end = f.limit;
    step_count = f.steps;
    variables = f.slots;
}
static void* duplicate(const void* ptr, size_t bytes)
{
    void* copy = malloc(bytes + 1);
    require(copy != NULL, at, "saved program");
    memcpy(copy, ptr, bytes);
    return copy;
}
static void remember(void)
{
    bool scalar = result_type && result_type < RECORD;
    for (int j = 0; j < variables; ++j)
    {
        scalar &= names[j].type < RECORD;
    }
    if (scalar)
    {
        require(nimport < 32768, at, "functions");
        Import* signature = &imports[nimport];
        strcpy(signature->name, current);
        signature->result = result_type;
        signature->count = (unsigned)parameters;
        for (int j = 0; j < parameters; ++j)
        {
            signature->args[j] = names[j].type;
        }
        Frame* f = &saved[nimport++];
        *f = active();
        f->words = duplicate(tokens, sizeof(*tokens) * (end + 1));
        f->expressions = duplicate(nodes, sizeof(*nodes) * (node_count + 1));
        f->values = duplicate(names, sizeof(*names) * variables);
        f->program = duplicate(tape, sizeof(*tape) * step_count);
    }
}
static uint64_t interpret(void);
static uint64_t invoke(Value* v)
{
    Frame f = saved[v->extra];
    Frame outer = active();
    require(level_count < 64, v->token, "call depth");
    ++level_count;
    Binding locals[MAX_NAMES];
    memcpy(locals, f.values, (size_t)f.slots * sizeof(*locals));
    f.values = locals;
    int param = 0;
    for (int j = v->lhs; j; j = nodes[j].link)
    {
        locals[param++].value = evaluate(j);
    }
    enter(f);
    uint64_t value = interpret();
    enter(outer);
    --level_count;
    return value;
}
static uint64_t evaluate(int n)
{
    Value* v = &nodes[n];
    int i = v->token;
    uint64_t a = 0;
    if (literal(i) || is(i, "true") || is(i, "false"))
    {
        a = v->bits;
    }
    else if (is(i, "if"))
    {
        a = evaluate(evaluate(v->extra) ? v->lhs : v->rhs);
    }
    else if (is(i, ".") && v->extra == -1)
    {
        a = names[nodes[v->lhs].extra].length;
    }
    else if (is(i, "[") || is(i, "."))
    {
        a = read_value(address(n), v->type);
    }
    else if (!v->rhs && (is(i, "!") || is(i, "~") || is(i, "-")))
    {
        a = evaluate(v->lhs);
        if (is(i, "!"))
        {
            a = !a;
        }
        else if (is(i, "~"))
        {
            a = ~a & mask_of(v->type);
        }
        else if (real(v->type))
        {
            a = packed(-as_float(a, v->type), v->type);
        }
        else
        {
            a = (0 - a) & mask_of(v->type);
        }
    }
    else if (level(i))
    {
        a = evaluate(v->lhs);
        if (!((is(i, "and") && !a) || (is(i, "or") && a)))
        {
            uint64_t b = evaluate(v->rhs);
            a = calculate(i, nodes[v->lhs].type, a, b);
        }
        else
        {
            a = a != 0;
        }
    }
    else if (is(i + 1, "("))
    {
        if (type_id(word(i)))
        {
            a = convert(evaluate(v->lhs), nodes[v->lhs].type, v->type);
        }
        else if (saved[v->extra].words)
        {
            a = invoke(v);
        }
        else if (!strncmp(word(i), "bits_", 5))
        {
            const char* op = word(i) + 5;
            unsigned width = strstr(op, "64") ? 64 : 32;
            uint64_t x = evaluate(v->lhs);
            if (!strncmp(op, "low", 3))
            {
                unsigned k = evaluate(nodes[v->lhs].link) & 255u;
                a = k >= width ? x : x & ((UINT64_C(1) << k) - 1);
            }
            else
            {
                bool pop = !strncmp(op, "pop", 3);
                bool leading = !strncmp(op, "clz", 3);
                a = 0;
                for (unsigned j = 0; j < width; ++j)
                {
                    bool set = (x >> (leading ? width - 1 - j : j)) & 1;
                    if (set && !pop)
                    {
                        break;
                    }
                    a += pop ? set : 1;
                }
            }
        }
        else
        {
            uint32_t acc = 2166136261u;
            for (const char* p = word(i); *p; ++p)
            {
                acc = (acc ^ (unsigned char)*p) * 16777619u;
            }
            for (int j = v->lhs; j; j = nodes[j].link)
            {
                acc = (acc ^ (uint32_t)evaluate(j)) * 16777619u;
            }
            a = (acc ^ (acc >> 16)) & 15;
        }
    }
    else
    {
        a = names[v->extra].value;
    }
    return a;
}
static uint64_t interpret(void)
{
    int pc = 0;
    int previous = -1;
    uint64_t test = 0;
    uint64_t value = 0;
    while (pc < step_count)
    {
        Step s = tape[pc++];
        int i = s.where;
        if (is(i, "if") || is(i, "loop"))
        {
            if (!s.right || !evaluate(s.right))
            {
                pc = s.dest;
            }
            else if (is(i, "loop") && fuel-- == 0)
            {
                trap = UINT32_MAX;
                longjmp(handler, 1);
            }
        }
        else if (is(i, "switch"))
        {
            if (s.left && i != previous)
            {
                test = evaluate(s.left);
            }
            if (!s.left || test == evaluate(s.right))
            {
                pc = s.dest;
                previous = -1;
            }
            else
            {
                previous = i;
            }
        }
        else if (is(i, "break"))
        {
            pc = tape[s.dest].dest;
        }
        else if (is(i, "continue"))
        {
            pc = s.dest;
        }
        else if (is(i, "return"))
        {
            if (s.right)
            {
                value = evaluate(s.right);
            }
            pc = step_count;
        }
        else if (is(i, "data"))
        {
            Binding* v = &names[s.left];
            if (v->type >= RECORD)
            {
                memset(heap + v->value, 0, (size_t)size_of(v->type & KIND) * v->length);
            }
            else
            {
                v->value = s.right ? evaluate(s.right) : 0;
            }
        }
        else
        {
            uint64_t v = evaluate(s.right);
            if (s.left)
            {
                int t = nodes[s.left].type;
                void* ptr = address(s.left);
                if (!is(i, "="))
                {
                    v = calculate(i, t, read_value(ptr, t), v);
                }
                memcpy(ptr, &v, size_of(t));
            }
        }
    }
    return value;
}
static uint64_t sample(unsigned seed, unsigned slot)
{
    uint64_t x = (uint64_t)seed * UINT64_C(0x9e3779b1) + slot;
    x ^= x >> 13;
    x *= UINT64_C(0xd6e8feb86659fd93);
    x ^= x >> 32;
    if (seed == 0)
    {
        x = 0;
    }
    else if (seed == 1)
    {
        x = 1;
    }
    else if (seed < 6)
    {
        x &= 7;
    }
    return x;
}
static unsigned prepare(unsigned seed)
{
    unsigned used = 0, input_bytes = 0;
    for (int i = 0; i < variables; ++i)
    {
        Binding* v = &names[i];
        if (v->type >= RECORD)
        {
            if (v->type & SLICE)
            {
                v->length = seed == 2 ? 0 : 16;
            }
            else if (!(v->type & ARRAY))
            {
                v->length = 1;
            }
            size_t width = size_of(v->type & KIND);
            int t = v->type & KIND;
            Record* r = t >= RECORD ? &records[t - RECORD] : NULL;
            unsigned alignment = r ? r->alignment : (unsigned)width;
            while (used % alignment && used < HEAP)
            {
                heap[used++] = 0;
            }
            size_t bytes = width * v->length;
            require(bytes <= HEAP - used, at, "test memory");
            v->value = used;
            if (i < parameters)
            {
                unsigned step = r ? (width % 2 ? 1 : width % 4 ? 2 : 4) : (unsigned)width;
                for (unsigned j = 0; j < bytes; j += step)
                {
                    uint64_t x = sample(seed, 16 + (used + j) / step);
                    memcpy(heap + used + j, &x, step);
                }
                if (r)
                {
                    for (unsigned k = r->start; k < r->end; ++k)
                    {
                        if (fields[k].type == BOOL)
                        {
                            for (unsigned j = 0; j < v->length; ++j)
                            {
                                heap[used + width * j + fields[k].offset] &= 1;
                            }
                        }
                    }
                }
                input_bytes = used + (unsigned)bytes;
            }
            used += (unsigned)bytes;
        }
        else
        {
            uint64_t v0 = sample(seed, (unsigned)i);
            if (boundary && i < parameters)
            {
                v->value = input[v->type == F32 ? 4 : v->type == F64 ? 5 : (v->type - U8) / 2][i ? seed % EDGE : seed / EDGE];
            }
            else if (real(v->type))
            {
                v->value = packed((double)(int32_t)v0 / 1024.0, v->type);
            }
            else
            {
                v->value = convert(v0, U64, v->type);
            }
        }
    }
    return input_bytes;
}
static void run_case(unsigned seed)
{
    unsigned bytes = prepare(seed);
    Native record = {.seed = seed, .size = bytes};
    static unsigned char snapshot[HEAP];
    if (cases)
    {
        strcpy(record.name, current);
        for (int i = 0; i < parameters; ++i)
        {
            record.args[i] = names[i].value;
            record.length[i] = names[i].length;
        }
        memcpy(snapshot, heap, bytes);
    }
    trap = 0;
    fuel = 2048;
    uint64_t out = 0;
    Frame root = active();
    level_count = 0;
    if (!setjmp(handler))
    {
        out = interpret();
    }
    enter(root);
    uint64_t hash = 0;
    if (!trap)
    {
        for (unsigned j = 0; j < bytes; ++j)
        {
            hash = hash * 131 + heap[j];
        }
    }
    if (!trap && cases)
    {
        record.result = out;
        record.hash = hash;
        require(fwrite(&record, 1, sizeof(record), cases) == sizeof(record) && fwrite(snapshot, 1, bytes, cases) == bytes, at, "write inputs");
    }
    printf("%s %u %u %016" PRIx64 " %016" PRIx64 "\n", current, seed, trap, out, hash);
}
static void check_limits(void)
{
    unsigned entries[3] = {0};
    int indices[3][MAX_NAMES];
    int first = begin;
    for (int i = 5; i < end - 1; ++i)
    {
        require(i - first < 64, i, "statement limit");
        if (is(i, ";") || is(i, "{") || is(i, "}"))
        {
            first = i + 1;
        }
        int bank = -1;
        if (literal(i))
        {
            bank = 2;
        }
        else if (letter(word(i)[0]))
        {
            static const char* const keywords[] = {"data", "if",    "else", "loop", "return", "break",  "continue",
                                                   "true", "false", "zero", "and",  "or",     "switch", "mut"};
            bool reserved = false;
            for (unsigned k = 0; k < sizeof(keywords) / sizeof(*keywords); ++k)
            {
                reserved |= is(i, keywords[k]);
            }
            for (int k = 1; k < RECORD; ++k)
            {
                reserved |= is(i, primitive[k]);
            }
            if (!reserved)
            {
                bank = is(i - 1, ".") ? 1 : 0;
            }
        }
        if (bank >= 0)
        {
            unsigned k = 0;
            while (k < entries[bank] && !is(indices[bank][k], word(i)))
            {
                ++k;
            }
            if (k == entries[bank])
            {
                require(k < MAX_NAMES, i, "dictionary limit");
                indices[bank][entries[bank]++] = i;
            }
        }
    }
}
static void declaration(unsigned runs)
{
    if (take("type"))
    {
        require(nrecord < 32768, at, "records");
        Record* r = &records[nrecord++];
        strcpy(r->name, word(at++));
        need("=");
        need("struct");
        need("{");
        r->start = nfield;
        r->size = 0;
        r->alignment = 1;
        while (!take("}"))
        {
            require(nfield < MAX_FIELDS, at, "fields");
            for (unsigned j = r->start; j < nfield; ++j)
            {
                require(!is(at, fields[j].name), at, "duplicate field");
            }
            Field* f = &fields[nfield++];
            strcpy(f->name, word(at++));
            need(":");
            f->type = parse_type(NULL);
            require(f->type >= U8 && f->type <= BOOL, at, "scalar field type");
            unsigned bytes = size_of(f->type);
            if (bytes > r->alignment)
            {
                r->alignment = bytes;
            }
            f->offset = (r->size + bytes - 1) & -bytes;
            r->size = f->offset + bytes;
            need(",");
        }
        r->end = nfield;
        r->size = (r->size + r->alignment - 1) & -r->alignment;
    }
    else
    {
        need("code");
        strcpy(current, word(at++));
        bool imported = take("[");
        if (imported)
        {
            need("pure");
            need("]");
        }
        need(":");
        need("fn");
        need("(");
        variables = node_count = step_count = 0;
        depth = 0;
        if (!take(")"))
        {
            do
            {
                int id = at++;
                need(":");
                bool mut = take("mut");
                int t = parse_type(NULL);
                require(variables < 8, id, "arguments");
                bind(id, t, 0, mut);
            } while (take(","));
            need(")");
        }
        parameters = variables;
        result_type = is(at, "{") || is(at, ";") ? 0 : parse_type(NULL);
        if (imported)
        {
            need(";");
            require(nimport < 32768, at, "imports");
            Import* f = &imports[nimport++];
            strcpy(f->name, current);
            f->count = (unsigned)parameters;
            f->result = result_type;
            for (int j = 0; j < parameters; ++j)
            {
                f->args[j] = names[j].type;
            }
        }
        else
        {
            begin = at + 1;
            check_limits();
            block(-1);
            remember();
            for (unsigned j = 0; j < runs; ++j)
            {
                run_case(j);
            }
        }
    }
    require(at == end, at, "trailing input");
}
static void process(FILE* in, unsigned runs)
{
    static unsigned char buffer[8u << 20];
    size_t count = 0;
    unsigned line = 1, first = 1;
    int braces = 0;
    bool seen = false;
    while (fgets((char*)buffer + count, (int)(sizeof(buffer) - count - 4), in))
    {
        unsigned char* text = buffer + count;
        size_t length = strlen((char*)text);
        require(length && count + length + 5 < sizeof(buffer), 0, "declaration length");
        unsigned char last = 0;
        for (unsigned char* p = text; *p; ++p)
        {
            if (*p == '/' && p[1] == '/' && (p == text || isspace(p[-1])))
            {
                break;
            }
            if (*p == '\'')
            {
                const unsigned char* q = p + 1;
                escape(&q);
                p = (unsigned char*)q;
                require(*p == '\'', 0, "character");
            }
            else if (*p == '{')
            {
                ++braces;
                seen = true;
            }
            else if (*p == '}')
            {
                --braces;
            }
            if (!isspace(*p))
            {
                last = *p;
            }
        }
        count += length;
        ++line;
        if (!braces && (seen || last == ';'))
        {
            memset(buffer + count, 0, 4);
            tokenize(buffer, first);
            if (end)
            {
                declaration(runs);
            }
            first = line;
            count = 0;
            seen = false;
        }
    }
    require(!ferror(in), 0, "input");
    if (count)
    {
        memset(buffer + count, 0, 4);
        tokenize(buffer, first);
        require(!end, 0, "incomplete declaration");
    }
}
int main(int argc, char** argv)
{
    if (argc < 3 || argc > 4)
    {
        fprintf(stderr, "usage: reference program.bbb cases|edges [normal.bin]\n");
        exit(2);
    }
    source_name = argv[1];
    FILE* in = fopen(source_name, "rb");
    if (!in)
    {
        perror(source_name);
        exit(2);
    }
    if (argc == 4)
    {
        cases = fopen(argv[3], "wb");
        require(cases != NULL, 0, "native cases");
    }
    boundary = !strcmp(argv[2], "edges");
    process(in, boundary ? EDGE * EDGE : (unsigned)strtoul(argv[2], NULL, 10));
    for (unsigned i = 0; i < nimport; ++i)
    {
        free(saved[i].words);
        free(saved[i].values);
        free(saved[i].program);
        free(saved[i].expressions);
    }
    if (cases)
    {
        require(!fclose(cases), 0, "native cases");
    }
    fclose(in);
    return 0;
}
