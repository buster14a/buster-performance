// buster#6135, X0.4: reads Itanium C++ ABI names into rows found by content (equal names and types have equal numbers) and
// writes them back. The writer knows only the rows: it works every substitution (S_, S0_, ...) out again, so that a name
// comes back unchanged only if the rows mean what the name says. usage: names < SYMBOLS   (one a line)
#include <setjmp.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum
{
    N_NONE, N_LIST, N_SOURCE, N_STD, N_ABBREVIATION, N_IN, N_ARGS, N_TAGGED, N_OPERATOR, N_CONVERSION, N_LITERAL_OPERATOR, N_CONSTRUCTOR, N_UNNAMED, N_LAMBDA, N_LOCAL, N_BINDINGS,
    N_BUILTIN, N_WRAP, N_QUALIFIED, N_VENDOR, N_FUNCTION, N_ARRAY, N_MEMBER, N_PARAMETER, N_DECLTYPE, N_VECTOR, N_EXPANSION, N_ELABORATED, N_BITS, N_VENDOR_TYPE,
    N_PACK, N_VALUE, N_CONSTANT, N_ADDRESS, N_CONSTRAINED, N_DECLARED,
    N_ENCODING, N_SPECIAL, N_THUNK, N_CONSTRUCTION, N_GUARD,
    N_EXPRESSION, N_CALL, N_CAST, N_MAKE, N_BRACES, N_FUNCTION_PARAMETER, N_DOT, N_UNRESOLVED, N_FOLD, N_REQUIRES, N_REQUIREMENT, N_TYPE_OPERAND, N_NEW, N_VENDOR_EXPRESSION, N_DESIGNATED,
};

typedef struct Row Row;
struct Row
{
    uint32_t op;
    uint32_t a;
    uint32_t b;
    uint32_t c;
    uint32_t text; // interned
};

static Row* rows;
static uint32_t row_count = 1;
static uint32_t* row_table;
#define ROW_TABLE (1u << 23)
static char* texts;
static uint32_t text_size = 1;
static uint32_t* text_table;
#define TEXT_TABLE (1u << 20)

static uint32_t intern(const char* s, size_t n)
{
    uint32_t h = 2166136261u;
    for (size_t i = 0; i < n; i += 1)
    {
        h = (h ^ (uint8_t)s[i]) * 16777619u;
    }
    uint32_t at = h & (TEXT_TABLE - 1u);
    while (text_table[at] != 0 && (strlen(texts + text_table[at]) != n || memcmp(texts + text_table[at], s, n) != 0))
    {
        at = (at + 1u) & (TEXT_TABLE - 1u);
    }
    if (text_table[at] == 0)
    {
        memcpy(texts + text_size, s, n);
        texts[text_size + n] = '\0';
        text_table[at] = text_size;
        text_size += (uint32_t)n + 1u;
    }
    return text_table[at];
}

static uint32_t make(uint32_t op, uint32_t a, uint32_t b, uint32_t c, uint32_t text)
{
    const Row r = { op, a, b, c, text };
    uint64_t h = 1469598103934665603u;
    for (uint32_t i = 0; i < 5u; i += 1)
    {
        h = (h ^ ((const uint32_t*)&r)[i]) * 1099511628211u;
    }
    uint32_t at = (uint32_t)(h ^ (h >> 29)) & (ROW_TABLE - 1u);
    while (row_table[at] != 0 && memcmp(&rows[row_table[at]], &r, sizeof(r)) != 0)
    {
        at = (at + 1u) & (ROW_TABLE - 1u);
    }
    if (row_table[at] == 0)
    {
        rows[row_count] = r;
        row_table[at] = row_count++;
    }
    return row_table[at];
}

static uint32_t text_row(uint32_t op, const char* s, size_t n)
{
    return make(op, 0, 0, 0, intern(s, n));
}

// ---------------------------------------------------------------------------
// Reading
// ---------------------------------------------------------------------------

static const char* p;
static const char* start;
static uint32_t subs[4096];
static uint32_t sub_count;
static jmp_buf giveup;
static const char* why;
static uint32_t why_at;

__attribute__((noreturn)) static void fail(const char* reason)
{
    why = reason;
    why_at = (uint32_t)(p - start);
    longjmp(giveup, 1);
}

static uint32_t remember(uint32_t n)
{
    subs[sub_count++] = n;
    return n;
}

static void want(char c)
{
    if (*p != c)
    {
        fail("another letter expected");
    }
    p += 1;
}

static uint32_t read_type(void);
static uint32_t read_expression(void);
static uint32_t read_encoding(void);
static uint32_t read_name(uint32_t* qualifiers);
static uint32_t read_args(void);

static bool digit(char c)
{
    return c >= '0' && c <= '9';
}

static uint32_t span(const char* from)
{
    return intern(from, (size_t)(p - from));
}

// <number>, with n for minus, kept as text.
static uint32_t read_number(void)
{
    const char* const from = p;
    p += *p == 'n';
    while (digit(*p))
    {
        p += 1;
    }
    return span(from);
}

static uint32_t append(uint32_t list, uint32_t item)
{
    return make(N_LIST, list, item, 0, 0);
}

static uint32_t read_source(void)
{
    char* end;
    const unsigned long n = strtoul(p, &end, 10);
    if (end == p || strlen(end) < n)
    {
        fail("a name's length");
    }
    p = end + n;
    return text_row(N_SOURCE, end, n);
}

static uint32_t read_tags(uint32_t name)
{
    while (*p == 'B')
    {
        p += 1;
        name = make(N_TAGGED, name, read_source(), 0, 0);
    }
    return name;
}

static const char* const operators = " nw na dl da aw ng ad de co pl mi ml dv rm an or eo aS pL mI mL dV rM aN oR eO ls rs lS rS eq ne lt gt le ge ss nt aa oo pp mm cm pm pt cl ix qu ps ";
static bool is_operator(const char* s)
{
    char find[5] = { ' ', s[0], s[0] != '\0' ? s[1] : '\0', ' ', '\0' };
    return s[0] >= 'a' && s[0] <= 'z' && strstr(operators, find) != NULL;
}

static uint32_t read_template_declarations(void);

static uint32_t read_unqualified(void)
{
    uint32_t n;
    if (*p == 'L' && digit(p[1]))
    {
        // Internal linkage.
        p += 1;
        n = make(N_TAGGED, read_source(), 0, 'L', 0);
    }
    else if (*p == 'F')
    {
        // A friend whose constraints depend on the class around it.
        p += 1;
        n = make(N_TAGGED, read_unqualified(), 0, 'F', 0);
    }
    else if (digit(*p))
    {
        n = read_source();
    }
    else if (*p == 'C' && (p[1] >= '1' && p[1] <= '5'))
    {
        n = text_row(N_CONSTRUCTOR, p, 2);
        p += 2;
    }
    else if (*p == 'C' && p[1] == 'I')
    {
        // The class it comes from is written as a name, so it doesn't become a substitution (g++ writes a type, which does).
        uint32_t q;
        const uint32_t kind = intern(p, 3);
        p += 3;
        n = make(N_CONSTRUCTOR, read_name(&q), 0, 0, kind);
    }
    else if (*p == 'D' && (p[1] >= '0' && p[1] <= '5'))
    {
        n = text_row(N_CONSTRUCTOR, p, 2);
        p += 2;
    }
    else if (*p == 'D' && p[1] == 'C')
    {
        uint32_t list = 0;
        p += 2;
        while (*p != 'E')
        {
            list = append(list, read_source());
        }
        p += 1;
        n = make(N_BINDINGS, list, 0, 0, 0);
    }
    else if (*p == 'U' && p[1] == 't')
    {
        p += 2;
        const uint32_t number = read_number();
        want('_');
        n = make(N_UNNAMED, 0, 0, 0, number);
    }
    else if (*p == 'U' && p[1] == 'l')
    {
        uint32_t list = 0;
        p += 2;
        const uint32_t declared = read_template_declarations();
        while (*p != 'E')
        {
            list = append(list, read_type());
        }
        p += 1;
        const uint32_t number = read_number();
        want('_');
        n = make(N_LAMBDA, list, declared, 0, number);
    }
    else if (*p == 'c' && p[1] == 'v')
    {
        p += 2;
        n = make(N_CONVERSION, read_type(), 0, 0, 0);
    }
    else if (*p == 'l' && p[1] == 'i')
    {
        p += 2;
        n = make(N_LITERAL_OPERATOR, read_source(), 0, 0, 0);
    }
    else if (is_operator(p))
    {
        n = text_row(N_OPERATOR, p, 2);
        p += 2;
    }
    else
    {
        fail("an unqualified name");
    }
    return read_tags(n);
}

static uint32_t overloads; // templates that a name spells out though one of the same name is a candidate already

// The template NAME, about to be followed by its arguments. A row stands for a declaration, and a name's text can't tell
// two overloads apart, but its spelling can: the same declaration would have been a substitution.
static uint32_t declared_template(uint32_t name)
{
    for (uint32_t i = 0; i < sub_count; i += 1)
    {
        if (subs[i] == name)
        {
            const Row r = rows[name];
            name = make(r.op, r.a, r.b, r.c + 1u, r.text);
            overloads += 1;
            i = UINT32_MAX;
        }
    }
    return name;
}

static uint32_t standard(void)
{
    return make(N_STD, 0, 0, 0, 0);
}

static uint32_t read_substitution(void)
{
    uint32_t result = 0;
    p += 1;
    if (*p == '_')
    {
        p += 1;
        result = sub_count != 0 ? subs[0] : 0;
    }
    else if (digit(*p) || (*p >= 'A' && *p <= 'Z'))
    {
        uint32_t n = 0;
        while (*p != '_')
        {
            n = n * 36u + (uint32_t)(digit(*p) ? *p - '0' : *p - 'A' + 10);
            p += 1;
        }
        p += 1;
        result = n + 1u < sub_count ? subs[n + 1u] : 0;
    }
    else if (strchr("absiod", *p) != NULL)
    {
        result = text_row(N_ABBREVIATION, p, 1);
        p += 1;
        // A tag makes another name of it.
        const uint32_t tagged = read_tags(result);
        result = tagged != result ? remember(tagged) : result;
    }
    else if (*p == 't')
    {
        p += 1;
        result = standard();
    }
    if (result == 0)
    {
        fail("a substitution");
    }
    return result;
}

static uint32_t read_nested(uint32_t* qualifiers)
{
    const char* const from = p;
    p += 1;
    while (*p == 'r' || *p == 'V' || *p == 'K')
    {
        p += 1;
    }
    if ((*p == 'R' || *p == 'O' || *p == 'H') && p[1] != 'E')
    {
        p += 1;
    }
    *qualifiers = p > from + 1 ? intern(from + 1, (size_t)(p - from - 1)) : 0;
    uint32_t n = 0;
    while (*p != 'E')
    {
        bool candidate = true;
        if (*p == 'S')
        {
            n = read_substitution();
            candidate = false;
        }
        else if (*p == 'I')
        {
            n = make(N_ARGS, n, read_args(), 0, 0);
        }
        else if (*p == 'T')
        {
            n = read_type();
            candidate = false;
        }
        else if (*p == 'D' && (p[1] == 't' || p[1] == 'T'))
        {
            n = read_type();
            candidate = false;
        }
        else
        {
            const uint32_t part = read_unqualified();
            n = n != 0 ? make(N_IN, n, part, 0, 0) : part;
            n = *p == 'I' && rows[n].op == N_IN ? declared_template(n) : n;
        }
        // The whole name is a candidate only as a type, which read_type adds.
        if (candidate && *p != 'E')
        {
            remember(n);
        }
    }
    p += 1;
    return n;
}

static uint32_t read_discriminator(void)
{
    uint32_t result = 0;
    const char* const from = p;
    if (*p == '_' && digit(p[1]))
    {
        p += 2;
        result = span(from);
    }
    else if (*p == '_' && p[1] == '_' && digit(p[2]))
    {
        p += 2;
        while (*p != '_')
        {
            p += 1;
        }
        p += 1;
        result = span(from);
    }
    return result;
}

static uint32_t read_name(uint32_t* qualifiers)
{
    uint32_t n;
    *qualifiers = 0;
    if (*p == 'N')
    {
        n = read_nested(qualifiers);
    }
    else if (*p == 'Z')
    {
        p += 1;
        const uint32_t function = read_encoding();
        want('E');
        if (*p == 's')
        {
            p += 1;
            n = make(N_LOCAL, function, 0, 0, read_discriminator());
        }
        else
        {
            uint32_t argument = 0;
            uint32_t inner = 0;
            if (*p == 'd')
            {
                const char* const from = p;
                p += 1;
                read_number();
                want('_');
                argument = span(from);
            }
            const uint32_t name = read_name(&inner);
            n = make(N_LOCAL, function, name, argument, read_discriminator());
            n = inner != 0 ? make(N_LOCAL, n, 0, inner, 0) : n;
        }
    }
    else if (*p == 'S' && p[1] != 't')
    {
        n = read_substitution();
        if (*p == 'I')
        {
            n = make(N_ARGS, n, read_args(), 0, 0);
        }
    }
    else
    {
        if (*p == 'S')
        {
            p += 2;
            n = make(N_IN, standard(), read_unqualified(), 0, 0);
        }
        else
        {
            n = read_unqualified();
        }
        if (*p == 'I')
        {
            n = rows[n].op == N_IN ? declared_template(n) : n;
            remember(n);
            n = make(N_ARGS, n, read_args(), 0, 0);
        }
    }
    return n;
}

static uint32_t read_literal(void)
{
    uint32_t n;
    p += 1;
    if (*p == '_' && p[1] == 'Z')
    {
        p += 2;
        n = make(N_ADDRESS, read_encoding(), 0, 0, 0);
        want('E');
    }
    else
    {
        const uint32_t type = read_type();
        const char* const from = p;
        while (*p != 'E')
        {
            if (*p == '\0')
            {
                fail("a constant");
            }
            p += 1;
        }
        n = make(N_CONSTANT, type, 0, 0, span(from));
        p += 1;
    }
    return n;
}

// T[y n t p k]: a template parameter's declaration in front of an argument, or in a generic lambda.
static uint32_t read_template_declaration(void)
{
    const uint32_t kind = intern(p, 2);
    uint32_t a = 0;
    uint32_t b = 0;
    p += 2;
    switch (p[-1])
    {
        case 'y': break;
        case 'n': a = read_type(); break;
        case 'k':
        {
            uint32_t q = 0;
            a = read_name(&q);
            break;
        }
        case 't':
            while (*p != 'E')
            {
                a = append(a, read_template_declaration());
            }
            p += 1;
            break;
        case 'p': a = read_template_declaration(); break;
        default: fail("a template parameter's declaration");
    }
    return make(N_DECLARED, a, b, 0, kind);
}

static bool starts_declaration(void)
{
    return *p == 'T' && p[1] != '\0' && strchr("yntpk", p[1]) != NULL;
}

static uint32_t read_template_declarations(void)
{
    uint32_t list = 0;
    while (starts_declaration())
    {
        list = append(list, read_template_declaration());
    }
    return list;
}

static uint32_t read_argument(void)
{
    uint32_t n;
    if (starts_declaration())
    {
        const uint32_t d = read_template_declaration();
        n = make(N_CONSTRAINED, d, read_argument(), 0, 0);
    }
    else if (*p == 'X')
    {
        p += 1;
        n = make(N_VALUE, read_expression(), 0, 0, 0);
        want('E');
    }
    else if (*p == 'L')
    {
        n = read_literal();
    }
    else if (*p == 'J')
    {
        uint32_t list = 0;
        p += 1;
        while (*p != 'E')
        {
            list = append(list, read_argument());
        }
        p += 1;
        n = make(N_PACK, list, 0, 0, 0);
    }
    else
    {
        n = read_type();
    }
    return n;
}

static uint32_t read_args(void)
{
    uint32_t list = 0;
    uint32_t constraint = 0;
    p += 1;
    while (*p != 'E')
    {
        if (*p == 'Q')
        {
            p += 1;
            constraint = read_expression();
        }
        else
        {
            list = append(list, read_argument());
        }
    }
    p += 1;
    return make(N_LIST, list, 0, constraint, 1);
}

static uint32_t read_function_type(uint32_t exception, uint32_t kind)
{
    uint32_t list = 0;
    p += 1;
    const bool c_linkage = *p == 'Y';
    p += c_linkage;
    while (*p != 'E' && !((*p == 'R' || *p == 'O') && p[1] == 'E'))
    {
        list = append(list, read_type());
    }
    uint32_t ref = 0;
    if (*p != 'E')
    {
        ref = (uint32_t)*p;
        p += 1;
    }
    p += 1;
    return make(N_FUNCTION, list, exception, ref | (c_linkage ? 256u : 0u), kind);
}

// T_, T0_, or TL0__ and TL0_0_ for a parameter of a template inside another.
static uint32_t read_parameter(bool pack)
{
    const char* const from = p;
    const uint32_t parts = p[1] == 'L' ? 2u : 1u;
    p += parts;
    for (uint32_t i = 0; i < parts; i += 1)
    {
        while (digit(*p))
        {
            p += 1;
        }
        want('_');
    }
    return make(N_PARAMETER, pack, 0, 0, span(from));
}

static uint32_t expansions; // around the current place: a parameter there is a pack, another type than one that isn't

static uint32_t read_type(void)
{
    const char c = *p;
    uint32_t n = 0;
    bool candidate = true;
    if (c != '\0' && strchr("vwbcahstijlmxynofdegz", c) != NULL)
    {
        n = text_row(N_BUILTIN, p, 1);
        p += 1;
        candidate = false;
    }
    else if (c == 'D' && p[1] != '\0' && strchr("defhisuacn", p[1]) != NULL)
    {
        n = text_row(N_BUILTIN, p, 2);
        p += 2;
        candidate = false;
    }
    else if (c == 'D' && (p[1] == 'F' || p[1] == 'B' || p[1] == 'U'))
    {
        const char* const from = p;
        while (*p != '_' && *p != 'x' && *p != 'b')
        {
            p += 1;
        }
        p += 1;
        n = make(N_BITS, 0, 0, 0, span(from));
        candidate = false;
    }
    else if (c == 'r' || c == 'V' || c == 'K')
    {
        const char* const from = p;
        while (*p == 'r' || *p == 'V' || *p == 'K')
        {
            p += 1;
        }
        const uint32_t q = span(from);
        n = make(N_QUALIFIED, read_type(), 0, 0, q);
    }
    else if (c == 'U' && digit(p[1]))
    {
        p += 1;
        const uint32_t name = read_source();
        const uint32_t args = *p == 'I' ? read_args() : 0;
        n = make(N_VENDOR, read_type(), name, args, 0);
    }
    else if (c == 'P' || c == 'R' || c == 'O' || c == 'C' || c == 'G')
    {
        const uint32_t kind = intern(p, 1);
        p += 1;
        n = make(N_WRAP, read_type(), 0, 0, kind);
    }
    else if (c == 'F')
    {
        n = read_function_type(0, 0);
    }
    else if (c == 'D' && p[1] == 'o')
    {
        const uint32_t kind = intern(p, 2);
        p += 2;
        n = read_function_type(0, kind);
    }
    else if (c == 'D' && p[1] == 'O')
    {
        const uint32_t kind = intern(p, 2);
        p += 2;
        const uint32_t e = read_expression();
        want('E');
        n = read_function_type(e, kind);
    }
    else if (c == 'A')
    {
        uint32_t bound = 0;
        uint32_t text = 0;
        p += 1;
        if (digit(*p))
        {
            text = read_number();
        }
        else if (*p != '_')
        {
            bound = read_expression();
        }
        want('_');
        n = make(N_ARRAY, read_type(), bound, 0, text);
    }
    else if (c == 'M')
    {
        p += 1;
        const uint32_t cls = read_type();
        n = make(N_MEMBER, cls, read_type(), 0, 0);
    }
    else if (c == 'T' && (p[1] == 's' || p[1] == 'u' || p[1] == 'e'))
    {
        const uint32_t kind = intern(p, 2);
        uint32_t q;
        p += 2;
        n = make(N_ELABORATED, read_name(&q), 0, 0, kind);
    }
    else if (c == 'T')
    {
        n = read_parameter(expansions != 0);
        if (*p == 'I')
        {
            remember(n);
            n = make(N_ARGS, n, read_args(), 0, 0);
        }
    }
    else if (c == 'D' && p[1] == 'p')
    {
        p += 2;
        expansions += 1;
        n = make(N_EXPANSION, read_type(), 0, 0, 0);
        expansions -= 1;
    }
    else if (c == 'D' && (p[1] == 't' || p[1] == 'T'))
    {
        const uint32_t kind = intern(p, 2);
        p += 2;
        n = make(N_DECLTYPE, read_expression(), 0, 0, kind);
        want('E');
    }
    else if (c == 'D' && p[1] == 'v')
    {
        p += 2;
        const uint32_t count = read_number();
        want('_');
        n = make(N_VECTOR, read_type(), 0, 0, count);
    }
    else if (c == 'u')
    {
        p += 1;
        const uint32_t name = read_source();
        n = make(N_VENDOR_TYPE, name, *p == 'I' ? read_args() : 0, 0, 0);
    }
    else if (c == 'S' && p[1] != 't')
    {
        n = read_substitution();
        candidate = false;
        if (*p == 'I')
        {
            n = make(N_ARGS, n, read_args(), 0, 0);
            candidate = true;
        }
    }
    else if (digit(c) || c == 'N' || c == 'Z' || c == 'S' || (c == 'U' && (p[1] == 'l' || p[1] == 't')) || (c == 'L' && digit(p[1])))
    {
        uint32_t q;
        n = read_name(&q);
    }
    else
    {
        fail("a type");
    }
    return candidate ? remember(n) : n;
}

// ---------------------------------------------------------------------------
// Expressions
// ---------------------------------------------------------------------------

static uint32_t read_simple_id(void)
{
    uint32_t n;
    if (*p == 'o' && p[1] == 'n')
    {
        p += 2;
        n = make(N_UNRESOLVED, read_unqualified(), 0, 0, intern("on", 2));
    }
    else if (*p == 'd' && p[1] == 'n')
    {
        p += 2;
        n = make(N_UNRESOLVED, digit(*p) ? read_source() : read_type(), 0, 0, intern("dn", 2));
    }
    else
    {
        n = read_tags(read_source());
    }
    return *p == 'I' ? make(N_ARGS, n, read_args(), 0, 0) : n;
}

static uint32_t read_until_end(uint32_t (*item)(void))
{
    uint32_t list = 0;
    while (*p != 'E')
    {
        list = append(list, item());
    }
    p += 1;
    return list;
}

static uint32_t read_requirement(void)
{
    uint32_t n;
    const char kind = *p;
    p += 1;
    if (kind == 'X')
    {
        const uint32_t e = read_expression();
        const bool none = *p == 'N';
        uint32_t constraint = 0;
        p += none;
        if (*p == 'R')
        {
            uint32_t q;
            p += 1;
            constraint = read_name(&q);
        }
        n = make(N_REQUIREMENT, e, constraint, none, intern("X", 1));
    }
    else if (kind == 'T')
    {
        n = make(N_REQUIREMENT, read_type(), 0, 0, intern("T", 1));
    }
    else if (kind == 'Q')
    {
        n = make(N_REQUIREMENT, read_expression(), 0, 0, intern("Q", 1));
    }
    else
    {
        fail("a requirement");
    }
    return n;
}

static uint32_t read_expression(void)
{
    uint32_t n = 0;
    const char a = p[0];
    const char b = a != '\0' ? p[1] : '\0';
#define IS(x, y) (a == (x) && b == (y))
    const uint32_t code = a != '\0' ? intern(p, 2) : 0;
    if (a == 'L')
    {
        n = read_literal();
    }
    else if (a == 'T' && (b == '_' || digit(b) || b == 'L'))
    {
        // In an expression a template's parameter is no candidate for a substitution.
        n = read_parameter(false);
    }
    else if (IS('f', 'p') || (IS('f', 'L') && digit(p[2])))
    {
        // A function's parameter.
        const char* const from = p;
        while (*p != '_')
        {
            p += 1;
        }
        p += 1;
        n = make(N_FUNCTION_PARAMETER, 0, 0, 0, span(from));
    }
    else if (digit(a) || IS('o', 'n') || IS('d', 'n'))
    {
        n = read_simple_id();
    }
    else if (IS('g', 's'))
    {
        p += 2;
        n = make(N_EXPRESSION, append(0, read_expression()), 0, 0, code);
    }
    else if (IS('s', 'r'))
    {
        uint32_t type = 0;
        uint32_t levels = 0;
        uint32_t kind;
        p += 2;
        if (*p == 'N')
        {
            p += 1;
            kind = intern("srN", 3);
            type = read_type();
            type = *p == 'I' ? remember(make(N_ARGS, type, read_args(), 0, 0)) : type;
            while (*p != 'E')
            {
                levels = append(levels, read_simple_id());
            }
            p += 1;
        }
        else if (digit(*p))
        {
            kind = intern("sr.", 3);
            while (*p != 'E')
            {
                levels = append(levels, read_simple_id());
            }
            p += 1;
        }
        else
        {
            kind = intern("sr", 2);
            type = read_type();
        }
        n = make(N_UNRESOLVED, type, levels, read_simple_id(), kind);
    }
    else if (IS('c', 'l') || IS('c', 'p'))
    {
        p += 2;
        n = make(N_CALL, read_until_end(read_expression), 0, 0, code);
    }
    else if (IS('c', 'v'))
    {
        p += 2;
        const uint32_t type = read_type();
        if (*p == '_')
        {
            p += 1;
            n = make(N_CAST, type, read_until_end(read_expression), 1, code);
        }
        else
        {
            n = make(N_CAST, type, read_expression(), 0, code);
        }
    }
    else if (IS('s', 'c') || IS('c', 'c') || IS('d', 'c') || IS('r', 'c'))
    {
        p += 2;
        const uint32_t type = read_type();
        n = make(N_CAST, type, read_expression(), 0, code);
    }
    else if (IS('t', 'l'))
    {
        p += 2;
        const uint32_t type = read_type();
        n = make(N_MAKE, type, read_until_end(read_expression), 0, code);
    }
    else if (IS('i', 'l'))
    {
        p += 2;
        n = make(N_BRACES, read_until_end(read_expression), 0, 0, code);
    }
    else if (IS('d', 'i'))
    {
        p += 2;
        const uint32_t field = read_source();
        n = make(N_DESIGNATED, field, read_expression(), 0, code);
    }
    else if (IS('s', 't') || IS('a', 't') || IS('t', 'i'))
    {
        p += 2;
        n = make(N_TYPE_OPERAND, read_type(), 0, 0, code);
    }
    else if (IS('d', 't') || IS('p', 't'))
    {
        p += 2;
        const uint32_t object = read_expression();
        n = make(N_DOT, object, read_expression(), 0, code);
    }
    else if (IS('s', 'P'))
    {
        p += 2;
        n = make(N_CALL, read_until_end(read_argument), 0, 1, code);
    }
    else if (IS('f', 'l') || IS('f', 'r') || IS('f', 'L') || IS('f', 'R'))
    {
        p += 2;
        const uint32_t how = intern(p, 2);
        p += 2;
        const uint32_t x = read_expression();
        n = make(N_FOLD, x, b == 'L' || b == 'R' ? read_expression() : 0, how, code);
    }
    else if (IS('n', 'w') || IS('n', 'a'))
    {
        uint32_t placed = 0;
        uint32_t init = 0;
        uint32_t has = 0;
        p += 2;
        while (*p != '_')
        {
            placed = append(placed, read_expression());
        }
        p += 1;
        const uint32_t type = read_type();
        if (*p == 'p' && p[1] == 'i')
        {
            p += 2;
            has = 1;
            init = read_until_end(read_expression);
        }
        else
        {
            want('E');
        }
        n = make(N_NEW, placed, type, append(has, init), code);
    }
    else if (IS('r', 'Q') || IS('r', 'q'))
    {
        uint32_t parameters = 0;
        p += 2;
        if (b == 'Q')
        {
            while (*p != '_')
            {
                parameters = append(parameters, read_type());
            }
            p += 1;
        }
        n = make(N_REQUIRES, parameters, read_until_end(read_requirement), 0, code);
    }
    else if (a == 'u')
    {
        p += 1;
        const uint32_t name = read_source();
        n = make(N_VENDOR_EXPRESSION, name, read_until_end(read_argument), 0, 0);
    }
    else if (IS('t', 'r'))
    {
        p += 2;
        n = make(N_EXPRESSION, 0, 0, 0, code);
    }
    else if (IS('s', 'z') || IS('a', 'z') || IS('n', 'x') || IS('t', 'e') || IS('s', 'p') || IS('s', 'Z') || IS('t', 'w') || IS('d', 'l') || IS('d', 'a') || IS('d', 's') || is_operator(p))
    {
        uint32_t count = 2;
        if (strstr(" sz az nx te sp sZ tw dl da aw ng ad de co ps nt pp mm ", (char[]){ ' ', a, b, ' ', '\0' }) != NULL)
        {
            count = 1;
        }
        if (IS('q', 'u'))
        {
            count = 3;
        }
        p += 2;
        // ++x and --x are pp_ and mm_.
        const uint32_t prefix = (IS('p', 'p') || IS('m', 'm')) && *p == '_';
        p += prefix;
        uint32_t list = 0;
        for (uint32_t i = 0; i < count; i += 1)
        {
            list = append(list, read_expression());
        }
        n = make(N_EXPRESSION, list, prefix, 0, code);
    }
    else
    {
        // A name in the form of a declaration's: clang has these for concepts.
        uint32_t q;
        n = make(N_UNRESOLVED, read_name(&q), 0, 0, intern("name", 4));
    }
    return n;
}

static uint32_t read_offset(void)
{
    const char* const from = p;
    if (*p == 'h')
    {
        p += 1;
        read_number();
        want('_');
    }
    else
    {
        want('v');
        read_number();
        want('_');
        read_number();
        want('_');
    }
    return span(from);
}

static uint32_t read_encoding(void)
{
    uint32_t n;
    if (*p == 'T' && p[1] != '\0' && strchr("VTIS", p[1]) != NULL)
    {
        const uint32_t kind = intern(p, 2);
        p += 2;
        n = make(N_SPECIAL, read_type(), 0, 0, kind);
    }
    else if (*p == 'T' && p[1] == 'C')
    {
        p += 2;
        const uint32_t whole = read_type();
        const uint32_t offset = read_number();
        want('_');
        n = make(N_CONSTRUCTION, whole, read_type(), 0, offset);
    }
    else if (*p == 'T' && (p[1] == 'h' || p[1] == 'v'))
    {
        p += 1;
        const uint32_t offset = read_offset();
        n = make(N_THUNK, read_encoding(), offset, 0, 0);
    }
    else if (*p == 'T' && p[1] == 'c')
    {
        p += 2;
        const uint32_t a = read_offset();
        const uint32_t b = read_offset();
        n = make(N_THUNK, read_encoding(), a, b, 0);
    }
    else if ((*p == 'G' && (p[1] == 'V' || p[1] == 'R')) || (*p == 'T' && (p[1] == 'W' || p[1] == 'H' || p[1] == 'A')))
    {
        const uint32_t kind = intern(p, 2);
        const bool counted = p[0] == 'G' && p[1] == 'R';
        const bool argument = p[1] == 'A';
        uint32_t q = 0;
        uint32_t number = 0;
        p += 2;
        const uint32_t name = argument ? read_argument() : read_name(&q);
        if (counted)
        {
            const char* const from = p;
            while (*p != '_')
            {
                p += 1;
            }
            p += 1;
            number = span(from);
        }
        n = make(N_GUARD, name, q, number, kind);
    }
    else
    {
        uint32_t q = 0;
        uint32_t list = 0;
        uint32_t constraint = 0;
        const uint32_t name = read_name(&q);
        while (*p != '\0' && *p != 'E' && *p != '.' && *p != 'Q')
        {
            list = append(list, read_type());
        }
        if (*p == 'Q')
        {
            p += 1;
            constraint = read_expression();
        }
        n = make(N_ENCODING, name, list, append(q, constraint), 0);
    }
    return n;
}

// ---------------------------------------------------------------------------
// Writing
// ---------------------------------------------------------------------------

static char out[1 << 20];
static uint32_t out_size;
static uint32_t* seen; // a row's substitution, plus 1, in this name
static uint32_t* seen_in;
static uint32_t seen_count;
static uint32_t round_number;

static void put(const char* s)
{
    const size_t n = strlen(s);
    memcpy(out + out_size, s, n);
    out_size += (uint32_t)n;
}

static void put_text(uint32_t text)
{
    if (text != 0)
    {
        put(texts + text);
    }
}

static void add(uint32_t n)
{
    if (seen_in[n] != round_number)
    {
        seen_in[n] = round_number;
        seen[n] = ++seen_count;
    }
    else
    {
        seen_count += 0;
    }
}

static bool put_seen(uint32_t n)
{
    const bool result = seen_in[n] == round_number;
    if (result)
    {
        char digits[16];
        uint32_t at = sizeof(digits);
        uint32_t v = seen[n] - 1u;
        digits[--at] = '\0';
        digits[--at] = '_';
        if (v != 0)
        {
            v -= 1;
            do
            {
                const uint32_t d = v % 36u;
                digits[--at] = (char)(d < 10u ? '0' + d : 'A' + d - 10u);
                v /= 36u;
            } while (v != 0);
        }
        put("S");
        put(digits + at);
    }
    return result;
}

static void write_type(uint32_t n);
static void write_expression(uint32_t n);
static void write_encoding(uint32_t n);
static void write_name(uint32_t n, uint32_t qualifiers);
static void write_args(uint32_t n);
static void write_argument(uint32_t n);

static void each(uint32_t list, void (*write)(uint32_t))
{
    if (list != 0)
    {
        each(rows[list].a, write);
        write(rows[list].b);
    }
}

static void write_source(uint32_t n)
{
    char number[16];
    const char* const s = texts + rows[n].text;
    snprintf(number, sizeof(number), "%zu", strlen(s));
    put(number);
    put(s);
}

static void write_declaration(uint32_t n)
{
    const Row r = rows[n];
    const char kind = texts[r.text + 1u];
    put_text(r.text);
    if (kind == 'n')
    {
        write_type(r.a);
    }
    else if (kind == 'k')
    {
        write_name(r.a, 0);
    }
    else if (kind == 't')
    {
        each(r.a, write_declaration);
        put("E");
    }
    else if (kind == 'p')
    {
        write_declaration(r.a);
    }
}

static void write_unqualified(uint32_t n)
{
    const Row r = rows[n];
    switch (r.op)
    {
        case N_SOURCE: write_source(n); break;
        case N_TAGGED:
            if (r.c != 0)
            {
                put(r.c == 'L' ? "L" : "F");
                write_unqualified(r.a);
            }
            else
            {
                write_unqualified(r.a);
                put("B");
                write_source(r.b);
            }
            break;
        case N_OPERATOR: put_text(r.text); break;
        case N_CONSTRUCTOR:
            put_text(r.text);
            if (r.a != 0)
            {
                write_name(r.a, 0);
            }
            break;
        case N_BINDINGS: put("DC"); each(r.a, write_source); put("E"); break;
        case N_UNNAMED: put("Ut"); put_text(r.text); put("_"); break;
        case N_LAMBDA: put("Ul"); each(r.b, write_declaration); each(r.a, write_type); put("E"); put_text(r.text); put("_"); break;
        case N_CONVERSION: put("cv"); write_type(r.a); break;
        case N_LITERAL_OPERATOR: put("li"); write_source(r.a); break;
        default: put("?unqualified?"); break;
    }
}

static bool is_std(uint32_t n)
{
    return rows[n].op == N_STD;
}

// A prefix of a nested name, with everything in front of it.
static void write_prefix(uint32_t n)
{
    const Row r = rows[n];
    if (r.op == N_STD)
    {
        put("St");
    }
    else if (r.op == N_ABBREVIATION)
    {
        put("S");
        put_text(r.text);
    }
    else if (r.op == N_PARAMETER || r.op == N_DECLTYPE)
    {
        write_type(n);
    }
    else if (!put_seen(n))
    {
        if (r.op == N_IN)
        {
            write_prefix(r.a);
            write_unqualified(r.b);
        }
        else if (r.op == N_ARGS)
        {
            write_prefix(r.a);
            write_args(r.b);
        }
        else if (r.op == N_TAGGED && rows[r.a].op == N_ABBREVIATION)
        {
            write_prefix(r.a);
            put("B");
            write_source(r.b);
        }
        else
        {
            write_unqualified(n);
        }
        add(n);
    }
}

static void write_name(uint32_t n, uint32_t qualifiers)
{
    const Row r = rows[n];
    const uint32_t base = r.op == N_ARGS ? r.a : n; // the template, for one with arguments
    const Row b = rows[base];
    const bool nested = qualifiers != 0 || (b.op == N_IN && !is_std(b.a)) || (b.op == N_ARGS);
    if (r.op == N_LOCAL && r.b == 0 && r.c != 0)
    {
        // The qualifiers of a local class's member function.
        const Row in = rows[r.a];
        put("Z");
        write_encoding(in.a);
        put("E");
        put_text(in.c);
        write_name(in.b, r.c);
        put_text(in.text);
    }
    else if (r.op == N_LOCAL)
    {
        put("Z");
        write_encoding(r.a);
        put("E");
        if (r.b == 0)
        {
            put("s");
        }
        else
        {
            put_text(r.c);
            write_name(r.b, 0);
        }
        put_text(r.text);
    }
    else if (nested)
    {
        put("N");
        put_text(qualifiers);
        if (r.op == N_ARGS)
        {
            write_prefix(r.a);
            write_args(r.b);
        }
        else if (r.op == N_IN)
        {
            write_prefix(r.a);
            write_unqualified(r.b);
        }
        else
        {
            write_unqualified(n);
        }
        put("E");
    }
    else if (r.op == N_ARGS)
    {
        if (b.op == N_ABBREVIATION)
        {
            put("S");
            put_text(b.text);
        }
        else if (!put_seen(base))
        {
            if (b.op == N_IN)
            {
                put("St");
                write_unqualified(b.b);
            }
            else if (b.op == N_PARAMETER)
            {
                put_text(b.text);
            }
            else
            {
                write_unqualified(base);
            }
            add(base);
        }
        write_args(r.b);
    }
    else if (r.op == N_IN)
    {
        put("St");
        write_unqualified(r.b);
    }
    else
    {
        write_unqualified(n);
    }
}

static void write_args(uint32_t n)
{
    put("I");
    each(rows[n].a, write_argument);
    if (rows[n].c != 0)
    {
        put("Q");
        write_expression(rows[n].c);
    }
    put("E");
}

static void write_argument(uint32_t n)
{
    const Row r = rows[n];
    switch (r.op)
    {
        case N_CONSTRAINED: write_declaration(r.a); write_argument(r.b); break;
        case N_VALUE: put("X"); write_expression(r.a); put("E"); break;
        case N_CONSTANT: case N_ADDRESS: write_expression(n); break;
        case N_PACK: put("J"); each(r.a, write_argument); put("E"); break;
        default: write_type(n); break;
    }
}

static void write_type(uint32_t n)
{
    const Row r = rows[n];
    bool candidate = true;
    if (r.op == N_BUILTIN || r.op == N_BITS)
    {
        put_text(r.text);
        candidate = false;
    }
    else if (r.op == N_ABBREVIATION)
    {
        put("S");
        put_text(r.text);
        candidate = false;
    }
    else if (put_seen(n))
    {
        candidate = false;
    }
    else
    {
        switch (r.op)
        {
            case N_QUALIFIED: case N_WRAP: put_text(r.text); write_type(r.a); break;
            case N_VENDOR:
                put("U");
                write_source(r.b);
                if (r.c != 0)
                {
                    write_args(r.c);
                }
                write_type(r.a);
                break;
            case N_FUNCTION:
                put_text(r.text);
                if (r.b != 0)
                {
                    write_expression(r.b);
                    put("E");
                }
                put((r.c & 256u) != 0 ? "FY" : "F");
                each(r.a, write_type);
                put((char[]){ (char)(r.c & 255u), '\0' });
                put("E");
                break;
            case N_ARRAY:
                put("A");
                put_text(r.text);
                if (r.b != 0)
                {
                    write_expression(r.b);
                }
                put("_");
                write_type(r.a);
                break;
            case N_MEMBER: put("M"); write_type(r.a); write_type(r.b); break;
            case N_ELABORATED: put_text(r.text); write_name(r.a, 0); break;
            case N_PARAMETER: put_text(r.text); break;
            case N_EXPANSION: put("Dp"); write_type(r.a); break;
            case N_DECLTYPE: put_text(r.text); write_expression(r.a); put("E"); break;
            case N_VECTOR: put("Dv"); put_text(r.text); put("_"); write_type(r.a); break;
            case N_VENDOR_TYPE:
                put("u");
                write_source(r.a);
                if (r.b != 0)
                {
                    write_args(r.b);
                }
                break;
            default: write_name(n, 0); break;
        }
    }
    if (candidate)
    {
        add(n);
    }
}

static void write_simple_id(uint32_t n)
{
    const Row r = rows[n];
    if (r.op == N_ARGS)
    {
        write_simple_id(r.a);
        write_args(r.b);
    }
    else if (r.op == N_UNRESOLVED)
    {
        put_text(r.text);
        if (texts[r.text] == 'o')
        {
            write_unqualified(r.a);
        }
        else if (rows[r.a].op == N_SOURCE)
        {
            write_source(r.a);
        }
        else
        {
            write_type(r.a);
        }
    }
    else
    {
        write_unqualified(n);
    }
}

static void write_requirement(uint32_t n)
{
    const Row r = rows[n];
    put_text(r.text);
    if (texts[r.text] == 'T')
    {
        write_type(r.a);
    }
    else
    {
        write_expression(r.a);
    }
    put(r.c != 0 ? "N" : "");
    if (r.b != 0)
    {
        put("R");
        write_name(r.b, 0);
    }
}

static void write_expression(uint32_t n)
{
    const Row r = rows[n];
    switch (r.op)
    {
        case N_CONSTANT: put("L"); write_type(r.a); put_text(r.text); put("E"); break;
        case N_ADDRESS: put("L_Z"); write_encoding(r.a); put("E"); break;
        case N_PARAMETER: put_text(r.text); break;
        case N_FUNCTION_PARAMETER: put_text(r.text); break;
        case N_EXPRESSION: put_text(r.text); put(r.b != 0 ? "_" : ""); each(r.a, write_expression); break;
        case N_CALL: put_text(r.text); each(r.a, r.c != 0 ? write_argument : write_expression); put("E"); break;
        case N_CAST:
            put_text(r.text);
            write_type(r.a);
            if (r.c != 0)
            {
                put("_");
                each(r.b, write_expression);
                put("E");
            }
            else
            {
                write_expression(r.b);
            }
            break;
        case N_MAKE: put_text(r.text); write_type(r.a); each(r.b, write_expression); put("E"); break;
        case N_BRACES: put_text(r.text); each(r.a, write_expression); put("E"); break;
        case N_DESIGNATED: put_text(r.text); write_source(r.a); write_expression(r.b); break;
        case N_TYPE_OPERAND: put_text(r.text); write_type(r.a); break;
        case N_DOT: put_text(r.text); write_expression(r.a); write_expression(r.b); break;
        case N_FOLD:
            put_text(r.text);
            put_text(r.c);
            write_expression(r.a);
            if (r.b != 0)
            {
                write_expression(r.b);
            }
            break;
        case N_NEW:
            put_text(r.text);
            each(r.a, write_expression);
            put("_");
            write_type(r.b);
            if (rows[r.c].a != 0)
            {
                put("pi");
                each(rows[r.c].b, write_expression);
            }
            put("E");
            break;
        case N_REQUIRES:
            put_text(r.text);
            if (texts[r.text + 1u] == 'Q')
            {
                each(r.a, write_type);
                put("_");
            }
            each(r.b, write_requirement);
            put("E");
            break;
        case N_VENDOR_EXPRESSION: put("u"); write_source(r.a); each(r.b, write_argument); put("E"); break;
        case N_UNRESOLVED:
            if (strcmp(texts + r.text, "sr") == 0)
            {
                put("sr");
                write_type(r.a);
                write_simple_id(r.c);
            }
            else if (strcmp(texts + r.text, "srN") == 0)
            {
                put("srN");
                write_type(r.a);
                each(r.b, write_simple_id);
                put("E");
                write_simple_id(r.c);
            }
            else if (strcmp(texts + r.text, "sr.") == 0)
            {
                put("sr");
                each(r.b, write_simple_id);
                put("E");
                write_simple_id(r.c);
            }
            else if (strcmp(texts + r.text, "name") == 0)
            {
                write_name(r.a, 0);
            }
            else
            {
                write_simple_id(n);
            }
            break;
        default: write_simple_id(n); break;
    }
}

static void write_encoding(uint32_t n)
{
    const Row r = rows[n];
    switch (r.op)
    {
        case N_SPECIAL: put_text(r.text); write_type(r.a); break;
        case N_CONSTRUCTION: put("TC"); write_type(r.a); put_text(r.text); put("_"); write_type(r.b); break;
        case N_THUNK:
            put(r.c != 0 ? "Tc" : "T");
            put_text(r.b);
            put_text(r.c);
            write_encoding(r.a);
            break;
        case N_GUARD:
            put_text(r.text);
            if (texts[r.text + 1u] == 'A')
            {
                write_argument(r.a);
            }
            else
            {
                write_name(r.a, r.b);
            }
            put_text(r.c);
            break;
        default:
            write_name(r.a, rows[r.c].a);
            each(r.b, write_type);
            if (rows[r.c].b != 0)
            {
                put("Q");
                write_expression(rows[r.c].b);
            }
            break;
    }
}

int main(void)
{
    static char line[1 << 20];
    uint64_t names = 0;
    uint64_t same = 0;
    uint64_t unread = 0;
    uint64_t differ = 0;
    uint64_t substituted = 0;
    rows = (Row*)calloc(1u << 22, sizeof(Row));
    row_table = (uint32_t*)calloc(ROW_TABLE, 4u);
    texts = (char*)calloc(1u << 26, 1u);
    text_table = (uint32_t*)calloc(TEXT_TABLE, 4u);
    seen = (uint32_t*)calloc(1u << 22, 4u);
    seen_in = (uint32_t*)calloc(1u << 22, 4u);
    while (fgets(line, sizeof(line), stdin) != NULL)
    {
        line[strcspn(line, "\n")] = '\0';
        if (strncmp(line, "_Z", 2) != 0)
        {
            continue;
        }
        names += 1;
        start = line;
        p = line + 2;
        sub_count = 0;
        overloads = 0;
        expansions = 0;
        if (setjmp(giveup) == 0)
        {
            const uint32_t n = read_encoding();
            if (*p != '\0' && *p != '.')
            {
                fail("more than a name");
            }
            out_size = 0;
            seen_count = 0;
            round_number += 1;
            put("_Z");
            write_encoding(n);
            put(p);
            out[out_size] = '\0';
            if (strcmp(out, line) == 0)
            {
                same += 1;
                substituted += seen_count;
                if (overloads != 0)
                {
                    printf("overload: %s\n", line);
                }
            }
            else
            {
                differ += 1;
                printf("differs: %s\n         %s\n", line, out);
            }
        }
        else
        {
            unread += 1;
            printf("not read: %s at %u: %s\n", why, why_at, line);
        }
    }
    printf("%llu names, %llu came back unchanged, %llu differ, %llu not read; %u rows, %llu substitutions\n", (unsigned long long)names, (unsigned long long)same, (unsigned long long)differ,
           (unsigned long long)unread, row_count - 1u, (unsigned long long)substituted);
    return same != names;
}
