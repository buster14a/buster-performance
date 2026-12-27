// Read clang's syntax tree for each unity build. A definition belongs to
// its spelling file, even when many drivers include it. emit_function
// preserves the tree's shape. The 'native' flag records the candidate
// domain for a separate check against the actual C implementation.
#include <clang-c/Index.h>
#include <ctype.h>
#include <inttypes.h>
#include <setjmp.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum
{
    MAX_AST = 262144,
    MAX_SOURCE = 32 << 20,
    MAX_TEXT = 8 << 20,
    MAX_UNIT = 65536,
    INFER = 0,
    BOOL,
    U8,
    S8,
    U16,
    S16,
    U32,
    S32,
    U64,
    S64,
    VOID,
    DIRECT,
    SPAN,
    STORED = 1,
    CAST = 2,
    VECTOR = 4,
    GLOBAL = 8
};
typedef struct Node Node;
struct Node
{
    CXCursor c;
    int kind;
    int child;
    int next;
    int last;
    int parent;
    int local;
    int type;
    int op;
    int temporary;
    int target;
    int view;
    bool length;
    bool presence;
    unsigned start;
    unsigned finish;
};
typedef struct Local Local;
struct Local
{
    char name[64];
    int type;
    int decl;
    int element;
    bool direct;
    bool span;
    bool written;
    bool mut;
    bool by_value;
};
typedef struct Symbol Symbol;
struct Symbol
{
    char name[64];
    int arity;
    int type;
    unsigned offset;
};
typedef struct Function Function;
struct Function
{
    char name[64];
    char path[512];
    int body;
    int result;
    int vars;
    int params;
    int calls;
    int fields;
    int loops;
    int temps;
    int nesting;
    int increment[128];
    Local local[1024];
    Symbol call[2048];
    Symbol field[4096];
    bool rows;
    bool heap;
    bool heap_mut;
    bool rows_mut;
    int table_type;
    int array_field;
    int row_field;
    int builder;
    int output;
    unsigned row_size;
    bool native;
    bool numeric;
    unsigned features;
    unsigned indent;
    unsigned original;
    unsigned body_tokens;
    unsigned line;
    unsigned token_count;
    unsigned body_count;
    unsigned windows;
    unsigned banks[3];
    unsigned biggest;
};
static const char* const types[] = {"", "bool", "u8", "s8", "u16", "s16", "u32", "s32", "u64", "s64", ""};
static const char* const operators[] = {"",  "",  "",  "*",   "/",  "%", "+",  "-",  "<<", ">>", "",   "<",   ">",   "<=", ">=", "==", "!=",
                                        "&", "^", "|", "and", "or", "=", "*=", "/=", "%=", "+=", "-=", "<<=", ">>=", "&=", "^=", "|=", ","};
// A previously emitted, closed integer definition may be called directly.
// The resulting edges are acyclic. Keep ordinary external projections for
// recursive, unknown, aggregate and differently projected interfaces.
typedef struct Scalar Scalar;
struct Scalar
{
    char name[64];
    int args[8];
    int count;
};
static Scalar signatures[8192];
static int known;
static int target(const char* name)
{
    int k = known;
    while (k && strcmp(signatures[k].name, name))
    {
        --k;
    }
    return k;
}
static Node tree[MAX_AST];
static int node_count;
static Function fn;
static char source[MAX_SOURCE + 1], output[MAX_TEXT], scratch[MAX_TEXT];
static size_t source_size, length, scrap;
static const char* unit;
static CXTranslationUnit tu;
static jmp_buf next_function;
static const char* why;
static int bad;
static FILE* log_file;
static FILE* bodies;
static FILE* facts;
static FILE* declarations;
static unsigned functions;
static unsigned accepted;
static uint64_t body_tokens;
static _Noreturn void fatal(const char* msg)
{
    fprintf(stderr, "%s: %s\n", unit, msg);
    exit(2);
}
static _Noreturn void drop(const char* reason, int n)
{
    why = reason;
    bad = n;
    longjmp(next_function, 1);
}
static void save(char* dest, unsigned cap, CXString value)
{
    const char* s = clang_getCString(value);
    if (!s)
    {
        s = "";
    }
    int n = snprintf(dest, cap, "%s", s);
    clang_disposeString(value);
    if (n < 0 || n >= (int)cap)
    {
        drop("long name", 0);
    }
}
static const char* spelling(int n)
{
    if (scrap + 64 > sizeof(scratch))
    {
        drop("spelling space", n);
    }
    char* s = scratch + scrap;
    save(s, 64, clang_getCursorSpelling(tree[n].c));
    scrap += strlen(s) + 1;
    return s;
}
static void print(const char* fmt, ...) __attribute__((format(printf, 1, 2)));
static void print(const char* fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    int n = vsnprintf(output + length, sizeof(output) - length, fmt, ap);
    va_end(ap);
    if (n < 0 || (size_t)n >= sizeof(output) - length)
    {
        drop("output space", 0);
    }
    length += (size_t)n;
}
static void indent(void)
{
    print("%*s", (int)fn.indent * 4, "");
}
static unsigned offset(CXSourceLocation location)
{
    unsigned place;
    clang_getFileLocation(location, NULL, NULL, NULL, &place);
    return place;
}
static int first(int n)
{
    return tree[n].child;
}
static int next(int n)
{
    return tree[n].next;
}
static int second(int n)
{
    return next(first(n));
}
static int third(int n)
{
    return next(second(n));
}
static int kind(int n)
{
    return tree[n].kind;
}
static int peel(int n)
{
    while (kind(n) == CXCursor_UnexposedExpr || kind(n) == CXCursor_ParenExpr)
    {
        n = first(n);
    }
    return n;
}
static CXType canonical(int n)
{
    return clang_getCanonicalType(clang_getCursorType(tree[n].c));
}
static int integer(CXType t)
{
    int type = 0;
    if (t.kind == CXType_Enum)
    {
        t = clang_getCanonicalType(clang_getEnumDeclIntegerType(clang_getTypeDeclaration(t)));
    }
    if (t.kind == CXType_Bool)
    {
        type = BOOL;
    }
    else if (t.kind == CXType_Void)
    {
        type = VOID;
    }
    else if (t.kind >= CXType_Char_U && t.kind <= CXType_LongLong && t.kind != CXType_UInt128)
    {
        long long w = clang_Type_getSizeOf(t);
        if (w == 1 || w == 2 || w == 4 || w == 8)
        {
            type = (w == 1 ? U8 : w == 2 ? U16 : w == 4 ? U32 : U64) + (t.kind >= CXType_Char_S);
        }
    }
    return type;
}
static int register_node(CXCursor c, int parent)
{
    if (++node_count == MAX_AST)
    {
        drop("tree space", 0);
    }
    int n = node_count;
    Node* p = &tree[n];
    *p = (Node){.c = c, .kind = clang_getCursorKind(c), .parent = parent, .local = -1};
    CXSourceRange range = clang_getCursorExtent(c);
    p->start = offset(clang_getRangeStart(range));
    p->finish = offset(clang_getRangeEnd(range));
    if (p->finish > source_size || p->finish < p->start)
    {
        drop("source range", 0);
    }
    if (parent)
    {
        Node* base = &tree[parent];
        if (base->last)
        {
            tree[base->last].next = n;
        }
        else
        {
            base->child = n;
        }
        base->last = n;
    }
    return n;
}
static enum CXChildVisitResult descend(CXCursor c, CXCursor parent, CXClientData arg)
{
    (void)parent;
    int owner = *(int*)arg;
    int k = clang_getCursorKind(c);
    if (clang_isExpression(k) || clang_isStatement(k) || k == CXCursor_VarDecl || k == CXCursor_ParmDecl)
    {
        int n = register_node(c, owner);
        if (++fn.nesting > 256)
        {
            drop("AST depth", n);
        }
        clang_visitChildren(c, descend, &n);
        --fn.nesting;
    }
    return CXChildVisit_Continue;
}
static const char* intrinsic(int n)
{
    const char* s = spelling(n);
    const char* name = NULL;
    if (!strcmp(s, "__builtin_ctz"))
    {
        name = "bits_ctz32";
    }
    else if (!strcmp(s, "__builtin_clz"))
    {
        name = "bits_clz32";
    }
    else if (!strcmp(s, "__builtin_popcount"))
    {
        name = "bits_pop32";
    }
    else if (!strcmp(s, "__builtin_ctzll"))
    {
        name = "bits_ctz64";
    }
    else if (!strcmp(s, "__builtin_clzll"))
    {
        name = "bits_clz64";
    }
    else if (!strcmp(s, "__builtin_popcountll"))
    {
        name = "bits_pop64";
    }
    else if (!strcmp(s, "_bzhi_u32"))
    {
        name = "bits_low32";
    }
    else if (!strcmp(s, "_bzhi_u64"))
    {
        name = "bits_low64";
    }
    return name;
}
// A struct constructor with no address or observable temporary can store
// its fields in one caller-owned result. This also exposes the stores to
// the two independent differential drivers.
typedef struct Part Part;
struct Part
{
    char name[64];
    int type;
    int value;
    unsigned offset;
};
static Part parts[64];
static int members;
static enum CXVisitorResult add_part(CXCursor c, CXClientData data)
{
    int t = integer(clang_getCanonicalType(clang_getCursorType(c)));
    long long off = clang_Cursor_getOffsetOfField(c);
    bool valid = t > 0 && t < VOID && members < 64 && off >= 0 && !(off & 7) && !clang_Cursor_isBitField(c);
    if (valid)
    {
        Part* p = &parts[members++];
        save(p->name, sizeof(p->name), clang_getCursorSpelling(c));
        p->value = 0;
        p->type = t;
        p->offset = (unsigned)(off / 8);
        valid = p->name[0] != 0;
    }
    if (!valid)
    {
        *(bool*)data = false;
    }
    return valid ? CXVisit_Continue : CXVisit_Break;
}
static bool constructor(CXType result)
{
    int ret = tree[fn.body].last;
    int source_var = 0, init = 0;
    bool ok = result.kind == CXType_Record && clang_getCursorKind(clang_getTypeDeclaration(result)) == CXCursor_StructDecl &&
              clang_Cursor_getNumArguments(tree[1].c) < 8 && kind(ret) == CXCursor_ReturnStmt;
    for (int n = 2; ok && n <= node_count; ++n)
    {
        if (kind(n) == CXCursor_ParmDecl && !integer(canonical(n)))
        {
            ok = false;
        }
        if (kind(n) == CXCursor_ReturnStmt && n != ret)
        {
            ok = false;
        }
        if (kind(n) == CXCursor_InitListExpr)
        {
            if (init || !clang_equalTypes(canonical(n), result))
            {
                ok = false;
            }
            init = n;
        }
    }
    if (ok && init)
    {
        int value = peel(first(ret));
        if (kind(value) == CXCursor_DeclRefExpr)
        {
            source_var = tree[init].parent;
            int decl = tree[source_var].parent;
            ok = kind(source_var) == CXCursor_VarDecl && kind(decl) == CXCursor_DeclStmt && next(decl) == ret &&
                 clang_equalCursors(clang_getCursorReferenced(tree[value].c), tree[source_var].c);
        }
        else
        {
            ok = kind(value) == CXCursor_CompoundLiteralExpr && first(value) == init;
        }
    }
    else
    {
        ok = false;
    }
    members = 0;
    if (ok)
    {
        clang_Type_visitFields(result, add_part, &ok);
        ok = ok && members > 0;
    }
    int index = 0;
    for (int j = first(init); ok && j; j = next(j))
    {
        unsigned p = tree[j].start;
        if (source[p] == '.')
        {
            ++p;
            while (isspace(source[p]))
            {
                ++p;
            }
            unsigned q = p;
            while (isalnum(source[q]) || source[q] == '_')
            {
                ++q;
            }
            index = 0;
            while (index < members && (strlen(parts[index].name) != q - p || memcmp(parts[index].name, source + p, q - p)))
            {
                ++index;
            }
        }
        if (index == members || parts[index].value)
        {
            ok = false;
        }
        else
        {
            parts[index++].value = j;
        }
    }
    if (ok)
    {
        fn.builder = init;
        fn.output = source_var;
    }
    return ok;
}
static int rank(int op);
static bool constant(int n, uint64_t* value);
static bool null_literal(int n)
{
    n = peel(n);
    if (kind(n) == CXCursor_CStyleCastExpr && canonical(n).kind == CXType_Pointer)
    {
        n = peel(first(n));
    }
    uint64_t v = 1;
    return kind(n) == CXCursor_IntegerLiteral && constant(n, &v) && !v;
}
// Preserve a comparator's view of an opaque argument when every use casts
// it back to the same integer pointer type and immediately indexes it.
static void pointer_views(void)
{
    for (int n = 2; n <= node_count; ++n)
    {
        if (kind(n) == CXCursor_CStyleCastExpr && canonical(n).kind == CXType_Pointer)
        {
            fn.features |= CAST;
            int child = peel(first(n));
            CXType base = canonical(child);
            CXType elem = clang_getCanonicalType(clang_getPointeeType(canonical(n)));
            int t = integer(elem);
            if (kind(child) == CXCursor_DeclRefExpr && base.kind == CXType_Pointer && clang_getCanonicalType(clang_getPointeeType(base)).kind == CXType_Void &&
                t >= U8 && t < VOID)
            {
                CXCursor name = clang_getCursorReferenced(tree[child].c);
                for (int j = 2; j <= node_count && kind(j) == CXCursor_ParmDecl; ++j)
                {
                    if (clang_equalCursors(name, tree[j].c))
                    {
                        if (tree[j].view && tree[j].view != t)
                        {
                            fn.numeric = false;
                        }
                        tree[j].view = t;
                        tree[n].kind = CXCursor_UnexposedExpr;
                    }
                }
            }
        }
    }
}
static void qualify(int n)
{
    int k = kind(n);
    CXType t = canonical(n);
    int type = integer(t);
    if (fn.builder && n == fn.output)
    {
        type = U32;
    }
    tree[n].type = type;
    if (t.kind == CXType_Vector || t.kind == CXType_ExtVector)
    {
        fn.features |= VECTOR;
    }
    if (k == CXCursor_CStyleCastExpr && (t.kind == CXType_Pointer || canonical(first(n)).kind == CXType_Pointer))
    {
        fn.features |= CAST;
    }
    if (k == CXCursor_MemberRefExpr)
    {
        if (t.kind == CXType_Pointer)
        {
            fn.features |= STORED;
        }
        CXCursor d = clang_getCursorReferenced(tree[n].c);
        if (t.kind == CXType_Pointer || t.kind == CXType_ConstantArray)
        {
            bool array = t.kind == CXType_ConstantArray;
            CXType elem = clang_getCanonicalType(array ? clang_getArrayElementType(t) : clang_getPointeeType(t));
            int target = integer(elem);
            bool rows = elem.kind == CXType_Record;
            int p = tree[n].parent, child = n;
            while (kind(p) == CXCursor_UnexposedExpr || kind(p) == CXCursor_ParenExpr)
            {
                child = p;
                p = tree[p].parent;
            }
            bool test = !array && kind(p) == CXCursor_BinaryOperator && (tree[p].op == CXBinaryOperator_EQ || tree[p].op == CXBinaryOperator_NE) &&
                        null_literal(first(p) == child ? second(p) : first(p));
            tree[n].presence = test;
            if (!test && rows)
            {
                if ((array && clang_getArraySize(t) < 16) || (fn.row_field && strcmp(spelling(fn.row_field), spelling(n))))
                {
                    fn.numeric = false;
                }
                fn.row_field = n;
            }
            else if (!test && array)
            {
                if (clang_getArraySize(t) < 16 || (fn.array_field && strcmp(spelling(fn.array_field), spelling(n))) || (fn.table_type && !fn.array_field))
                {
                    fn.numeric = false;
                }
                fn.array_field = n;
            }
            else if (fn.array_field)
            {
                fn.numeric = false;
            }
            bool indexed =
                (kind(p) == CXCursor_ArraySubscriptExpr && first(p) == child) || (kind(p) == CXCursor_UnaryOperator && tree[p].op == CXUnaryOperator_Deref);
            // A pointer observed only for nullness occupies a handle.
            if (!test && rows)
            {
                if (kind(p) != CXCursor_ArraySubscriptExpr || first(p) != child)
                {
                    fn.numeric = false;
                }
            }
            else if (!test)
            {
                if (!indexed || target < U8 || target >= VOID || (fn.table_type && target != fn.table_type))
                {
                    fn.numeric = false;
                }
                fn.table_type = target;
            }
        }
        else if (!type || type >= VOID || clang_Cursor_isBitField(d))
        {
            fn.numeric = false;
            fn.native = false;
        }
    }
    if (k == CXCursor_CallExpr && strcmp(spelling(n), "__builtin_expect") && !intrinsic(n))
    {
        int f = target(spelling(n));
        if (f && signatures[f].count == clang_Cursor_getNumArguments(tree[n].c))
        {
            tree[n].target = f;
        }
        else
        {
            fn.native = false;
            fn.numeric = false;
        }
    }
    if (k == CXCursor_DeclRefExpr)
    {
        CXCursor d = clang_getCursorReferenced(tree[n].c);
        int target = clang_getCursorKind(d);
        if (target == CXCursor_VarDecl || target == CXCursor_ParmDecl)
        {
            int v = 0;
            while (v < fn.vars && !clang_equalCursors(tree[fn.local[v].decl].c, d))
            {
                ++v;
            }
            if (v < fn.vars)
            {
                tree[n].local = v;
                int p = tree[n].parent, child = n;
                while (kind(p) == CXCursor_UnexposedExpr || kind(p) == CXCursor_ParenExpr)
                {
                    child = p;
                    p = tree[p].parent;
                }
                Local* a = &fn.local[v];
                a->direct &= kind(p) == CXCursor_MemberRefExpr || (kind(p) == CXCursor_CStyleCastExpr && tree[p].type == VOID);
                bool null_test = kind(p) == CXCursor_BinaryOperator && (tree[p].op == CXBinaryOperator_EQ || tree[p].op == CXBinaryOperator_NE) &&
                                 null_literal(first(p) == child ? second(p) : first(p));
                bool used_as_bool =
                    (kind(p) == CXCursor_UnaryOperator && tree[p].op == CXUnaryOperator_LNot) ||
                    (kind(p) == CXCursor_BinaryOperator && rank(tree[p].op) == 1) ||
                    ((kind(p) == CXCursor_IfStmt || kind(p) == CXCursor_ConditionalOperator || kind(p) == CXCursor_WhileStmt) && first(p) == child);
                tree[n].length = a->span && (null_test || used_as_bool);
                bool ignored = kind(p) == CXCursor_CStyleCastExpr && tree[p].type == VOID;
                a->span &= tree[n].length || ignored || (kind(p) == CXCursor_ArraySubscriptExpr && first(p) == child) ||
                           (kind(p) == CXCursor_UnaryOperator && tree[p].op == CXUnaryOperator_Deref);
                if ((kind(p) == CXCursor_UnaryOperator && tree[p].op <= CXUnaryOperator_PreDec) ||
                    ((kind(p) == CXCursor_BinaryOperator || kind(p) == CXCursor_CompoundAssignOperator) && first(p) == child &&
                     tree[p].op >= CXBinaryOperator_Assign && tree[p].op < CXBinaryOperator_Comma))
                {
                    a->written = true;
                }
            }
            else
            {
                if (!clang_isConstQualifiedType(clang_getCursorType(d)))
                {
                    fn.features |= GLOBAL;
                }
                fn.native = false;
                fn.numeric = false;
            }
        }
        else if (target != CXCursor_EnumConstantDecl && !(target == CXCursor_FunctionDecl))
        {
            fn.native = false;
            fn.numeric = false;
        }
    }
    if (k == CXCursor_BinaryOperator || k == CXCursor_CompoundAssignOperator)
    {
        tree[n].op = clang_getCursorBinaryOperatorKind(tree[n].c);
    }
    else if (k == CXCursor_UnaryOperator)
    {
        tree[n].op = clang_getCursorUnaryOperatorKind(tree[n].c);
    }
    if (k == CXCursor_ParmDecl || k == CXCursor_VarDecl)
    {
        if (fn.vars >= 1024)
        {
            drop("local space", n);
        }
        int v = fn.vars++;
        Local* local = &fn.local[v];
        const char* name = spelling(n);
        if (!name[0])
        {
            drop("unnamed local", n);
        }
        unsigned suffix = 0;
        for (int j = 0; j < v; ++j)
        {
            if (!strcmp(name, spelling(fn.local[j].decl)))
            {
                ++suffix;
            }
        }
        int count = suffix ? snprintf(local->name, 64, "v_%s_%u", name, suffix) : snprintf(local->name, 64, "v_%s", name);
        if (count >= 64)
        {
            drop("long local", n);
        }
        local->decl = n;
        tree[n].local = v;
        if (k == CXCursor_ParmDecl)
        {
            ++fn.params;
        }
        if (!type)
        {
            bool array = t.kind == CXType_ConstantArray || t.kind == CXType_IncompleteArray;
            CXType base = clang_getCanonicalType(array ? clang_getArrayElementType(t) : clang_getPointeeType(t));
            local->by_value = k == CXCursor_ParmDecl && t.kind == CXType_Record;
            local->direct = local->by_value || (k == CXCursor_ParmDecl && t.kind == CXType_Pointer && base.kind == CXType_Record);
            local->element = tree[n].view ? tree[n].view : integer(base);
            if (local->element == VOID)
            {
                local->element = U8;
            }
            local->span =
                k == CXCursor_ParmDecl && (array || t.kind == CXType_Pointer) && local->element > 0 && local->element < VOID && local->element != BOOL;
            if (!local->span && !local->direct)
            {
                fn.numeric = false;
            }
            if (!local->direct && !local->span)
            {
                fn.native = false;
            }
        }
        if (k == CXCursor_VarDecl && clang_Cursor_hasVarDeclGlobalStorage(tree[n].c) == 1)
        {
            fn.features |= GLOBAL;
            fn.native = false;
        }
    }
    if (k == CXCursor_CStyleCastExpr && !type && !null_literal(n))
    {
        fn.numeric = false;
        fn.native = false;
    }
    if (k == CXCursor_UnaryOperator && tree[n].op == CXUnaryOperator_AddrOf)
    {
        fn.numeric = false;
        fn.native = false;
    }
    if (t.kind == CXType_Float || t.kind == CXType_Double || t.kind == CXType_LongDouble || t.kind == CXType_Int128 || t.kind == CXType_UInt128)
    {
        fn.native = false;
        fn.numeric = false;
    }
}
static void categorize(void)
{
    CXType r = clang_getCanonicalType(clang_getCursorResultType(tree[1].c));
    int result = integer(r);
    if (!result && r.kind == CXType_Record && constructor(r))
    {
        result = VOID;
    }
    fn.native = fn.numeric = result != 0;
    pointer_views();
    for (int n = 2; n <= node_count; ++n)
    {
        qualify(n);
    }
    for (int i = 0; i < fn.vars; ++i)
    {
        Local* v = &fn.local[i];
        if (!tree[v->decl].type && !v->span && !v->direct)
        {
            fn.numeric = false;
        }
        if (!tree[v->decl].type && !v->span && !v->direct)
        {
            fn.native = false;
        }
    }
    for (int n = 2; fn.numeric && n <= node_count; ++n)
    {
        if (kind(n) == CXCursor_MemberRefExpr)
        {
            int v = tree[peel(first(n))].local;
            if (v < 0 || !fn.local[v].direct)
            {
                int owner = peel(first(n));
                int base = peel(first(owner));
                if (!fn.row_field || kind(owner) != CXCursor_ArraySubscriptExpr || kind(base) != CXCursor_MemberRefExpr ||
                    strcmp(spelling(base), spelling(fn.row_field)) || !tree[n].type)
                {
                    fn.numeric = false;
                }
            }
            for (int j = 2; j < n; ++j)
            {
                if (kind(j) == CXCursor_MemberRefExpr && (tree[j].type != tree[n].type || tree[j].presence != tree[n].presence) &&
                    !strcmp(spelling(n), spelling(j)))
                {
                    fn.numeric = false;
                }
            }
        }
        if (kind(n) == CXCursor_StringLiteral || (kind(n) == CXCursor_InitListExpr && n != fn.builder))
        {
            fn.numeric = false;
        }
    }
    if (!fn.numeric && fn.builder)
    {
        fn.builder = 0;
        fn.output = 0;
        result = 0;
    }
    fn.result = result == VOID ? VOID : fn.numeric ? result : U32;
    if (!fn.numeric)
    {
        fn.native = false;
    }
    for (int i = 0; i < fn.vars; ++i)
    {
        Local* v = &fn.local[i];
        v->type = v->direct ? DIRECT : v->span ? SPAN : fn.numeric ? tree[v->decl].type : U32;
        if (!fn.numeric)
        {
            v->element = U32;
        }
    }
}
static const char* field(const char* s, bool global, int n)
{
    char name[64];
    int len = snprintf(name, 64, "%s%s", global ? "g_" : "m_", s);
    if (len >= 64 || len <= 2)
    {
        drop("field name", 0);
    }
    int j = 0;
    while (j < fn.fields && strcmp(name, fn.field[j].name))
    {
        ++j;
    }
    if (j == fn.fields)
    {
        if (j >= 4096)
        {
            drop("field space", 0);
        }
        fn.field[j].type = fn.numeric && n && tree[n].type ? tree[n].type : U32;
        strcpy(fn.field[fn.fields++].name, name);
    }
    return fn.field[j].name;
}
static const char* import_name(int n, int argc)
{
    if (argc > 8)
    {
        drop("call arity", n);
    }
    char name[64];
    const char* original = spelling(n);
    if (!*original)
    {
        drop("indirect call", n);
    }
    if (fn.numeric && intrinsic(n))
    {
        strcpy(name, intrinsic(n));
    }
    else if (fn.numeric && tree[n].target)
    {
        snprintf(name, 64, "b_%s", original);
    }
    else if (snprintf(name, 64, "ext%d_%s", argc, original) >= 64)
    {
        drop("callee length", n);
    }
    int j = 0;
    while (j < fn.calls && strcmp(fn.call[j].name, name))
    {
        ++j;
    }
    if (j == fn.calls)
    {
        if (j >= 2048)
        {
            drop("call space", n);
        }
        strcpy(fn.call[j].name, name);
        fn.call[j].arity = argc;
        ++fn.calls;
    }
    return fn.call[j].name;
}
static bool constant(int n, uint64_t* value)
{
    CXEvalResult r = clang_Cursor_Evaluate(tree[n].c);
    bool ok = r && clang_EvalResult_getKind(r) == CXEval_Int;
    if (ok)
    {
        *value = clang_EvalResult_getAsUnsigned(r);
    }
    if (r)
    {
        clang_EvalResult_dispose(r);
    }
    return ok;
}
static int rank(int op)
{
    int p = 0;
    if (op == CXBinaryOperator_LAnd || op == CXBinaryOperator_LOr)
    {
        p = 1;
    }
    else if (op >= CXBinaryOperator_LT && op <= CXBinaryOperator_NE)
    {
        p = 2;
    }
    else if (op == CXBinaryOperator_Add || op == CXBinaryOperator_Sub || op == CXBinaryOperator_Or || op == CXBinaryOperator_Xor)
    {
        p = 3;
    }
    else if (op > 0 && op < CXBinaryOperator_Assign)
    {
        p = 4;
    }
    return p;
}
static int effective(int n)
{
    int p = peel(n), k = kind(p);
    int t = fn.numeric && tree[p].type ? tree[p].type : U32;
    if (k == CXCursor_BinaryOperator && rank(tree[p].op) <= 2 && rank(tree[p].op) > 0)
    {
        t = BOOL;
    }
    if (k == CXCursor_UnaryOperator && tree[p].op == CXUnaryOperator_LNot)
    {
        t = BOOL;
    }
    if (k == CXCursor_DeclRefExpr && tree[p].local >= 0)
    {
        t = fn.local[tree[p].local].type;
        if (t == SPAN && tree[p].length)
        {
            t = U32;
        }
    }
    if (k == CXCursor_ArraySubscriptExpr || (k == CXCursor_UnaryOperator && tree[p].op == CXUnaryOperator_Deref))
    {
        int base = tree[peel(first(p))].local;
        t = base >= 0 && fn.local[base].span ? fn.local[base].element : fn.numeric && fn.table_type ? fn.table_type : U32;
    }
    return t;
}
static void expression(int n, int wanted, int precedence);
static void access(int n, bool record)
{
    int l = peel(first(n));
    int slot = tree[l].local;
    int r = second(n);
    if (!record && slot >= 0 && fn.local[slot].span)
    {
        print("%s[", fn.local[slot].name);
        if (r)
        {
            expression(r, U32, 0);
        }
        else
        {
            print("0");
        }
    }
    else
    {
        if (record)
        {
            fn.rows = true;
            print("rows[");
        }
        else
        {
            fn.heap = true;
            print("words[");
        }
        expression(l, U32, r ? 3 : 0);
        if (r)
        {
            print(" + ");
            expression(r, U32, 4);
        }
    }
    print("]");
}
static int preferred(int n)
{
    int type = fn.numeric ? tree[n].type : U32;
    if (!type || type >= VOID)
    {
        type = U32;
    }
    return type;
}
static void binary(int n)
{
    int l = first(n), r = next(l);
    int op = tree[n].op;
    int order = rank(op);
    if (!order || !r)
    {
        drop("effect in expression", n);
    }
    int t = order == 1 ? BOOL : order == 2 ? preferred(l) : preferred(n);
    if (order == 2 && !fn.numeric && effective(l) == BOOL && effective(r) == BOOL && (op == CXBinaryOperator_EQ || op == CXBinaryOperator_NE))
    {
        t = BOOL;
    }
    bool same = order == 1 && kind(peel(l)) == CXCursor_BinaryOperator && tree[peel(l)].op == op;
    expression(l, t, order + (order <= 2 && !same));
    print(" %s ", operators[op]);
    expression(r, t, order + 1);
}
static void expression(int n, int wanted, int precedence)
{
    if (!n)
    {
        drop("missing expression", 0);
    }
    n = peel(n);
    if (!n)
    {
        drop("empty expression", 0);
    }
    int k = kind(n);
    int t = effective(n);
    int l = first(n);
    int op = tree[n].op;
    int order = k == CXCursor_BinaryOperator ? rank(op) : k == CXCursor_ConditionalOperator ? 0 : k == CXCursor_UnaryOperator ? 5 : 6;
    uint64_t value = 0;
    bool scalar = k == CXCursor_IntegerLiteral || k == CXCursor_CharacterLiteral || k == CXCursor_UnaryExpr ||
                  (k == CXCursor_DeclRefExpr && clang_getCursorKind(clang_getCursorReferenced(tree[n].c)) == CXCursor_EnumConstantDecl);
    bool simple = scalar && constant(n, &value);
    bool cast = wanted && t != wanted && !(simple && wanted != BOOL && (!fn.numeric || value <= INT32_MAX));
    if (t == DIRECT || t == SPAN)
    {
        drop("bare aggregate", n);
    }
    bool predicted = k == CXCursor_CallExpr && fn.numeric && !strcmp(spelling(n), "__builtin_expect");
    if (wanted == BOOL && (simple || predicted))
    {
        cast = false;
    }
    bool bracket = !cast && order < precedence;
    if (cast)
    {
        print("%s(", types[wanted]);
    }
    else if (bracket)
    {
        print("(");
    }
    if (tree[n].temporary)
    {
        print("old%d", tree[n].temporary);
    }
    else if (simple)
    {
        if (wanted == BOOL)
        {
            print("%s", value ? "true" : "false");
        }
        else
        {
            if (!fn.numeric)
            {
                value = (uint32_t)value;
            }
            else if (t >= U8 && t <= S32)
            {
                value &= UINT64_MAX >> (64 - (8u << ((t - U8) / 2)));
            }
            if (cast)
            {
                print("%s(", types[t]);
            }
            print("%" PRIu64, value);
            if (cast)
            {
                print(")");
            }
        }
    }
    else if (k == CXCursor_DeclRefExpr)
    {
        if (tree[n].local >= 0)
        {
            Local* v = &fn.local[tree[n].local];
            print("%s%s", v->name, v->span && tree[n].length ? ".count" : "");
        }
        else
        {
            const char* name = spelling(n);
            fn.rows = true;
            print("rows[0].%s", field(name, true, 0));
        }
    }
    else if (k == CXCursor_MemberRefExpr)
    {
        int owner = peel(l);
        int slot = tree[owner].local;
        if (slot >= 0 && fn.local[slot].direct)
        {
            print("%s", fn.local[slot].name);
        }
        else if (kind(owner) == CXCursor_ArraySubscriptExpr)
        {
            access(owner, true);
        }
        else
        {
            fn.rows = true;
            print("rows[");
            expression(l, U32, 0);
            print("]");
        }
        print(".%s", field(spelling(n), false, n));
    }
    else if (k == CXCursor_ArraySubscriptExpr)
    {
        access(n, false);
    }
    else if (k == CXCursor_BinaryOperator)
    {
        binary(n);
    }
    else if (k == CXCursor_ConditionalOperator)
    {
        print("if (");
        expression(l, BOOL, 0);
        print(") ");
        expression(second(n), t, 0);
        print(" else ");
        expression(third(n), t, 0);
    }
    else if (k == CXCursor_CStyleCastExpr)
    {
        if (!l || t == VOID)
        {
            drop("void cast", n);
        }
        if (!tree[n].type && null_literal(n))
        {
            print("0");
        }
        else if (!fn.numeric && effective(l) == t)
        {
            expression(l, t, precedence);
        }
        else
        {
            print("%s(", types[t]);
            expression(l, 0, 0);
            print(")");
        }
    }
    else if (k == CXCursor_UnaryOperator)
    {
        if (op == CXUnaryOperator_Deref)
        {
            access(n, false);
        }
        else if (op == CXUnaryOperator_AddrOf || op == CXUnaryOperator_Plus || op == CXUnaryOperator_Extension)
        {
            expression(l, t, precedence);
        }
        else if (op == CXUnaryOperator_LNot || op == CXUnaryOperator_Not || op == CXUnaryOperator_Minus)
        {
            print("%s", op == CXUnaryOperator_LNot ? "!" : op == CXUnaryOperator_Not ? "~" : "-");
            expression(l, t, 5);
        }
        else
        {
            drop("nested increment", n);
        }
    }
    else if (predicted)
    {
        // The second operand is a branch probability hint. Testing the
        // first directly has the same truth value as testing its long.
        if (wanted == BOOL)
        {
            expression(second(n), BOOL, precedence);
        }
        else
        {
            print("%s(", types[t]);
            expression(second(n), 0, 0);
            print(")");
        }
    }
    else if (k == CXCursor_CallExpr)
    {
        int arity = clang_Cursor_getNumArguments(tree[n].c);
        const char* name = import_name(n, arity);
        print("%s(", name);
        int count = 0;
        for (int a = next(l); a; a = next(a))
        {
            if (count)
            {
                print(", ");
            }
            int type = fn.numeric && tree[n].target ? signatures[tree[n].target].args[count] : U32;
            if (fn.numeric && intrinsic(n) && !count)
            {
                type = strstr(name, "64") ? U64 : U32;
            }
            expression(a, type, 0);
            ++count;
        }
        if (count != arity)
        {
            drop("call shape", n);
        }
        print(")");
    }
    else if (k == CXCursor_StringLiteral || k == CXCursor_FloatingLiteral)
    {
        uint32_t h = 2166136261u;
        for (unsigned j = tree[n].start; j < tree[n].finish; ++j)
        {
            h = (h ^ (unsigned char)source[j]) * 16777619u;
        }
        print("%u", h);
    }
    else if (k == CXCursor_CompoundLiteralExpr)
    {
        expression(l, t, 0);
    }
    else if (k == CXCursor_InitListExpr)
    {
        if (!l)
        {
            print("0");
        }
        else
        {
            print("(");
            for (int j = l; j; j = next(j))
            {
                if (j != l)
                {
                    print(" ^ ");
                }
                expression(j, U32, 4);
            }
            print(")");
        }
    }
    else if (constant(n, &value))
    {
        print("%" PRIu64, value);
    }
    else
    {
        drop("expression", n);
    }
    if (cast || bracket)
    {
        print(")");
    }
}

static void statement(int n);
// Lift effects into their own statements. Never hoist them across a
// short-circuit edge, out of a conditional arm or out of a loop test.
static void effects(int n, bool conditional)
{
    if (n)
    {
        int op = tree[n].op;
        bool increment = kind(n) == CXCursor_UnaryOperator && op >= CXUnaryOperator_PostInc && op <= CXUnaryOperator_PreDec;
        bool assign = (kind(n) == CXCursor_BinaryOperator || kind(n) == CXCursor_CompoundAssignOperator) && op >= CXBinaryOperator_Assign;
        if (increment || assign)
        {
            if (conditional)
            {
                drop("conditional effect", n);
            }
            int l = first(n);
            if (assign && op == CXBinaryOperator_Comma)
            {
                statement(l);
                effects(second(n), false);
                int t = effective(second(n));
                indent();
                print("data old%d: %s = ", ++fn.temps, types[t]);
                expression(second(n), t, 0);
                print(";\n");
            }
            else
            {
                if (!increment || op >= CXUnaryOperator_PreInc)
                {
                    statement(n);
                }
                indent();
                print("data old%d = ", ++fn.temps);
                expression(l, 0, 0);
                print(";\n");
                if (increment && op <= CXUnaryOperator_PostDec)
                {
                    statement(n);
                }
            }
            tree[n].temporary = fn.temps;
            // The assignment and the saved value each read the place.
            // A second effect in it would not be a stable projection.
            int place = peel(l);
            if (kind(place) != CXCursor_DeclRefExpr && kind(place) != CXCursor_MemberRefExpr && kind(place) != CXCursor_ArraySubscriptExpr &&
                !(kind(place) == CXCursor_UnaryOperator && tree[place].op == CXUnaryOperator_Deref))
            {
                fn.native = false;
            }
        }
        else
        {
            bool lazy = kind(n) == CXCursor_ConditionalOperator || (kind(n) == CXCursor_BinaryOperator && rank(op) == 1);
            for (int j = first(n); j; j = next(j))
            {
                effects(j, conditional || (lazy && j != first(n)));
            }
        }
    }
}
static void open_block(void)
{
    print(" {\n");
    ++fn.indent;
}
static void close_block(void)
{
    --fn.indent;
    indent();
    print("}\n");
}
static void nested(int n)
{
    open_block();
    statement(n);
    close_block();
}
static void switch_statement(int n)
{
    int test = first(n), body = next(test);
    if (kind(body) != CXCursor_CompoundStmt)
    {
        drop("switch form", n);
    }
    indent();
    print("switch (");
    expression(test, 0, 0);
    print(")");
    open_block();
    bool fallback = false;
    for (int arm = first(body); arm;)
    {
        indent();
        int following = next(arm), item = arm;
        if (fallback)
        {
            drop("default order", arm);
        }
        if (kind(item) == CXCursor_DefaultStmt)
        {
            print("else");
            fallback = true;
            item = first(item);
        }
        else if (kind(item) == CXCursor_CaseStmt)
        {
            do
            {
                if (item != arm)
                {
                    print(", ");
                }
                uint64_t value = 0;
                if (!constant(first(item), &value))
                {
                    drop("case constant", item);
                }
                print("%" PRIu64, fn.numeric ? value : (uint32_t)value);
                item = second(item);
            } while (kind(item) == CXCursor_CaseStmt);
        }
        else
        {
            drop("switch label", item);
        }
        print(" =>");
        open_block();
        bool ends = false;
        while (item)
        {
            if (kind(item) == CXCursor_BreakStmt || kind(item) == CXCursor_ReturnStmt)
            {
                ends = true;
            }
            if (kind(item) != CXCursor_BreakStmt)
            {
                statement(item);
            }
            if (!following || kind(following) == CXCursor_CaseStmt || kind(following) == CXCursor_DefaultStmt)
            {
                item = 0;
            }
            else
            {
                item = following;
                following = next(item);
            }
        }
        if (!ends && following)
        {
            drop("fallthrough", arm);
        }
        close_block();
        arm = following;
    }
    if (!fallback)
    {
        indent();
        print("else => {\n");
        indent();
        print("}\n");
    }
    close_block();
}
static void repeat(int n)
{
    int body = tree[n].last;
    int init = 0, cond = 0, step = 0;
    if (kind(n) == CXCursor_ForStmt)
    {
        int part = 0, parens = 0;
        for (unsigned pos = tree[n].start; pos < tree[body].start; ++pos)
        {
            char c = source[pos];
            if (c == '(')
            {
                ++parens;
            }
            else if (c == ')')
            {
                --parens;
            }
            for (int j = first(n); j && j != body; j = next(j))
            {
                if (pos == tree[j].start)
                {
                    if (!part)
                    {
                        init = j;
                    }
                    else if (part == 1)
                    {
                        cond = j;
                    }
                    else
                    {
                        step = j;
                    }
                }
            }
            if (parens == 1 && c == ';')
            {
                ++part;
            }
        }
        if (part != 2)
        {
            drop("loop header", n);
        }
    }
    else
    {
        cond = first(n);
    }
    if (init)
    {
        statement(init);
    }
    indent();
    print("loop (");
    if (cond)
    {
        expression(cond, BOOL, 0);
    }
    else
    {
        print("true");
    }
    print(")");
    if (fn.loops >= 128)
    {
        drop("loop depth", n);
    }
    fn.increment[fn.loops++] = step;
    open_block();
    statement(body);
    if (step)
    {
        statement(step);
    }
    close_block();
    --fn.loops;
}
static bool anchored(int n)
{
    n = peel(n);
    int k = kind(n);
    bool result = k == CXCursor_DeclRefExpr
                      ? tree[n].local >= 0
                      : k == CXCursor_MemberRefExpr || k == CXCursor_ArraySubscriptExpr || k == CXCursor_CStyleCastExpr || k == CXCursor_CallExpr;
    if (k == CXCursor_CStyleCastExpr && !fn.numeric && effective(first(n)) == effective(n))
    {
        result = anchored(first(n));
    }
    if (k == CXCursor_BinaryOperator && effective(n) != BOOL)
    {
        result = anchored(first(n)) || anchored(second(n));
    }
    return result;
}
static void variable(int n)
{
    Local* var = &fn.local[tree[n].local];
    int init = clang_Cursor_isNull(clang_Cursor_getVarDeclInitializer(tree[n].c)) ? 0 : tree[n].last;
    indent();
    print("data %s", var->name);
    if (!init || (!anchored(init) && effective(init) != BOOL && var->type != S32))
    {
        print(": %s", types[var->type]);
    }
    print(" = ");
    if (init)
    {
        expression(init, var->type, 0);
    }
    else
    {
        print("zero");
    }
    print(";\n");
}
// Track writes on the projected representation. Reading a handle while
// writing the table does not make the handle itself mutable.
static void mark_write(int n)
{
    n = peel(n);
    int base = tree[peel(first(n))].local;
    if (kind(n) == CXCursor_MemberRefExpr)
    {
        if (base >= 0 && fn.local[base].direct)
        {
            fn.local[base].mut = true;
        }
        else
        {
            fn.rows_mut = true;
        }
    }
    else if (kind(n) == CXCursor_ArraySubscriptExpr || (kind(n) == CXCursor_UnaryOperator && tree[n].op == CXUnaryOperator_Deref))
    {
        if (base >= 0 && fn.local[base].span)
        {
            fn.local[base].mut = true;
        }
        else
        {
            fn.heap_mut = true;
        }
    }
    else if (kind(n) == CXCursor_DeclRefExpr && tree[n].local < 0)
    {
        fn.rows_mut = true;
    }
}
static void statement(int n)
{
    n = peel(n);
    int k = kind(n);
    int l = first(n), r = next(l);
    int op = tree[n].op;
    if (k == CXCursor_CompoundStmt || k == CXCursor_DeclStmt || (k == CXCursor_UnexposedStmt && l))
    {
        for (int p = l; p; p = next(p))
        {
            statement(p);
        }
    }
    else if (k == CXCursor_VarDecl)
    {
        if (n != fn.output)
        {
            effects(tree[n].last, false);
            variable(n);
        }
    }
    else if (k == CXCursor_ReturnStmt && fn.builder)
    {
        effects(fn.builder, false);
        for (int j = 0; j < members; ++j)
        {
            Part* p = &parts[j];
            const char* name = field(p->name, false, 0);
            fn.field[j].type = p->type;
            indent();
            print("result.%s = ", name);
            if (p->value)
            {
                expression(p->value, p->type, 0);
            }
            else
            {
                print("%s", p->type == BOOL ? "false" : "0");
            }
            print(";\n");
        }
        indent();
        print("return;\n");
    }
    else if (k == CXCursor_ReturnStmt)
    {
        effects(l, false);
        indent();
        print("return");
        if (l)
        {
            print(" ");
            expression(l, fn.result, 0);
        }
        else if (fn.result != VOID)
        {
            drop("return", n);
        }
        print(";\n");
    }
    else if (k == CXCursor_IfStmt)
    {
        effects(l, false);
        indent();
        print("if (");
        expression(l, BOOL, 0);
        print(")");
        nested(r);
        if (next(r))
        {
            indent();
            print("else");
            nested(next(r));
        }
    }
    else if (k == CXCursor_ForStmt || k == CXCursor_WhileStmt)
    {
        repeat(n);
    }
    else if (k == CXCursor_DoStmt)
    {
        if (fn.loops >= 128)
        {
            drop("loop depth", n);
        }
        fn.increment[fn.loops++] = -1;
        indent();
        print("loop (true)");
        open_block();
        statement(l);
        indent();
        print("if (!(");
        expression(r, BOOL, 0);
        print("))");
        open_block();
        indent();
        print("break;\n");
        close_block();
        close_block();
        --fn.loops;
    }
    else if (k == CXCursor_BreakStmt || k == CXCursor_ContinueStmt)
    {
        if (!fn.loops)
        {
            drop("nested switch break", n);
        }
        if (k == CXCursor_ContinueStmt)
        {
            int inc = fn.increment[fn.loops - 1];
            if (inc < 0)
            {
                drop("do continue", n);
            }
            if (inc)
            {
                statement(inc);
            }
        }
        indent();
        print("%s;\n", k == CXCursor_BreakStmt ? "break" : "continue");
    }
    else if (k == CXCursor_SwitchStmt)
    {
        switch_statement(n);
    }
    else if (k == CXCursor_CallExpr)
    {
        effects(n, false);
        indent();
        expression(n, 0, 0);
        print(";\n");
    }
    else if (k == CXCursor_CStyleCastExpr && tree[n].type == VOID)
    {
        if (kind(peel(l)) == CXCursor_CallExpr)
        {
            statement(l);
        }
    }
    else if (k == CXCursor_UnaryOperator && op >= CXUnaryOperator_PostInc && op <= CXUnaryOperator_PreDec)
    {
        mark_write(l);
        indent();
        expression(l, 0, 0);
        print(" %s= 1;\n", op == CXUnaryOperator_PreInc || op == CXUnaryOperator_PostInc ? "+" : "-");
    }
    else if (k == CXCursor_BinaryOperator && op == CXBinaryOperator_Comma)
    {
        statement(l);
        statement(r);
    }
    else if (k == CXCursor_BinaryOperator || k == CXCursor_CompoundAssignOperator)
    {
        if (op < CXBinaryOperator_Assign || op >= CXBinaryOperator_Comma)
        {
            drop("unused value", n);
        }
        effects(r, false);
        effects(l, false);
        mark_write(l);
        indent();
        expression(l, 0, 0);
        print(" %s ", operators[op]);
        expression(r, effective(l), 0);
        print(";\n");
    }
    else if (k == CXCursor_UnaryOperator && op == CXUnaryOperator_AddrOf)
    {
        fn.native = false;
        indent();
        print("data discard%d: u32 = ", ++fn.temps);
        expression(l, U32, 0);
        print(";\n");
    }
    else if (k != CXCursor_NullStmt)
    {
        drop("statement", n);
    }
}
static void header(void)
{
    print("code b_%s : fn (", fn.name);
    int total = fn.params + fn.rows + fn.heap + (fn.builder != 0);
    if (total > 8)
    {
        drop("function arity", 1);
    }
    for (int i = 0; i < fn.params; ++i)
    {
        Local* v = &fn.local[i];
        if (i)
        {
            print(", ");
        }
        if (v->type == DIRECT)
        {
            print("%s: %sRow_%u", v->name, v->mut ? "mut " : "", functions);
        }
        else if (v->type == SPAN)
        {
            print("%s: %s[..u32]%s", v->name, v->mut ? "mut " : "", types[v->element]);
        }
        else if (v->written)
        {
            print("in%d: %s", i, types[v->type]);
        }
        else
        {
            print("%s: %s", v->name, types[v->type]);
        }
    }
    if (fn.builder)
    {
        print("%sresult: mut Row_%u", fn.params ? ", " : "", functions);
    }
    if (fn.heap)
    {
        print("%swords: %s[..u32]%s", fn.params ? ", " : "", fn.heap_mut ? "mut " : "", types[fn.numeric && fn.table_type ? fn.table_type : U32]);
    }
    if (fn.rows)
    {
        print("%srows: %s[..u32]Row_%u", fn.params || fn.heap ? ", " : "", fn.rows_mut ? "mut " : "", functions);
    }
    print(")");
    if (fn.result != VOID)
    {
        print(" %s", types[fn.result]);
    }
    print(" {\n");
}
static bool reserved(const char* s)
{
    static const char* const words[] = {"if",   "else", "switch", "loop", "break", "continue", "true", "false",
                                        "zero", "data", "return", "mut",  "and",   "or",       "fn",   "code"};
    bool found = false;
    for (int i = BOOL; i < VOID; ++i)
    {
        found |= !strcmp(types[i], s);
    }
    for (unsigned i = 0; i < sizeof(words) / sizeof(*words); ++i)
    {
        found |= !strcmp(words[i], s);
    }
    return found;
}
static void count_body(size_t start)
{
    static char dict[3][4096][64];
    unsigned used = 0, statement_size = 0;
    const char* p = output;
    int previous = 0;
    while (*p)
    {
        if (isspace(*p))
        {
            ++p;
            continue;
        }
        const char* s = p++;
        bool id = isalpha(*s) || *s == '_';
        if (id || isdigit(*s))
        {
            while (isalnum(*p) || *p == '_')
            {
                ++p;
            }
        }
        else if ((*p == '=' && strchr("<>=!+-*/%&^|", *s)) || (*s == '=' && *p == '>') || (*p == *s && strchr(".<>", *s)))
        {
            if (*p++ == *s && (*s == '<' || *s == '>') && *p == '=')
            {
                ++p;
            }
        }
        ++fn.token_count;
        if (s >= output + start && (*s != '}' || p[1] != 0))
        {
            ++fn.body_count;
            ++statement_size;
            if (*s == ';' || *s == '{' || *s == '}')
            {
                if (statement_size > fn.biggest)
                {
                    fn.biggest = statement_size;
                }
                if (used + statement_size > 64)
                {
                    ++fn.windows;
                    used = 0;
                }
                used += statement_size;
                statement_size = 0;
            }
        }
        if (fn.token_count > 2 && (id || isdigit(*s)))
        {
            char key[64];
            if (p - s > 63)
            {
                drop("long name", 1);
            }
            memcpy(key, s, (size_t)(p - s));
            key[p - s] = 0;
            if (!reserved(key))
            {
                int bank = id ? (previous == '.') : 2;
                unsigned k = 0;
                while (k < fn.banks[bank] && strcmp(key, dict[bank][k]))
                {
                    ++k;
                }
                if (k == fn.banks[bank])
                {
                    if (k == 4096)
                    {
                        drop("dictionary storage", 1);
                    }
                    strcpy(dict[bank][fn.banks[bank]++], key);
                }
            }
        }
        previous = *s;
    }
    fn.windows += used > 0;
    if (fn.banks[0] > 256 || fn.banks[1] > 256 || fn.banks[2] > 256)
    {
        drop("dictionary", 1);
    }
    if (fn.biggest > 64)
    {
        drop("statement width", 1);
    }
}
static void common_subset(void)
{
    // Keep an identical function list even in the practical C arm. An
    // implicit clang builtin with no declaration would not link as an
    // ordinary external, and C atomics have no L0 projection here.
    for (int j = 0; j < fn.calls; ++j)
    {
        if (fn.call[j].name[0] == 'b')
        {
            continue;
        }
        const char* s = fn.call[j].name + 5;
        if (!strcmp(s, "__rdtsc"))
        {
            drop("implicit intrinsic", 1);
        }
        if (!strncmp(s, "__builtin_", 10))
        {
            const char* allow[] = {"expect",     "ctz",          "ctzll",        "clz",      "clzll",  "bswap64", "popcount",
                                   "popcountll", "mul_overflow", "add_overflow", "va_start", "va_end", "trap"};
            bool found = false;
            for (unsigned k = 0; k < sizeof(allow) / sizeof(*allow); ++k)
            {
                found |= !strcmp(s + 10, allow[k]);
            }
            if (!found)
            {
                drop("clang builtin", 1);
            }
        }
    }
    for (unsigned j = tree[fn.body].start; j < tree[fn.body].finish; ++j)
    {
        if (source[j] == '_' && (!strncmp(source + j, "__atomic_", 9) || !strncmp(source + j, "__c11_atomic", 12)))
        {
            drop("atomic", 1);
        }
    }
}
// Append to just the original bodies of the native subset. Do not pull
// library headers into a preprocessed file. Guard each pointer argument
// independently under ASan, even when two slices are adjacent in the model.
static FILE* bridge;
static CXType base_type(int i)
{
    CXType t = canonical(fn.local[i].decl);
    return fn.local[i].by_value ? t : clang_getPointeeType(t);
}
static CXType row_element(void)
{
    CXType t = canonical(fn.row_field);
    return clang_getCanonicalType(t.kind == CXType_Pointer ? clang_getPointeeType(t) : clang_getArrayElementType(t));
}
static void row_copy(FILE* f, bool input)
{
    CXType row = row_element();
    long long size = clang_Type_getSizeOf(row);
    int slot = fn.params + fn.heap;
    if (input)
    {
        long long align = clang_Type_getAlignOf(row);
        fprintf(f, "unsigned char *records=aligned_alloc(%lld,%lld*n[%d]); __builtin_memset(records,0,%lld*n[%d]);\n", align, size, slot, size, slot);
    }
    fprintf(f, "for(unsigned k=0;k<n[%d];k++){\n", slot);
    for (int j = 0; j < fn.fields; ++j)
    {
        Symbol* s = &fn.field[j];
        for (int n = 2; n <= node_count; ++n)
        {
            if (kind(n) == CXCursor_MemberRefExpr && kind(peel(first(n))) == CXCursor_ArraySubscriptExpr && !strcmp(spelling(n), s->name + 2))
            {
                long long off = clang_Type_getOffsetOf(row, s->name + 2);
                long long bytes = clang_Type_getSizeOf(canonical(n));
                if (off < 0 || off % 8 || bytes < 1 || bytes > 8)
                {
                    fatal("row layout");
                }
                if (input)
                {
                    fprintf(f, "__builtin_memcpy(records+k*%lld+%lld,p+a[%d]+k*%u+%u,%lld);\n", size, off / 8, slot, fn.row_size, s->offset, bytes);
                }
                else
                {
                    fprintf(f, "__builtin_memcpy(p+a[%d]+k*%u+%u,records+k*%lld+%lld,%lld);\n", slot, fn.row_size, s->offset, size, off / 8, bytes);
                }
                break;
            }
        }
    }
    fprintf(f, "}\n");
    if (!input)
    {
        fprintf(f, "__builtin_free(records);\n");
    }
}
static void copy_fields(FILE* f, int i, bool input)
{
    for (int j = 0; j < fn.fields; ++j)
    {
        Symbol* s = &fn.field[j];
        for (int n = 2; n <= node_count; ++n)
        {
            if (kind(n) == CXCursor_MemberRefExpr && tree[peel(first(n))].local == i && !strcmp(spelling(n), s->name + 2))
            {
                long long off = clang_Type_getOffsetOf(base_type(i), s->name + 2);
                long long size = clang_Type_getSizeOf(canonical(n));
                bool array = canonical(n).kind == CXType_ConstantArray;
                if (off < 0 || off % 8 || size < 1 || (size > 8 && !array))
                {
                    fatal("field layout");
                }
                if (tree[n].presence)
                {
                    if (input)
                    {
                        fprintf(f, "{unsigned h; __builtin_memcpy(&h,p+a[%d]+%u,4); void *ptr=h?x%d:(void*)0; __builtin_memcpy(x%d+%lld,&ptr,sizeof(ptr));}\n",
                                i, s->offset, i, i, off / 8);
                    }
                }
                else if (fn.row_field && !strcmp(spelling(n), spelling(fn.row_field)))
                {
                    long long width = clang_Type_getSizeOf(row_element());
                    int slot = fn.params + fn.heap;
                    fprintf(f, "{unsigned h; __builtin_memcpy(&h,p+a[%d]+%u,4); if(h>=n[%d]){n[0]=~0u; return 0;} unsigned char *ptr=records+h*%lld; ", i,
                            s->offset, slot, width);
                    if (array && input)
                    {
                        fprintf(f, "__builtin_memcpy(x%d+%lld,ptr,(n[%d]-h)*%lld);", i, off / 8, slot, width);
                    }
                    else if (array)
                    {
                        fprintf(f, "__builtin_memcpy(ptr,x%d+%lld,(n[%d]-h)*%lld);", i, off / 8, slot, width);
                    }
                    else if (input)
                    {
                        fprintf(f, "__builtin_memcpy(x%d+%lld,&ptr,sizeof(ptr));", i, off / 8);
                    }
                    fprintf(f, "}\n");
                }
                else if (array)
                {
                    unsigned width = 1u << ((fn.table_type - U8) / 2);
                    fprintf(f, "{unsigned h; __builtin_memcpy(&h,p+a[%d]+%u,4); if(h>=n[%d]){n[0]=~0u; return 0;} unsigned len=(n[%d]-h)*%u; ", i, s->offset,
                            fn.params, fn.params, width);
                    if (input)
                    {
                        fprintf(f, "__builtin_memcpy(x%d+%lld,table+h*%u,len);}\n", i, off / 8, width);
                    }
                    else
                    {
                        fprintf(f, "__builtin_memcpy(table+h*%u,x%d+%lld,len);}\n", width, i, off / 8);
                    }
                }
                else if (canonical(n).kind == CXType_Pointer)
                {
                    if (input)
                    {
                        unsigned width = 1u << ((fn.table_type - U8) / 2);
                        fprintf(f,
                                "{unsigned h; __builtin_memcpy(&h,p+a[%d]+%u,4); if(h>=n[%d]){n[0]=~0u; return 0;} unsigned char *ptr=table+h*%u; "
                                "__builtin_memcpy(x%d+%lld,&ptr,sizeof(ptr));}\n",
                                i, s->offset, fn.params, width, i, off / 8);
                    }
                }
                else if (input)
                {
                    fprintf(f, "__builtin_memcpy(x%d+%lld,p+a[%d]+%u,%lld);\n", i, off / 8, i, s->offset, size);
                }
                else
                {
                    fprintf(f, "__builtin_memcpy(p+a[%d]+%u,x%d+%lld,%lld);\n", i, s->offset, i, off / 8, size);
                }
                break;
            }
        }
    }
}
static void adapter(void)
{
    FILE* f = bridge;
    unsigned stride = fn.heap ? 1u << ((fn.table_type - U8) / 2) : 0;
    fprintf(f, "\nunsigned long long original_b_%s(unsigned long long *a,unsigned *n,unsigned char *p){\n", fn.name);
    if (fn.rows)
    {
        row_copy(f, true);
    }
    if (fn.heap)
    {
        fprintf(f, "unsigned char *table=__builtin_malloc(n[%d]*%u); __builtin_memcpy(table,p+a[%d],n[%d]*%u);\n", fn.params, stride, fn.params, fn.params,
                stride);
    }
    for (int i = 0; i < fn.params; ++i)
    {
        Local* v = &fn.local[i];
        if (v->span)
        {
            unsigned width = 1u << ((v->element - U8) / 2);
            fprintf(f, "void *x%d=__builtin_malloc(n[%d]*%u); __builtin_memcpy(x%d,p+a[%d],n[%d]*%u);\n", i, i, width, i, i, i, width);
        }
        else if (v->direct)
        {
            long long size = clang_Type_getSizeOf(base_type(i));
            if (size <= 0)
            {
                fatal("record size");
            }
            long long align = clang_Type_getAlignOf(base_type(i));
            fprintf(f, "unsigned char *x%d=aligned_alloc(%lld,%lld); __builtin_memset(x%d,0,%lld);\n", i, align, size, i, size);
            copy_fields(f, i, true);
        }
    }
    fprintf(f, "unsigned long long result=0;\n");
    if (fn.builder)
    {
        fprintf(f, "__auto_type answer=");
    }
    else if (fn.result != VOID)
    {
        fprintf(f, "result=(unsigned long long)");
    }
    fprintf(f, "b_%s(", fn.name);
    for (int i = 0; i < fn.params; ++i)
    {
        if (i)
        {
            fprintf(f, ",");
        }
        if (fn.local[i].by_value)
        {
            char type[256];
            save(type, sizeof(type), clang_getTypeSpelling(clang_getCursorType(tree[fn.local[i].decl].c)));
            fprintf(f, "*(%s*)x%d", type, i);
        }
        else if (fn.local[i].span)
        {
            fprintf(f, "n[%d]?x%d:(void*)0", i, i);
        }
        else if (fn.local[i].direct)
        {
            fprintf(f, "(void*)x%d", i);
        }
        else
        {
            fprintf(f, "a[%d]", i);
        }
    }
    fprintf(f, ");\n");
    if (fn.builder)
    {
        for (int i = 0; i < members; ++i)
        {
            int t = parts[i].type;
            unsigned width = t == BOOL ? 1u : 1u << ((t - U8) / 2);
            fprintf(f, "__builtin_memcpy(p+a[%d]+%u,(unsigned char*)&answer+%u,%u);\n", fn.params, fn.field[i].offset, parts[i].offset, width);
        }
    }
    for (int i = 0; i < fn.params; ++i)
    {
        Local* v = &fn.local[i];
        if (v->span)
        {
            unsigned width = 1u << ((v->element - U8) / 2);
            fprintf(f, "__builtin_memcpy(p+a[%d],x%d,n[%d]*%u); __builtin_free(x%d);\n", i, i, i, width, i);
        }
        else if (v->direct)
        {
            copy_fields(f, i, false);
            fprintf(f, "__builtin_free(x%d);\n", i);
        }
    }
    if (fn.heap)
    {
        fprintf(f, "__builtin_memcpy(p+a[%d],table,n[%d]*%u); __builtin_free(table);\n", fn.params, fn.params, stride);
    }
    if (fn.rows)
    {
        row_copy(f, false);
    }
    unsigned bits = fn.result <= BOOL ? 1 : fn.result >= U64 ? 64 : 8u << ((fn.result - U8) / 2);
    fprintf(f, "return result&0x%" PRIx64 "ull;\n}\n", UINT64_MAX >> (64 - bits));
}
static void emit_function(void)
{
    static char body[MAX_TEXT];
    length = 0;
    fn.indent = 1;
    for (int i = 0; i < fn.params; ++i)
    {
        Local* v = &fn.local[i];
        if (v->written)
        {
            indent();
            print("data %s = in%d;\n", v->name, i);
        }
    }
    statement(fn.body);
    for (int i = 0; i < fn.params && !fn.fields; ++i)
    {
        if (fn.local[i].type == DIRECT)
        {
            field("slot", false, 0);
        }
    }
    size_t size = length;
    memcpy(body, output, size);
    length = 0;
    header();
    size_t start = length;
    if (length + size + 4 >= sizeof(output))
    {
        drop("body size", 1);
    }
    memcpy(output + length, body, size);
    length += size;
    print("}\n");
    count_body(start);
    common_subset();
    unsigned row_size = 0, row_align = 1;
    for (int j = 0; j < fn.fields; ++j)
    {
        Symbol* f = &fn.field[j];
        unsigned b = f->type == BOOL ? 1u : 1u << ((f->type - U8) / 2);
        if (b > row_align)
        {
            row_align = b;
        }
        row_size = (row_size + b - 1) & -b;
        f->offset = row_size;
        row_size += b;
    }
    fn.row_size = (row_size + row_align - 1) & -row_align;
    if ((fn.rows && !fn.row_field) || (fn.heap && !fn.table_type))
    {
        fn.native = false;
    }
    for (int i = 0; i < fn.params; ++i)
    {
        if (fn.local[i].by_value && fn.local[i].mut)
        {
            fn.native = false;
        }
    }
    if (fn.native)
    {
        adapter();
        bool closed = fn.result != VOID && !fn.heap && !fn.rows;
        for (int i = 0; i < fn.params; ++i)
        {
            closed &= fn.local[i].type < VOID;
        }
        if (closed)
        {
            if (known == 8191)
            {
                fatal("scalar signatures");
            }
            Scalar* sig = &signatures[++known];
            strcpy(sig->name, fn.name);
            sig->count = fn.params;
            for (int i = 0; i < fn.params; ++i)
            {
                sig->args[i] = fn.local[i].type;
            }
        }
    }
    fprintf(declarations, "%s\t%u\t%s\t%d", unit, functions, fn.name, fn.calls);
    for (int j = 0; j < fn.calls; ++j)
    {
        fprintf(declarations, "\t%s", fn.call[j].name);
    }
    fprintf(declarations, "\n");
    long where = ftell(bodies);
    if (fn.fields)
    {
        fprintf(bodies, "type Row_%u = struct {\n", functions);
        for (int j = 0; j < fn.fields; ++j)
        {
            fprintf(bodies, "    %s: %s,\n", fn.field[j].name, types[fn.field[j].type]);
        }
        fprintf(bodies, "}\n");
    }
    fprintf(bodies, "%s", output);
    fprintf(facts, "%s\t%u\t%s\t%ld\t%ld\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%d\t%d\t%u\t%u\t%u\t%u\t%s\t%u\n", unit, functions, fn.name, where,
            ftell(bodies) - where, fn.original, fn.body_tokens, fn.token_count, fn.body_count, fn.windows, fn.banks[0], fn.banks[1], fn.banks[2], fn.biggest,
            fn.features, fn.fields, fn.native, fn.numeric, tree[1].start, offset(clang_getCursorLocation(tree[1].c)), tree[fn.body].start, tree[1].finish,
            fn.path, fn.line);
    ++accepted;
    body_tokens += fn.body_count;
}
static bool belongs(const char* s)
{
    const char* src = "src/buster/compiler/";
    static const char* const prefixes[] = {"c_wavefront", "foreign", "link", "import", "lane", "executable", "inflate", "zstd"};
    bool match = false;
    if (!strncmp(s, src, strlen(src)))
    {
        const char* file = s + strlen(src);
        for (unsigned j = 0; j < sizeof(prefixes) / sizeof(*prefixes); ++j)
        {
            match |= !strncmp(file, prefixes[j], strlen(prefixes[j]));
        }
    }
    else
    {
        match = !strncmp(s, "tools/ci/", 9) || !strncmp(s, "tools/dco/", 10) || !strncmp(s, "tools/wavefront/", 16) || !strncmp(s, "tools/performance/", 18);
    }
    return match;
}
static bool unique(void)
{
    static char seen[MAX_UNIT][256];
    char key[256];
    int len = snprintf(key, sizeof(key), "%s/%s", fn.path, fn.name);
    if (len < 0 || len >= (int)sizeof(key))
    {
        fatal("deduplication key");
    }
    unsigned h = 0;
    for (int j = 0; j < len; ++j)
    {
        h = h * 101 + (unsigned char)key[j];
    }
    h %= MAX_UNIT;
    while (seen[h][0] && strcmp(key, seen[h]))
    {
        h = (h + 1) % MAX_UNIT;
    }
    bool fresh = !seen[h][0];
    if (fresh)
    {
        strcpy(seen[h], key);
    }
    return fresh;
}
static unsigned count_tokens(CXCursor cursor)
{
    CXToken* tokens = NULL;
    unsigned count = 0;
    clang_tokenize(tu, clang_getCursorExtent(cursor), &tokens, &count);
    unsigned total = 0, skip = 0;
    for (unsigned j = 0; j < count; ++j)
    {
        unsigned i = offset(clang_getTokenLocation(tu, tokens[j]));
        if (i >= skip && source[i] == '#' && (!i || source[i - 1] == '\n'))
        {
            skip = i;
            while (skip < source_size && source[skip] != '\n')
            {
                ++skip;
            }
        }
        total += i >= skip;
    }
    clang_disposeTokens(tu, tokens, count);
    return total;
}
static void translate(CXCursor c)
{
    memset(&fn, 0, offsetof(Function, local));
    memset(&fn.rows, 0, sizeof(fn) - offsetof(Function, rows));
    node_count = 0;
    scrap = 0;
    bad = 0;
    why = "keep";
    if (!setjmp(next_function))
    {
        CXString name;
        clang_getPresumedLocation(clang_getCursorLocation(c), &name, &fn.line, NULL);
        save(fn.path, sizeof(fn.path), name);
        if (belongs(fn.path))
        {
            save(fn.name, sizeof(fn.name), clang_getCursorSpelling(c));
            if (unique())
            {
                ++functions;
                int root = register_node(c, 0);
                fn.original = count_tokens(c);
                if (clang_Cursor_isVariadic(c))
                {
                    drop("variadic", 1);
                }
                if (clang_Cursor_getNumArguments(c) > 8)
                {
                    drop("function arity", 1);
                }
                clang_visitChildren(c, descend, &root);
                fn.body = tree[root].last;
                if (kind(fn.body) != CXCursor_CompoundStmt)
                {
                    drop("missing body", 1);
                }
                fn.body_tokens = count_tokens(tree[fn.body].c) - 2;
                memset(fn.local, 0, sizeof(fn.local));
                categorize();
                if (!strcmp(fn.name, "main"))
                {
                    snprintf(fn.name, 64, "entry_%s_%u", unit, functions);
                }
                if (strlen(fn.name) > 61)
                {
                    drop("long name", 1);
                }
                emit_function();
            }
            else
            {
                why = NULL;
            }
        }
        else
        {
            why = NULL;
        }
    }
    if (why)
    {
        fprintf(log_file, "%s\t%u\t%s\t%s\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%s", unit, functions, fn.path, fn.name, fn.line, fn.original, fn.body_tokens,
                fn.body_count, fn.banks[0], fn.banks[1], fn.banks[2], fn.biggest, fn.features, why);
        if (bad)
        {
            unsigned size = tree[bad].finish - tree[bad].start;
            fprintf(log_file, "\t%d\t", kind(bad));
            for (unsigned k = 0; k < size && k < 96; ++k)
            {
                char ch = source[tree[bad].start + k];
                fputc(isspace(ch) ? ' ' : ch, log_file);
            }
        }
        fputc('\n', log_file);
    }
}
static enum CXChildVisitResult visit(CXCursor c, CXCursor parent, CXClientData arg)
{
    (void)parent;
    (void)arg;
    if (clang_getCursorKind(c) == CXCursor_FunctionDecl && clang_isCursorDefinition(c))
    {
        translate(c);
    }
    return CXChildVisit_Continue;
}
static void process(CXIndex ix, const char* path)
{
    FILE* file = fopen(path, "rb");
    if (!file)
    {
        fatal("cannot open unit");
    }
    source_size = fread(source, 1, MAX_SOURCE, file);
    if (!feof(file) || !source_size)
    {
        fatal("unit size");
    }
    source[source_size] = 0;
    fclose(file);
    const char* args[] = {"-x",
                          "c",
                          "-std=gnu17",
                          "-march=x86-64-v4",
                          "-maes",
                          "-mgfni",
                          "-mvaes",
                          "-mavx512vbmi",
                          "-mavx512vbmi2",
                          "-mavx512vpopcntdq",
                          "-mavx512bitalg",
                          "-mavx512vnni",
                          "-Wno-everything"};
    tu = clang_parseTranslationUnit(ix, path, args, (int)(sizeof(args) / sizeof(*args)), NULL, 0, 0);
    if (!tu)
    {
        fatal("clang parse");
    }
    int errors = 0;
    for (unsigned i = 0; i < clang_getNumDiagnostics(tu); ++i)
    {
        CXDiagnostic d = clang_getDiagnostic(tu, i);
        if (clang_getDiagnosticSeverity(d) >= CXDiagnostic_Error && ++errors <= 2)
        {
            CXString text = clang_formatDiagnostic(d, clang_defaultDiagnosticDisplayOptions());
            fprintf(stderr, "%s: %s\n", unit, clang_getCString(text));
            clang_disposeString(text);
        }
        clang_disposeDiagnostic(d);
    }
    if (!errors)
    {
        clang_visitChildren(clang_getTranslationUnitCursor(tu), visit, NULL);
    }
    else
    {
        fatal("translation unit has diagnostics");
    }
    clang_disposeTranslationUnit(tu);
}
int main(int argc, char** argv)
{
    if (argc < 2)
    {
        fprintf(stderr, "usage: from 000 001 ... (in a directory with units/NNN.i)\n");
        exit(2);
    }
    CXIndex ix = clang_createIndex(1, 0);
    log_file = fopen("attempts.tsv", "w");
    facts = fopen("facts.tsv", "w");
    bodies = fopen("bodies.bbb", "w");
    declarations = fopen("imports.tsv", "w");
    if (!log_file || !facts || !bodies || !declarations)
    {
        fatal("outputs");
    }
    for (int i = 1; i < argc; ++i)
    {
        unit = argv[i];
        known = 0;
        char path[128];
        if (snprintf(path, sizeof(path), "units/%s.i", unit) >= (int)sizeof(path))
        {
            fatal("unit name");
        }
        char wrapper[80];
        snprintf(wrapper, sizeof(wrapper), "%s.bridge", unit);
        bridge = fopen(wrapper, "w");
        if (!bridge)
        {
            fatal("bridge");
        }
        fprintf(bridge, "extern void *aligned_alloc(unsigned long,unsigned long);\n");
        process(ix, path);
        if (fclose(bridge))
        {
            fatal("bridge");
        }
        fprintf(stderr, "%s: %u/%u, %" PRIu64 " body tokens\n", unit, accepted, functions, body_tokens);
        fflush(facts);
        fflush(bodies);
        fflush(declarations);
        fflush(log_file);
    }
    if (fclose(log_file) || fclose(facts) || fclose(bodies) || fclose(declarations))
    {
        fatal("output write");
    }
    clang_disposeIndex(ix);
    return 0;
}
