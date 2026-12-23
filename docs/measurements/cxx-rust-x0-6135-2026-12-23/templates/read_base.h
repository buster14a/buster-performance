// buster#6135, X0.2: the reader prototype's tables. Throwaway measuring code; read.c says what it is.
#ifndef X0_READ_BASE_H
#define X0_READ_BASE_H
#include <immintrin.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include "cxx_tape.h"

typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;

#define LIKELY(x) __builtin_expect(!!(x), 1)
#define UNLIKELY(x) __builtin_expect(!!(x), 0)
#define COLD __attribute__((noinline, cold))

// ---------------------------------------------------------------------------
// The tape
// ---------------------------------------------------------------------------

static const u8* tk;       // kinds
static const u32* td;      // data
static u32 tn;             // tokens
static u32 name_count;
static const u32* name_at;
static const char* name_text;

// 0: a table's memory is there before the clock starts. 1: it comes as 4 KiB pages on demand (X0.5).
#ifndef SMALL_PAGES
#define SMALL_PAGES 0
#endif

static void* reserve(size_t bytes)
{
    void* const p = mmap(NULL, bytes, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | (SMALL_PAGES ? MAP_NORESERVE : MAP_POPULATE), -1, 0);
    if (p == MAP_FAILED)
    {
        perror("mmap");
        exit(2);
    }
#if SMALL_PAGES
    (void)madvise(p, bytes, MADV_NOHUGEPAGE);
#endif
    return p;
}

// ---------------------------------------------------------------------------
// Declarations and scopes
// ---------------------------------------------------------------------------

enum
{
    D_NONE, D_NAMESPACE, D_CLASS, D_ENUM, D_TYPEDEF, D_VAR, D_FIELD, D_FUNC, D_ENUMERATOR, D_PARAM, D_TPARM_TYPE, D_TPARM_VALUE, D_TPARM_TEMPLATE,
    D_CONCEPT, D_USING, D_USING_WAITS, D_LABEL,
};

// Flags of a declaration.
enum
{
    F_TEMPLATE = 1,   // the name takes template arguments
    F_WAITS = 2,      // its declared type depends on a template parameter
    F_VALUE = 4,      // its value does
    F_STATIC = 8,
    F_PACK = 16,
    F_HIDDEN = 32,    // a friend that only argument-dependent lookup finds
    F_AUTO = 64,      // a deduced type not known yet
    F_USING_TYPE = 128,
};

typedef struct Decl Decl;
struct Decl
{
    u32 name;
    u32 scope; // where it is declared
    u32 pos;   // its name's token
    u32 type;
    u32 inner; // a class's or namespace's scope, a using-declaration's target, a function's first parameter
    u32 prev;  // the declaration of the same name in the same scope before it
    u32 body;  // a function's first body token
    u8 kind;
    u8 flags;
    u16 count; // a function's parameters
};

enum { S_GLOBAL, S_NAMESPACE, S_CLASS, S_TPARMS, S_ENUM };

typedef struct Scope Scope;
struct Scope
{
    u32 parent;
    u32 decl;
    u32 links;    // the first of its bases, inline namespaces and using-directives
    u32 link_count;
    u32 chain;    // the scopes that an unqualified name inside it looks in, once made
    u32 first;    // a template header's parameters
    u32 last;
    u8 kind;
    u8 waits;     // a template's or inside one
    u8 waiting_base;
    u8 depth;     // template parameter lists around it
};

typedef struct Link Link;
struct Link
{
    u32 type;  // a base class, or 0
    u32 scope; // a namespace, or a settled base's scope
    u32 next;
};

#define MAX_DECLS (1u << 20)
#define MAX_SCOPES (1u << 17)
#define MAX_TYPES (1u << 21)
static Decl* decls;
static u32 decl_count = 1;
static Scope* scopes;
static u32 scope_count = 1;
static Link* links;
static u32 link_count = 1;

// (scope, name) to the newest declaration: one-line buckets of five keys, their declarations behind them.
typedef struct SymLine SymLine;
struct __attribute__((aligned(64))) SymLine
{
    u64 key[5];
    u32 decl[5];
    u32 full;
};
#define SYM_LINES (1u << 16)
static SymLine* syms;

static inline u32 sym_hash(u64 key)
{
    return (u32)((key * UINT64_C(0x9e3779b97f4a7c15)) >> 48);
}

static inline u32 find_in(u32 scope, u32 name)
{
    const u64 key = ((u64)scope << 32) | name;
    u32 at = sym_hash(key);
    u32 result = 0;
    bool more = true;
    while (more)
    {
        const SymLine* const line = &syms[at];
        const u32 hit = _mm512_cmpeq_epi64_mask(_mm512_load_si512(line), _mm512_set1_epi64((long long)key)) & 31u;
        if (hit != 0u)
        {
            result = line->decl[_tzcnt_u32(hit)];
        }
        more = UNLIKELY(line->full == 5u) && hit == 0u;
        at = (at + 1u) & (SYM_LINES - 1u);
    }
    return result;
}

static u32 add_decl(u32 scope, u32 name, u8 kind, u8 flags, u32 pos, u32 type)
{
    const u32 id = decl_count++;
    Decl* const d = &decls[id];
    *d = (Decl){ .name = name, .scope = scope, .pos = pos, .type = type, .kind = kind, .flags = flags };
    return id;
}

static bool rereading;

// Makes ID what lookup finds for its name in its scope.
static void enter(u32 id)
{
    if (rereading)
    {
        return;
    }
    Decl* const d = &decls[id];
    const u64 key = ((u64)d->scope << 32) | d->name;
    u32 at = sym_hash(key);
    bool done = false;
    while (!done)
    {
        SymLine* const line = &syms[at];
        const u32 hit = _mm512_cmpeq_epi64_mask(_mm512_load_si512(line), _mm512_set1_epi64((long long)key)) & 31u;
        if (hit != 0u)
        {
            const u32 i = _tzcnt_u32(hit);
            d->prev = line->decl[i];
            line->decl[i] = id;
            done = true;
        }
        else if (line->full < 5u)
        {
            line->key[line->full] = key;
            line->decl[line->full] = id;
            line->full += 1u;
            done = true;
        }
        at = (at + 1u) & (SYM_LINES - 1u);
    }
}

static u32 add_scope(u32 parent, u32 decl, u8 kind, bool waits)
{
    const u32 id = scope_count++;
    scopes[id] = (Scope){ .parent = parent, .decl = decl, .kind = kind, .waits = waits, .depth = scopes[parent].depth };
    return id;
}

static void add_link(u32 scope, u32 type, u32 target)
{
    // In order: the chain asks for the first base first.
    const u32 id = link_count++;
    links[id] = (Link){ .type = type, .scope = target };
    u32* at = &scopes[scope].links;
    while (*at != 0u)
    {
        at = &links[*at].next;
    }
    *at = id;
    scopes[scope].link_count += 1u;
}

// ---------------------------------------------------------------------------
// Types: rows found by content, so that equal types have equal numbers
// ---------------------------------------------------------------------------

enum
{
    T_UNKNOWN,  // settled, but this prototype can't say what it is
    T_BUILTIN,  // a: its number
    T_POINTER, T_LREF, T_RREF, T_CV, T_ARRAY, T_FUNC, T_CLASS, T_ENUM_TYPE, T_TPARM, T_SPEC, T_MEMBER_NAME, T_MEMBER_POINTER, T_DECLTYPE, T_AUTO, T_PACK,
    T_LIST,     // a: the types before, b: the last
    T_VALUE,    // a constant as a template argument; a: its token
    T_TEMPLATE, // a template's name as an argument
};

typedef struct Type Type;
struct Type
{
    u32 op : 8;
    u32 waits : 1;
    u32 extra : 23;
    u32 a;
    u32 b;
};

static Type* types;
static u32 type_count = 1;
#define TYPE_LINES (1u << 15)
static u32 (*type_lines)[16];

enum
{
    B_VOID = 1, B_BOOL, B_CHAR, B_SCHAR, B_UCHAR, B_CHAR8, B_CHAR16, B_CHAR32, B_WCHAR, B_SHORT, B_USHORT, B_INT, B_UINT, B_LONG, B_ULONG, B_LLONG,
    B_ULLONG, B_INT128, B_UINT128, B_FLOAT16, B_FLOAT, B_DOUBLE, B_LDOUBLE, B_FLOAT128, B_NULLPTR, B_COUNT,
};

static u32 make_type(u32 op, u32 extra, u32 a, u32 b, bool waits)
{
    const u32 word = op | ((u32)waits << 8) | (extra << 9);
    const u64 h = (((u64)a << 32 | b) * UINT64_C(0x9e3779b97f4a7c15)) ^ ((u64)word * UINT64_C(0xc2b2ae3d27d4eb4f));
    const u32 tag = (u32)(h >> 40) & 0xffu;
    u32 at = (u32)(h >> 49);
    u32 result = 0;
    while (result == 0u)
    {
        u32* const line = type_lines[at];
        const __m512i v = _mm512_load_si512(line);
        u32 hits = _mm512_cmplt_epu32_mask(_mm512_xor_si512(v, _mm512_set1_epi32((int)(tag << 24))), _mm512_set1_epi32(1 << 24)) & _mm512_test_epi32_mask(v, _mm512_set1_epi32(0xffffff));
        while (hits != 0u && result == 0u)
        {
            const u32 id = line[_tzcnt_u32(hits)] & 0xffffffu;
            u32 have;
            memcpy(&have, &types[id], 4u);
            result = have == word && types[id].a == a && types[id].b == b ? id : 0u;
            hits &= hits - 1u;
        }
        if (result == 0u)
        {
            const u32 empty = _mm512_testn_epi32_mask(v, v);
            if (empty != 0u)
            {
                result = type_count++;
                memcpy(&types[result], &word, 4u);
                types[result].a = a;
                types[result].b = b;
                line[_tzcnt_u32(empty)] = (tag << 24) | result;
            }
            at = (at + 1u) & (TYPE_LINES - 1u);
        }
    }
    return result;
}

static inline bool waits(u32 type)
{
    return types[type].waits != 0u;
}

static inline u32 builtin(u32 b)
{
    return b; // rows 1 to B_COUNT - 1 are the built-in types
}

static void make_tables(void)
{
    decls = (Decl*)reserve(sizeof(Decl) * (size_t)MAX_DECLS);
    scopes = (Scope*)reserve(sizeof(Scope) * (size_t)MAX_SCOPES);
    links = (Link*)reserve(sizeof(Link) * (size_t)MAX_SCOPES);
    types = (Type*)reserve(sizeof(Type) * (size_t)MAX_TYPES);
    syms = (SymLine*)reserve(sizeof(SymLine) * (size_t)SYM_LINES);
    type_lines = (u32(*)[16])reserve(64u * (size_t)TYPE_LINES);
    for (u32 b = 1; b < B_COUNT; b += 1)
    {
        make_type(T_BUILTIN, 0, b, 0, false);
    }
}
#endif
