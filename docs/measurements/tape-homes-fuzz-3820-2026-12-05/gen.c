// gen.c: random C programs aimed at the tape path's register homes (buster #3820, #3817).
//
//     gen SEED [--trace] [--pin-offsets] > program.c
//
// --trace makes every mix print its line, its value and a hash of the globals
// (for finding the first statement two builds part at); --pin-offsets is
// described at pin() below.
//
// Each seed writes one translation unit that prints checksums and exits 0. The
// programs are meant to be compiled by `buster -c --tape` and by clang, linked
// with lib.c (compiled by clang -O2), run, and compared: run.c does that.
//
// Homes keep up to five int, unsigned, long or pointer locals and parameters,
// each named at least three times, in rbx and r12 to r15; a census of each
// function's tokens marks the names that can't have one (an address taken,
// records, double, char, short and _Bool, arrays, typedefs of non-scalars,
// labels). What the programs put in front of that:
//
// - many scalar locals and parameters of mixed int, long, unsigned and pointer
//   types, spelled every way C allows (typedefs, `int long`, `signed`), and
//   functions of more than six parameters, so that some arrive on the stack;
// - locals whose address is taken (`&x`, `&(x)`, through a macro, through runs
//   of up to four parentheses, `&(&(x))[0]`), stored in pointers and passed to
//   callees, here and in lib.c, that write through them, or written through
//   their own address (`(&(x))[0] = ...`); pointers' elements and members
//   behind a parenthesis (`&(p)[0]`, `&(k)->y`), whose names the census leaves
//   unmarked;
// - names shadowed in nested blocks, statement expressions and for loops, and
//   redeclared in sibling blocks with other types (char, _Bool, double,
//   records, arrays), and names that are also labels and record members;
// - recursion and chains of calls, where callers' homes must survive their
//   callees'; callbacks called by clang -O2 code; lib_guard, which checks that
//   every callee-saved register came back; lib_rsp_mod16, which checks the
//   stack's alignment;
// - variadic functions with integer, double and pointer arguments;
// - switch, goto (forward, backward, out of loops, into a block past a
//   declaration) and labels;
// - statement expressions, records beside scalars, doubles;
// - setjmp/longjmp, _setjmp/_longjmp and sigsetjmp/siglongjmp, thrown from a
//   recursive function with homes of its own;
// - early returns from inside loops and switches; in about one function in
//   seven, empty asm statements, which stop that function's census, and a
//   binary `&` after a `)`, which the census reads as unary, so that it marks
//   the name after it (the others write such an `&` as `& (0UL | ...)`, so
//   that most functions have homes); and, in one seed in 150, a function of
//   about 32,768 or 262,144 tokens, the census's limit before and after the
//   homes branch's 929709e8.
//
// Free of undefined behaviour by construction:
//
// - Unsigned arithmetic is free. A signed value's magnitude is tracked through
//   each expression (a bound per operand) and reduced with `%` before an
//   operation could overflow; signed locals hold at most 2^20 (int) or 2^40
//   (long) after each assignment, plus a small drift from `+= c` and `++`.
//   Doubles stay below 2^42, so that converting them to long is defined.
// - Every local is initialized where it is declared; a goto into a block
//   assigns the one variable it skips before reading it.
// - Loops count a counter the body can't write, to a constant of at most six;
//   `continue` appears only in for loops. Each top-level call gets 3,000 calls
//   of fuel, so chains of calls end.
// - Array indices are reduced into range; a pointer either points into the
//   middle of a global array (indexed by at most 15 either way) or at one
//   object that outlives it.
// - Within one expression at most one call appears, and the rest of that
//   expression reads only locals whose address is never taken, so the order
//   C leaves open can't change the result.
// - After setjmp a function writes only volatile locals, locals declared after
//   it, and globals: no local whose value longjmp would make indeterminate.
// - No checksum mixes in an address.

#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// ---------------------------------------------------------------- randomness

static uint64_t random_state;

// SplitMix64, as in Sebastiano Vigna's public-domain reference (https://prng.di.unimi.it/splitmix64.c; its notice is
// LICENSES/SplitMix64.txt at this repository's root), written from it here.
static uint64_t next_random(void)
{
    random_state += 0x9E3779B97F4A7C15ULL;
    uint64_t z = random_state;
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    return z ^ (z >> 31);
}

static unsigned below(unsigned n)
{
    unsigned result = 0;
    if (n != 0)
    {
        result = (unsigned)(next_random() % n);
    }
    return result;
}

static int chance(unsigned percent)
{
    return below(100) < percent;
}

// ---------------------------------------------------------------- text

static char* text(const char* format, ...)
{
    va_list arguments;
    va_start(arguments, format);
    va_list copy;
    va_copy(copy, arguments);
    int length = vsnprintf(NULL, 0, format, copy);
    va_end(copy);
    char* result = malloc((size_t)length + 1);
    if (result == NULL)
    {
        abort();
    }
    vsnprintf(result, (size_t)length + 1, format, arguments);
    va_end(arguments);
    return result;
}

typedef struct
{
    char* data;
    size_t length;
    size_t capacity;
} Buffer;

static Buffer* out;
static int indent;

static void buffer_append(Buffer* buffer, const char* s)
{
    size_t n = strlen(s);
    if (buffer->length + n + 1 > buffer->capacity)
    {
        size_t capacity = buffer->capacity * 2 + n + 4096;
        buffer->data = realloc(buffer->data, capacity);
        if (buffer->data == NULL)
        {
            abort();
        }
        buffer->capacity = capacity;
    }
    memcpy(buffer->data + buffer->length, s, n + 1);
    buffer->length += n;
}

static void line(const char* format, ...)
{
    for (int i = 0; i < indent; i += 1)
    {
        buffer_append(out, "    ");
    }
    va_list arguments;
    va_start(arguments, format);
    va_list copy;
    va_copy(copy, arguments);
    int length = vsnprintf(NULL, 0, format, copy);
    va_end(copy);
    char* s = malloc((size_t)length + 1);
    if (s == NULL)
    {
        abort();
    }
    vsnprintf(s, (size_t)length + 1, format, arguments);
    va_end(arguments);
    buffer_append(out, s);
    buffer_append(out, "\n");
    free(s);
}

// A rough count of C tokens in text, for the census's limit on a body's tokens.
static size_t count_tokens(const char* s, size_t length)
{
    size_t count = 0;
    size_t i = 0;
    while (i < length)
    {
        char c = s[i];
        if (c == ' ' || c == '\n' || c == '\t')
        {
            i += 1;
        }
        else if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' || c == '.')
        {
            while (i < length && ((s[i] >= 'a' && s[i] <= 'z') || (s[i] >= 'A' && s[i] <= 'Z') ||
                                  (s[i] >= '0' && s[i] <= '9') || s[i] == '_' || s[i] == '.'))
            {
                i += 1;
            }
            count += 1;
        }
        else if (c == '"')
        {
            i += 1;
            while (i < length && s[i] != '"')
            {
                i += 1;
            }
            i += 1;
            count += 1;
        }
        else
        {
            static const char* const pairs[] = { "->", "<<", ">>", "<=", ">=", "==", "!=", "&&", "||", "++", "--",
                                                 "+=", "-=", "*=", "/=", "%=", "&=", "|=", "^=" };
            size_t advance = 1;
            for (size_t p = 0; p < sizeof(pairs) / sizeof(pairs[0]); p += 1)
            {
                if (i + 1 < length && s[i] == pairs[p][0] && s[i + 1] == pairs[p][1])
                {
                    advance = 2;
                }
            }
            i += advance;
            count += 1;
        }
    }
    return count;
}

// ---------------------------------------------------------------- kinds

typedef enum
{
    K_INT,
    K_UINT,
    K_LONG,
    K_ULONG,
    K_LLONG,
    K_SHORT,
    K_USHORT,
    K_SCHAR,
    K_UCHAR,
    K_CHAR,
    K_BOOL,
    K_ENUM,
    K_DOUBLE,
    K_PLONG,
    K_PINT,
    K_PUINT,
    K_PSTRUCT,
    K_STRUCT,
    K_ARRAY,
    K_VOID,
} Kind;

static int kind_is_integer(Kind k)
{
    return k <= K_ENUM;
}

static int kind_is_scalar(Kind k)
{
    return k <= K_DOUBLE;
}

static int kind_is_pointer(Kind k)
{
    return k == K_PLONG || k == K_PINT || k == K_PUINT || k == K_PSTRUCT;
}

static int kind_is_signed(Kind k)
{
    return k == K_INT || k == K_LONG || k == K_LLONG || k == K_SHORT || k == K_SCHAR || k == K_CHAR || k == K_ENUM ||
           k == K_BOOL;
}

static int kind_is_wide(Kind k)
{
    return k == K_LONG || k == K_LLONG;
}

static Kind pointee_of(Kind k)
{
    Kind result = K_STRUCT;
    if (k == K_PLONG)
    {
        result = K_LONG;
    }
    else if (k == K_PINT)
    {
        result = K_INT;
    }
    else if (k == K_PUINT)
    {
        result = K_UINT;
    }
    return result;
}

#define B_INT 2097152.0
#define B_LONG 2199023255552.0
#define B_DOUBLE 4398046511104.0
#define LIMIT_INT 2000000000.0
#define LIMIT_LONG 4.0e18

static double kind_bound(Kind k)
{
    double bound = 1.8446744073709552e19;
    switch (k)
    {
    case K_INT:
    case K_ENUM:
        bound = B_INT;
        break;
    case K_LONG:
    case K_LLONG:
        bound = B_LONG;
        break;
    case K_SHORT:
        bound = 32768.0;
        break;
    case K_SCHAR:
    case K_CHAR:
        bound = 128.0;
        break;
    case K_BOOL:
        bound = 1.0;
        break;
    case K_UINT:
        bound = 4294967295.0;
        break;
    case K_USHORT:
        bound = 65535.0;
        break;
    case K_UCHAR:
        bound = 255.0;
        break;
    case K_DOUBLE:
        bound = B_DOUBLE;
        break;
    default:
        break;
    }
    return bound;
}

static const char* pick_text(const char* const* options, unsigned count)
{
    return options[below(count)];
}

#define PICK(...) pick_text((const char* const[]){ __VA_ARGS__ }, sizeof((const char* const[]){ __VA_ARGS__ }) / sizeof(const char*))

// A spelling of a kind's type, for declarations and casts.
static const char* spell(Kind k)
{
    const char* s = "long";
    switch (k)
    {
    case K_INT:
        s = PICK("int", "int", "signed", "signed int", "int signed", "I_t");
        break;
    case K_UINT:
        s = PICK("unsigned", "unsigned", "unsigned int", "int unsigned", "U_t");
        break;
    case K_LONG:
        s = PICK("long", "long", "long int", "signed long", "long signed int", "int long", "L_t");
        break;
    case K_ULONG:
        s = PICK("unsigned long", "long unsigned", "unsigned long int", "UL_t", "size_t");
        break;
    case K_LLONG:
        s = PICK("long long", "long long int", "signed long long");
        break;
    case K_SHORT:
        s = PICK("short", "short int", "signed short", "S_t");
        break;
    case K_USHORT:
        s = PICK("unsigned short", "unsigned short int");
        break;
    case K_SCHAR:
        s = "signed char";
        break;
    case K_UCHAR:
        s = PICK("unsigned char", "UC_t");
        break;
    case K_CHAR:
        s = "char";
        break;
    case K_BOOL:
        s = PICK("_Bool", "B_t");
        break;
    case K_ENUM:
        s = "enum E";
        break;
    case K_DOUBLE:
        s = PICK("double", "D_t");
        break;
    case K_PLONG:
        s = PICK("long *", "long *", "LP_t ", "L_t *");
        break;
    case K_PINT:
        s = PICK("int *", "I_t *");
        break;
    case K_PUINT:
        s = PICK("unsigned *", "unsigned int *");
        break;
    case K_PSTRUCT:
        s = PICK("struct S *", "SS_t *");
        break;
    case K_STRUCT:
        s = PICK("struct S", "SS_t");
        break;
    case K_VOID:
        s = "void";
        break;
    default:
        break;
    }
    return s;
}

// The plain spelling of a kind, for casts where a typedef would read badly.
static const char* plain(Kind k)
{
    const char* s = "long";
    switch (k)
    {
    case K_INT:
        s = "int";
        break;
    case K_UINT:
        s = "unsigned";
        break;
    case K_LONG:
        s = "long";
        break;
    case K_ULONG:
        s = "unsigned long";
        break;
    case K_LLONG:
        s = "long long";
        break;
    case K_SHORT:
        s = "short";
        break;
    case K_USHORT:
        s = "unsigned short";
        break;
    case K_SCHAR:
        s = "signed char";
        break;
    case K_UCHAR:
        s = "unsigned char";
        break;
    case K_CHAR:
        s = "char";
        break;
    case K_BOOL:
        s = "_Bool";
        break;
    case K_ENUM:
        s = "enum E";
        break;
    case K_DOUBLE:
        s = "double";
        break;
    case K_VOID:
        s = "void";
        break;
    default:
        break;
    }
    return s;
}

// A declarator: the type's spelling with the name in its place.
static char* declarator(Kind k, const char* name)
{
    const char* t = spell(k);
    size_t n = strlen(t);
    char* result;
    if (n > 0 && (t[n - 1] == '*' || t[n - 1] == ' '))
    {
        result = text("%s%s", t, name);
    }
    else
    {
        result = text("%s %s", t, name);
    }
    return result;
}

// ---------------------------------------------------------------- variables

enum
{
    F_ADDR = 1,         // its address may be taken: never read beside a call
    F_COUNTER = 2,      // a loop's counter or a depth: never written in the body
    F_CONST = 4,
    F_VOLATILE = 8,
    F_STATIC = 16,
    F_GLOBAL = 32,
    F_PARAM = 64,
    F_REGISTER = 128,
    F_ARRAY_PTR = 256,  // points into the middle of a global array
    F_FULL = 512,       // may hold any value of its type (from lib.c)
};

typedef struct
{
    char name[24];
    Kind kind;
    unsigned flags;
    int level;
    int length;
    int serial;
} Var;

#define MAX_VARS 8192
static Var vars[MAX_VARS];
static int var_count;
static int level_start[256];
static int level;
static int var_serial;

static const char* const pool[] = { "a",   "b",   "c",   "d",   "e",   "i",  "j",  "k",  "n",  "p",   "q",
                                    "r",   "s",   "t",   "u",   "v",   "w",  "x",  "y",  "z",  "acc", "idx",
                                    "len", "tmp", "val", "cnt", "x1",  "xx", "g1", "g3", "lo", "hi" };
#define POOL_COUNT (sizeof(pool) / sizeof(pool[0]))

static void open_level(void)
{
    level += 1;
    level_start[level] = var_count;
}

static void close_level(void)
{
    var_count = level_start[level];
    level -= 1;
}

static Var* declare(const char* name, Kind kind, unsigned flags)
{
    if (var_count >= MAX_VARS)
    {
        fprintf(stderr, "gen: too many variables\n");
        exit(2);
    }
    Var* v = &vars[var_count];
    var_count += 1;
    snprintf(v->name, sizeof(v->name), "%s", name);
    v->kind = kind;
    v->flags = flags;
    v->level = level;
    v->length = 0;
    v->serial = var_serial;
    var_serial += 1;
    return v;
}

// The name being declared: its scope starts at its declarator, so its own initializer may name neither it nor the
// variable it shadows.
static const char* hidden;

static int is_visible(int index)
{
    int visible = hidden == NULL || strcmp(vars[index].name, hidden) != 0;
    for (int j = index + 1; j < var_count && visible; j += 1)
    {
        if (strcmp(vars[j].name, vars[index].name) == 0)
        {
            visible = 0;
        }
    }
    return visible;
}

static int declared_here(const char* name)
{
    int found = 0;
    for (int j = level_start[level]; j < var_count && !found; j += 1)
    {
        if (strcmp(vars[j].name, name) == 0)
        {
            found = 1;
        }
    }
    return found;
}

// A name not declared in the current scope; shadowing a visible one is likely.
static const char* fresh_name(void)
{
    const char* result = NULL;
    if (chance(55))
    {
        int candidates[MAX_VARS];
        int count = 0;
        for (int j = 0; j < var_count; j += 1)
        {
            // A recursive function's depth is never shadowed: its test and its recursive call name it.
            if ((!(vars[j].flags & F_GLOBAL) || strcmp(vars[j].name, "g1") == 0 || strcmp(vars[j].name, "g3") == 0) &&
                strcmp(vars[j].name, "dep") != 0)
            {
                if (!declared_here(vars[j].name) && is_visible(j))
                {
                    candidates[count] = j;
                    count += 1;
                }
            }
        }
        if (count > 0)
        {
            result = vars[candidates[below((unsigned)count)]].name;
        }
    }
    for (int attempt = 0; attempt < 64 && result == NULL; attempt += 1)
    {
        const char* name = pool[below(POOL_COUNT)];
        if (!declared_here(name))
        {
            result = name;
        }
    }
    return result;
}

// ---------------------------------------------------------------- functions

typedef enum
{
    FN_PLAIN,
    FN_REC,
    FN_CALLBACK,
    FN_WRAP,
    FN_SETJMP,
    FN_VARIADIC,
    FN_THROWER,
    FN_BIG,
} FnKind;

typedef struct
{
    char name[16];
    FnKind kind;
    Kind ret;
    int param_count;
    Kind params[16];
    unsigned param_flags[16];
    char param_names[16][24];
    int rank;
    int jump_style;
    int partner;
    char pattern[8];
    int pattern_length;
    int is_static;
    unsigned register_mask;
} Fn;

#define MAX_FNS 64
static Fn fns[MAX_FNS];
static int fn_count;

// The function being written, and where its statements stand.
typedef struct
{
    Fn* fn;
    int nest;
    int budget;
    int in_stmt_expr;
    int after_setjmp;
    int freeze_serial;
    int loop_kinds[64];
    int loop_depth;
    int switch_depth;
    char labels[4096][24];
    int label_count;
    char exit_labels[64][24];
    int exit_depth;
    int pure;
    int big;
    // The function may hold inline asm, which stops the homes' census outright, and a binary `&` after a `)`, which
    // the census reads as a cast's operand's address and so marks the name after it (until the homes branch's
    // 929709e8 an `&((` after a `)` stopped the census too). The other functions write such an `&` as
    // `& (0UL | ...)`, so most functions keep their homes.
    int census_hostile;
} State;

static State st;

// ---------------------------------------------------------------- choosing variables

typedef int (*Filter)(const Var* v);

static int pick_var(Filter filter)
{
    int candidates[MAX_VARS];
    int count = 0;
    for (int j = 0; j < var_count; j += 1)
    {
        if (filter(&vars[j]) && is_visible(j))
        {
            candidates[count] = j;
            count += 1;
        }
    }
    int result = -1;
    if (count > 0)
    {
        if (count > 3 && chance(45))
        {
            result = candidates[count - 1 - (int)below(4)];
        }
        else
        {
            result = candidates[below((unsigned)count)];
        }
    }
    return result;
}

static int is_frozen(const Var* v)
{
    return st.after_setjmp && !(v->flags & (F_VOLATILE | F_GLOBAL | F_STATIC)) && v->serial < st.freeze_serial;
}

static int readable_pure(const Var* v)
{
    return kind_is_scalar(v->kind) && !(v->flags & (F_ADDR | F_GLOBAL | F_STATIC));
}

static int readable_integer(const Var* v)
{
    int ok = kind_is_integer(v->kind);
    if (st.pure)
    {
        ok = ok && readable_pure(v);
    }
    return ok;
}

static int readable_signed(const Var* v)
{
    return readable_integer(v) && kind_is_signed(v->kind);
}

static int readable_unsigned(const Var* v)
{
    return readable_integer(v) && !kind_is_signed(v->kind);
}

static int readable_double(const Var* v)
{
    int ok = v->kind == K_DOUBLE;
    if (st.pure)
    {
        ok = ok && readable_pure(v);
    }
    return ok;
}

static int readable_indirect(const Var* v)
{
    return !st.pure && (kind_is_pointer(v->kind) || v->kind == K_STRUCT || v->kind == K_ARRAY);
}

static int any_var(const Var* v)
{
    return v->kind != K_VOID;
}

static int writable(const Var* v)
{
    return !(v->flags & (F_CONST | F_COUNTER)) && !is_frozen(v);
}

// ---------------------------------------------------------------- expressions

typedef struct
{
    char* s;
    double bound;
    int wide;
    int is_const;
    int is_bool;
} SExpr;

typedef struct
{
    char* s;
    double bound;
} DExpr;

static char* gen_u(int depth);
static SExpr gen_s(int depth);
static DExpr gen_d(int depth);
static char* gen_cond(int depth);

static double var_bound(const Var* v)
{
    double bound = kind_bound(v->kind);
    if (v->flags & F_FULL)
    {
        if (v->kind == K_INT)
        {
            bound = 2147483648.0;
        }
        else if (v->kind == K_LONG)
        {
            bound = 9.3e18;
        }
    }
    return bound;
}

static SExpr fit(SExpr e, double limit)
{
    if (e.bound > limit)
    {
        static const double moduli[] = { 1099511627689.0, 2147483629.0, 1000003.0, 40009.0, 32749.0, 251.0 };
        static const char* const names[] = { "1099511627689", "2147483629", "1000003", "40009", "32749", "251" };
        int chosen = 5;
        for (int m = 5; m >= 0; m -= 1)
        {
            if (moduli[m] - 1.0 <= limit && (e.wide || moduli[m] < 2147483647.0))
            {
                chosen = m;
            }
        }
        e.s = text("(%s %% %s%s)", e.s, names[chosen], e.wide ? "L" : "");
        e.bound = moduli[chosen] - 1.0;
        e.is_bool = 0;
    }
    return e;
}

static char* index16(void)
{
    char* result;
    if (chance(50))
    {
        result = text("((int)(%s %% 31UL) - 15)", gen_u(1));
    }
    else
    {
        SExpr e = gen_s(1);
        result = text("(int)(%s %% 16)", e.s);
    }
    return result;
}

static char* index64(void)
{
    char* result;
    if (chance(60))
    {
        result = text("(%s & 63UL)", gen_u(1));
    }
    else
    {
        SExpr e = gen_s(1);
        result = text("((unsigned)%s %% 64u)", e.s);
    }
    return result;
}

static const char* array_base(Kind pointer)
{
    const char* base = "GL";
    if (pointer == K_PINT)
    {
        base = "GI";
    }
    else if (pointer == K_PUINT)
    {
        base = "GU";
    }
    return base;
}

// An lvalue-free read of a record's member, through `access` ("." or "->").
static SExpr member_s(const char* object, const char* access)
{
    SExpr e;
    e.wide = 1;
    e.is_const = 0;
    e.is_bool = 0;
    switch (below(6))
    {
    case 0:
        e.s = text("%s%sx", object, access);
        e.bound = B_LONG;
        break;
    case 1:
        e.s = text("%s%sy", object, access);
        e.bound = B_INT;
        e.wide = 0;
        break;
    case 2:
        e.s = text("(long)%s%sz", object, access);
        e.bound = 4294967295.0;
        break;
    case 3:
        e.s = text("(long)%s%sd", object, access);
        e.bound = B_DOUBLE;
        break;
    case 4:
        e.s = text("*%s%sp", object, access);
        e.bound = B_LONG;
        break;
    default:
        e.s = text("%s%sa", object, access);
        e.bound = B_LONG;
        break;
    }
    return e;
}

static SExpr indirect_s(const Var* v)
{
    SExpr e = { "0", 0.0, 0, 0, 0 };
    if (v->kind == K_STRUCT)
    {
        e = member_s(v->name, ".");
    }
    else if (v->kind == K_PSTRUCT)
    {
        e = member_s(v->name, "->");
    }
    else if (v->kind == K_ARRAY)
    {
        e.s = text("%s[%s %% %dUL]", v->name, gen_u(1), v->length);
        e.bound = B_LONG;
        e.wide = 1;
    }
    else
    {
        Kind target = pointee_of(v->kind);
        char* read;
        if ((v->flags & F_ARRAY_PTR) && chance(70))
        {
            read = text("%s[%s]", v->name, index16());
        }
        else if ((v->flags & F_ARRAY_PTR) && chance(50))
        {
            read = text("(%s - %s)", v->name, array_base(v->kind));
            target = K_LONG;
        }
        else
        {
            read = text("*%s", v->name);
        }
        if (target == K_UINT)
        {
            e.s = text("(long)%s", read);
            e.bound = 4294967295.0;
            e.wide = 1;
        }
        else
        {
            e.s = read;
            e.bound = kind_bound(target);
            e.wide = target == K_LONG;
            if (v->flags & F_ARRAY_PTR)
            {
                e.bound = kind_bound(target);
            }
        }
    }
    return e;
}

static SExpr constant_s(void)
{
    SExpr e;
    if (chance(70))
    {
        int value = (int)below(2001) - 1000;
        e.s = value < 0 ? text("(%d)", value) : text("%d", value);
        e.bound = value < 0 ? -(double)value : (double)value;
        e.wide = 0;
    }
    else
    {
        long value = (long)(next_random() % 2000000001ULL) - 1000000000L;
        e.s = value < 0 ? text("(%ldL)", value) : text("%ldL", value);
        e.bound = value < 0 ? -(double)value : (double)value;
        e.wide = 1;
    }
    e.is_const = 1;
    e.is_bool = 0;
    return e;
}

static int same_text(const char* a, const char* b);

static SExpr leaf_s(void)
{
    SExpr e = constant_s();
    unsigned roll = below(100);
    int j = -1;
    int was_constant = 1;
    const char* constant_text = e.s;
    if (roll < 45)
    {
        j = pick_var(readable_signed);
        if (j >= 0)
        {
            const Var* v = &vars[j];
            if (v->kind == K_INT || v->kind == K_LONG || v->kind == K_LLONG || v->kind == K_ENUM)
            {
                e.s = text("%s", v->name);
            }
            else
            {
                e.s = text("(int)%s", v->name);
            }
            e.bound = var_bound(v);
            e.wide = kind_is_wide(v->kind);
        }
    }
    else if (roll < 62)
    {
        j = pick_var(readable_unsigned);
        if (j >= 0)
        {
            const Var* v = &vars[j];
            if (v->kind == K_ULONG)
            {
                if (chance(50))
                {
                    e.s = text("(long)(%s %% 1000003UL)", v->name);
                    e.bound = 1000002.0;
                }
                else
                {
                    e.s = text("(long)(%s >> 24)", v->name);
                    e.bound = 1099511627776.0;
                }
                e.wide = 1;
            }
            else if (v->kind == K_UINT)
            {
                e.s = text("(long)%s", v->name);
                e.bound = 4294967295.0;
                e.wide = 1;
            }
            else
            {
                e.s = text("(int)%s", v->name);
                e.bound = kind_bound(v->kind);
                e.wide = 0;
            }
        }
    }
    else if (roll < 68)
    {
        j = pick_var(readable_double);
        if (j >= 0)
        {
            e.s = text("(long)%s", vars[j].name);
            e.bound = B_DOUBLE;
            e.wide = 1;
        }
    }
    else if (roll < 82 && !st.pure)
    {
        if (chance(25))
        {
            static const char* const globals[] = { "GL", "GI", "GU" };
            unsigned g = below(3);
            e.s = g == 2 ? text("(long)GU[%s]", index64()) : text("%s[%s]", globals[g], index64());
            e.bound = g == 0 ? B_LONG : (g == 1 ? B_INT : 4294967295.0);
            e.wide = g != 1;
        }
        else
        {
            j = pick_var(readable_indirect);
            if (j >= 0)
            {
                e = indirect_s(&vars[j]);
            }
        }
    }
    was_constant = e.s == constant_text;
    e.is_const = was_constant;
    e.is_bool = j >= 0 && vars[j].kind == K_BOOL && roll < 45;
    return e;
}

// A comparison clang reads without a warning: a constant beside an int expression stays in int's range, and a
// truth is compared with 0 by == or != alone.
static char* compare_s(SExpr a, SExpr b)
{
    static const char* const compares[] = { "<", "<=", ">", ">=", "==", "!=" };
    const char* op = compares[below(6)];
    if (same_text(a.s, b.s))
    {
        b = constant_s();
    }
    if ((a.is_bool && b.is_const) || (b.is_bool && a.is_const))
    {
        op = chance(50) ? "==" : "!=";
        if (a.is_const)
        {
            a.s = "0";
        }
        else
        {
            b.s = "0";
        }
    }
    else if (a.is_bool && b.is_bool)
    {
        op = chance(50) ? "==" : "!=";
    }
    else if (a.is_bool || b.is_bool)
    {
        op = chance(50) ? "==" : "!=";
    }
    else
    {
        if (a.is_const && !b.wide)
        {
            a.s = text("%d", (int)below(2001) - 1000);
            a.s = a.s[0] == '-' ? text("(%s)", a.s) : a.s;
        }
        if (b.is_const && !a.wide)
        {
            b.s = text("%d", (int)below(2001) - 1000);
            b.s = b.s[0] == '-' ? text("(%s)", b.s) : b.s;
        }
    }
    return text("(%s %s %s)", a.s, op, b.s);
}

static int same_text(const char* a, const char* b)
{
    return strcmp(a, b) == 0;
}

static SExpr gen_s(int depth)
{
    SExpr result;
    if (depth <= 0 || chance(30))
    {
        result = leaf_s();
    }
    else
    {
        unsigned op = below(15);
        SExpr a = gen_s(depth - 1);
        SExpr b = gen_s(depth - 1);
        int wide = a.wide || b.wide;
        double limit = wide ? LIMIT_LONG : LIMIT_INT;
        result.is_const = 0;
        result.is_bool = 0;
        switch (op)
        {
        case 0:
        case 1:
        case 2:
        {
            a = fit(a, limit / 2);
            b = fit(b, limit / 2);
            result.s = text("(%s %s %s)", a.s, op == 2 ? "-" : "+", b.s);
            result.bound = a.bound + b.bound;
            result.wide = wide;
            break;
        }
        case 3:
        case 4:
        {
            if (a.bound * b.bound > limit)
            {
                double cap = wide ? 2.0e9 : 40000.0;
                a = fit(a, cap);
                b = fit(b, cap);
            }
            result.s = text("(%s * %s)", a.s, b.s);
            result.bound = a.bound * b.bound;
            result.wide = wide;
            break;
        }
        case 5:
        case 6:
        {
            a = fit(a, limit);
            result.s = text("(%s %s (%s | 1))", a.s, op == 5 ? "/" : "%", b.s);
            result.bound = a.bound;
            result.wide = wide;
            break;
        }
        case 7:
        {
            unsigned k = below(a.wide ? 63 : 31);
            result.s = text("(%s >> %u)", a.s, k);
            result.bound = a.bound;
            result.wide = a.wide;
            break;
        }
        case 8:
        {
            unsigned mask = below(65536);
            result.s = text("(%s & %u)", a.s, mask);
            result.bound = (double)mask;
            result.wide = a.wide;
            break;
        }
        case 9:
        case 10:
        {
            static const char* const compares[] = { "<", "<=", ">", ">=", "==", "!=" };
            (void)compares;
            result.s = compare_s(a, b);
            result.bound = 1.0;
            result.wide = 0;
            result.is_bool = 1;
            result.is_const = a.is_const && b.is_const;
            break;
        }
        case 11:
        {
            result.s = text("(%s ? %s : %s)", gen_cond(depth - 1), a.s, b.s);
            result.bound = a.bound > b.bound ? a.bound : b.bound;
            result.wide = wide;
            result.is_bool = a.is_bool && b.is_bool;
            break;
        }
        case 12:
        {
            a = fit(a, limit);
            result.s = text("(-%s)", a.s);
            result.bound = a.bound;
            result.wide = a.wide;
            break;
        }
        case 13:
        {
            result.s = text("((long)%s)", a.s);
            result.bound = a.bound;
            result.wide = 1;
            break;
        }
        default:
        {
            if (a.wide)
            {
                result.s = text("((int)(%s %% 1000003L))", a.s);
            }
            else
            {
                result.s = text("(%s %% 1000003)", a.s);
            }
            result.bound = a.bound < 1000002.0 ? a.bound : 1000002.0;
            result.wide = 0;
            result.is_const = a.is_const;
            break;
        }
        }
        if (op <= 8 || op == 12 || op == 13)
        {
            result.is_const = a.is_const && (op >= 7 || b.is_const);
        }
    }
    return result;
}

static char* constant_u(void)
{
    char* result;
    switch (below(4))
    {
    case 0:
    {
        unsigned value = below(100);
        result = text("%uUL", value == 2 || value == 10 ? value + 1 : value);
        break;
    }
    case 1:
        result = text("%luUL", (unsigned long)(next_random() & 0xFFFFFFFFUL));
        break;
    case 2:
        result = text("0x%lxUL", (unsigned long)next_random());
        break;
    default:
        result = text("%uUL", below(70000));
        break;
    }
    return result;
}

static char* leaf_u(void)
{
    char* result = NULL;
    unsigned roll = below(100);
    if (roll < 55)
    {
        int j = pick_var(readable_integer);
        if (j >= 0)
        {
            result = text("(unsigned long)%s", vars[j].name);
        }
    }
    else if (roll < 60)
    {
        int j = pick_var(readable_double);
        if (j >= 0)
        {
            result = text("(unsigned long)(long)%s", vars[j].name);
        }
    }
    else if (roll < 78 && !st.pure)
    {
        SExpr e = { NULL, 0.0, 0, 0, 0 };
        if (chance(25))
        {
            static const char* const globals[] = { "GL", "GI", "GU" };
            e.s = text("%s[%s]", globals[below(3)], index64());
        }
        else
        {
            int j = pick_var(readable_indirect);
            if (j >= 0)
            {
                e = indirect_s(&vars[j]);
            }
        }
        if (e.s != NULL)
        {
            result = text("(unsigned long)%s", e.s);
        }
    }
    else if (roll < 82)
    {
        int j = pick_var(any_var);
        if (j >= 0)
        {
            result = chance(50) ? text("(unsigned long)sizeof(%s)", vars[j].name)
                                : text("(unsigned long)sizeof %s", vars[j].name);
        }
    }
    if (result == NULL)
    {
        result = constant_u();
    }
    return result;
}

static char* gen_u(int depth)
{
    char* result;
    if (depth <= 0 || chance(30))
    {
        result = leaf_u();
    }
    else
    {
        unsigned op = below(17);
        char* a = gen_u(depth - 1);
        char* b = gen_u(depth - 1);
        switch (op)
        {
        case 0:
        case 1:
            result = text("(%s + %s)", a, b);
            break;
        case 2:
            result = text("(%s - %s)", a, b);
            break;
        case 3:
        case 4:
            result = text("(%s * %s)", a, b);
            break;
        case 5:
            result = text("(%s ^ %s)", a, b);
            break;
        case 6:
            if (!st.census_hostile && a[strlen(a) - 1] == ')')
            {
                result = text("(%s & (0UL | %s))", a, b);
            }
            else
            {
                result = text("(%s & %s)", a, b);
            }
            break;
        case 7:
            result = text("(%s | %s)", a, b);
            break;
        case 8:
            result = chance(50) ? text("(%s << (%s & 63UL))", a, b) : text("(%s << %u)", a, below(64));
            break;
        case 9:
            result = chance(50) ? text("(%s >> (%s %% 64UL))", a, b) : text("(%s >> %u)", a, below(64));
            break;
        case 10:
            result = text("(%s / (%s | 1UL))", a, b);
            break;
        case 11:
            result = text("(%s %% (%s | 1UL))", a, b);
            break;
        case 12:
            result = chance(50) ? text("(~%s)", a) : text("(-%s)", a);
            break;
        case 13:
        {
            SExpr s = gen_s(depth - 1);
            result = text("((unsigned long)%s)", s.s);
            break;
        }
        case 14:
            result = text("(%s ? %s : %s)", gen_cond(depth - 1), a, b);
            break;
        case 15:
            result = chance(50) ? text("((unsigned long)(unsigned)%s)", a) : text("((unsigned long)(int)%s)", a);
            break;
        default:
        {
            DExpr d = gen_d(depth - 1);
            result = text("((unsigned long)(long)%s)", d.s);
            break;
        }
        }
    }
    return result;
}

static DExpr fit_d(DExpr e, double limit)
{
    while (e.bound > limit)
    {
        e.s = text("(%s * 0.0009765625)", e.s);
        e.bound = e.bound / 1024.0;
    }
    return e;
}

static DExpr leaf_d(void)
{
    DExpr e;
    unsigned roll = below(100);
    int j = -1;
    if (roll < 40)
    {
        j = pick_var(readable_double);
    }
    if (j >= 0)
    {
        e.s = text("%s", vars[j].name);
        e.bound = B_DOUBLE;
    }
    else if (roll < 80)
    {
        SExpr s = fit(gen_s(1), B_DOUBLE);
        e.s = text("(double)%s", s.s);
        e.bound = s.bound;
    }
    else
    {
        static const char* const constants[] = { "0.5", "1.25", "(-3.0)", "2.0", "1024.0", "(-0.75)" };
        static const double bounds[] = { 0.5, 1.25, 3.0, 2.0, 1024.0, 0.75 };
        unsigned c = below(6);
        e.s = text("%s", constants[c]);
        e.bound = bounds[c];
    }
    return e;
}

static DExpr gen_d(int depth)
{
    DExpr result;
    if (depth <= 0 || chance(35))
    {
        result = leaf_d();
    }
    else
    {
        DExpr a = gen_d(depth - 1);
        DExpr b = gen_d(depth - 1);
        switch (below(6))
        {
        case 0:
            result.s = text("(%s + %s)", a.s, b.s);
            result.bound = a.bound + b.bound;
            break;
        case 1:
            result.s = text("(%s - %s)", a.s, b.s);
            result.bound = a.bound + b.bound;
            break;
        case 2:
        {
            static const char* const constants[] = { "0.5", "0.25", "1.5", "2.0", "(-1.0)" };
            static const double factors[] = { 0.5, 0.25, 1.5, 2.0, 1.0 };
            unsigned c = below(5);
            result.s = text("(%s * %s)", a.s, constants[c]);
            result.bound = a.bound * factors[c];
            break;
        }
        case 3:
            result.s = text("(%s / 4.0)", a.s);
            result.bound = a.bound / 4.0;
            break;
        case 4:
            a = fit_d(a, 67108864.0);
            b = fit_d(b, 67108864.0);
            result.s = text("(%s * %s)", a.s, b.s);
            result.bound = a.bound * b.bound;
            break;
        default:
            result.s = text("(%s ? %s : %s)", gen_cond(depth - 1), a.s, b.s);
            result.bound = a.bound > b.bound ? a.bound : b.bound;
            break;
        }
    }
    return result;
}

static int pointer_pair_ok(const Var* v)
{
    return kind_is_pointer(v->kind) && !st.pure;
}

static char* gen_cond(int depth)
{
    char* result;
    unsigned roll = below(100);
    if (depth > 0 && roll < 12)
    {
        result = text("(%s %s %s)", gen_cond(depth - 1), chance(50) ? "&&" : "||", gen_cond(depth - 1));
    }
    else if (depth > 0 && roll < 17)
    {
        result = text("(!%s)", gen_cond(depth - 1));
    }
    else if (roll < 60)
    {
        SExpr a = gen_s(depth > 0 ? depth - 1 : 0);
        SExpr b = gen_s(depth > 0 ? depth - 1 : 0);
        result = compare_s(a, b);
    }
    else if (roll < 80)
    {
        static const char* const compares[] = { "<", ">", "!=", "==" };
        char* a = gen_u(depth > 0 ? depth - 1 : 0);
        char* b = gen_u(depth > 0 ? depth - 1 : 0);
        if (same_text(a, b))
        {
            b = constant_u();
        }
        result = text("(%s %s %s)", a, compares[below(4)], b);
    }
    else if (roll < 88)
    {
        DExpr a = gen_d(1);
        DExpr b = gen_d(1);
        if (same_text(a.s, b.s))
        {
            b.s = "0.5";
        }
        result = text("(%s < %s)", a.s, b.s);
    }
    else
    {
        int j = pick_var(pointer_pair_ok);
        result = NULL;
        if (j >= 0)
        {
            const Var* v = &vars[j];
            for (int other = var_count - 1; other >= 0 && result == NULL; other -= 1)
            {
                if (other != j && vars[other].kind == v->kind && is_visible(other) && chance(50))
                {
                    result = text("(%s %s %s)", v->name, chance(50) ? "==" : "!=", vars[other].name);
                }
            }
        }
        if (result == NULL)
        {
            result = text("((%s & 1UL) != 0UL)", gen_u(1));
        }
    }
    return result;
}

// ---------------------------------------------------------------- conversions

static char* from_s(Kind k, SExpr e)
{
    char* result;
    switch (k)
    {
    case K_INT:
    case K_ENUM:
    {
        if (e.wide)
        {
            e = fit(e, 1048576.0);
        }
        else
        {
            e = fit(e, 1048576.0);
        }
        result = text("(%s)(%s)", k == K_ENUM ? "enum E" : spell(K_INT), e.s);
        break;
    }
    case K_LONG:
    case K_LLONG:
    {
        e = fit(e, 1099511627776.0);
        result = text("(%s)(%s)", spell(k), e.s);
        break;
    }
    case K_DOUBLE:
    {
        e = fit(e, B_DOUBLE);
        result = text("(%s)(%s)", spell(k), e.s);
        break;
    }
    default:
        result = text("(%s)(%s)", spell(k), e.s);
        break;
    }
    return result;
}

static char* from_u(Kind k, const char* u)
{
    char* result;
    switch (k)
    {
    case K_INT:
        result = text("((%s)(%s %% 2097153UL) - 1048576)", spell(k), u);
        break;
    case K_ENUM:
        result = text("(enum E)((int)(%s %% 2097153UL) - 1048576)", u);
        break;
    case K_LONG:
    case K_LLONG:
        result = text("((%s)(%s %% 2199023255553UL) - 1099511627776L)", spell(k), u);
        break;
    case K_DOUBLE:
        result = text("(%s)((long)(%s %% 2199023255553UL) - 1099511627776L)", spell(k), u);
        break;
    default:
        result = text("(%s)(%s)", spell(k), u);
        break;
    }
    return result;
}

static char* from_d(Kind k, DExpr e)
{
    char* result;
    if (k == K_DOUBLE)
    {
        e = fit_d(e, B_DOUBLE);
        result = text("(%s)(%s)", spell(k), e.s);
    }
    else
    {
        e = fit_d(e, B_DOUBLE);
        SExpr s = { text("(long)(%s)", e.s), e.bound, 1, 0, 0 };
        result = from_s(k, s);
    }
    return result;
}

static char* gen_value(Kind k, int depth)
{
    char* result;
    if (k == K_DOUBLE)
    {
        result = chance(60) ? from_d(k, gen_d(depth)) : from_s(k, gen_s(depth));
    }
    else if (chance(10))
    {
        result = from_d(k, gen_d(depth));
    }
    else if (chance(50))
    {
        result = from_s(k, gen_s(depth));
    }
    else
    {
        result = from_u(k, gen_u(depth));
    }
    return result;
}

// ---------------------------------------------------------------- addresses

static int address_level;

static int addressable_target(const Var* v)
{
    return (v->flags & F_ADDR) && !(v->flags & (F_CONST | F_VOLATILE | F_GLOBAL)) && v->level <= address_level &&
           !is_frozen(v);
}

static Kind wanted_pointee;

static int addressable_of_kind(const Var* v)
{
    return v->kind == wanted_pointee && addressable_target(v);
}

static int struct_holder(const Var* v)
{
    return (v->kind == K_STRUCT && addressable_target(v)) ||
           (v->kind == K_PSTRUCT && v->level <= address_level && !st.after_setjmp);
}

static int pointer_of_kind(const Var* v)
{
    return v->kind == wanted_pointee && v->level <= address_level && (!st.after_setjmp || (v->flags & F_ARRAY_PTR));
}

static int long_array(const Var* v)
{
    return v->kind == K_ARRAY && v->level <= address_level && !is_frozen(v);
}

// The address of `name` in one of the forms the census must read.
static char* take_address(const char* name)
{
    char* result;
    // The census follows a run of parentheses after a unary `&` to the name, and leaves it unmarked where a member or
    // an element follows the run's `)` (the homes branch's 929709e8 and d1e27281): `&(&(x))[0]` takes x's address all
    // the same.
    static const char* const forms[] = {
        "&%s",
        "&(%s)",
        "REF(%s)",
        "& /* the address */ %s",
        "&*&%s",
        "&((%s))",
        "&(((%s)))",
        "&((((%s))))",
        "&(&(%s))[0]",
        "&*(&((%s)))",
    };
    static const unsigned bounds[] = { 40, 62, 72, 76, 80, 87, 91, 94, 97, 100 };
    unsigned roll = below(100);
    unsigned form = 0;
    while (roll >= bounds[form])
    {
        form += 1;
    }
    result = text(forms[form], name);
    return result;
}

// Under --pin-offsets, an address at a constant nonzero offset from a global or through a pointer passes through
// lib_pin_*, an identity function from lib.c. The tape path keeps such an address pending as a base plus an `add`, and
// on main as of 2026-12-05 emits that `add` between the `cmp` and the `jcc` of a later `?:`, `&&` or `||` in the same
// expression, so the branch reads the add's flags (buster #4237). The switch draws no random
// numbers: a seed gives the same program with and without it, but for the wrappers.
static int pin_offsets;

static char* pin(Kind target, char* address)
{
    char* result = address;
    if (pin_offsets)
    {
        const char* name = target == K_LONG ? "lib_pin_long" : (target == K_INT ? "lib_pin_int" : "lib_pin_uint");
        result = text("%s(%s)", name, address);
    }
    return result;
}

// A valid pointer to an object of kind `target` (K_LONG, K_INT, K_UINT or K_STRUCT) that lives at least as long as
// a pointer declared at `max_level`.
static char* address_of(Kind target, int max_level)
{
    address_level = max_level;
    char* result = NULL;
    unsigned roll = below(100);
    if (target == K_STRUCT)
    {
        int j = roll < 70 ? pick_var(struct_holder) : -1;
        if (j >= 0)
        {
            result = vars[j].kind == K_STRUCT ? take_address(vars[j].name) : text("%s", vars[j].name);
        }
        else
        {
            result = text("&gs");
        }
    }
    else
    {
        if (roll < 50)
        {
            wanted_pointee = target;
            int j = pick_var(addressable_of_kind);
            if (j >= 0)
            {
                result = take_address(vars[j].name);
            }
        }
        else if (roll < 65)
        {
            wanted_pointee = target == K_LONG ? K_PLONG : (target == K_INT ? K_PINT : K_PUINT);
            int j = pick_var(pointer_of_kind);
            if (j >= 0)
            {
                // `&(p)[0]` is p: an element's address, which leaves p unmarked; `&((p))[0]` marks it.
                unsigned form = below(10);
                result = text(form < 7 ? "%s" : (form < 9 ? "&(%s)[0]" : "&((%s))[0]"), vars[j].name);
            }
        }
        else if (roll < 75)
        {
            int j = pick_var(struct_holder);
            if (j >= 0)
            {
                const char* member = target == K_LONG ? (chance(50) ? "x" : "a") : (target == K_INT ? "y" : "z");
                if (vars[j].kind == K_STRUCT)
                {
                    result = text("&%s.%s", vars[j].name, member);
                }
                else
                {
                    result = text(chance(30) ? "&(%s)->%s" : "&%s->%s", vars[j].name, member);
                    if (strcmp(member, "x") != 0)
                    {
                        result = pin(target, result);
                    }
                }
            }
        }
        else if (roll < 80 && target == K_LONG)
        {
            int j = pick_var(long_array);
            if (j >= 0)
            {
                unsigned index = below((unsigned)vars[j].length);
                result = text("&%s[%u]", vars[j].name, index);
                if (index != 0 && (vars[j].flags & F_STATIC))
                {
                    result = pin(target, result);
                }
            }
        }
        if (result == NULL)
        {
            const char* scalar = target == K_LONG ? "g0" : (target == K_INT ? "g2" : "g4");
            const char* array = target == K_LONG ? "GL" : (target == K_INT ? "GI" : "GU");
            switch (below(3))
            {
            case 0:
                result = text("&%s", scalar);
                break;
            case 1:
            {
                unsigned index = below(64);
                result = text("&%s[%u]", array, index);
                if (index != 0)
                {
                    result = pin(target, result);
                }
                break;
            }
            default:
                result = text("&gs.%s", target == K_LONG ? "x" : (target == K_INT ? "y" : "z"));
                if (target != K_LONG)
                {
                    result = pin(target, result);
                }
                break;
            }
        }
    }
    return result;
}

// ---------------------------------------------------------------- statements

static void gen_statement(void);
static void gen_block(int statements);

static int callable(const Fn* callee)
{
    const Fn* self = st.fn;
    int ok = 0;
    if (self->kind == FN_VARIADIC || self->kind == FN_THROWER)
    {
        ok = callee->kind == FN_VARIADIC && self->kind == FN_THROWER;
    }
    else if (callee->kind == FN_VARIADIC)
    {
        ok = 1;
    }
    else if (callee->kind == FN_THROWER || callee->kind == FN_BIG)
    {
        ok = 0;
    }
    else
    {
        ok = callee->rank > self->rank;
    }
    return ok;
}

static char* argument(Kind k, unsigned flags)
{
    char* result;
    if (flags & F_COUNTER)
    {
        result = text("(int)(%s %% 4UL)", gen_u(1));
    }
    else if (k == K_PLONG || k == K_PINT || k == K_PUINT || k == K_PSTRUCT)
    {
        result = address_of(pointee_of(k), st.after_setjmp ? -1 : 1000);
    }
    else if (k == K_STRUCT)
    {
        address_level = 1000;
        int j = pick_var(struct_holder);
        if (j >= 0 && chance(70))
        {
            result = vars[j].kind == K_STRUCT ? text("%s", vars[j].name) : text("*%s", vars[j].name);
        }
        else if (chance(50))
        {
            result = text("gs");
        }
        else
        {
            result = text("(struct S){ .x = %s, .y = 3, .p = &g0, .d = 0.25 }", gen_value(K_LONG, 1));
        }
    }
    else
    {
        result = gen_value(k, 2);
    }
    return result;
}

static char* call_text(const Fn* callee)
{
    char* args = text("");
    if (callee->kind == FN_VARIADIC)
    {
        int count = (int)below(10);
        args = text("%d", count);
        for (int p = 1; p < callee->param_count; p += 1)
        {
            args = text("%s, %s", args, argument(callee->params[p], callee->param_flags[p]));
        }
        for (int i = 0; i < count; i += 1)
        {
            char kind = callee->pattern[i % callee->pattern_length];
            char* value;
            if (kind == 'l')
            {
                value = gen_value(K_LONG, 1);
            }
            else if (kind == 'i')
            {
                value = gen_value(K_INT, 1);
            }
            else if (kind == 'u')
            {
                value = text("(unsigned)%s", gen_u(1));
            }
            else if (kind == 'd')
            {
                value = gen_value(K_DOUBLE, 1);
            }
            else
            {
                value = address_of(K_LONG, st.after_setjmp ? -1 : 1000);
            }
            args = text("%s, %s", args, value);
        }
    }
    else
    {
        for (int p = 0; p < callee->param_count; p += 1)
        {
            char* value;
            if (callee == st.fn && strcmp(callee->param_names[p], "dep") == 0)
            {
                value = text("dep - 1");
            }
            else
            {
                value = argument(callee->params[p], callee->param_flags[p]);
            }
            args = text("%s%s%s", args, p == 0 ? "" : ", ", value);
        }
    }
    return text("%s(%s)", callee->name, args);
}

// The unsigned value of a call's result.
static char* call_value(const Fn* callee, const char* call)
{
    char* result;
    if (callee->ret == K_DOUBLE)
    {
        result = text("(unsigned long)(long)%s", call);
    }
    else
    {
        result = text("(unsigned long)%s", call);
    }
    return result;
}

static int assignable(const Var* v)
{
    int ok = writable(v) && (kind_is_scalar(v->kind) || kind_is_pointer(v->kind) || v->kind == K_STRUCT ||
                             v->kind == K_ARRAY);
    if (st.after_setjmp && ok)
    {
        ok = !kind_is_pointer(v->kind) || (v->flags & F_ARRAY_PTR);
    }
    return ok;
}

static int assignable_scalar(const Var* v)
{
    return writable(v) && kind_is_scalar(v->kind);
}

// An lvalue and its kind, for an assignment.
static char* gen_lvalue(Kind* kind, int simple)
{
    char* result = NULL;
    int j = pick_var(simple ? assignable_scalar : assignable);
    if (j >= 0)
    {
        const Var* v = &vars[j];
        *kind = v->kind;
        if (v->kind == K_STRUCT)
        {
            static const char* const members[] = { "x", "y", "z", "d", "a" };
            static const Kind kinds[] = { K_LONG, K_INT, K_UINT, K_DOUBLE, K_LONG };
            unsigned m = below(5);
            if (!simple && chance(15))
            {
                result = text("*%s.p", v->name);
                *kind = K_LONG;
            }
            else
            {
                result = text("%s.%s", v->name, members[m]);
                *kind = kinds[m];
            }
        }
        else if (v->kind == K_ARRAY)
        {
            result = text("%s[%s %% %dUL]", v->name, gen_u(1), v->length);
            *kind = K_LONG;
        }
        else if (kind_is_pointer(v->kind) && !simple && chance(60) && (!st.after_setjmp || (v->flags & F_ARRAY_PTR)))
        {
            if (v->kind == K_PSTRUCT)
            {
                static const char* const members[] = { "x", "y", "z", "d", "a" };
                static const Kind kinds[] = { K_LONG, K_INT, K_UINT, K_DOUBLE, K_LONG };
                unsigned m = below(5);
                result = text("%s->%s", v->name, members[m]);
                *kind = kinds[m];
            }
            else if (v->flags & F_ARRAY_PTR)
            {
                result = text("%s[%s]", v->name, index16());
                *kind = pointee_of(v->kind);
            }
            else
            {
                result = text("*%s", v->name);
                *kind = pointee_of(v->kind);
            }
        }
        else if ((v->flags & F_ADDR) && kind_is_integer(v->kind) && chance(8))
        {
            // A write through the name's own address, behind a parenthesis the census must read past (`(&(x))[0]`
            // is x's element only to a census that misses the `&`).
            static const char* const forms[] = { "(&(%s))[0]", "(&((%s)))[0]", "*&((%s))", "*(&(((%s))))" };
            result = text(forms[below(4)], v->name);
        }
        else
        {
            result = text("%s", v->name);
        }
    }
    if (result == NULL)
    {
        switch (below(4))
        {
        case 0:
            result = text("g0");
            *kind = K_LONG;
            break;
        case 1:
            result = text("GL[%s]", index64());
            *kind = K_LONG;
            break;
        case 2:
            result = text("GU[%s]", index64());
            *kind = K_UINT;
            break;
        default:
            result = text("gs.y");
            *kind = K_INT;
            break;
        }
    }
    return result;
}

static Var* find_var(const char* name)
{
    Var* found = NULL;
    for (int j = var_count - 1; j >= 0 && found == NULL; j -= 1)
    {
        if (strcmp(vars[j].name, name) == 0)
        {
            found = &vars[j];
        }
    }
    return found;
}

static char* pointer_value(const Var* v)
{
    char* result;
    if (v->flags & F_ARRAY_PTR)
    {
        int j = -1;
        if (chance(30))
        {
            wanted_pointee = v->kind;
            address_level = v->level;
            for (int other = var_count - 1; other >= 0 && j < 0; other -= 1)
            {
                if (&vars[other] != v && vars[other].kind == v->kind && (vars[other].flags & F_ARRAY_PTR) &&
                    is_visible(other))
                {
                    j = other;
                }
            }
        }
        if (j >= 0)
        {
            result = text("%s", vars[j].name);
        }
        else
        {
            result = text("&%s[16UL + (%s %% 32UL)]", array_base(v->kind), gen_u(1));
        }
    }
    else
    {
        result = address_of(pointee_of(v->kind), v->level);
    }
    return result;
}

static void gen_assignment(void)
{
    Kind kind = K_LONG;
    char* lvalue = gen_lvalue(&kind, 0);
    Var* whole = find_var(lvalue);
    if (whole != NULL && kind_is_pointer(kind))
    {
        if (kind == K_PSTRUCT)
        {
            line("%s = %s;", lvalue, address_of(K_STRUCT, whole->level));
        }
        else if (chance(20) && !(whole->flags & F_ARRAY_PTR))
        {
            line("%s = %s ? %s : %s;", lvalue, gen_cond(1), pointer_value(whole), pointer_value(whole));
        }
        else
        {
            line("%s = %s;", lvalue, pointer_value(whole));
        }
    }
    else if (whole != NULL && kind == K_STRUCT)
    {
        address_level = 1000;
        int j = pick_var(struct_holder);
        if (j >= 0 && vars[j].kind == K_STRUCT && &vars[j] != whole)
        {
            line("%s = %s;", lvalue, vars[j].name);
        }
        else
        {
            line("%s = gs;", lvalue);
        }
    }
    else if (kind == K_STRUCT)
    {
        line("%s = gs;", lvalue);
    }
    else
    {
        int local = whole != NULL && !(whole->flags & (F_STATIC | F_GLOBAL));
        unsigned roll = below(100);
        if (roll < 12 && kind_is_integer(kind) && kind != K_BOOL && (local || !kind_is_signed(kind)))
        {
            static const char* const steps[] = { "%s++;", "%s--;", "++%s;", "--%s;" };
            line(steps[below(4)], lvalue[0] == '*' ? text("(%s)", lvalue) : lvalue);
        }
        else if (roll < 22 && kind_is_integer(kind) && kind != K_BOOL && local && kind_is_signed(kind))
        {
            line("%s %s %u;", lvalue, chance(50) ? "+=" : "-=", below(64));
        }
        else if (roll < 30 && (kind == K_UINT || kind == K_ULONG))
        {
            static const char* const operators[] = { "+=", "-=", "*=", "^=", "|=", "&=" };
            line("%s %s (%s)%s;", lvalue, operators[below(6)], plain(kind), gen_u(2));
        }
        else
        {
            char* value = gen_value(kind, 3);
            if (strstr(value, lvalue) != NULL && strlen(value) < strlen(lvalue) + 20)
            {
                value = text("(%s)(%s + 1UL)", spell(kind) , constant_u());
                value = gen_value(kind, 1);
            }
            line("%s = %s;", lvalue, value);
        }
    }
}

static int has_callee(void)
{
    int found = 0;
    for (int f = 0; f < fn_count && !found; f += 1)
    {
        if (callable(&fns[f]) && &fns[f] != st.fn)
        {
            found = 1;
        }
    }
    return found;
}

static const Fn* choose_callee(void)
{
    const Fn* chosen = NULL;
    int candidates[MAX_FNS];
    int count = 0;
    for (int f = 0; f < fn_count; f += 1)
    {
        if (callable(&fns[f]) && &fns[f] != st.fn)
        {
            candidates[count] = f;
            count += 1;
        }
    }
    if (count > 0)
    {
        chosen = &fns[candidates[below((unsigned)count)]];
    }
    return chosen;
}

// target = (pure expression) op call, or the call alone.
static void assign_call(const char* call_unsigned, const char* call_plain, Kind ret)
{
    Kind kind = K_LONG;
    char* lvalue = NULL;
    st.pure = 1;
    // Only a local, a global or a member of a record may receive a call's result: an index or a pointer read beside
    // the call could be read before or after the callee writes it.
    int j = pick_var(assignable_scalar);
    st.pure = 0;
    if (j >= 0 && chance(85))
    {
        lvalue = vars[j].name;
        kind = vars[j].kind;
    }
    else
    {
        lvalue = text("g0");
        kind = K_LONG;
    }
    st.pure = 1;
    unsigned roll = below(100);
    if (roll < 25 && call_plain != NULL && (ret == K_LONG || ret == K_INT) && kind != K_DOUBLE)
    {
        SExpr e = { text("%s", call_plain), ret == K_LONG ? B_LONG : B_INT, ret == K_LONG, 0, 0 };
        line("%s = %s;", lvalue, from_s(kind, e));
    }
    else if (roll < 80)
    {
        static const char* const operators[] = { "+", "-", "^", "*", "|" };
        char* pure = gen_u(2);
        if (chance(50))
        {
            line("%s = %s;", lvalue, from_u(kind, text("(%s %s %s)", pure, operators[below(5)], call_unsigned)));
        }
        else
        {
            line("%s = %s;", lvalue, from_u(kind, text("(%s %s %s)", call_unsigned, operators[below(5)], pure)));
        }
    }
    else
    {
        line("%s = %s;", lvalue, from_u(kind, call_unsigned));
    }
    st.pure = 0;
}

static void gen_call(void)
{
    unsigned roll = below(100);
    Fn* self = st.fn;
    int leaf = self->kind == FN_VARIADIC || self->kind == FN_THROWER;
    if (roll < 8)
    {
        line("mix((unsigned long)lib_rsp_mod16());");
    }
    else if (roll < 18)
    {
        static const Kind kinds[] = { K_LONG, K_INT, K_UINT };
        static const char* const names[] = { "lib_set_long", "lib_set_int", "lib_set_uint" };
        unsigned which = below(3);
        line("%s(%s, %s);", names[which], address_of(kinds[which], st.after_setjmp ? -1 : 1000),
             gen_value(kinds[which], 2));
    }
    else if (!leaf && roll < 28)
    {
        // A callback driven by clang -O2 code, or a guarded call that checks every callee-saved register.
        int candidates[MAX_FNS];
        int count = 0;
        for (int f = 0; f < fn_count; f += 1)
        {
            if ((fns[f].kind == FN_CALLBACK || fns[f].kind == FN_WRAP) && fns[f].rank > self->rank)
            {
                candidates[count] = f;
                count += 1;
            }
        }
        if (count > 0)
        {
            const Fn* target = &fns[candidates[below((unsigned)count)]];
            if (target->kind == FN_CALLBACK)
            {
                char* call = text("lib_drive(%s, %s, %u)", target->name, gen_value(K_LONG, 1), 1 + below(4));
                assign_call(text("(unsigned long)%s", call), NULL, K_LONG);
            }
            else
            {
                line("{");
                indent += 1;
                open_level();
                const char* result_name = fresh_name();
                if (result_name == NULL)
                {
                    result_name = "tmp";
                }
                declare(result_name, K_LONG, F_ADDR);
                line("long %s = 0;", result_name);
                line("mix(lib_guard(%s, %s, &%s));", target->name, gen_value(K_LONG, 1), result_name);
                line("mix((unsigned long)%s);", result_name);
                close_level();
                indent -= 1;
                line("}");
            }
        }
        else
        {
            line("mix((unsigned long)lib_rsp_mod16());");
        }
    }
    else
    {
        const Fn* callee = NULL;
        if (self->kind == FN_REC && chance(40))
        {
            callee = self;
        }
        else if (self->kind == FN_THROWER)
        {
            callee = NULL;
        }
        else
        {
            callee = choose_callee();
        }
        if (callee == NULL)
        {
            line("mix((unsigned long)lib_rsp_mod16());");
        }
        else if (callee == self)
        {
            line("if (dep > 0)");
            line("{");
            indent += 1;
            char* call = call_text(callee);
            if (callee->ret == K_VOID)
            {
                line("%s;", call);
            }
            else
            {
                assign_call(call_value(callee, call), call, callee->ret);
            }
            indent -= 1;
            line("}");
        }
        else
        {
            char* call = call_text(callee);
            if (callee->ret == K_VOID || chance(15))
            {
                line("%s;", call);
            }
            else
            {
                assign_call(call_value(callee, call), call, callee->ret);
            }
        }
    }
}

static void gen_mix(void)
{
    if (chance(50))
    {
        line("mix(%s);", gen_u(3));
    }
    else
    {
        char* sum = text("0UL");
        int count = 1 + (int)below(5);
        for (int i = 0; i < count; i += 1)
        {
            int j = pick_var(readable_integer);
            if (j >= 0)
            {
                sum = text("(%s * 31UL + (unsigned long)%s)", sum, vars[j].name);
            }
        }
        line("mix(%s);", sum);
    }
}

static Kind random_local_kind(void)
{
    static const Kind kinds[] = { K_INT,    K_INT,    K_INT,   K_UINT,  K_UINT,  K_LONG,  K_LONG,   K_LONG,
                                  K_LONG,   K_ULONG,  K_LLONG, K_SHORT, K_USHORT, K_SCHAR, K_UCHAR, K_CHAR,
                                  K_BOOL,   K_ENUM,   K_DOUBLE, K_DOUBLE, K_PLONG, K_PLONG, K_PINT,  K_PUINT,
                                  K_PSTRUCT, K_STRUCT, K_STRUCT, K_ARRAY };
    return kinds[below(sizeof(kinds) / sizeof(kinds[0]))];
}

static char* struct_initializer(void)
{
    char* result;
    address_level = 1000;
    unsigned roll = below(100);
    int j = pick_var(struct_holder);
    if (roll < 25 && j >= 0)
    {
        result = vars[j].kind == K_STRUCT ? text("%s", vars[j].name) : text("*%s", vars[j].name);
    }
    else if (roll < 35)
    {
        result = text("gs");
    }
    else if (roll < 50)
    {
        unsigned index = below(64);
        char* p = index != 0 ? pin(K_LONG, text("&GL[%u]", index)) : text("&GL[0]");
        result = text("(struct S){ .p = %s, .x = %s, .d = %s }", p, gen_value(K_LONG, 1), gen_value(K_DOUBLE, 1));
    }
    else
    {
        char* x = gen_value(K_LONG, 2);
        char* y = gen_value(K_INT, 2);
        char* z = gen_value(K_UINT, 1);
        char* p = "&g0";
        if (!chance(50))
        {
            unsigned index = below(64);
            p = index != 0 ? pin(K_LONG, text("&GL[%u]", index)) : text("&GL[0]");
        }
        result = text("{ %s, %s, %s, %s, %s, %s }", x, y, z, p, gen_value(K_DOUBLE, 1), gen_value(K_LONG, 1));
    }
    return result;
}

static int typeof_source(const Var* v)
{
    return (kind_is_scalar(v->kind) || kind_is_pointer(v->kind) || v->kind == K_STRUCT) && !(v->flags & F_CONST) &&
           !(v->flags & F_VOLATILE);
}

static void gen_declaration(void)
{
    const char* name = fresh_name();
    if (name == NULL)
    {
        gen_mix();
        return;
    }
    Kind kind = random_local_kind();
    unsigned flags = 0;
    const char* storage = "";
    hidden = name;
    const char* qualifier = "";
    if (st.big && kind == K_ARRAY)
    {
        kind = K_LONG;
    }
    // typeof(name) of a visible variable: the census must take its type from the name's.
    if (chance(7))
    {
        hidden = NULL;
        int j = pick_var(typeof_source);
        hidden = name;
        if (j >= 0)
        {
            const Var* source = &vars[j];
            Kind k = source->kind;
            unsigned inherited = source->flags & F_ARRAY_PTR;
            char* init;
            if (kind_is_pointer(k) || k == K_STRUCT)
            {
                init = text("%s", source->name);
                if (kind_is_pointer(k) && !(source->flags & F_ARRAY_PTR) && source->level > level)
                {
                    init = NULL;
                }
            }
            else
            {
                init = gen_value(k, 2);
            }
            if (init != NULL && strcmp(init, name) == 0)
            {
                init = NULL;
            }
            if (init != NULL)
            {
                hidden = NULL;
                char* line_text = text("__typeof__(%s) %s = %s;", source->name, name, init);
                Var* v = declare(name, k, inherited | (k == K_STRUCT ? F_ADDR : 0));
                v->level = kind_is_pointer(k) ? (source->level < level ? source->level : level) : level;
                v->level = level;
                line("%s", line_text);
                return;
            }
        }
    }
    if (kind_is_scalar(kind) && !st.in_stmt_expr && chance(5) && kind != K_DOUBLE)
    {
        storage = "static ";
        flags |= F_STATIC;
    }
    else if ((kind_is_integer(kind) || kind_is_pointer(kind)) && chance(7))
    {
        storage = "register ";
        flags |= F_REGISTER;
    }
    if (!(flags & F_STATIC) && chance(5) && kind_is_scalar(kind))
    {
        qualifier = chance(50) ? "const " : "";
        if (qualifier[0] == 'c')
        {
            flags |= F_CONST;
        }
    }
    if (!(flags & (F_STATIC | F_CONST | F_REGISTER)) && kind_is_integer(kind) && chance(3))
    {
        qualifier = "volatile ";
        flags |= F_VOLATILE;
    }
    if ((kind == K_INT || kind == K_UINT || kind == K_LONG) && !(flags & (F_REGISTER | F_CONST | F_VOLATILE)) &&
        chance(30))
    {
        flags |= F_ADDR;
    }
    if (kind == K_STRUCT || kind == K_ARRAY)
    {
        flags |= F_ADDR;
    }
    char* init;
    if (flags & F_STATIC)
    {
        if (kind == K_DOUBLE)
        {
            init = text("0.5");
        }
        else if (kind == K_BOOL)
        {
            init = text("1");
        }
        else if (kind_is_signed(kind))
        {
            init = text("%d", (int)below(100) - 50);
        }
        else
        {
            init = text("%uu", below(200));
        }
    }
    else if (kind_is_scalar(kind))
    {
        init = gen_value(kind, 3);
    }
    else if (kind == K_STRUCT)
    {
        init = struct_initializer();
    }
    else if (kind == K_ARRAY)
    {
        int length = 1 << (1 + below(3));
        init = text("{ %s", gen_value(K_LONG, 1));
        for (int i = 1; i < length; i += 1)
        {
            init = text("%s, %s", init, chance(50) ? gen_value(K_LONG, 1) : text("%d", (int)below(100)));
        }
        init = text("%s }", init);
        hidden = NULL;
        line("%s%slong %s[%d] = %s;", storage, qualifier, name, length, init);
        Var* v = declare(name, K_ARRAY, flags);
        v->length = length;
        return;
    }
    else if (kind == K_PSTRUCT)
    {
        init = address_of(K_STRUCT, level);
    }
    else
    {
        if (chance(35))
        {
            flags |= F_ARRAY_PTR;
            init = text("&%s[16UL + (%s %% 32UL)]", array_base(kind), gen_u(1));
        }
        else
        {
            init = address_of(pointee_of(kind), level);
        }
    }
    // Two declarators in one declaration, the second sometimes a pointer to the first.
    if ((kind == K_LONG || kind == K_INT || kind == K_UINT) && !(flags & (F_STATIC | F_CONST)) && chance(12))
    {
        const char* second = NULL;
        for (int attempt = 0; attempt < 16 && second == NULL; attempt += 1)
        {
            const char* candidate = pool[below(POOL_COUNT)];
            if (!declared_here(candidate) && strcmp(candidate, name) != 0)
            {
                second = candidate;
            }
        }
        if (second != NULL)
        {
            hidden = NULL;
            const char* base = plain(kind);
            if (chance(50) && !(flags & F_REGISTER) && !(flags & F_VOLATILE))
            {
                Kind pointer = kind == K_LONG ? K_PLONG : (kind == K_INT ? K_PINT : K_PUINT);
                line("%s%s%s %s = %s, *%s = %s;", storage, qualifier, base, name, init, second,
                     take_address(name));
                declare(name, kind, flags | F_ADDR);
                declare(second, pointer, 0);
                return;
            }
            Var* first = declare(name, kind, flags);
            hidden = second;
            char* second_init = gen_value(kind, 2);
            hidden = NULL;
            line("%s%s%s %s = %s, %s = %s;", storage, qualifier, base, first->name, init, second, second_init);
            declare(second, kind, flags & ~F_ADDR);
            return;
        }
    }
    hidden = NULL;
    line("%s%s%s = %s;", storage, qualifier, declarator(kind, name), init);
    declare(name, kind, flags);
}

static const char* new_label(void)
{
    const char* result = NULL;
    for (int attempt = 0; attempt < 32 && result == NULL; attempt += 1)
    {
        const char* candidate = chance(60) ? pool[below(POOL_COUNT)] : text("L%u", below(1000));
        int used = 0;
        for (int l = 0; l < st.label_count && !used; l += 1)
        {
            if (strcmp(st.labels[l], candidate) == 0)
            {
                used = 1;
            }
        }
        if (!used && st.label_count < 4096)
        {
            snprintf(st.labels[st.label_count], sizeof(st.labels[0]), "%s", candidate);
            result = st.labels[st.label_count];
            st.label_count += 1;
        }
    }
    // A function of a quarter of a million tokens can use up the pool and L0 to L999: number the rest.
    if (result == NULL && st.label_count < 4096)
    {
        snprintf(st.labels[st.label_count], sizeof(st.labels[0]), "Lx%d", st.label_count);
        result = st.labels[st.label_count];
        st.label_count += 1;
    }
    return result;
}

static int counter_candidate(const Var* v)
{
    return (v->kind == K_INT || v->kind == K_LONG || v->kind == K_UINT || v->kind == K_SHORT) && writable(v) &&
           !(v->flags & (F_ADDR | F_VOLATILE | F_STATIC | F_GLOBAL));
}

// A counter for a loop: an existing local, or a new one in its own scope (the caller opens it).
static Var* loop_counter(int* fresh)
{
    Var* result = NULL;
    *fresh = 0;
    int j = chance(50) ? pick_var(counter_candidate) : -1;
    if (j >= 0)
    {
        result = &vars[j];
    }
    else
    {
        const char* name = fresh_name();
        if (name != NULL)
        {
            static const Kind kinds[] = { K_INT, K_INT, K_LONG, K_UINT, K_SHORT };
            Kind kind = kinds[below(5)];
            result = declare(name, kind, 0);
            *fresh = 1;
        }
    }
    return result;
}

static void body_block(int statements)
{
    line("{");
    indent += 1;
    open_level();
    gen_block(statements);
    close_level();
    indent -= 1;
    line("}");
}

static void gen_loop(void)
{
    unsigned kind = below(4);
    int limit = 1 + (int)below(6);
    open_level();
    int fresh = 0;
    Var* counter = loop_counter(&fresh);
    if (counter == NULL)
    {
        close_level();
        gen_mix();
        return;
    }
    const char* name = counter->name;
    const char* exit_label = NULL;
    if (chance(20))
    {
        exit_label = new_label();
    }
    if (exit_label != NULL)
    {
        snprintf(st.exit_labels[st.exit_depth], sizeof(st.exit_labels[0]), "%s", exit_label);
        st.exit_depth += 1;
    }
    int statements = 1 + (int)below(5);
    if (kind == 0)
    {
        static const char* const conditions[] = { "%s < %d", "%s != %d", "%s <= %d - 1" };
        char* condition = text(conditions[below(3)], name, limit);
        if (fresh)
        {
            line("for (%s = 0; %s; %s++)", declarator(counter->kind, name), condition, name);
        }
        else
        {
            line("for (%s = 0; %s; %s += 1)", name, condition, name);
        }
        counter->flags |= F_COUNTER;
        st.loop_kinds[st.loop_depth] = 1;
        st.loop_depth += 1;
        body_block(statements);
        st.loop_depth -= 1;
    }
    else
    {
        if (fresh)
        {
            line("{");
            indent += 1;
            line("%s = 0;", declarator(counter->kind, name));
        }
        else
        {
            line("%s = 0;", name);
        }
        counter->flags |= F_COUNTER;
        if (kind == 1)
        {
            line("while (%s < %d)", name, limit);
            line("{");
            indent += 1;
            st.loop_kinds[st.loop_depth] = 0;
            st.loop_depth += 1;
            body_block(statements);
            st.loop_depth -= 1;
            line("%s++;", name);
            indent -= 1;
            line("}");
        }
        else if (kind == 2)
        {
            line("do");
            line("{");
            indent += 1;
            st.loop_kinds[st.loop_depth] = 0;
            st.loop_depth += 1;
            body_block(statements);
            st.loop_depth -= 1;
            line("%s += 1;", name);
            indent -= 1;
            line("} while (%s < %d);", name, limit);
        }
        else
        {
            const char* label = new_label();
            if (label == NULL)
            {
                label = "Lback";
            }
            // A goto loop: break and continue still belong to the loops around it.
            line("%s:", label);
            body_block(statements);
            line("%s++;", name);
            line("if (%s < %d)", name, limit);
            line("{");
            line("    goto %s;", label);
            line("}");
        }
        if (fresh)
        {
            indent -= 1;
            line("}");
        }
    }
    counter->flags &= ~F_COUNTER;
    close_level();
    if (exit_label != NULL)
    {
        st.exit_depth -= 1;
        line("%s:", exit_label);
        line("mix(%s);", gen_u(1));
    }
}

static void gen_if(void)
{
    line("if %s", gen_cond(2));
    body_block(1 + (int)below(4));
    if (chance(50))
    {
        line("else");
        body_block(1 + (int)below(3));
    }
}

static void gen_switch(void)
{
    char* selector;
    int j = pick_var(readable_integer);
    const char* name = j >= 0 ? vars[j].name : "fuel";
    if (chance(50) || j < 0 || !kind_is_signed(vars[j].kind))
    {
        selector = text("(int)(((unsigned long)%s + %s) %% 7UL)", name, gen_u(1));
    }
    else
    {
        selector = text("(int)(%s %% 5)", name);
    }
    line("switch (%s)", selector);
    line("{");
    int used[16] = { 0 };
    int cases = 2 + (int)below(4);
    int defaulted = 0;
    st.switch_depth += 1;
    for (int c = 0; c < cases; c += 1)
    {
        int value = (int)below(13) - 4;
        if (!used[value + 4])
        {
            used[value + 4] = 1;
            line("case %d:", value);
            indent += 1;
            if (chance(70))
            {
                body_block(1 + (int)below(3));
            }
            else
            {
                gen_assignment();
            }
            if (chance(75))
            {
                line("break;");
            }
            indent -= 1;
        }
        if (!defaulted && chance(30))
        {
            defaulted = 1;
            line("default:");
            indent += 1;
            body_block(1 + (int)below(2));
            line("break;");
            indent -= 1;
        }
    }
    st.switch_depth -= 1;
    line("}");
}

static void gen_goto_forward(void)
{
    const char* label = new_label();
    if (label == NULL)
    {
        gen_mix();
        return;
    }
    line("if %s", gen_cond(1));
    line("{");
    line("    goto %s;", label);
    line("}");
    body_block(1 + (int)below(3));
    line("%s:", label);
    gen_mix();
}

// A goto into a block, past a declaration: the label assigns the one variable it skips.
static void gen_goto_into_block(void)
{
    const char* label = new_label();
    if (label == NULL)
    {
        gen_mix();
        return;
    }
    line("if %s", gen_cond(1));
    line("{");
    line("    goto %s;", label);
    line("}");
    line("{");
    indent += 1;
    open_level();
    const char* name = fresh_name();
    if (name == NULL)
    {
        name = "tmp";
    }
    static const Kind kinds[] = { K_INT, K_LONG, K_UINT, K_LONG };
    Kind kind = kinds[below(4)];
    hidden = name;
    char* init = gen_value(kind, 2);
    hidden = NULL;
    line("%s = %s;", declarator(kind, name), init);
    Var* skipped = declare(name, kind, 0);
    // The statements the goto skips may read it (the way in that runs them initialized it), but none may write it:
    // the label's assignment is the one the goto relies on.
    skipped->flags |= F_COUNTER;
    body_block(1 + (int)below(3));
    skipped->flags &= ~F_COUNTER;
    // On the goto's way the variable is uninitialized here: its new value can't read it.
    hidden = name;
    char* value = gen_value(kind, 2);
    hidden = NULL;
    line("%s:", label);
    line("%s = %s;", name, value);
    gen_block(1 + (int)below(3));
    close_level();
    indent -= 1;
    line("}");
}

// A goto backward to before a block: the block's declarations run again.
static void gen_goto_back(void)
{
    open_level();
    int fresh = 0;
    Var* counter = loop_counter(&fresh);
    const char* label = new_label();
    if (counter == NULL || label == NULL)
    {
        close_level();
        gen_mix();
        return;
    }
    if (fresh)
    {
        line("{");
        indent += 1;
        line("%s = 0;", declarator(counter->kind, counter->name));
    }
    else
    {
        line("%s = 0;", counter->name);
    }
    counter->flags |= F_COUNTER;
    line("%s:", label);
    line("{");
    indent += 1;
    line("{");
    indent += 1;
    open_level();
    gen_declaration();
    gen_block(1 + (int)below(3));
    close_level();
    indent -= 1;
    line("}");
    line("%s++;", counter->name);
    line("if (%s < %d)", counter->name, 1 + (int)below(4));
    line("{");
    line("    goto %s;", label);
    line("}");
    indent -= 1;
    line("}");
    counter->flags &= ~F_COUNTER;
    if (fresh)
    {
        indent -= 1;
        line("}");
    }
    close_level();
}

static void gen_return(void)
{
    Fn* fn = st.fn;
    line("if %s", gen_cond(1));
    line("{");
    indent += 1;
    gen_mix();
    if (fn->ret == K_VOID)
    {
        line("return;");
    }
    else
    {
        line("return %s;", gen_value(fn->ret, 2));
    }
    indent -= 1;
    line("}");
}

// A statement expression: its own declarations (shadowing outer names), statements that write only them, and a
// value; around it, only locals a call can't change.
static void gen_stmt_expr(void)
{
    Kind kind = K_LONG;
    st.pure = 1;
    int target = pick_var(assignable_scalar);
    st.pure = 0;
    if (target < 0)
    {
        gen_mix();
        return;
    }
    kind = vars[target].kind;
    char* lvalue = vars[target].name;
    Buffer inner = { NULL, 0, 0 };
    Buffer* saved = out;
    int saved_indent = indent;
    out = &inner;
    indent = 0;
    st.in_stmt_expr += 1;
    open_level();
    int first_inner = var_count;
    int declarations = 1 + (int)below(3);
    for (int i = 0; i < declarations; i += 1)
    {
        const char* name = fresh_name();
        if (name != NULL)
        {
            static const Kind kinds[] = { K_INT, K_LONG, K_UINT, K_LONG, K_ULONG, K_SHORT, K_DOUBLE };
            Kind k = kinds[below(7)];
            hidden = name;
            char* init = gen_value(k, 2);
            hidden = NULL;
            line("%s = %s;", declarator(k, name), init);
            declare(name, k, 0);
        }
    }
    int inner_count = var_count - first_inner;
    int statements = (int)below(4);
    for (int i = 0; i < statements && inner_count > 0; i += 1)
    {
        const Var* v = &vars[first_inner + (int)below((unsigned)inner_count)];
        unsigned roll = below(100);
        if (roll < 40)
        {
            line("%s = %s;", v->name, gen_value(v->kind, 2));
        }
        else if (roll < 60)
        {
            line("if %s { %s = %s; } else { %s = %s; }", gen_cond(1), v->name, gen_value(v->kind, 1), v->name,
                 gen_value(v->kind, 1));
        }
        else if (roll < 75)
        {
            const char* counter = fresh_name();
            if (counter != NULL)
            {
                line("int %s = 0;", counter);
                Var* c = declare(counter, K_INT, F_COUNTER);
                line("do { %s = %s; %s += 1; } while (%s < %u);", v->name, gen_value(v->kind, 1), c->name, c->name,
                     1 + below(4));
            }
        }
        else if (roll < 85 && has_callee() && st.fn->kind != FN_THROWER && st.fn->kind != FN_VARIADIC)
        {
            const Fn* callee = choose_callee();
            char* call = call_text(callee);
            if (callee->ret == K_VOID)
            {
                line("%s;", call);
            }
            else
            {
                line("%s = %s;", v->name, from_u(v->kind, call_value(callee, call)));
            }
        }
        else
        {
            line("mix(%s);", gen_u(2));
        }
    }
    char* value = gen_u(2);
    close_level();
    st.in_stmt_expr -= 1;
    out = saved;
    indent = saved_indent;
    // The inner text on one line: newlines inside a statement expression read fine, but one line keeps it short.
    for (size_t i = 0; i < inner.length; i += 1)
    {
        if (inner.data[i] == '\n')
        {
            inner.data[i] = ' ';
        }
    }
    char* expression = text("({ %s(unsigned long)%s; })", inner.data != NULL ? inner.data : "", value);
    free(inner.data);
    st.pure = 1;
    if (chance(50))
    {
        line("%s = %s;", lvalue, from_u(kind, text("(%s + %s)", gen_u(1), expression)));
    }
    else
    {
        line("%s = %s;", lvalue, from_u(kind, expression));
    }
    st.pure = 0;
}

static void gen_asm(void)
{
    if (chance(70))
    {
        line("__asm__ __volatile__(\"\" ::: \"memory\");");
    }
    else
    {
        line("__asm__ volatile(\"\" ::: \"rbx\", \"r12\");");
    }
}

static void gen_jump_out(void)
{
    if (st.exit_depth > 0 && chance(50))
    {
        line("if %s", gen_cond(1));
        line("{");
        line("    goto %s;", st.exit_labels[st.exit_depth - 1 - (int)below((unsigned)st.exit_depth)]);
        line("}");
    }
    else if (st.loop_depth > 0 && st.loop_kinds[st.loop_depth - 1] == 1 && st.switch_depth == 0 && chance(40))
    {
        line("if %s", gen_cond(1));
        line("{");
        line("    continue;");
        line("}");
    }
    else if (st.loop_depth > 0 || st.switch_depth > 0)
    {
        line("if %s", gen_cond(1));
        line("{");
        line("    break;");
        line("}");
    }
    else
    {
        gen_mix();
    }
}

static void gen_statement(void)
{
    st.budget -= 1;
    unsigned roll = below(100);
    int compound = st.nest < (st.big ? 2 : 4) && st.budget > 0;
    st.nest += 1;
    if (roll < 20)
    {
        gen_declaration();
    }
    else if (roll < 42)
    {
        gen_assignment();
    }
    else if (roll < 54)
    {
        if (st.big)
        {
            gen_assignment();
        }
        else
        {
            gen_call();
        }
    }
    else if (roll < 60)
    {
        gen_mix();
    }
    else if (roll < 66 && compound)
    {
        gen_if();
    }
    else if (roll < 73 && compound)
    {
        gen_loop();
    }
    else if (roll < 76 && compound)
    {
        gen_switch();
    }
    else if (roll < 78 && compound)
    {
        gen_goto_forward();
    }
    else if (roll < 80 && compound)
    {
        gen_goto_into_block();
    }
    else if (roll < 81 && compound)
    {
        gen_goto_back();
    }
    else if (roll < 85 && compound)
    {
        body_block(1 + (int)below(4));
    }
    else if (roll < 89)
    {
        gen_stmt_expr();
    }
    else if (roll < 93 && st.nest > 1)
    {
        gen_return();
    }
    else if (roll < 96)
    {
        gen_jump_out();
    }
    else if (roll < 97 && !st.big && st.fn->kind != FN_SETJMP && st.census_hostile && chance(60))
    {
        gen_asm();
    }
    else
    {
        gen_assignment();
    }
    st.nest -= 1;
}

static void gen_block(int statements)
{
    for (int i = 0; i < statements; i += 1)
    {
        gen_statement();
    }
}

// ---------------------------------------------------------------- signatures

static Kind random_param_kind(void)
{
    static const Kind kinds[] = { K_INT,   K_INT,   K_INT,   K_UINT,   K_UINT,  K_LONG,  K_LONG,  K_LONG,
                                  K_LONG,  K_ULONG, K_SHORT, K_UCHAR,  K_BOOL,  K_DOUBLE, K_PLONG, K_PLONG,
                                  K_PINT,  K_PUINT, K_PSTRUCT, K_STRUCT, K_LLONG, K_CHAR };
    return kinds[below(sizeof(kinds) / sizeof(kinds[0]))];
}

static void name_params(Fn* fn, int first)
{
    for (int p = first; p < fn->param_count; p += 1)
    {
        const char* name = NULL;
        while (name == NULL)
        {
            const char* candidate = pool[below(POOL_COUNT)];
            int used = 0;
            for (int q = 0; q < p; q += 1)
            {
                if (strcmp(fn->param_names[q], candidate) == 0)
                {
                    used = 1;
                }
            }
            if (!used)
            {
                name = candidate;
            }
        }
        snprintf(fn->param_names[p], sizeof(fn->param_names[0]), "%s", name);
    }
}

static Kind random_return(void)
{
    static const Kind kinds[] = { K_LONG, K_LONG, K_LONG, K_INT,   K_INT,   K_UINT,
                                  K_ULONG, K_VOID, K_VOID, K_SHORT, K_DOUBLE, K_LLONG };
    return kinds[below(sizeof(kinds) / sizeof(kinds[0]))];
}

static void plan_program(void)
{
    int dag = 6 + (int)below(9);
    fn_count = 0;
    int setjmps = 0;
    for (int i = 0; i < dag; i += 1)
    {
        Fn* fn = &fns[fn_count];
        memset(fn, 0, sizeof(*fn));
        fn->rank = i;
        unsigned roll = below(100);
        if (roll < 14)
        {
            fn->kind = FN_REC;
        }
        else if (roll < 22)
        {
            fn->kind = FN_CALLBACK;
        }
        else if (roll < 30)
        {
            fn->kind = FN_WRAP;
        }
        else if (roll < 40 && setjmps < 2)
        {
            fn->kind = FN_SETJMP;
            setjmps += 1;
        }
        else
        {
            fn->kind = FN_PLAIN;
        }
        snprintf(fn->name, sizeof(fn->name), "%s%d",
                 fn->kind == FN_CALLBACK ? "cb" : (fn->kind == FN_WRAP ? "w" : (fn->kind == FN_SETJMP ? "sj" : "f")),
                 i);
        if (fn->kind == FN_CALLBACK)
        {
            static const Kind kinds[] = { K_INT, K_UINT, K_LONG, K_PLONG, K_INT, K_UINT, K_LONG, K_INT };
            fn->ret = K_LONG;
            fn->param_count = 8;
            for (int p = 0; p < 8; p += 1)
            {
                fn->params[p] = kinds[p];
                fn->param_flags[p] = (kinds[p] == K_INT || kinds[p] == K_LONG) ? F_FULL : 0;
            }
            name_params(fn, 0);
        }
        else if (fn->kind == FN_WRAP)
        {
            fn->ret = K_LONG;
            fn->param_count = 1;
            fn->params[0] = K_LONG;
            name_params(fn, 0);
        }
        else
        {
            fn->ret = random_return();
            if (fn->kind == FN_SETJMP && fn->ret == K_VOID)
            {
                fn->ret = K_LONG;
            }
            int first = 0;
            fn->param_count = (int)below(4) == 0 ? (int)below(4) : 4 + (int)below(9);
            if (fn->kind == FN_REC)
            {
                fn->params[0] = K_INT;
                fn->param_flags[0] = F_COUNTER;
                snprintf(fn->param_names[0], sizeof(fn->param_names[0]), "dep");
                first = 1;
                if (fn->param_count < 1)
                {
                    fn->param_count = 1;
                }
            }
            for (int p = first; p < fn->param_count; p += 1)
            {
                fn->params[p] = random_param_kind();
                fn->param_flags[p] = 0;
            }
            name_params(fn, first);
        }
        fn_count += 1;
    }
    // Leaves: variadic functions, and each setjmp function's thrower.
    int variadics = (int)below(3);
    for (int i = 0; i < variadics; i += 1)
    {
        Fn* fn = &fns[fn_count];
        memset(fn, 0, sizeof(*fn));
        fn->kind = FN_VARIADIC;
        fn->rank = 1000;
        fn->ret = K_LONG;
        snprintf(fn->name, sizeof(fn->name), "va%d", i);
        fn->param_count = 1 + 1 + (int)below(7);
        fn->params[0] = K_INT;
        fn->param_flags[0] = F_COUNTER;
        static const Kind named[] = { K_INT, K_LONG, K_UINT, K_DOUBLE, K_PLONG, K_LONG };
        for (int p = 1; p < fn->param_count; p += 1)
        {
            fn->params[p] = named[below(6)];
        }
        name_params(fn, 0);
        fn->pattern_length = 1 + (int)below(5);
        for (int c = 0; c < fn->pattern_length; c += 1)
        {
            fn->pattern[c] = "liudp"[below(5)];
        }
        fn_count += 1;
    }
    int dag_end = dag;
    for (int i = 0; i < dag_end; i += 1)
    {
        if (fns[i].kind == FN_SETJMP)
        {
            Fn* fn = &fns[fn_count];
            memset(fn, 0, sizeof(*fn));
            fn->kind = FN_THROWER;
            fn->rank = 1000;
            fn->ret = K_LONG;
            snprintf(fn->name, sizeof(fn->name), "throw%d", i);
            fn->param_count = 2 + (int)below(7);
            fn->params[0] = K_LONG;
            fn->params[1] = K_INT;
            fn->param_flags[1] = F_COUNTER;
            snprintf(fn->param_names[1], sizeof(fn->param_names[1]), "dep");
            name_params(fn, 2);
            snprintf(fn->param_names[0], sizeof(fn->param_names[0]), "%s", "seed");
            for (int p = 2; p < fn->param_count; p += 1)
            {
                static const Kind kinds[] = { K_INT, K_LONG, K_UINT, K_LONG, K_ULONG };
                fn->params[p] = kinds[below(5)];
            }
            fn->partner = i;
            fn->jump_style = (int)below(3);
            fns[i].partner = fn_count;
            fns[i].jump_style = fn->jump_style;
            fn_count += 1;
        }
    }
    if (below(150) == 0)
    {
        Fn* fn = &fns[fn_count];
        memset(fn, 0, sizeof(*fn));
        fn->kind = FN_BIG;
        fn->rank = 999;
        fn->ret = K_LONG;
        snprintf(fn->name, sizeof(fn->name), "big");
        fn->param_count = 3;
        fn->params[0] = K_LONG;
        fn->params[1] = K_INT;
        fn->params[2] = K_UINT;
        name_params(fn, 0);
        fn_count += 1;
    }
}

// Linkage, and which parameters are declared register, once per function.
static void plan_storage(Fn* fn)
{
    fn->is_static = !(fn->kind == FN_CALLBACK || fn->kind == FN_WRAP || chance(20));
    fn->register_mask = 0;
    for (int p = 0; p < fn->param_count; p += 1)
    {
        if (fn->kind != FN_VARIADIC && fn->kind != FN_CALLBACK && kind_is_integer(fn->params[p]) &&
            !(fn->param_flags[p] & F_COUNTER) && chance(6))
        {
            fn->register_mask |= 1u << p;
        }
    }
}

static char* signature(const Fn* fn)
{
    char* params = text("");
    for (int p = 0; p < fn->param_count; p += 1)
    {
        const char* storage = (fn->register_mask >> p) & 1u ? "register " : "";
        params = text("%s%s%s%s", params, p == 0 ? "" : ", ", storage, declarator(fn->params[p], fn->param_names[p]));
    }
    if (fn->kind == FN_VARIADIC)
    {
        params = text("%s, ...", params);
    }
    if (fn->param_count == 0)
    {
        params = text("void");
    }
    const char* linkage = fn->is_static ? "static " : "";
    return text("%s%s %s(%s)", linkage, plain(fn->ret), fn->name, params);
}

static void declare_params(const Fn* fn)
{
    for (int p = 0; p < fn->param_count; p += 1)
    {
        unsigned flags = F_PARAM | fn->param_flags[p];
        // A parameter whose address may be taken: C allows it, and the census must mark it.
        if (((fn->register_mask >> p) & 1u) != 0)
        {
            flags |= F_REGISTER;
        }
        else if ((fn->params[p] == K_INT || fn->params[p] == K_LONG || fn->params[p] == K_UINT) &&
                 !(flags & F_COUNTER) && chance(20) && !(flags & F_FULL))
        {
            // (Not one that may hold any value: a read through its address assumes the usual bound.)
            flags |= F_ADDR;
        }
        if (fn->params[p] == K_STRUCT)
        {
            flags |= F_ADDR;
        }
        declare(fn->param_names[p], fn->params[p], flags);
    }
}

static void fuel_check(const Fn* fn)
{
    line("if (fuel <= 0)");
    line("{");
    if (fn->ret == K_VOID)
    {
        line("    return;");
    }
    else
    {
        line("    return 0;");
    }
    line("}");
    line("fuel -= 1;");
}

static void final_return(const Fn* fn)
{
    gen_mix();
    if (fn->ret != K_VOID)
    {
        line("return %s;", gen_value(fn->ret, 3));
    }
}

static void write_function(Fn* fn, const char* header)
{
    memset(&st, 0, sizeof(st));
    st.fn = fn;
    st.budget = 12 + (int)below(40);
    st.census_hostile = chance(15);
    line("%s", header);
    line("{");
    indent = 1;
    // The parameters and the body's outermost block are one scope.
    open_level();
    declare_params(fn);
    if (fn->kind != FN_VARIADIC && fn->kind != FN_THROWER)
    {
        fuel_check(fn);
    }
    int declarations = 2 + (int)below(7);
    if (fn->kind == FN_VARIADIC)
    {
        line("va_list ap;");
    }
    for (int i = 0; i < declarations; i += 1)
    {
        gen_declaration();
    }
    if (fn->kind == FN_VARIADIC)
    {
        const char* acc = fresh_name();
        if (acc == NULL)
        {
            acc = "tmp";
        }
        hidden = acc;
        char* acc_init = gen_value(K_LONG, 2);
        hidden = NULL;
        line("long %s = %s;", acc, acc_init);
        Var* accumulator = declare(acc, K_LONG, 0);
        gen_block(1 + (int)below(4));
        line("va_start(ap, %s);", fn->param_names[fn->param_count - 1]);
        const char* counter = fresh_name();
        if (counter == NULL)
        {
            counter = "cnt";
        }
        line("for (int %s = 0; %s < %s; %s++)", counter, counter, fn->param_names[0], counter);
        line("{");
        indent += 1;
        open_level();
        Var* c = declare(counter, K_INT, F_COUNTER);
        accumulator->flags |= F_COUNTER;
        line("switch (%s %% %d)", c->name, fn->pattern_length);
        line("{");
        for (int k = 0; k < fn->pattern_length; k += 1)
        {
            line("case %d:", k);
            switch (fn->pattern[k])
            {
            case 'l':
                line("    %s = (%s + va_arg(ap, long) %% 1000003L) %% 1099511627689L;", acc, acc);
                break;
            case 'i':
                line("    %s = (%s + (long)va_arg(ap, int)) %% 1099511627689L;", acc, acc);
                break;
            case 'u':
                line("    %s = (%s ^ (long)va_arg(ap, unsigned)) %% 1099511627689L;", acc, acc);
                break;
            case 'd':
                line("    %s = (%s + (long)va_arg(ap, double)) %% 1099511627689L;", acc, acc);
                break;
            default:
                line("    {");
                line("        long *pp = va_arg(ap, long *);");
                line("        *pp = *pp / 2 + 3;");
                line("        %s = (%s + *pp) %% 1099511627689L;", acc, acc);
                line("    }");
                break;
            }
            line("    break;");
        }
        line("}");
        gen_block(1 + (int)below(3));
        close_level();
        indent -= 1;
        line("}");
        line("va_end(ap);");
        accumulator->flags &= ~F_COUNTER;
        gen_block(1 + (int)below(4));
        line("mix((unsigned long)%s);", acc);
        final_return(fn);
    }
    else if (fn->kind == FN_THROWER)
    {
        static const char* const jumps[] = { "longjmp", "_longjmp", "siglongjmp" };
        gen_block(st.budget / 2);
        line("if (dep > 0)");
        line("{");
        indent += 1;
        char* call = call_text(fn);
        assign_call(call_value(fn, call), call, fn->ret);
        indent -= 1;
        line("}");
        line("else if %s", gen_cond(1));
        line("{");
        indent += 1;
        gen_mix();
        line("%s(jb_%s, (int)(%s %% 5UL) + 1);", jumps[fn->jump_style], fns[fn->partner].name, gen_u(2));
        indent -= 1;
        line("}");
        gen_block(1 + (int)below(3));
        final_return(fn);
    }
    else if (fn->kind == FN_SETJMP)
    {
        const Fn* thrower = &fns[fn->partner];
        const char* volatile_name = fresh_name();
        if (volatile_name == NULL)
        {
            volatile_name = "tmp";
        }
        hidden = volatile_name;
        char* volatile_init = gen_value(K_LONG, 2);
        hidden = NULL;
        line("volatile long %s = %s;", volatile_name, volatile_init);
        Var* vv = declare(volatile_name, K_LONG, F_VOLATILE);
        gen_block(st.budget / 2);
        st.after_setjmp = 1;
        st.freeze_serial = var_serial;
        static const char* const setjmps[] = { "setjmp(jb_%s)", "_setjmp(jb_%s)", "sigsetjmp(jb_%s, %d)" };
        char* jump = text(setjmps[fn->jump_style], fn->name, (int)below(2));
        unsigned form = below(4);
        if (form == 0)
        {
            line("if (%s == 0)", jump);
        }
        else if (form == 1)
        {
            line("if (!%s)", jump);
        }
        else
        {
            line("switch (%s)", jump);
            line("{");
            line("case 0:");
        }
        line("{");
        indent += 1;
        body_block(1 + (int)below(3));
        char* call = call_text(thrower);
        st.pure = 1;
        line("%s = %s;", vv->name, from_u(K_LONG, text("(%s + (unsigned long)%s)", gen_u(1), call)));
        st.pure = 0;
        body_block(1 + (int)below(3));
        indent -= 1;
        line("}");
        if (form >= 2)
        {
            line("break;");
            line("default:");
        }
        else
        {
            line("else");
        }
        line("{");
        indent += 1;
        line("%s = %s + 1000L;", vv->name, vv->name);
        body_block(1 + (int)below(3));
        indent -= 1;
        line("}");
        if (form >= 2)
        {
            line("break;");
            line("}");
        }
        gen_block(1 + (int)below(4));
        line("mix((unsigned long)%s);", vv->name);
        final_return(fn);
    }
    else if (fn->kind == FN_BIG)
    {
        st.big = 1;
        // The census's limit on a body's tokens: 32,768 until the homes branch's 929709e8, 262,144 after.
        size_t target = chance(50) ? 30000 + below(7000) : 250000 + below(25000);
        size_t counted = 0;
        size_t start = out->length;
        size_t mark = start;
        while (counted < target)
        {
            st.budget = 1000000;
            gen_statement();
            counted += count_tokens(out->data + mark, out->length - mark);
            mark = out->length;
        }
        final_return(fn);
    }
    else
    {
        gen_block(st.budget);
        final_return(fn);
    }
    close_level();
    indent = 0;
    line("}");
    line("");
}

// ---------------------------------------------------------------- the unit

static int trace;

static void write_prelude(void)
{
    line("// Generated by gen.c (buster-performance tape-homes-fuzz-3820) from seed %lu.", 0UL);
    line("#include <setjmp.h>");
    line("#include <stdarg.h>");
    line("#include <stdio.h>");
    line("");
    line("#define REF(v) (&(v))");
    line("typedef int I_t;");
    line("typedef unsigned U_t;");
    line("typedef long L_t;");
    line("typedef unsigned long UL_t;");
    line("typedef short S_t;");
    line("typedef unsigned char UC_t;");
    line("typedef _Bool B_t;");
    line("typedef double D_t;");
    line("typedef long *LP_t;");
    line("struct S");
    line("{");
    line("    long x;");
    line("    int y;");
    line("    unsigned z;");
    line("    long *p;");
    line("    double d;");
    line("    long a;");
    line("};");
    line("typedef struct S SS_t;");
    line("enum E");
    line("{");
    line("    E0,");
    line("    E1 = 5,");
    line("    E2 = -3,");
    line("};");
    line("typedef long Callback8(int, unsigned, long, long *, int, unsigned, long, int);");
    line("long lib_drive(Callback8 *callback, long seed, int count);");
    line("unsigned long lib_guard(long (*f)(long), long a, long *out);");
    line("long lib_rsp_mod16(void);");
    line("void lib_set_long(long *p, long v);");
    line("void lib_set_int(int *p, int v);");
    line("void lib_set_uint(unsigned *p, unsigned v);");
    line("long *lib_pin_long(long *p);");
    line("int *lib_pin_int(int *p);");
    line("unsigned *lib_pin_uint(unsigned *p);");
    line("");
    line("static unsigned long ck;");
    line("static long fuel;");
    line("long GL[64];");
    line("int GI[64];");
    line("unsigned GU[64];");
    line("long g0;");
    line("long g1;");
    line("int g2;");
    line("int g3;");
    line("unsigned g4;");
    line("unsigned long g5;");
    line("struct S gs;");
    line("");
    line("static void mix(unsigned long v)");
    line("{");
    line("    ck = (ck ^ v) * 1099511628211UL + 0x9E3779B97F4A7C15UL;");
    line("}");
    if (trace)
    {
        // Triage: every mix prints its line, its value and a hash of the globals, so two builds' traces show the first
        // statement they part at.
        line("static void mix_at(unsigned long v, int at)");
        line("{");
        line("    unsigned long h = (unsigned long)g0 ^ ((unsigned long)g1 << 7) ^ ((unsigned long)g2 << 14) ^ ((unsigned long)g3 << 21) ^ ((unsigned long)g4 << 28) ^ (g5 << 35);");
        line("    h = h * 31UL + (unsigned long)gs.x + (unsigned long)gs.y * 3UL + (unsigned long)gs.z * 5UL + (unsigned long)gs.a * 7UL + (unsigned long)(long)gs.d;");
        line("    for (int i = 0; i < 64; i += 1)");
        line("    {");
        line("        h = h * 31UL + (unsigned long)GL[i] + (unsigned long)GI[i] * 7UL + (unsigned long)GU[i] * 13UL;");
        line("    }");
        line("    printf(\"%%d %%lx %%lx\\n\", at, v, h);");
        line("    mix(v);");
        line("}");
        line("#define mix(v) mix_at((v), __LINE__)");
    }
    line("");
}

static void declare_globals(void)
{
    level = 0;
    level_start[0] = 0;
    var_count = 0;
    declare("g0", K_LONG, F_GLOBAL | F_ADDR);
    declare("g1", K_LONG, F_GLOBAL);
    declare("g2", K_INT, F_GLOBAL | F_ADDR);
    declare("g3", K_INT, F_GLOBAL);
    declare("g4", K_UINT, F_GLOBAL | F_ADDR);
    declare("g5", K_ULONG, F_GLOBAL);
    declare("gs", K_STRUCT, F_GLOBAL | F_ADDR);
}

static void write_main(void)
{
    line("int main(void)");
    line("{");
    indent = 1;
    line("for (int i = 0; i < 64; i += 1)");
    line("{");
    line("    GL[i] = (long)i * 1234567L - 40000000L;");
    line("    GI[i] = i * 37 - 1000;");
    line("    GU[i] = (unsigned)i * 2654435761u;");
    line("}");
    line("g0 = %ldL;", (long)below(2000000) - 1000000);
    line("g1 = %ldL;", (long)below(2000000) - 1000000);
    line("g2 = %d;", (int)below(20000) - 10000);
    line("g3 = %d;", (int)below(20000) - 10000);
    line("g4 = %uu;", (unsigned)next_random());
    line("g5 = %luUL;", (unsigned long)next_random());
    line("gs.x = 5;");
    line("gs.y = -6;");
    line("gs.z = 7u;");
    line("gs.p = &g0;");
    line("gs.d = 0.5;");
    line("gs.a = 9;");
    memset(&st, 0, sizeof(st));
    Fn main_fn;
    memset(&main_fn, 0, sizeof(main_fn));
    main_fn.kind = FN_PLAIN;
    main_fn.rank = -1;
    st.fn = &main_fn;
    for (int f = 0; f < fn_count; f += 1)
    {
        const Fn* fn = &fns[f];
        if (fn->kind == FN_THROWER)
        {
            continue;
        }
        line("fuel = 3000;");
        if (fn->kind == FN_CALLBACK)
        {
            line("mix((unsigned long)lib_drive(%s, %ldL, %u));", fn->name, (long)below(100000), 1 + below(4));
        }
        else if (fn->kind == FN_WRAP)
        {
            line("{");
            line("    long result = 0;");
            line("    mix(lib_guard(%s, %ldL, &result));", fn->name, (long)below(100000));
            line("    mix((unsigned long)result);");
            line("}");
        }
        else
        {
            char* args = text("");
            if (fn->kind == FN_VARIADIC)
            {
                int count = (int)below(8);
                args = text("%d", count);
                for (int p = 1; p < fn->param_count; p += 1)
                {
                    Kind k = fn->params[p];
                    args = text("%s, %s", args,
                                k == K_PLONG ? "&g0" : (k == K_DOUBLE ? "1.5" : text("%d", (int)below(1000))));
                }
                for (int i = 0; i < count; i += 1)
                {
                    char kind = fn->pattern[i % fn->pattern_length];
                    args = text("%s, %s", args,
                                kind == 'l' ? "7L"
                                            : (kind == 'i' ? "-3" : (kind == 'u' ? "9u" : (kind == 'd' ? "2.5" : "&g1"))));
                }
            }
            else
            {
                for (int p = 0; p < fn->param_count; p += 1)
                {
                    Kind k = fn->params[p];
                    char* value;
                    if (fn->param_flags[p] & F_COUNTER)
                    {
                        value = text("%u", 2 + below(3));
                    }
                    else if (k == K_PLONG)
                    {
                        value = text("&GL[%u]", below(64));
                    }
                    else if (k == K_PINT)
                    {
                        value = text("&g2");
                    }
                    else if (k == K_PUINT)
                    {
                        value = text("&GU[%u]", below(64));
                    }
                    else if (k == K_PSTRUCT)
                    {
                        value = text("&gs");
                    }
                    else if (k == K_STRUCT)
                    {
                        value = text("gs");
                    }
                    else if (k == K_DOUBLE)
                    {
                        value = text("%u.25", below(100));
                    }
                    else if (kind_is_signed(k))
                    {
                        value = text("(%s)(%d)", plain(k), (int)below(200) - 100);
                    }
                    else
                    {
                        value = text("(%s)%uu", plain(k), below(100000));
                    }
                    args = text("%s%s%s", args, p == 0 ? "" : ", ", value);
                }
            }
            if (fn->ret == K_VOID)
            {
                line("%s(%s);", fn->name, args);
            }
            else if (fn->ret == K_DOUBLE)
            {
                line("mix((unsigned long)(long)%s(%s));", fn->name, args);
            }
            else
            {
                line("mix((unsigned long)%s(%s));", fn->name, args);
            }
        }
        line("printf(\"%s %%016lx\\n\", ck);", fn->name);
    }
    line("printf(\"end %%016lx %%ld %%ld %%d\\n\", ck, g0, g1, g2);");
    line("return 0;");
    indent = 0;
    line("}");
}

int main(int argc, char** argv)
{
    int usage = argc < 2;
    for (int i = 2; i < argc; i += 1)
    {
        if (strcmp(argv[i], "--trace") == 0)
        {
            trace = 1;
        }
        else if (strcmp(argv[i], "--pin-offsets") == 0)
        {
            pin_offsets = 1;
        }
        else
        {
            usage = 1;
        }
    }
    if (usage)
    {
        fprintf(stderr, "usage: gen SEED [--trace] [--pin-offsets] > program.c\n");
        return 2;
    }
    unsigned long seed = strtoul(argv[1], NULL, 10);
    random_state = seed * 0x2545F4914F6CDD1DULL + 0x1234567ULL;
    Buffer program = { NULL, 0, 0 };
    out = &program;
    write_prelude();
    plan_program();
    declare_globals();
    for (int f = 0; f < fn_count; f += 1)
    {
        plan_storage(&fns[f]);
    }
    for (int f = 0; f < fn_count; f += 1)
    {
        line("%s;", signature(&fns[f]));
    }
    for (int f = 0; f < fn_count; f += 1)
    {
        if (fns[f].kind == FN_SETJMP)
        {
            static const char* const buffers[] = { "jmp_buf", "jmp_buf", "sigjmp_buf" };
            line("static %s jb_%s;", buffers[fns[f].jump_style], fns[f].name);
        }
    }
    line("");
    for (int f = 0; f < fn_count; f += 1)
    {
        char* header = signature(&fns[f]);
        write_function(&fns[f], header);
    }
    write_main();
    // The seed in the first line.
    char first[128];
    snprintf(first, sizeof(first), "// Generated by gen.c (buster-performance tape-homes-fuzz-3820) from seed %lu.", seed);
    char* newline = strchr(program.data, '\n');
    fputs(first, stdout);
    fputs(newline, stdout);
    return 0;
}
