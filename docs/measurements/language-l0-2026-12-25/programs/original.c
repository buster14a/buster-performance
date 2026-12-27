// Produce the original, already-preprocessed C arm. Visit a translation unit
// once. Follow dependencies from each selection back into its declarations.
// Unselected function bodies do not travel with a needed prototype.
#include <clang-c/Index.h>
#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

enum
{
    MAX_BYTES = 32 << 20,
    MAX_DECL = 65536,
    MAX_CURSOR = 131072,
    MAX_SET = 24
};
typedef struct Decl Decl;
struct Decl
{
    unsigned start;
    unsigned end;
    unsigned name;
    unsigned brace;
    unsigned first;
    unsigned limit;
    unsigned used;
    unsigned body;
    unsigned sent;
    unsigned id;
    unsigned insert;
    unsigned bound;
    int kind;
    char symbol[64];
};
static Decl decl[MAX_DECL];
static unsigned count;
static CXCursor cursors[MAX_CURSOR];
static unsigned total;
static char source[MAX_BYTES + 1];
static unsigned bytes;
static const char* unit;
static unsigned bits;
static unsigned cutoff;
static unsigned identifiers[MAX_BYTES];
static bool changed;
static void check(bool ok, const char* what)
{
    if (!ok)
    {
        fprintf(stderr, "original: %s %s\n", unit, what);
        exit(2);
    }
}
static unsigned offset(CXSourceLocation loc)
{
    unsigned off;
    clang_getFileLocation(loc, NULL, NULL, NULL, &off);
    return off;
}
static unsigned left(CXCursor c)
{
    return offset(clang_getRangeStart(clang_getCursorExtent(c)));
}
static unsigned right(CXCursor c)
{
    return offset(clang_getRangeEnd(clang_getCursorExtent(c)));
}
static int compare(const void* a, const void* b)
{
    CXCursor x = *(const CXCursor*)a, y = *(const CXCursor*)b;
    unsigned i = left(x), j = left(y);
    return i == j ? (int)right(y) - (int)right(x) : (int)i - (int)j;
}
static enum CXChildVisitResult collect(CXCursor c, CXCursor parent, CXClientData arg)
{
    (void)parent;
    (void)arg;
    if (clang_isDeclaration(clang_getCursorKind(c)) && right(c) > left(c))
    {
        check(total < MAX_CURSOR, "cursor space");
        cursors[total++] = c;
    }
    return CXChildVisit_Continue;
}
static enum CXChildVisitResult find_brace(CXCursor c, CXCursor parent, CXClientData arg)
{
    (void)parent;
    if (clang_getCursorKind(c) == CXCursor_CompoundStmt)
    {
        *(unsigned*)arg = left(c);
    }
    return CXChildVisit_Continue;
}
static void index_unit(void)
{
    count = 0;
    qsort(cursors, total, sizeof(*cursors), compare);
    for (unsigned i = 0; i < total; ++i)
    {
        CXCursor c = cursors[i];
        unsigned a = left(c), b = right(c);
        check(b <= bytes, "range");
        if (!count || a >= decl[count - 1].end)
        {
            check(count < MAX_DECL, "declaration space");
            Decl* d = &decl[count++];
            *d = (Decl){.start = a, .end = b, .name = offset(clang_getCursorLocation(c)), .first = i, .kind = clang_getCursorKind(c)};
            if (d->kind == CXCursor_FunctionDecl && clang_isCursorDefinition(c))
            {
                clang_visitChildren(c, find_brace, &d->brace);
            }
        }
        Decl* d = &decl[count - 1];
        d->limit = i + 1;
        if (b > d->end)
        {
            d->end = b;
        }
    }
}
static Decl* containing(unsigned p)
{
    unsigned a = 0, b = count;
    while (a < b)
    {
        unsigned m = (a + b) / 2;
        if (decl[m].start <= p)
        {
            a = m + 1;
        }
        else
        {
            b = m;
        }
    }
    return a && p < decl[a - 1].end ? &decl[a - 1] : NULL;
}
static void use(CXCursor c)
{
    if (!clang_Cursor_isNull(c))
    {
        unsigned off = offset(clang_getCursorLocation(c));
        Decl* d = off ? containing(off) : NULL;
        if (d && (bits & ~d->used))
        {
            d->used |= bits;
            changed = true;
        }
    }
}
// Use the same external namespace in all three forms, including for
// definitions that would otherwise preempt libc symbols in the test driver.
static void definition(CXCursor use_site, CXCursor function)
{
    CXCursor body = clang_getCursorDefinition(function);
    if (!clang_Cursor_isNull(body))
    {
        unsigned pos = offset(clang_getCursorLocation(use_site));
        Decl* d = containing(offset(clang_getCursorLocation(body)));
        if (d && d->body && pos < bytes)
        {
            identifiers[pos] = 1u + (unsigned)(d - decl);
        }
    }
}
static enum CXChildVisitResult reference(CXCursor c, CXCursor parent, CXClientData arg)
{
    (void)parent;
    (void)arg;
    enum CXChildVisitResult result = CXChildVisit_Continue;
    if (left(c) < cutoff)
    {
        int kind = clang_getCursorKind(c);
        if (clang_isReference(kind) || kind == CXCursor_DeclRefExpr || kind == CXCursor_MemberRefExpr)
        {
            CXCursor ref = clang_getCursorReferenced(c);
            use(ref);
            if (clang_getCursorKind(ref) == CXCursor_FunctionDecl)
            {
                definition(c, ref);
            }
            if (kind == CXCursor_TypeRef)
            {
                use(clang_getCursorDefinition(ref));
            }
        }
        result = CXChildVisit_Recurse;
    }
    return result;
}
static void closure(void)
{
    do
    {
        changed = false;
        for (unsigned j = count; j > 0; --j)
        {
            Decl* d = &decl[j - 1];
            bits = d->used & ~d->sent;
            if (bits)
            {
                d->sent |= bits;
                for (unsigned i = d->first; i < d->limit; ++i)
                {
                    CXCursor c = cursors[i];
                    if (d->kind == CXCursor_FunctionDecl)
                    {
                        use(clang_getCanonicalCursor(c));
                        definition(c, c);
                        cutoff = d->brace ? d->brace : d->end;
                        clang_visitChildren(c, reference, NULL);
                        if (d->brace && (d->body & bits))
                        {
                            unsigned old = bits;
                            bits &= d->body;
                            cutoff = d->end;
                            clang_visitChildren(c, reference, NULL);
                            bits = old;
                        }
                    }
                    else
                    {
                        cutoff = d->end;
                        if (d->kind == CXCursor_VarDecl)
                        {
                            CXCursor init = clang_Cursor_getVarDeclInitializer(c);
                            if (!clang_Cursor_isNull(init))
                            {
                                cutoff = left(init);
                            }
                        }
                        clang_visitChildren(c, reference, NULL);
                    }
                }
            }
        }
    } while (changed);
}
static unsigned selection(const char* set, unsigned flag)
{
    char path[512];
    snprintf(path, sizeof(path), "%s/%s.ids", set, unit);
    FILE* file = fopen(path, "r");
    unsigned n = 0;
    if (file)
    {
        unsigned id, start, symbol, brace, end;
        char name[64];
        while (fscanf(file, "%u%63s%u%u%u%u", &id, name, &start, &symbol, &brace, &end) == 6)
        {
            Decl* d = containing(symbol);
            check(d && d->start == start && d->end == end && d->brace == brace && d->name == symbol, "selection");
            d->id = id;
            strcpy(d->symbol, name);
            d->body |= flag;
            d->used |= flag;
            ++n;
        }
        check(feof(file), "ids");
        fclose(file);
    }
    return n;
}
static unsigned after_name(unsigned p)
{
    while (p < bytes && (isalnum(source[p]) || source[p] == '_'))
    {
        ++p;
    }
    return p;
}
static bool same(unsigned start, unsigned end, const char* key)
{
    return end - start == strlen(key) && !memcmp(source + start, key, end - start);
}
// Give every selected definition external linkage and every dependency
// without a selected body just a declaration. Keep the original body bytes.
static void normalize(Decl* d)
{
    if (d->kind == CXCursor_StructDecl || d->kind == CXCursor_UnionDecl || d->kind == CXCursor_TypedefDecl ||
        clang_getCursorKind(cursors[d->limit - 1]) == CXCursor_TypedefDecl)
    {
        unsigned end = d->end;
        while (end < bytes && isspace(source[end]))
        {
            ++end;
        }
        if (!strncmp(source + end, "__attribute__", 13))
        {
            while (end < bytes && source[end] != ';')
            {
                ++end;
            }
            check(end < bytes, "attribute");
            d->end = end;
        }
    }
    if (d->kind == CXCursor_FunctionDecl || d->kind == CXCursor_VarDecl)
    {
        unsigned i = d->start;
        while (i < d->name)
        {
            if (isalpha(source[i]) || source[i] == '_')
            {
                unsigned end = after_name(i);
                if (same(i, end, "static") || same(i, end, "inline") || same(i, end, "__inline__") || same(i, end, "__inline") || same(i, end, "extern"))
                {
                    memset(source + i, ' ', end - i);
                }
                if ((same(i, end, "section") || same(i, end, "target") || same(i, end, "__target__")) && source[end] == '(')
                {
                    while (end < d->name && source[end] != ')')
                    {
                        ++end;
                    }
                    check(end < d->name, "function attribute");
                    ++end;
                    memset(source + i, ' ', end - i);
                    memcpy(source + i, "unused", 6);
                }
                if (same(i, end, "no_builtin") || same(i, end, "preserve_most") || same(i, end, "naked") || same(i, end, "__always_inline__") ||
                    same(i, end, "always_inline") || (same(i, end, "weak") && d->kind == CXCursor_FunctionDecl && identifiers[d->name]))
                {
                    memset(source + i, ' ', end - i);
                    if (end - i >= 6)
                    {
                        memcpy(source + i, "unused", 6);
                    }
                    else
                    {
                        memcpy(source + i, "used", 4);
                    }
                }
                i = end;
            }
            else
            {
                ++i;
            }
        }
        if (d->kind == CXCursor_FunctionDecl && !d->brace)
        {
            for (unsigned k = d->name; k + 6 < d->end; ++k)
            {
                if (!memcmp(source + k, "alias(", 6))
                {
                    unsigned stop = k + 6;
                    while (stop < d->end && source[stop] != ')')
                    {
                        ++stop;
                    }
                    check(stop < d->end, "alias");
                    memset(source + k, ' ', stop + 1 - k);
                    memcpy(source + k, "unused", 6);
                }
            }
        }
        if (d->kind == CXCursor_VarDecl && d->limit == d->first + 1)
        {
            CXCursor c = clang_Cursor_getVarDeclInitializer(cursors[d->first]);
            if (!clang_Cursor_isNull(c))
            {
                unsigned pos = left(c);
                while (pos > d->name && source[pos - 1] != '=')
                {
                    --pos;
                }
                if (pos > d->name)
                {
                    d->end = pos - 1;
                    long long size = clang_getArraySize(clang_getCanonicalType(clang_getCursorType(cursors[d->first])));
                    if (size > 0)
                    {
                        unsigned i = after_name(d->name);
                        while (i < d->end && isspace(source[i]))
                        {
                            ++i;
                        }
                        if (i < d->end && source[i] == '[')
                        {
                            ++i;
                            while (i < d->end && isspace(source[i]))
                            {
                                ++i;
                            }
                            if (i < d->end && source[i] == ']')
                            {
                                d->insert = i;
                                d->bound = (unsigned)size;
                            }
                        }
                    }
                }
            }
        }
    }
}
static void write_range(FILE* file, unsigned start, unsigned end, unsigned flag)
{
    for (unsigned i = start; i < end; ++i)
    {
        if (identifiers[i])
        {
            Decl* d = &decl[identifiers[i] - 1];
            if (d->body & flag)
            {
                fprintf(file, "%.*sb_%s", (int)(i - start), source + start, d->symbol);
                start = after_name(i);
                check(start > i && start <= end, "identifier");
                i = start - 1;
            }
        }
    }
    fprintf(file, "%.*s", (int)(end - start), source + start);
}
static void write_unit(const char* set, unsigned flag, unsigned expected)
{
    char path[512];
    snprintf(path, sizeof(path), "%s/%s.orig.c", set, unit);
    FILE* file = fopen(path, "w");
    check(file != NULL, path);
    unsigned n = 0;
    for (unsigned j = 0; j < count; ++j)
    {
        Decl* d = &decl[j];
        if (d->used & flag)
        {
            unsigned end = d->brace ? d->brace : d->end;
            if (d->kind == CXCursor_VarDecl)
            {
                fprintf(file, "extern ");
            }
            if (d->body & flag)
            {
                ++n;
                check(identifiers[d->name] == j + 1, "definition name");
                write_range(file, d->start, d->end, flag);
                fputc('\n', file);
            }
            else if (!strncmp(source + d->start, "typedef enum WfDeclMode : uint8_t", strlen("typedef enum WfDeclMode : uint8_t")))
            {
                const char* open = strchr(source + d->start, '{');
                const char* close = strchr(open, '}');
                check(open && close && close < source + end, "enum base");
                fprintf(file, "enum WfDeclMode %.*s;\ntypedef uint8_t WfDeclMode;\n", (int)(close + 1 - open), open);
            }
            else if (d->insert)
            {
                fprintf(file, "%.*s%u%.*s;\n", (int)(d->insert - d->start), source + d->start, d->bound, (int)(end - d->insert), source + d->insert);
            }
            else
            {
                write_range(file, d->start, end, flag);
                fprintf(file, ";\n");
            }
        }
    }
    check(!fclose(file) && n == expected, "write");
}
static void process(CXIndex ix, int sets, char** dirs)
{
    char path[512];
    snprintf(path, sizeof(path), "units/%s.i", unit);
    FILE* f = fopen(path, "rb");
    check(f != NULL, path);
    bytes = (unsigned)fread(source, 1, MAX_BYTES, f);
    source[bytes] = 0;
    check(feof(f) && bytes, "size");
    fclose(f);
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
    CXTranslationUnit tu = clang_parseTranslationUnit(ix, path, args, (int)(sizeof(args) / sizeof(*args)), NULL, 0, 0);
    check(tu != NULL, "clang");
    total = 0;
    clang_visitChildren(clang_getTranslationUnitCursor(tu), collect, NULL);
    index_unit();
    unsigned sizes[MAX_SET] = {0};
    for (int k = 0; k < sets; ++k)
    {
        sizes[k] = selection(dirs[k], 1u << k);
    }
    memset(identifiers, 0, bytes * sizeof(*identifiers));
    closure();
    for (unsigned j = 0; j < bytes; ++j)
    {
        if ((!j || source[j - 1] == '\n') && source[j] == '#')
        {
            while (j < bytes && source[j] != '\n')
            {
                source[j++] = ' ';
            }
        }
    }
    for (unsigned j = 0; j < count; ++j)
    {
        if (decl[j].used)
        {
            normalize(&decl[j]);
        }
    }
    for (int k = 0; k < sets; ++k)
    {
        if (sizes[k])
        {
            write_unit(dirs[k], 1u << k, sizes[k]);
        }
    }
    clang_disposeTranslationUnit(tu);
}
int main(int argc, char** argv)
{
    if (argc < 2 || argc - 1 > MAX_SET)
    {
        fprintf(stderr, "usage: original all [other sets ...] < all/list\n");
        exit(2);
    }
    CXIndex index = clang_createIndex(1, 0);
    char id[16];
    while (scanf("%15s %*u", id) == 1)
    {
        unit = id;
        process(index, argc - 1, argv + 1);
        fprintf(stderr, "%s\n", id);
    }
    clang_disposeIndex(index);
    return 0;
}
