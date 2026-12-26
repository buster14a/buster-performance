// Correctness fixtures for the 64-token question. Generate typed trees
// first, print them, and check both SIMD algorithms against the original
// edges. No reference parser or type checker.
#define _GNU_SOURCE
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

#include "window.c"
#include "locals.c"
#include "roles.c"

static unsigned checks;
static uint32_t state = 0xa3656435;

static unsigned draw(unsigned n)
{
    state ^= state << 13;
    state ^= state >> 17;
    state ^= state << 5;
    return state % n;
}

static void require(bool ok, const char *description)
{
    if (!ok)
    {
        fprintf(stderr, "failed %s at check %u (state %08x)\n", description, checks, state);
        exit(1);
    }
}

static void same_tree(Tree a, Tree b)
{
    require(!_mm512_cmpneq_epi8_mask(a.left, b.left), "left children");
    require(!_mm512_cmpneq_epi8_mask(a.right, b.right), "right children");
    require(!_mm512_cmpneq_epi8_mask(a.parent, b.parent), "parents");
}

static void compare(const uint8_t *k, const uint8_t *x, unsigned n)
{
    Input in;
    require(!prepare(&in, k, x, n), "generated syntax");
    Tree a = fold(&in);
    Tree b = nearest(&in, NULL);
    same_tree(a, b);
    checks++;
}

static void exhaustive(void)
{
    uint8_t k[64];
    uint8_t x[64] = {0};
    static const uint8_t levels[] =
    {
        Or,
        Less,
        Add,
        Mul
    };
    for (unsigned n = 0; n <= 8; ++n)
    {
        for (unsigned word = 0; word < (1u << (2 * n)); ++word)
        {
            k[0] = Name;
            for (unsigned i = 0; i < n; ++i)
            {
                k[2 * i + 1] = levels[(word >> (2 * i)) & 3];
                k[2 * i + 2] = Name;
            }
            k[2 * n + 1] = End;
            compare(k, x, 2 * n + 2);
        }
    }
}

static void examples(void)
{
    // One character per token. a/b/c/d/x denote u8/u32/bool/s8/distinct.
    // ! ends a statement with a u8 expectation. # is the literal 255.
    static const uint8_t names[64] =
    {
        ['a' - 'a'] = U8,
        ['b' - 'a'] = U32,
        ['c' - 'a'] = Bool,
        ['d' - 'a'] = S8,
        ['x' - 'a'] = 255
    };
    static const uint8_t tokens[128] =
    {
        ['('] = Open,
        [')'] = Close,
        ['+'] = Add,
        ['-'] = Sub,
        ['*'] = Mul,
        ['/'] = Div,
        ['&'] = BitAnd,
        ['|'] = BitOr,
        ['<'] = Less,
        ['='] = Equal,
        ['A'] = And,
        ['O'] = Or,
        [';'] = End,
        ['!'] = Expect,
        ['1'] = Literal,
        ['#'] = Literal
    };
    static const struct Example
    {
        const char *text;
        Mask syntax;
        Mask conflict;
        Mask illegal;
    } cases[] =
    {
        {"a*a+a+a;", 0, 0, 0},
        {"a+a+a*a;", 0, 0, 0},
        {"(1+1)*a;1+b;1+1!1+1;", 0, 0, 0},
        {"(a<b)A(c=c);", 0, 8, 0},
        {"a+b;", 0, 4, 0},
        {"b!", 0, 1, 0},
        {"d+#;", 0, 0, 4},
        {"c+c;", 0, 0, 2},
        {"x=x;", 0, 0, 0},
        {"x<x;", 0, 0, 2},
        {"a<a<a;", 8, 16, 8},
        {"a<a+a<a;", 32, 64, 32},
        {"cAcOc;", 8, 0, 0},
        {"cA(cOc);", 0, 0, 0},
        {"(a<a)&(b<b);", 0, 0, 0},
        {"(1+1)<bAc;", 0, 0, 0},
        {"a++a;", 4, 0, 0},
        {"a+;", 4, 0, 0},
        {"a", 1, 0, 0},
        {"(a;b);", 4, 0, 0},
        {"();", 2, 0, 0},
        {"a);(b;", 6, 0, 0}
    };
    for (unsigned i = 0; i < sizeof(cases) / sizeof(*cases); ++i)
    {
        const struct Example *c = &cases[i];
        unsigned n = strlen(c->text);
        uint8_t k[64];
        uint8_t x[64];
        for (unsigned j = 0; j < n; ++j)
        {
            unsigned ch = c->text[j];
            k[j] = ch >= 'a' ? Name : tokens[ch];
            x[j] = ch >= 'a' ? ch - 'a' : ch == '#' ? 255 : ch == '1' ? 1 : 0;
        }
        Output out = {0};
        window(&out, k, x, n, names, 64);
        if (out.syntax != c->syntax || out.conflict != c->conflict || out.illegal != c->illegal)
        {
            fprintf(stderr, "%s -> %llx %llx %llx\n", c->text, (unsigned long long)out.syntax,
                    (unsigned long long)out.conflict, (unsigned long long)out.illegal);
            require(0, "example error masks");
        }
        if (i == 2)
        {
            require((is(out.type, U32) & 0xfffff) == 0x700, "u32 literal from right");
            require((is(out.type, U8) & 0x706e) == 0x706e, "u8 literal context");
            require((is(out.type, S32) & 0xfffff) == 0x70000, "default at own root");
        }
        checks++;
    }
}

typedef struct Node Node;
struct Node
{
    uint8_t kind;
    uint8_t type;
    uint8_t force;
    uint8_t position;
    uint8_t left;
    uint8_t right;
    uint8_t parens;
};

static unsigned precedence(unsigned k)
{
    return k <= Or ? 1 : k <= Less ? 2 : k <= BitOr ? 3 : 4;
}

static int wrap(unsigned k, unsigned parent, unsigned right)
{
    unsigned level = precedence(k);
    unsigned outer = precedence(parent);
    return level < outer || (level == outer && (right || level == 2 || (level == 1 && k != parent)));
}

static unsigned operation(unsigned type)
{
    static const uint8_t numeric[] =
    {
        Add,
        Sub,
        Mul,
        Div,
        BitAnd,
        BitOr
    };
    static const uint8_t boolean[] =
    {
        Or,
        And,
        Equal,
        Less,
        Less,
        BitAnd,
        BitOr
    };
    return type == Bool ? boolean[draw(sizeof(boolean))] : numeric[draw(sizeof(numeric))];
}

// Grow a tree by splitting leaves. Mark at least one concrete leaf in
// every numeric component without a context, even below comparisons.
static unsigned generate(Node *nodes, unsigned room, unsigned expect)
{
    nodes[0].type = draw(5);
    nodes[0].force = !expect;
    unsigned count = 1;
    unsigned length = 2;
    unsigned leaves[32] = {0};
    unsigned used = 1;
    unsigned goal = draw(room / 2);
    for (unsigned i = 0; i < goal && length + 4 <= room; ++i)
    {
        unsigned slot = draw(used);
        unsigned id = leaves[slot];
        Node *p = &nodes[id];
        unsigned op = operation(p->type);
        p->kind = op;
        p->left = count++;
        p->right = count++;
        leaves[slot] = p->left;
        leaves[used++] = p->right;
        unsigned cmp = op == Equal || op == Less;
        unsigned child = cmp ? draw(op == Less ? 4 : 5) : p->type;
        nodes[p->left].type = child;
        nodes[p->right].type = child;
        nodes[draw(2) ? p->left : p->right].force = cmp || p->force;
        for (unsigned j = 0; j < id; ++j)
        {
            if (nodes[j].left == id || nodes[j].right == id)
            {
                p->parens = wrap(op, nodes[j].kind, nodes[j].right == id);
            }
        }
        p->parens |= !draw(6);
        length += 2 + 2 * p->parens;
    }
    for (unsigned i = 0; i < used; ++i)
    {
        Node *p = &nodes[leaves[i]];
        p->kind = p->force || p->type == Bool || draw(2) ? Name : Literal;
    }
    return count;
}

static unsigned print_tree(Node *nodes, uint8_t *k, uint8_t *x, unsigned start, unsigned size, unsigned expect)
{
    enum
    {
        Token = 64,
        Begin = 128,
        Finish
    };
    unsigned stack[128] = {0};
    unsigned n = 1;
    unsigned pos = start;
    while (n)
    {
        unsigned action = stack[--n];
        if (action >= Begin)
        {
            k[pos++] = action == Begin ? Open : Close;
        }
        else if (action >= Token)
        {
            Node *p = &nodes[action - Token];
            p->position = pos;
            k[pos] = p->kind;
            if (p->kind == Name)
            {
                x[pos] = p->type + 5 * draw(1 + (size - 1 - p->type) / 5);
            }
            else if (p->kind == Literal)
            {
                x[pos] = draw(128);
            }
            ++pos;
        }
        else
        {
            Node *p = &nodes[action];
            if (p->parens)
            {
                stack[n++] = Finish;
            }
            if (p->right)
            {
                stack[n++] = p->right;
            }
            stack[n++] = Token + action;
            if (p->left)
            {
                stack[n++] = p->left;
            }
            if (p->parens)
            {
                stack[n++] = Begin;
            }
        }
    }
    k[pos] = expect ? Expect : End;
    x[pos] = nodes[0].type;
    return pos + 1;
}

static void generated(void)
{
    static const unsigned sizes[] =
    {
        63,
        64,
        65,
        127,
        128,
        129,
        255,
        256
    };
    uint8_t table[256];
    for (unsigned i = 0; i < 256; ++i)
    {
        table[i] = i % 5;
    }
    unsigned windows = 100000;
    unsigned statements = 0;
    unsigned tokens = 0;
    unsigned rounds = 0;
    unsigned searches = 0;
    unsigned longest = 0;
    unsigned empty = 0;
    unsigned most = 0;
    for (unsigned i = 0; i < windows; ++i)
    {
        unsigned size = sizes[i % 8];
        uint8_t k[64];
        uint8_t x[64] = {0};
        uint8_t type[64] = {0};
        uint8_t left[64];
        uint8_t right[64];
        uint8_t parent[64];
        _mm512_storeu_si512(left, lanes());
        _mm512_storeu_si512(right, lanes());
        _mm512_storeu_si512(parent, lanes());
        unsigned n = 0;
        unsigned limit = (i & 1) ? 64 : 2 * (1 + draw(32));
        do
        {
            Node nodes[64] = {0};
            unsigned expect = draw(2);
            unsigned count = generate(nodes, limit - n, expect);
            n = print_tree(nodes, k, x, n, size, expect);
            for (unsigned j = 0; j < count; ++j)
            {
                Node *p = &nodes[j];
                unsigned pos = p->position;
                type[pos] = p->type;
                if (p->left)
                {
                    left[pos] = nodes[p->left].position;
                    right[pos] = nodes[p->right].position;
                    parent[left[pos]] = pos;
                    parent[right[pos]] = pos;
                }
            }
            ++statements;
        } while (n < limit);
        require(n == limit, "window length");
        tokens += n;
        Tree expected =
        {
            .left = _mm512_loadu_si512(left),
            .right = _mm512_loadu_si512(right),
            .parent = _mm512_loadu_si512(parent)
        };
        Output out;
        window(&out, k, x, n, table, size);
        require(!out.syntax && !out.conflict && !out.illegal, "valid generated program");
        same_tree(out.tree, expected);
        require(!_mm512_cmpneq_epi8_mask(out.type, _mm512_loadu_si512(type)), "generated types");
        Input in;
        require(!prepare(&in, k, x, n), "valid generated input");
        unsigned iterations = 0;
        same_tree(nearest(&in, &iterations), expected);
        searches += iterations;
        if (iterations > longest)
        {
            longest = iterations;
        }
        unsigned depth = 0;
        Mask pending = in.ops;
        while (pending)
        {
            pending &= ~ready_ops(&in, pending);
            ++depth;
        }
        rounds += depth;
        empty += depth == 0;
        if (depth > most)
        {
            most = depth;
        }
        ++checks;
    }
    printf("%u generated windows, %u statements, %u tokens, %u fold rounds, max %u, %u without operators\n",
           windows, statements, tokens, rounds, most, empty);
    printf("%u nearest rounds, max %u\n", searches, longest);
}

static void boundaries(void)
{
    unsigned page = (unsigned)sysconf(_SC_PAGESIZE);
    uint8_t *mem = mmap(NULL, 6 * page, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    require(mem != MAP_FAILED, "map");
    for (unsigned i = 1; i < 6; i += 2)
    {
        require(!mprotect(mem + i * page, page, PROT_NONE), "guard");
    }
    Output out;
    for (unsigned size = 1; size <= 256; ++size)
    {
        unsigned capacity = size <= 64 ? 64 : size <= 128 ? 128 : 256;
        uint8_t *table = mem + 5 * page - capacity;
        for (unsigned i = 0; i < capacity; ++i)
        {
            table[i] = i;
        }
        for (unsigned n = 1; n <= 64; ++n)
        {
            uint8_t *k = mem + page - n;
            uint8_t *x = mem + 3 * page - n;
            for (unsigned i = 0; i < n; ++i)
            {
                k[i] = i % 2 ? End : Name;
                x[i] = size - 1;
            }
            window(&out, k, x, n, table, size);
            if (n % 2)
            {
                require(out.syntax == (UINT64_C(1) << (n - 1)), "unterminated tail");
            }
            else
            {
                Mask atoms = (UINT64_MAX >> (64 - n)) & UINT64_C(0x5555555555555555);
                require(!out.syntax && !out.conflict && !out.illegal, "valid guarded input");
                require(!(atoms & ~is(out.type, size - 1)), "last dictionary slot");
                if (size < 256)
                {
                    x[n - 2] = size;
                    window(&out, k, x, n, table, size);
                    require(out.illegal == (UINT64_C(1) << (n - 2)), "one past dictionary");
                }
            }
            checks++;
        }
    }
    require(!munmap(mem, 6 * page), "unmap");
    uint8_t k[64];
    uint8_t x[64] = {0};
    uint8_t table[64] = {U32};
    memset(k, Open, 31);
    k[31] = Name;
    memset(k + 32, Close, 31);
    k[63] = End;
    window(&out, k, x, 64, table, 1);
    require(!out.syntax && is(out.type, U32) == (UINT64_C(1) << 31), "depth 31");
    for (unsigned i = 0; i < 63; ++i)
    {
        k[i] = i == 62 ? Name : i % 2 ? Sub : Literal;
    }
    compare(k, x, 64);
    window(&out, k, x, 64, table, 1);
    require(!out.syntax && !out.conflict && !out.illegal, "31 subtractions");
    require(is(out.type, U32) == UINT64_MAX >> 1, "63 node cycle");
    window(&out, k, x, 65, table, 1);
    require(out.syntax, "65 tokens");
    window(&out, k, x, 0, table, 1);
    require(out.syntax, "no tokens");
    window(&out, k, x, 64, table, 257);
    require(out.syntax, "257 names");
    window(&out, k, x, 64, table, 0);
    require(out.illegal == (UINT64_C(1) << 62), "no names");
}

static void locals(void)
{
    uint8_t links[256];
    uint8_t ids[256];
    for (unsigned n = 1; n <= 256; ++n)
    {
        for (unsigned i = 0; i < 256; ++i)
        {
            links[i] = i;
            ids[i] = i;
        }
        for (unsigned i = 1; i < n; ++i)
        {
            unsigned j = draw(i + 1);
            ids[i] = ids[j];
            ids[j] = i;
        }
        for (unsigned i = 1; i < n; ++i)
        {
            links[ids[i]] = ids[i - 1];
        }
        jump_locals(links, n);
        for (unsigned i = 0; i < 256; ++i)
        {
            require(links[i] == (i < n ? ids[0] : i), "shuffled alias chain or padding");
        }
        ++checks;
    }

    uint8_t known[256] = {0};
    uint8_t types[256] = {0};
    for (unsigned i = 0; i < 256; ++i)
    {
        links[i] = i;
    }
    known[0] = 1;
    types[0] = S8;
    known[255] = 1;
    types[255] = U32;
    links[190] = 0;
    links[32] = 190;
    links[95] = 255;
    links[199] = 95;
    links[33] = 130;
    links[130] = 191;
    links[191] = 33;
    links[34] = 33;
    links[35] = 36;
    jump_locals(links, 256);
    Bytes terminals = _mm512_loadu_si512(links);
    Mask pending = is(lookup(known, 256, terminals), 0);
    require(~pending == (UINT64_C(1) | (UINT64_C(1) << 32)), "unanchored chains");
    require(links[199] == 255, "last terminal");
    uint8_t resolved[64];
    _mm512_storeu_si512(resolved, lookup(types, 256, terminals));
    const uint8_t k[] = {Name, Add, Literal, End};
    const uint8_t x[] = {32, 0, 1, 0};
    Output out;
    window(&out, k, x, 4, resolved, 64);
    require(!out.syntax && !out.conflict && !out.illegal && is(out.type, S8) == 7, "local use");
    ++checks;
}

static void roles(void)
{
    // r.f[i+1] + f(u8(n), if (ok) 1 else v);
    // Bind one property row per lane to keep the constraints visible.
    enum
    {
        Record = 60,
        FieldName,
        Array,
        Function,
        Pair,
        TypeName
    };
    const uint8_t k[64] =
    {
        Name, Field, Name, Index, Name, Add, Literal, Close, Add,
        Name, Call, Name, Cast, Name, Close, Comma,
        If, Open, Name, Guard, Literal, Choice, Name, Close, End
    };
    const uint8_t expected[64] =
    {
        Record, Array, FieldName, U8, U32, U32, U32, 0, U8,
        Function, U8, TypeName, U8, S32, 0, Pair,
        0, 0, Bool, U32, U32, U32, U32, 0, 0
    };
    const Facts facts =
    {
        .flags =
        {
            [0] = Concrete,
            [1] = Concrete | NeedsLeft | NeedsRight,
            [2] = Concrete,
            [3] = Concrete | NeedsLeft | NeedsRight,
            [4] = Concrete,
            [9] = Concrete,
            [10] = Concrete | NeedsLeft | NeedsRight,
            [11] = Concrete,
            [12] = Concrete | NeedsLeft,
            [13] = Concrete,
            [15] = Concrete | NeedsLeft | NeedsRight,
            [18] = Concrete,
            [19] = NeedsLeft,
            [22] = Concrete
        },
        .result =
        {
            [0] = Record,
            [1] = Array,
            [2] = FieldName,
            [3] = U8,
            [4] = U32,
            [9] = Function,
            [10] = U8,
            [11] = TypeName,
            [12] = U8,
            [13] = S32,
            [15] = Pair,
            [18] = Bool,
            [22] = U32
        },
        .left =
        {
            [1] = Record,
            [3] = Array,
            [10] = Function,
            [12] = TypeName,
            [15] = U8,
            [19] = Bool
        },
        .right =
        {
            [1] = FieldName,
            [3] = U32,
            [10] = Pair,
            [15] = U32
        }
    };
    Input in = classify_roles(_mm512_loadu_si512(k), lanes());
    Tree tree = fold(&in);
    same_tree(tree, nearest(&in, NULL));
    Mask conflict;
    Bytes result = role_types(&in, tree, &facts, &conflict);
    require(!conflict && !_mm512_cmpneq_epi8_mask(result, _mm512_loadu_si512(expected)), "postfix and if");
    const uint8_t failures[] = {0, 2, 4, 9, 11, 13, 18, 22};
    for (unsigned i = 0; i < sizeof(failures); ++i)
    {
        Facts wrong = facts;
        unsigned pos = failures[i];
        wrong.result[pos] = pos == 18 ? U8 : Bool;
        role_types(&in, tree, &wrong, &conflict);
        unsigned error = pos == 13 ? 12 : pos;
        require(conflict == (UINT64_C(1) << error), "bad owner, index, call, conversion, condition or arm");
        ++checks;
    }
    Facts wrong = facts;
    wrong.left[15] = U32;
    role_types(&in, tree, &wrong, &conflict);
    require(conflict == (UINT64_C(1) << 12), "wrong first argument type");
    ++checks;
}

int main(void)
{
    examples();
    exhaustive();
    generated();
    boundaries();
    locals();
    roles();
    printf("passed %u checks\n", checks);
    return 0;
}
