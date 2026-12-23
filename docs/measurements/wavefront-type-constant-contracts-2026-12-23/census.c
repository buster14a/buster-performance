// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin.
// Which types of a unit would need a row in the type table that docs/c-types-and-constants.md (buster) describes, and where
// they are held: names, members and the parameters of signatures. The types come from clang 23's libclang, because the
// engine's type word doesn't say that a type was an enum or an `aligned` typedef.
//
//   census [--rows] LABEL UNIT [CLANG_ARGUMENT...]      one line of counts for the unit; --rows prints each row first
//
// A type is in place when all of these hold, and has a row otherwise:
//   - it has no enum, no `aligned` or `may_alias` typedef, no atomic struct, pointer or array and no array of 0 elements,
//     but for a function's parameters, which its signature holds;
//   - it has at most seven pointers in a row to an object type, or four to a function;
//   - each `const` and `volatile` is on one of its first four levels, and each `restrict` on one of its first three;
//   - nothing is qualified behind a pointer to an array or a function.
//
// Build (no libclang headers needed; the few declarations are below):
//   clang -std=c17 -O2 -Wall -Wextra -Werror census.c -o census /usr/lib/x86_64-linux-gnu/libclang-23.so.1
#define _GNU_SOURCE
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// ---------------------------------------------------------------------------------------------------------------
// libclang's C interface, as clang-c/Index.h has it.

typedef struct
{
    int kind;
    int xdata;
    const void* data[3];
} CXCursor;

typedef struct
{
    int kind;
    void* data[2];
} CXType;

typedef struct
{
    const void* data;
    unsigned private_flags;
} CXString;

typedef void* CXIndex;
typedef void* CXTranslationUnit;
typedef void* CXDiagnostic;
typedef int (*CXCursorVisitor)(CXCursor cursor, CXCursor parent, void* data);

enum
{
    CXType_Void = 2,
    CXType_LongDouble = 23,
    CXType_Complex = 100,
    CXType_Pointer = 101,
    CXType_Record = 105,
    CXType_Enum = 106,
    CXType_Typedef = 107,
    CXType_FunctionNoProto = 110,
    CXType_FunctionProto = 111,
    CXType_ConstantArray = 112,
    CXType_Vector = 113,
    CXType_IncompleteArray = 114,
    CXType_VariableArray = 115,
    CXType_Elaborated = 119,
    CXType_ExtVector = 176,
    CXType_Atomic = 177,
};

enum
{
    CXCursor_FieldDecl = 6,
    CXCursor_FunctionDecl = 8,
    CXCursor_VarDecl = 9,
    CXCursor_ParmDecl = 10,
    CXCursor_TypedefDecl = 20,
    CXCursor_FirstExpr = 100,
    CXCursor_LastExpr = 199,
    CXCursor_TranslationUnit = 350,
    CXCursor_AlignedAttr = 441,
};

enum
{
    CX_SC_Extern = 2,
};

enum
{
    CXChildVisit_Continue = 1,
    CXChildVisit_Recurse = 2,
};

CXIndex clang_createIndex(int exclude, int display);
int clang_parseTranslationUnit2(CXIndex index, const char* unit, const char* const* argv, int argc, void* unsaved, unsigned unsaved_count, unsigned options, CXTranslationUnit* out);
CXCursor clang_getTranslationUnitCursor(CXTranslationUnit unit);
unsigned clang_visitChildren(CXCursor parent, CXCursorVisitor visitor, void* data);
CXType clang_getCursorType(CXCursor cursor);
CXType clang_getCanonicalType(CXType type);
CXType clang_getTypedefDeclUnderlyingType(CXCursor cursor);
CXCursor clang_getTypeDeclaration(CXType type);
CXCursor clang_getCanonicalCursor(CXCursor cursor);
CXCursor clang_getCursorSemanticParent(CXCursor cursor);
unsigned clang_equalCursors(CXCursor a, CXCursor b);
int clang_Cursor_getStorageClass(CXCursor cursor);
CXType clang_getPointeeType(CXType type);
CXType clang_getArrayElementType(CXType type);
long long clang_getArraySize(CXType type);
CXType clang_getElementType(CXType type);
long long clang_getNumElements(CXType type);
CXType clang_getResultType(CXType type);
int clang_getNumArgTypes(CXType type);
CXType clang_getArgType(CXType type, unsigned i);
unsigned clang_isFunctionTypeVariadic(CXType type);
CXType clang_Type_getNamedType(CXType type);
CXType clang_Type_getValueType(CXType type);
long long clang_Type_getAlignOf(CXType type);
unsigned clang_isConstQualifiedType(CXType type);
unsigned clang_isVolatileQualifiedType(CXType type);
unsigned clang_isRestrictQualifiedType(CXType type);
unsigned clang_isCursorDefinition(CXCursor cursor);
CXString clang_getTypeSpelling(CXType type);
CXString clang_getTypeKindSpelling(int kind);
CXString clang_getCursorKindSpelling(int kind);
CXString clang_getCursorPrettyPrinted(CXCursor cursor, void* policy);
const char* clang_getCString(CXString string);
void clang_disposeString(CXString string);
unsigned clang_getNumDiagnostics(CXTranslationUnit unit);
CXDiagnostic clang_getDiagnostic(CXTranslationUnit unit, unsigned i);
int clang_getDiagnosticSeverity(CXDiagnostic diagnostic);
CXString clang_formatDiagnostic(CXDiagnostic diagnostic, unsigned options);

// ---------------------------------------------------------------------------------------------------------------
// The types of a unit.

// Why a type has a row: the first that fits, from its outside in.
typedef enum Reason
{
    REASON_NONE,
    REASON_ENUM,
    REASON_ALIGNED,
    REASON_MAY_ALIAS,
    REASON_ATOMIC,
    REASON_ZERO_ARRAY,
    REASON_POINTERS,
    REASON_QUALIFIERS,
    REASON_BEHIND,
    REASON_QUALIFIED_ROW,
    REASON_POINTER_TO_ROW,
    REASON_ARRAY_OF_ROW,
    REASON_RETURNS_ROW,
    REASONS,
} Reason;

static const char* const reason_names[REASONS] = {
    "in place",
    "enum",
    "aligned",
    "may_alias",
    "atomic",
    "zero_array",
    "pointers",
    "qualifiers",
    "behind",
    "qualified_row",
    "pointer_to_row",
    "array_of_row",
    "returns_row",
};

enum
{
    QUAL_CONST = 1,
    QUAL_VOLATILE = 2,
    QUAL_RESTRICT = 4,
};

typedef struct Type Type;
struct Type
{
    char* key; // the same for the same type
    char* spelling;
    Reason reason;
    uint32_t used; // by expressions only: 0
    int pointers;  // in a row, from the outside
    int plain_level;    // the deepest level with `const` or `volatile`, or -1
    int restrict_level; // and with `restrict`
    bool to_function;   // the pointers end at a function
    bool compound;      // an array or a function
};

#define TYPES 262144u
#define SLOTS 1048576u
static Type types[TYPES];
static uint32_t type_count = 1u;
static uint32_t key_slots[SLOTS];

// Types by clang's own pointer, so that each is taken apart once.
typedef struct Seen Seen;
struct Seen
{
    const void* type;
    uint32_t id;
};
static Seen seen[SLOTS];

static void die(const char* what)
{
    fprintf(stderr, "census: %s\n", what);
    exit(1);
}

static uint64_t hash_bytes(const void* bytes, size_t n)
{
    uint64_t h = 1469598103934665603u;
    for (size_t i = 0u; i < n; i += 1u)
    {
        h = (h ^ ((const uint8_t*)bytes)[i]) * 1099511628211u;
    }
    return h ^ (h >> 29);
}

static uint32_t type_of_key(const char* key, bool* is_new)
{
    uint64_t slot = hash_bytes(key, strlen(key)) % SLOTS;
    while (key_slots[slot] != 0u && strcmp(types[key_slots[slot]].key, key) != 0)
    {
        slot = (slot + 1u) % SLOTS;
    }
    *is_new = key_slots[slot] == 0u;
    if (*is_new)
    {
        if (type_count == TYPES)
        {
            die("too many types");
        }
        key_slots[slot] = type_count;
        types[type_count].key = strdup(key);
        type_count += 1u;
    }
    return key_slots[slot];
}

static char* text_of(CXString string)
{
    const char* const c = clang_getCString(string);
    char* const copy = strdup(c != NULL ? c : "");
    clang_disposeString(string);
    return copy;
}

static int own_qualifiers(CXType type)
{
    return (clang_isConstQualifiedType(type) != 0u ? QUAL_CONST : 0) | (clang_isVolatileQualifiedType(type) != 0u ? QUAL_VOLATILE : 0) |
           (clang_isRestrictQualifiedType(type) != 0u ? QUAL_RESTRICT : 0);
}

static int visit_aligned(CXCursor cursor, CXCursor parent, void* data)
{
    (void)parent;
    *(bool*)data = *(bool*)data || cursor.kind == CXCursor_AlignedAttr;
    return CXChildVisit_Continue;
}

static uint32_t type_id(CXType type, int added, bool* ok);

static int max_int(int a, int b)
{
    return a > b ? a : b;
}

// What a new type's levels are, and whether it has a row. INNER is what it is made of; FUNCTION says that it is a function, or
// of a pointer that it points to one.
static void describe(uint32_t id, CXType type, int quals, uint32_t inner, Reason own, bool pointer, bool array, bool function)
{
    Type* const t = &types[id];
    t->spelling = text_of(clang_getTypeSpelling(type));
    const Type* const in = &types[inner];
    t->plain_level = -1;
    t->restrict_level = -1;
    t->compound = !pointer && (array || function);
    if (inner != 0u)
    {
        const int down = pointer ? 1 : 0;
        t->plain_level = in->plain_level >= 0 ? in->plain_level + down : -1;
        t->restrict_level = in->restrict_level >= 0 ? in->restrict_level + down : -1;
        t->pointers = pointer ? in->pointers + 1 : (array || function ? 0 : in->pointers);
        t->to_function = pointer ? (in->pointers == 0 ? function || (in->compound && in->to_function) : in->to_function) : function;
    }
    t->plain_level = max_int(t->plain_level, (quals & (QUAL_CONST | QUAL_VOLATILE)) != 0 ? 0 : -1);
    t->restrict_level = max_int(t->restrict_level, (quals & QUAL_RESTRICT) != 0 ? 0 : -1);
    Reason reason = own;
    if (reason == REASON_NONE && inner != 0u && in->reason != REASON_NONE)
    {
        reason = pointer ? REASON_POINTER_TO_ROW : (array ? REASON_ARRAY_OF_ROW : (function ? REASON_RETURNS_ROW : REASON_QUALIFIED_ROW));
    }
    else if (reason == REASON_NONE && pointer && in->compound && (in->plain_level >= 0 || in->restrict_level >= 0))
    {
        reason = REASON_BEHIND;
    }
    else if (reason == REASON_NONE && t->pointers > (t->to_function ? 4 : 7))
    {
        reason = REASON_POINTERS;
    }
    else if (reason == REASON_NONE && (t->plain_level > 3 || t->restrict_level > 2))
    {
        reason = REASON_QUALIFIERS;
    }
    t->reason = reason;
}

// A type without its own qualifiers, as a component's key.
static uint32_t unqualified(uint32_t id)
{
    const char* const bar = strchr(types[id].key, '|');
    bool is_new = false;
    uint32_t result = id;
    if (bar != NULL && bar != types[id].key)
    {
        result = type_of_key(bar, &is_new);
        if (is_new)
        {
            // Only a type that has been seen qualified and never plain gets here.
            types[result] = types[id];
            types[result].key = strdup(bar);
            types[result].reason = types[id].reason == REASON_QUALIFIED_ROW ? REASON_ENUM : types[id].reason;
            types[result].plain_level = types[id].plain_level > 0 ? types[id].plain_level : -1;
            types[result].restrict_level = types[id].restrict_level > 0 ? types[id].restrict_level : -1;
        }
    }
    return result;
}

// The key of a type is its own qualifiers, a `|` and its shape, whose components are numbers of types.
static uint32_t make(CXType type, int quals, const char* shape, uint32_t inner, Reason own, bool pointer, bool array, bool function)
{
    char key[4096];
    // An array's qualifiers are its elements'.
    const int written = snprintf(key, sizeof(key), "|%s", shape);
    if (written < 0 || (size_t)written >= sizeof(key))
    {
        die("a type is too long");
    }
    bool is_new = false;
    uint32_t id = type_of_key(key, &is_new);
    if (is_new)
    {
        describe(id, type, 0, inner, own, pointer, array, function);
    }
    // A function has no qualifiers (C17 6.7.3p9); a pointer to one can.
    if (quals != 0 && (pointer || !function))
    {
        const uint32_t plain = id;
        snprintf(key, sizeof(key), "%d|%s", quals, shape);
        id = type_of_key(key, &is_new);
        if (is_new)
        {
            describe(id, type, quals, plain, REASON_NONE, false, false, false);
            types[id].compound = types[plain].compound;
            types[id].to_function = types[plain].to_function;
        }
    }
    return id;
}

// A parameter's type as its signature has it: adjusted, and without its own qualifiers.
static uint32_t parameter_id(CXType type, bool own, bool* ok)
{
    uint32_t id = type_id(type, 0, ok);
    if (types[id].compound)
    {
        // `T a[3]` is a `T *`, and a function a pointer to it.
        const char* const shape = strchr(types[id].key, '|') + 1;
        uint32_t element = 0u;
        char key[64];
        if (sscanf(shape, "A%*[^:]:%u", &element) == 1)
        {
            // The array's elements carry its qualifiers.
            const int quals = atoi(types[id].key);
            if (quals != 0)
            {
                char qualified[4096];
                snprintf(qualified, sizeof(qualified), "%d%s", quals, strchr(types[element].key, '|'));
                bool is_new = false;
                const uint32_t q = type_of_key(qualified, &is_new);
                if (is_new)
                {
                    describe(q, type, quals, element, REASON_NONE, false, false, false);
                }
                element = q;
            }
        }
        else
        {
            element = id;
        }
        snprintf(key, sizeof(key), "P:%u", element);
        id = make(type, 0, key, element, REASON_NONE, true, false, false);
    }
    return own ? id : unqualified(id);
}

// The number of a type with the qualifiers `added` on top; ok is cleared for a type that this program can't tell.
static uint32_t type_id(CXType type, int added, bool* ok)
{
    const int quals = added | own_qualifiers(type);
    uint64_t slot = hash_bytes(&type.data[0], sizeof(type.data[0])) % SLOTS;
    while (added == 0 && seen[slot].type != NULL && seen[slot].type != type.data[0])
    {
        slot = (slot + 1u) % SLOTS;
    }
    uint32_t id = added == 0 && seen[slot].type != NULL ? seen[slot].id : 0u;
    char shape[4096];
    if (id != 0u)
    {
        // Known.
    }
    else if (type.kind == CXType_Typedef)
    {
        const CXCursor declaration = clang_getTypeDeclaration(type);
        const CXType underlying = clang_getTypedefDeclUnderlyingType(declaration);
        bool aligned = false;
        (void)clang_visitChildren(declaration, visit_aligned, &aligned);
        char* const text = text_of(clang_getCursorPrettyPrinted(declaration, NULL));
        const bool may_alias = strstr(text, "may_alias") != NULL && strchr(text, '{') == NULL;
        free(text);
        const long long alignment = clang_Type_getAlignOf(type);
        const long long natural = clang_Type_getAlignOf(underlying);
        if ((aligned && alignment != natural) || may_alias)
        {
            const uint32_t base = unqualified(type_id(underlying, 0, ok));
            snprintf(shape, sizeof(shape), "V%lld%s:%u", aligned ? alignment : 0, may_alias ? "a" : "", base);
            id = make(type, quals, shape, 0u, aligned && alignment != natural ? REASON_ALIGNED : REASON_MAY_ALIAS, false, false, false);
        }
        else
        {
            id = type_id(underlying, quals, ok);
        }
    }
    else if (type.kind == CXType_Elaborated)
    {
        id = type_id(clang_Type_getNamedType(type), quals, ok);
    }
    else if (type.kind == CXType_Pointer)
    {
        const uint32_t to = type_id(clang_getPointeeType(type), 0, ok);
        snprintf(shape, sizeof(shape), "P:%u", to);
        id = make(type, quals, shape, to, REASON_NONE, true, false, types[to].compound && strchr(types[to].key, '|')[1] == 'F');
    }
    else if (type.kind == CXType_ConstantArray || type.kind == CXType_IncompleteArray || type.kind == CXType_VariableArray)
    {
        const uint32_t of = type_id(clang_getArrayElementType(type), quals, ok);
        const long long size = type.kind == CXType_ConstantArray ? clang_getArraySize(type) : -1;
        // The key names the plain element, and the array has its qualifiers, as C17 6.7.3p9 has it the other way round.
        const uint32_t plain = unqualified(of);
        const int element_quals = atoi(types[of].key);
        snprintf(shape, sizeof(shape), "A%s%lld:%u", type.kind == CXType_VariableArray ? "*" : "", size, plain);
        id = make(type, element_quals, shape, plain, size == 0 ? REASON_ZERO_ARRAY : REASON_NONE, false, true, false);
    }
    else if (type.kind == CXType_FunctionProto || type.kind == CXType_FunctionNoProto)
    {
        const uint32_t result = unqualified(type_id(clang_getResultType(type), 0, ok));
        int at = snprintf(shape, sizeof(shape), "F%s:%u", type.kind == CXType_FunctionNoProto ? "k" : (clang_isFunctionTypeVariadic(type) != 0u ? "v" : ""), result);
        const int count = type.kind == CXType_FunctionProto ? clang_getNumArgTypes(type) : 0;
        for (int i = 0; i < count && at < (int)sizeof(shape) - 16; i += 1)
        {
            at += snprintf(shape + at, sizeof(shape) - (size_t)at, ",%u", parameter_id(clang_getArgType(type, (unsigned)i), false, ok));
        }
        id = make(type, 0, shape, result, REASON_NONE, false, false, true);
        types[id].compound = true;
    }
    else if (type.kind == CXType_Atomic)
    {
        const CXType value = clang_getCanonicalType(clang_Type_getValueType(type));
        const uint32_t of = type_id(value, 0, ok);
        snprintf(shape, sizeof(shape), "T:%u", of);
        id = make(type, quals, shape, 0u, value.kind > CXType_Void && value.kind <= CXType_LongDouble ? REASON_NONE : REASON_ATOMIC, false, false, false);
    }
    else if (type.kind == CXType_Enum || type.kind == CXType_Record)
    {
        const CXCursor declaration = clang_getCanonicalCursor(clang_getTypeDeclaration(type));
        snprintf(shape, sizeof(shape), "%c%p", type.kind == CXType_Enum ? 'E' : 'R', declaration.data[0]);
        id = make(type, quals, shape, 0u, type.kind == CXType_Enum ? REASON_ENUM : REASON_NONE, false, false, false);
    }
    else if (type.kind == CXType_Vector || type.kind == CXType_ExtVector || type.kind == CXType_Complex)
    {
        const uint32_t of = unqualified(type_id(clang_getElementType(type), 0, ok));
        snprintf(shape, sizeof(shape), "%c%lld:%u", type.kind == CXType_Complex ? 'C' : 'X', type.kind == CXType_Complex ? 0 : clang_getNumElements(type), of);
        id = make(type, quals, shape, 0u, REASON_NONE, false, false, false);
    }
    else if (type.kind >= CXType_Void && type.kind < CXType_Complex)
    {
        snprintf(shape, sizeof(shape), "B%d", type.kind);
        id = make(type, quals, shape, 0u, REASON_NONE, false, false, false);
    }
    else
    {
        // Sugar that libclang doesn't name, such as an attribute's or __typeof__'s.
        const CXType canonical = clang_getCanonicalType(type);
        if (canonical.kind == type.kind)
        {
            *ok = false;
            snprintf(shape, sizeof(shape), "U%d", type.kind);
            id = make(type, quals, shape, 0u, REASON_NONE, false, false, false);
        }
        else
        {
            id = type_id(canonical, quals, ok);
        }
    }
    if (added == 0 && type.data[0] != NULL)
    {
        slot = hash_bytes(&type.data[0], sizeof(type.data[0])) % SLOTS;
        while (seen[slot].type != NULL && seen[slot].type != type.data[0])
        {
            slot = (slot + 1u) % SLOTS;
        }
        seen[slot] = (Seen){ type.data[0], id };
    }
    return id;
}

// ---------------------------------------------------------------------------------------------------------------
// The unit's declarations.

typedef struct Count Count;
struct Count
{
    uint32_t all;
    uint32_t rows;
};

typedef struct Census Census;
struct Census
{
    Count file_names;  // functions by their return types, objects and typedefs at file scope
    Count block_names; // parameters of definitions and what a block declares
    Count members;
    Count parameters; // of every function type that is declared
    Count phrases;    // declarations at file scope that a remembered phrase can serve: prototypes, extern objects, typedefs
    uint32_t phrases_by_name; // those with a row whose declared type is that of the typedef they start with
    uint32_t repeated;        // declarations at file scope of a name that has one there already
    uint32_t block_externs;   // declarations of functions and `extern` objects in a block
    uint32_t unknown;
    bool expressions; // the second round, over the types of expressions
};

static bool count_type(Count* count, uint32_t id)
{
    const bool row = types[id].reason != REASON_NONE;
    count->all += 1u;
    count->rows += row ? 1u : 0u;
    return row;
}

static int visit(CXCursor cursor, CXCursor parent, void* data)
{
    Census* const census = data;
    bool ok = true;
    if (census->expressions)
    {
        if (cursor.kind >= CXCursor_FirstExpr && cursor.kind <= CXCursor_LastExpr)
        {
            const CXType type = clang_getCursorType(cursor);
            if (type.kind != 0)
            {
                (void)type_id(type, 0, &ok);
            }
        }
    }
    else
    {
        const bool file = parent.kind == CXCursor_TranslationUnit;
        const bool declares = cursor.kind == CXCursor_FunctionDecl || cursor.kind == CXCursor_VarDecl || cursor.kind == CXCursor_TypedefDecl;
        census->repeated += file && declares && clang_equalCursors(clang_getCanonicalCursor(cursor), cursor) == 0u ? 1u : 0u;
        census->block_externs += !file && declares && clang_Cursor_getStorageClass(cursor) == CX_SC_Extern ? 1u : 0u;
        if (cursor.kind == CXCursor_FunctionDecl)
        {
            const CXType type = clang_getCursorType(cursor);
            const CXType result = clang_getResultType(type);
            const uint32_t id = unqualified(type_id(result, 0, &ok));
            const bool row = count_type(file ? &census->file_names : &census->block_names, id);
            if (file && clang_isCursorDefinition(cursor) == 0u)
            {
                (void)count_type(&census->phrases, id);
                census->phrases_by_name += row && result.kind == CXType_Typedef && own_qualifiers(result) == 0 && type_id(result, 0, &ok) == id ? 1u : 0u;
            }
            const int count = type.kind == CXType_FunctionProto ? clang_getNumArgTypes(type) : 0;
            for (int i = 0; i < count; i += 1)
            {
                (void)count_type(&census->parameters, parameter_id(clang_getArgType(type, (unsigned)i), false, &ok));
            }
        }
        else if (cursor.kind == CXCursor_ParmDecl)
        {
            // Only a definition binds its parameters.
            if (parent.kind == CXCursor_FunctionDecl && clang_isCursorDefinition(parent) != 0u)
            {
                (void)count_type(&census->block_names, parameter_id(clang_getCursorType(cursor), true, &ok));
            }
        }
        else if (cursor.kind == CXCursor_VarDecl || cursor.kind == CXCursor_TypedefDecl)
        {
            const CXType type = cursor.kind == CXCursor_VarDecl ? clang_getCursorType(cursor) : clang_getTypedefDeclUnderlyingType(cursor);
            uint32_t id = type_id(type, 0, &ok);
            if (cursor.kind == CXCursor_TypedefDecl)
            {
                id = type_id(clang_getCursorType(cursor), 0, &ok);
            }
            const bool row = count_type(file ? &census->file_names : &census->block_names, id);
            if (file && (cursor.kind == CXCursor_TypedefDecl || clang_isCursorDefinition(cursor) == 0u))
            {
                (void)count_type(&census->phrases, id);
                census->phrases_by_name += row && type.kind == CXType_Typedef ? 1u : 0u;
            }
        }
        else if (cursor.kind == CXCursor_FieldDecl)
        {
            (void)count_type(&census->members, type_id(clang_getCursorType(cursor), 0, &ok));
        }
    }
    census->unknown += ok ? 0u : 1u;
    return CXChildVisit_Recurse;
}

static uint32_t count_rows(uint32_t by_reason[REASONS])
{
    uint32_t rows = 0u;
    memset(by_reason, 0, REASONS * sizeof(by_reason[0]));
    for (uint32_t i = 1u; i < type_count; i += 1u)
    {
        by_reason[types[i].reason] += 1u;
        rows += types[i].reason != REASON_NONE ? 1u : 0u;
    }
    return rows;
}

static void expect_name(CXString string, const char* name)
{
    char* const text = text_of(string);
    if (strcmp(text, name) != 0)
    {
        fprintf(stderr, "census: a number of libclang's changed: %s, not %s\n", text, name);
        exit(1);
    }
    free(text);
}

int main(int argc, char** argv)
{
    const bool print = argc > 1 && strcmp(argv[1], "--rows") == 0;
    const int first = print ? 2 : 1;
    if (argc < first + 2)
    {
        die("usage: census [--rows] LABEL UNIT [CLANG_ARGUMENT...]");
    }
    expect_name(clang_getTypeKindSpelling(CXType_Pointer), "Pointer");
    expect_name(clang_getTypeKindSpelling(CXType_Enum), "Enum");
    expect_name(clang_getTypeKindSpelling(CXType_Typedef), "Typedef");
    expect_name(clang_getTypeKindSpelling(CXType_FunctionProto), "FunctionProto");
    expect_name(clang_getTypeKindSpelling(CXType_FunctionNoProto), "FunctionNoProto");
    expect_name(clang_getTypeKindSpelling(CXType_ConstantArray), "ConstantArray");
    expect_name(clang_getTypeKindSpelling(CXType_Vector), "Vector");
    expect_name(clang_getTypeKindSpelling(CXType_VariableArray), "VariableArray");
    expect_name(clang_getTypeKindSpelling(CXType_Atomic), "Atomic");
    expect_name(clang_getTypeKindSpelling(CXType_LongDouble), "LongDouble");
    expect_name(clang_getTypeKindSpelling(CXType_Complex), "Complex");
    expect_name(clang_getCursorKindSpelling(CXCursor_AlignedAttr), "attribute(aligned)");
    expect_name(clang_getCursorKindSpelling(CXCursor_FieldDecl), "FieldDecl");
    expect_name(clang_getCursorKindSpelling(CXCursor_ParmDecl), "ParmDecl");
    CXTranslationUnit unit = NULL;
    const int error = clang_parseTranslationUnit2(clang_createIndex(0, 0), argv[first + 1], (const char* const*)argv + first + 2, argc - first - 2, NULL, 0u, 0u, &unit);
    if (error != 0 || unit == NULL)
    {
        die("libclang can't parse the unit");
    }
    uint32_t errors = 0u;
    for (unsigned i = 0u; i < clang_getNumDiagnostics(unit); i += 1u)
    {
        const CXDiagnostic diagnostic = clang_getDiagnostic(unit, i);
        if (clang_getDiagnosticSeverity(diagnostic) >= 3)
        {
            char* const text = text_of(clang_formatDiagnostic(diagnostic, 1u));
            fprintf(stderr, "census: %s\n", text);
            free(text);
            errors += 1u;
        }
    }
    Census census = { 0 };
    (void)clang_visitChildren(clang_getTranslationUnitCursor(unit), visit, &census);
    uint32_t declared[REASONS];
    const uint32_t declared_types = type_count - 1u;
    const uint32_t declared_rows = count_rows(declared);
    census.expressions = true;
    (void)clang_visitChildren(clang_getTranslationUnitCursor(unit), visit, &census);
    uint32_t all[REASONS];
    const uint32_t all_rows = count_rows(all);
    if (print)
    {
        for (uint32_t i = 1u; i < type_count; i += 1u)
        {
            printf("%u\t%s\t%s\t%s\t%s\n", i, i <= declared_types ? "declared" : "expression", reason_names[types[i].reason], types[i].key, types[i].spelling);
        }
    }
    printf("%s\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u", argv[first], errors, census.unknown, declared_types, declared_rows, type_count - 1u, all_rows, census.file_names.all,
           census.file_names.rows, census.block_names.all, census.block_names.rows, census.members.all, census.members.rows, census.parameters.all, census.parameters.rows,
           census.phrases.all, census.phrases.rows, census.phrases_by_name);
    for (uint32_t r = REASON_ENUM; r < REASONS; r += 1u)
    {
        printf("\t%u", all[r]);
    }
    printf("\t%u\t%u\n", census.repeated, census.block_externs);
    return errors == 0u ? 0 : 1;
}
