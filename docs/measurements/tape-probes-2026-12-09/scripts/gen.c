// Scaling probes of the tape path: gen KIND N writes a C unit in which one construct is repeated N times.
// Each unit compiles with `-c -w`; the runner reads cost an item at N and 4N.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define P(...) printf(__VA_ARGS__)

typedef void Generator(long n);

static void repeat(const char* text, long count)
{
    for (long i = 0; i < count; i += 1)
    {
        fputs(text, stdout);
    }
}

// ---- baselines
static void g_bigfunc(long n)
{
    P("int f(int x)\n{\n");
    for (long i = 0; i < n; i += 1) P("    x += %ld;\n", i % 1000);
    P("    return x;\n}\n");
}

static void g_funcs(long n)
{
    for (long i = 0; i < n; i += 1) P("int f%ld(int a, int b)\n{\n    return a * %ld + b;\n}\n", i, i % 1000);
}

// ---- lexical
static void g_banner(long n)
{
    for (long i = 0; i < n; i += 1)
    {
        fputs("/", stdout);
        repeat("*", 77);
        fputs("/\n", stdout);
    }
    P("int x;\n");
}

static void g_boxcomment(long n)
{
    // The usual boxed header: a line of stars, lines that begin " * ", a line of stars.
    for (long i = 0; i < n; i += 4)
    {
        fputs("/", stdout);
        repeat("*", 77);
        fputs("\n * The quick brown fox jumps over the lazy dog, twice a day.\n * And then again.\n ", stdout);
        repeat("*", 76);
        fputs("/\n", stdout);
    }
    P("int x;\n");
}

static void g_doccomment(long n)
{
    for (long i = 0; i < n; i += 4)
    {
        fputs("/*\n** The quick brown fox jumps over the lazy dog, twice a day.\n** And then again.\n*/\n", stdout);
    }
    P("int x;\n");
}

static void g_linecomment(long n)
{
    for (long i = 0; i < n; i += 1) fputs("// The quick brown fox jumps over the lazy dog, twice a day.\n", stdout);
    P("int x;\n");
}

static void g_slashcomment(long n)
{
    for (long i = 0; i < n; i += 1)
    {
        repeat("/", 78);
        fputs("\n", stdout);
    }
    P("int x;\n");
}

static void g_trailcomment(long n)
{
    P("int f(int x)\n{\n");
    for (long i = 0; i < n; i += 1) P("    x += %ld; /* add %ld */\n", i % 1000, i);
    P("    return x;\n}\n");
}

static void g_trailline(long n)
{
    P("int f(int x)\n{\n");
    for (long i = 0; i < n; i += 1) P("    x += %ld; // add %ld\n", i % 1000, i);
    P("    return x;\n}\n");
}

static void g_blanklines(long n)
{
    for (long i = 0; i < n; i += 1) fputs("\n", stdout);
    P("int x;\n");
}

static void g_spaces(long n)
{
    for (long i = 0; i < n; i += 1)
    {
        repeat(" ", 79);
        fputs("\n", stdout);
    }
    P("int x;\n");
}

static void g_tabs(long n)
{
    P("int f(int x)\n{\n");
    for (long i = 0; i < n; i += 1) P("\t\t\t\t\t\t\t\tx += %ld;\n", i % 1000);
    P("    return x;\n}\n");
}

static void g_oneline(long n)
{
    P("int f(int x) {");
    for (long i = 0; i < n; i += 1) P(" x += %ld;", i % 1000);
    P(" return x; }\n");
}

static void g_dense(long n)
{
    // No whitespace at all between tokens.
    P("int f(int x){");
    for (long i = 0; i < n; i += 1) P("x+=%ld;", i % 1000);
    P("return x;}\n");
}

static void g_longident(long n)
{
    // 96-byte names that differ at the end.
    for (long i = 0; i < n; i += 1)
    {
        P("int the_quick_brown_fox_jumps_over_the_lazy_dog_and_then_the_lazy_dog_jumps_over_the_fox_%09ld;\n", i);
    }
}

static void g_longident_use(long n)
{
    P("int the_quick_brown_fox_jumps_over_the_lazy_dog_and_then_the_lazy_dog_jumps_over_the_fox_000000001;\n");
    P("int f(int x)\n{\n");
    for (long i = 0; i < n; i += 1)
    {
        P("    x += the_quick_brown_fox_jumps_over_the_lazy_dog_and_then_the_lazy_dog_jumps_over_the_fox_000000001;\n");
    }
    P("    return x;\n}\n");
}

static void g_ident_use(long n)
{
    P("int fox;\n");
    P("int f(int x)\n{\n");
    for (long i = 0; i < n; i += 1) P("    x += fox;\n");
    P("    return x;\n}\n");
}

static void g_ident17_use(long n)
{
    // One byte past the 16-byte tier.
    P("int quick_brown_fox17;\n");
    P("int f(int x)\n{\n");
    for (long i = 0; i < n; i += 1) P("    x += quick_brown_fox17;\n");
    P("    return x;\n}\n");
}

static void g_ident33_use(long n)
{
    P("int the_quick_brown_fox_jumps_over_33;\n");
    P("int f(int x)\n{\n");
    for (long i = 0; i < n; i += 1) P("    x += the_quick_brown_fox_jumps_over_33;\n");
    P("    return x;\n}\n");
}

static void g_longstring(long n)
{
    P("const char* t[] =\n{\n");
    for (long i = 0; i < n; i += 1)
    {
        P("    \"%08ld", i);
        repeat("the quick brown fox ", 10);
        P("\",\n");
    }
    P("};\n");
}

static void g_adjacent(long n)
{
    P("const char t[] =\n");
    for (long i = 0; i < n; i += 1) P("    \"%08ld\"\n", i);
    P(";\n");
}

static void g_adjacent_many(long n)
{
    // Many strings of 16 pieces each.
    P("const char* t[] =\n{\n");
    for (long i = 0; i < n; i += 16)
    {
        for (long j = 0; j < 16; j += 1) P("    \"%08ld\"\n", i + j);
        P("    ,\n");
    }
    P("};\n");
}

static void g_bigstring(long n)
{
    P("const char t[] = \"");
    for (long i = 0; i < n; i += 1) P("%07ld ", i);
    P("\";\n");
}

static void g_samestring(long n)
{
    P("int g(const char*);\nint f(int x)\n{\n");
    for (long i = 0; i < n; i += 1) P("    x += g(\"the same string\");\n");
    P("    return x;\n}\n");
}

static void g_widestring(long n)
{
    P("const int* t[] =\n{\n");
    for (long i = 0; i < n; i += 1) P("    L\"wide %08ld\",\n", i);
    P("};\n");
}

static void g_percent(long n)
{
    P("int printf(const char*, ...);\nint f(int x)\n{\n");
    for (long i = 0; i < n; i += 1) P("    printf(\"%%d %%s %%ld\", x, \"s\", %ldL);\n", i);
    P("    return x;\n}\n");
}

// ---- preprocessor
static void g_objchain(long n)
{
    // One use of a chain N deep.
    P("#define A0 1\n");
    for (long i = 1; i <= n; i += 1) P("#define A%ld A%ld\n", i, i - 1);
    P("int x = A%ld;\n", n);
}

static void g_objchain_use(long n)
{
    P("#define A0 1\n");
    for (long i = 1; i <= 16; i += 1) P("#define A%ld A%ld\n", i, i - 1);
    P("int f(int x)\n{\n");
    for (long i = 0; i < n; i += 1) P("    x += A16;\n");
    P("    return x;\n}\n");
}

static void g_obj_use(long n)
{
    P("#define A 7\n");
    P("int f(int x)\n{\n");
    for (long i = 0; i < n; i += 1) P("    x += A;\n");
    P("    return x;\n}\n");
}

static void g_obj_expr_use(long n)
{
    P("#define A (1 << 3)\n#define B (A | 2)\n");
    P("int f(int x)\n{\n");
    for (long i = 0; i < n; i += 1) P("    x += B;\n");
    P("    return x;\n}\n");
}

static void g_defines(long n)
{
    for (long i = 0; i < n; i += 1) P("#define MACRO_NAME_%ld %ld\n", i, i);
    P("int x;\n");
}

static void g_defines_fn(long n)
{
    for (long i = 0; i < n; i += 1) P("#define MACRO_NAME_%ld(a, b) ((a) + (b) * %ld)\n", i, i);
    P("int x;\n");
}

static void g_defundef(long n)
{
    P("int f(int x)\n{\n");
    for (long i = 0; i < n; i += 1) P("#define X %ld\n    x += X;\n#undef X\n", i % 1000);
    P("    return x;\n}\n");
}

static void g_redefine_same(long n)
{
    // The same definition again, as headers without guards give.
    for (long i = 0; i < n; i += 1) P("#define X 1\n");
    P("int x = X;\n");
}

static void g_define_between(long n)
{
    // A macro defined once and used in every function, with an unrelated #define before each function.
    P("#define ADD(a, b) ((a) + (b))\n#define K 3\n");
    for (long i = 0; i < n; i += 1)
    {
        P("#define LOCAL_%ld %ld\nint f%ld(int a)\n{\n    return ADD(a, K) + ADD(K, a);\n}\n", i, i % 1000, i);
    }
}

static void g_nodefine_between(long n)
{
    P("#define ADD(a, b) ((a) + (b))\n#define K 3\n");
    for (long i = 0; i < n; i += 1)
    {
        P("int f%ld(int a)\n{\n    return ADD(a, K) + ADD(K, a);\n}\n", i);
    }
}

static void g_ifdef(long n)
{
    P("#define YES 1\n");
    for (long i = 0; i < n; i += 1) P("#ifdef YES\nint a%ld;\n#endif\n", i);
}

static void g_ifndef_skip(long n)
{
    P("#define YES 1\n");
    for (long i = 0; i < n; i += 1) P("#ifndef YES\nint a%ld;\n#endif\n", i);
    P("int x;\n");
}

static void g_if_expr(long n)
{
    P("#define VERSION 7\n");
    for (long i = 0; i < n; i += 1) P("#if VERSION >= 5 && defined(VERSION) && !defined(NOPE)\nint a%ld;\n#endif\n", i);
}

static void g_if_long(long n)
{
    // One #if of N terms.
    P("#if 0");
    for (long i = 0; i < n; i += 1) P(" || defined(NAME_%ld)", i);
    P("\nint y;\n#endif\nint x;\n");
}

static void g_elif(long n)
{
    P("#define V %ld\n#if V == 0\nint a;\n", n);
    for (long i = 1; i <= n; i += 1) P("#elif V == %ld\nint a%ld;\n", i, i);
    P("#endif\n");
}

static void g_ifnest(long n)
{
    for (long i = 0; i < n; i += 1) P("#if 1\n");
    P("int x;\n");
    for (long i = 0; i < n; i += 1) P("#endif\n");
}

static void g_bigarg(long n)
{
    P("#define ID(x) x\nint x = ID(0");
    for (long i = 0; i < n; i += 1) P(" + %ld", i % 10);
    P(");\n");
}

static void g_manyargs(long n)
{
    P("#define COUNT(...) __VA_ARGS__\nint t[] = { COUNT(0");
    for (long i = 0; i < n; i += 1) P(", %ld", i % 10);
    P(") };\n");
}

static void g_fn_use(long n)
{
    P("#define ADD3(a, b, c) ((a) + (b) + (c))\n");
    P("int f(int x)\n{\n");
    for (long i = 0; i < n; i += 1) P("    x = ADD3(x, %ld, 1);\n", i % 1000);
    P("    return x;\n}\n");
}

static void g_fn_nested_def(long n)
{
    // A use expands through 24 function-like macros.
    P("#define F0(x) ((x) + 1)\n");
    for (long i = 1; i <= 24; i += 1) P("#define F%ld(x) F%ld(x)\n", i, i - 1);
    P("int f(int x)\n{\n");
    for (long i = 0; i < n; i += 1) P("    x = F24(x);\n");
    P("    return x;\n}\n");
}

static void g_fn_arg_macro(long n)
{
    // An argument that is itself a macro, used twice in the body.
    P("#define K (3)\n#define TWICE(a) ((a) + (a))\n");
    P("int f(int x)\n{\n");
    for (long i = 0; i < n; i += 1) P("    x += TWICE(K);\n");
    P("    return x;\n}\n");
}

static void g_line_directive(long n)
{
    for (long i = 0; i < n; i += 1) P("#line %ld \"file%ld.c\"\nint a%ld;\n", i + 1, i % 16, i);
}

static void g_line_plain(long n)
{
    for (long i = 0; i < n; i += 1) P("#line %ld\nint a%ld;\n", i * 3 + 1, i);
}

static void g_pragma_pack(long n)
{
    for (long i = 0; i < n; i += 1) P("#pragma pack(push, 1)\nstruct s%ld { char a; int b; };\n#pragma pack(pop)\n", i);
}

static void g_pragma_unknown(long n)
{
    for (long i = 0; i < n; i += 1) P("#pragma mark section %ld\nint a%ld;\n", i, i);
}

static void g_pragma_diag(long n)
{
    for (long i = 0; i < n; i += 1)
    {
        P("#pragma GCC diagnostic push\n#pragma GCC diagnostic ignored \"-Wunused-variable\"\nint a%ld;\n#pragma GCC diagnostic pop\n", i);
    }
}

static void g_skipped(long n)
{
    P("#if 0\n");
    for (long i = 0; i < n; i += 1) P("    x += %ld; /* don't */\n", i);
    P("#endif\nint x;\n");
}

static void g_skipped_nested(long n)
{
    P("#if 0\n");
    for (long i = 0; i < n; i += 1) P("#ifdef A%ld\nint a%ld;\n#else\nint b%ld;\n#endif\n", i, i, i);
    P("#endif\nint x;\n");
}

static void g_has_include(long n)
{
    for (long i = 0; i < n; i += 1) P("#if __has_include(<stddef.h>)\nint a%ld;\n#endif\n", i);
}

static void g_counter(long n)
{
    P("int t[] =\n{\n");
    for (long i = 0; i < n; i += 1) P("    __COUNTER__,\n");
    P("};\n");
}

static void g_file_macro(long n)
{
    P("int g(const char*);\nint f(int x)\n{\n");
    for (long i = 0; i < n; i += 1) P("    x += g(__FILE__);\n");
    P("    return x;\n}\n");
}

static void g_func_name(long n)
{
    P("int g(const char*);\n");
    for (long i = 0; i < n; i += 1) P("int f%ld(void)\n{\n    return g(__func__);\n}\n", i);
}

static void g_paste_use(long n)
{
    P("#define CAT(a, b) a##b\nint value_1;\n");
    P("int f(int x)\n{\n");
    for (long i = 0; i < n; i += 1) P("    x += CAT(value_, 1);\n");
    P("    return x;\n}\n");
}

static void g_assert_like(long n)
{
    P("void fail(const char*, const char*, int);\n#define CHECK(e) ((e) ? (void)0 : fail(#e, __FILE__, __LINE__))\n");
    P("int f(int x)\n{\n");
    for (long i = 0; i < n; i += 1) P("    CHECK(x != %ld);\n", i);
    P("    return x;\n}\n");
}

static void g_va_opt(long n)
{
    P("int g(int, ...);\n#define LOG(level, ...) g(level, __VA_ARGS__)\n");
    P("int f(int x)\n{\n");
    for (long i = 0; i < n; i += 1) P("    LOG(1, x, %ld);\n", i);
    P("    return x;\n}\n");
}

static void g_do_while0(long n)
{
    P("#define SWAP(a, b) do { int t_ = (a); (a) = (b); (b) = t_; } while (0)\n");
    P("int f(int x, int y)\n{\n");
    for (long i = 0; i < n; i += 1) P("    SWAP(x, y);\n");
    P("    return x;\n}\n");
}

// ---- declarations
static void g_protos(long n)
{
    for (long i = 0; i < n; i += 1) P("int function_%ld(int a, const char* b, unsigned long c);\n", i);
}

static void g_protos_unnamed(long n)
{
    for (long i = 0; i < n; i += 1) P("int function_%ld(int, const char*, unsigned long);\n", i);
}

static void g_protos_extern(long n)
{
    for (long i = 0; i < n; i += 1) P("extern int function_%ld (int __a, const char *__b, unsigned long __c);\n", i);
}

static void g_protos_attr(long n)
{
    for (long i = 0; i < n; i += 1)
    {
        P("extern int function_%ld (int __a, const char *__b, unsigned long __c) __attribute__ ((__nothrow__ , __leaf__)) __attribute__ ((__nonnull__ (2)));\n", i);
    }
}

static void g_protos_void(long n)
{
    for (long i = 0; i < n; i += 1) P("void function_%ld(void);\n", i);
}

static void g_protos_8(long n)
{
    for (long i = 0; i < n; i += 1)
    {
        P("long function_%ld(int a, const char* b, unsigned long c, void* d, double e, short f, char** g, unsigned h);\n", i);
    }
}

static void g_protos_typedef(long n)
{
    P("typedef unsigned long size_t;\ntypedef struct file FILE;\ntypedef int error_t;\n");
    for (long i = 0; i < n; i += 1) P("error_t function_%ld(FILE* a, const void* b, size_t c);\n", i);
}

static void g_protos_fnptr(long n)
{
    for (long i = 0; i < n; i += 1) P("int function_%ld(void* base, int (*compare)(const void*, const void*));\n", i);
}

static void g_redeclare(long n)
{
    for (long i = 0; i < n; i += 1) P("int function(int a, const char* b, unsigned long c);\n");
}

static void g_extern_redeclare(long n)
{
    for (long i = 0; i < n; i += 1) P("extern int value;\n");
}

static void g_tentative(long n)
{
    for (long i = 0; i < n; i += 1) P("int value;\n");
}

static void g_externs(long n)
{
    for (long i = 0; i < n; i += 1) P("extern int value_%ld;\n", i);
}

static void g_typedefs(long n)
{
    for (long i = 0; i < n; i += 1) P("typedef int type_%ld;\n", i);
}

static void g_typedef_chain(long n)
{
    P("typedef int type_0;\n");
    for (long i = 1; i <= n; i += 1) P("typedef type_%ld type_%ld;\n", i - 1, i);
    P("type_%ld x;\n", n);
}

static void g_typedef_same(long n)
{
    for (long i = 0; i < n; i += 1) P("typedef unsigned long size_type;\n");
}

static void g_typedef_use(long n)
{
    P("typedef unsigned int u32;\n");
    for (long i = 0; i < n; i += 1) P("u32 value_%ld;\n", i);
}

static void g_structs(long n)
{
    for (long i = 0; i < n; i += 1) P("struct s%ld\n{\n    int a;\n    char* b;\n    long c;\n    short d;\n};\n", i);
}

static void g_structs_typedef(long n)
{
    for (long i = 0; i < n; i += 1) P("typedef struct s%ld\n{\n    int a;\n    char* b;\n    long c;\n    short d;\n} t%ld;\n", i, i);
}

static void g_structs_anon(long n)
{
    for (long i = 0; i < n; i += 1) P("typedef struct\n{\n    int a;\n    char* b;\n    long c;\n    short d;\n} t%ld;\n", i);
}

static void g_struct_forward(long n)
{
    for (long i = 0; i < n; i += 1) P("struct s%ld;\n", i);
}

static void g_struct_nest(long n)
{
    P("struct s0 { int a; };\n");
    for (long i = 1; i <= n; i += 1) P("struct s%ld { struct s%ld inner; int a; };\n", i, i - 1);
    P("struct s%ld x;\n", n);
}

static void g_struct_ptr_members(long n)
{
    // Members that point to earlier records, as a header's types do.
    P("struct s0 { int a; };\n");
    for (long i = 1; i <= n; i += 1) P("struct s%ld { struct s%ld* next; struct s%ld* self; int a; };\n", i, i - 1, i);
}

static void g_unions(long n)
{
    for (long i = 0; i < n; i += 1) P("union u%ld\n{\n    int a;\n    char* b;\n    long c;\n    short d;\n};\n", i);
}

static void g_enums(long n)
{
    for (long i = 0; i < n; i += 1) P("enum e%ld { E%ld_A, E%ld_B, E%ld_C, E%ld_D };\n", i, i, i, i, i);
}

static void g_enum_dep(long n)
{
    P("enum e\n{\n    E0 = 1,\n");
    for (long i = 1; i < n; i += 1) P("    E%ld = E%ld + 1,\n", i, i - 1);
    P("};\n");
}

static void g_enum_flags(long n)
{
    P("enum e\n{\n");
    for (long i = 0; i < n; i += 1) P("    E%ld = 1 << %ld,\n", i, i % 31);
    P("};\n");
}

static void g_ptr_types(long n)
{
    for (long i = 0; i < n; i += 1) P("struct s%ld* p%ld;\n", i, i);
}

static void g_array_types(long n)
{
    for (long i = 0; i < n; i += 1) P("extern int a%ld[%ld];\n", i, i + 1);
}

static void g_fn_types(long n)
{
    for (long i = 0; i < n; i += 1) P("typedef int (*fn%ld)(int, struct s%ld*);\n", i, i);
}

static void g_ptr_depth(long n)
{
    P("int ");
    repeat("*", n);
    P("p;\n");
}

static void g_dims(long n)
{
    P("extern char a");
    for (long i = 0; i < n; i += 1) P("[1]");
    P(";\nint x = sizeof a;\n");
}

static void g_globals(long n)
{
    for (long i = 0; i < n; i += 1) P("int value_%ld = %ld;\n", i, i);
}

static void g_globals_static(long n)
{
    for (long i = 0; i < n; i += 1) P("static int value_%ld = %ld;\n", i, i);
}

static void g_globals_zero(long n)
{
    for (long i = 0; i < n; i += 1) P("int value_%ld;\n", i);
}

static void g_globals_use(long n)
{
    for (long i = 0; i < n; i += 1) P("int value_%ld;\n", i);
    P("int f(int x)\n{\n");
    for (long i = 0; i < n; i += 1) P("    x += value_%ld;\n", i);
    P("    return x;\n}\n");
}

static void g_local_statics(long n)
{
    P("int f(int x)\n{\n");
    for (long i = 0; i < n; i += 1) P("    static int v%ld = %ld;\n    x += v%ld;\n", i, i, i);
    P("    return x;\n}\n");
}

static void g_sections(long n)
{
    for (long i = 0; i < n; i += 1) P("int value_%ld __attribute__((section(\"sec_%ld\"))) = %ld;\n", i, i, i + 1);
}

static void g_section_same(long n)
{
    for (long i = 0; i < n; i += 1) P("int value_%ld __attribute__((section(\"mysec\"))) = %ld;\n", i, i + 1);
}

static void g_weak(long n)
{
    for (long i = 0; i < n; i += 1) P("int value_%ld __attribute__((weak)) = %ld;\n", i, i + 1);
}

static void g_alias(long n)
{
    P("int target(void) { return 1; }\n");
    for (long i = 0; i < n; i += 1) P("int alias_%ld(void) __attribute__((alias(\"target\")));\n", i);
}

static void g_static_assert(long n)
{
    for (long i = 0; i < n; i += 1) P("_Static_assert(sizeof(int) == 4, \"int is four bytes\");\n");
}

static void g_static_inline(long n)
{
    for (long i = 0; i < n; i += 1) P("static inline int function_%ld(int a)\n{\n    return a + %ld;\n}\n", i, i % 1000);
}

static void g_static_unused(long n)
{
    for (long i = 0; i < n; i += 1) P("static int function_%ld(int a)\n{\n    return a + %ld;\n}\n", i, i % 1000);
}

static void g_const_tables(long n)
{
    // Many small tables.
    for (long i = 0; i < n; i += 1) P("static const int table_%ld[4] = { %ld, 2, 3, 4 };\n", i, i);
}

static void g_string_globals(long n)
{
    for (long i = 0; i < n; i += 1) P("const char* const name_%ld = \"name %ld\";\n", i, i);
}

static void g_char_arrays(long n)
{
    for (long i = 0; i < n; i += 1) P("const char name_%ld[] = \"name %ld\";\n", i, i);
}

static void g_struct_globals(long n)
{
    P("struct s { int a; const char* b; long c; };\n");
    for (long i = 0; i < n; i += 1) P("struct s value_%ld = { %ld, \"b\", %ld };\n", i, i, i);
}

static void g_struct_designated(long n)
{
    P("struct s { int a; const char* b; long c; };\n");
    for (long i = 0; i < n; i += 1) P("struct s value_%ld = { .a = %ld, .b = \"b\", .c = %ld };\n", i, i, i);
}

static void g_fnptr_globals(long n)
{
    P("int target(int);\n");
    for (long i = 0; i < n; i += 1) P("int (*pointer_%ld)(int) = target;\n", i);
}

// ---- initializers
static void g_init_reverse(long n)
{
    P("int t[%ld] =\n{\n", n);
    for (long i = n - 1; i >= 0; i -= 1) P("    [%ld] = %ld,\n", i, i % 1000);
    P("};\n");
}

static void g_init_forward(long n)
{
    P("int t[%ld] =\n{\n", n);
    for (long i = 0; i < n; i += 1) P("    [%ld] = %ld,\n", i, i % 1000);
    P("};\n");
}

static void g_init_range(long n)
{
    P("int t[%ld] = { [0 ... %ld] = 5 };\n", n * 16, n * 16 - 1);
}

static void g_init_sparse(long n)
{
    // One entry at the end of a large array.
    P("int t[%ld] = { [%ld] = 1 };\n", n * 16, n * 16 - 1);
}

static void g_init_zero(long n)
{
    P("int t[%ld] = { 0 };\nint x = 1;\n", n * 16);
}

static void g_bss(long n)
{
    P("int t[%ld];\nint x = 1;\n", n * 16);
}

static void g_init_nested(long n)
{
    // Rows of rows.
    P("int t[][4][2] =\n{\n");
    for (long i = 0; i < n; i += 8) P("    { { 1, 2 }, { 3, 4 }, { 5, 6 }, { 7, 8 } },\n");
    P("};\n");
}

static void g_init_flat2d(long n)
{
    P("int t[][8] =\n{\n");
    for (long i = 0; i < n; i += 8) P("    { 1, 2, 3, 4, 5, 6, 7, 8 },\n");
    P("};\n");
}

static void g_init_structs_nested(long n)
{
    P("struct in { int a; int b; };\nstruct out { struct in x; struct in y; const char* name; };\nstruct out t[] =\n{\n");
    for (long i = 0; i < n; i += 1) P("    { { %ld, 2 }, { 3, 4 }, \"n\" },\n", i);
    P("};\n");
}

static void g_init_structs_desig(long n)
{
    P("struct row { int a; int b; const char* name; int c; };\nstruct row t[] =\n{\n");
    for (long i = 0; i < n; i += 1) P("    { .a = %ld, .b = 2, .name = \"n\", .c = 4 },\n", i);
    P("};\n");
}

static void g_init_union(long n)
{
    P("union u { int a; long b; const char* c; };\nunion u t[] =\n{\n");
    for (long i = 0; i < n; i += 1) P("    { .b = %ld },\n", i);
    P("};\n");
}

static void g_init_chars(long n)
{
    P("char t[][16] =\n{\n");
    for (long i = 0; i < n; i += 1) P("    \"name %08ld\",\n", i);
    P("};\n");
}

static void g_init_local_array(long n)
{
    P("int g(int*);\nint f(int x)\n{\n");
    for (long i = 0; i < n; i += 1) P("    { int a[4] = { %ld, 2, 3, 4 }; x += g(a); }\n", i % 1000);
    P("    return x;\n}\n");
}

static void g_init_local_struct(long n)
{
    P("struct s { int a; int b; long c; };\nint g(struct s*);\nint f(int x)\n{\n");
    for (long i = 0; i < n; i += 1) P("    { struct s a = { %ld, x, 3 }; x += g(&a); }\n", i % 1000);
    P("    return x;\n}\n");
}

static void g_init_local_big(long n)
{
    P("int g(int*);\nint f(int x)\n{\n    int a[%ld] =\n    {\n", n);
    for (long i = 0; i < n; i += 8) P("        1, 2, 3, 4, 5, 6, 7, 8,\n");
    P("    };\n    return g(a);\n}\n");
}

static void g_init_local_string(long n)
{
    P("int g(char*);\nint f(int x)\n{\n");
    for (long i = 0; i < n; i += 1) P("    { char a[32] = \"name %08ld\"; x += g(a); }\n", i);
    P("    return x;\n}\n");
}

static void g_compound_literal(long n)
{
    P("struct s { int a; int b; };\nint g(struct s*);\nint f(int x)\n{\n");
    for (long i = 0; i < n; i += 1) P("    x += g(&(struct s){ %ld, x });\n", i % 1000);
    P("    return x;\n}\n");
}

static void g_float_table(long n)
{
    P("float t[] =\n{\n");
    for (long i = 0; i < n; i += 8) P("    1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 6.0f, 7.0f, 8.0f,\n");
    P("};\n");
}

static void g_bool_table(long n)
{
    P("_Bool t[] =\n{\n");
    for (long i = 0; i < n; i += 8) P("    1, 0, 1, 0, 1, 1, 0, 0,\n");
    P("};\n");
}

static void g_ptr_table_null(long n)
{
    P("void* t[] =\n{\n");
    for (long i = 0; i < n; i += 8) P("    0, 0, 0, 0, 0, 0, 0, 0,\n");
    P("};\n");
}

static void g_sizeof_table(long n)
{
    P("struct s { int a; long b; };\nunsigned long t[] =\n{\n");
    for (long i = 0; i < n; i += 4) P("    sizeof(struct s), sizeof(int), sizeof(long), sizeof(char*),\n");
    P("};\n");
}

static void g_addr_offset_table(long n)
{
    P("extern int base[];\nint* t[] =\n{\n");
    for (long i = 0; i < n; i += 1) P("    &base[%ld],\n", i);
    P("};\n");
}

static void g_string_table_same(long n)
{
    P("const char* t[] =\n{\n");
    for (long i = 0; i < n; i += 1) P("    \"same\",\n");
    P("};\n");
}

// ---- statements and expressions
static void g_locals(long n)
{
    P("int f(int x)\n{\n");
    for (long i = 0; i < n; i += 1) P("    int v%ld = x + %ld;\n", i, i % 1000);
    P("    return v0 + v%ld;\n}\n", n - 1);
}

static void g_locals_use(long n)
{
    P("int f(int x)\n{\n");
    for (long i = 0; i < n; i += 1) P("    int v%ld = x;\n", i);
    for (long i = 0; i < n; i += 1) P("    x += v%ld;\n", i);
    P("    return x;\n}\n");
}

static void g_blocks(long n)
{
    P("int f(int x)\n{\n");
    for (long i = 0; i < n; i += 1) P("    { int v = x + %ld; x ^= v; }\n", i % 1000);
    P("    return x;\n}\n");
}

static void g_blocks_shadow(long n)
{
    P("int f(int x)\n{\n    int v = 0;\n");
    for (long i = 0; i < n; i += 1) P("    { int v = x + %ld; x ^= v; }\n", i % 1000);
    P("    return x + v;\n}\n");
}

static void g_nest_blocks(long n)
{
    P("int f(int x)\n{\n");
    for (long i = 0; i < n; i += 1) P("{ int v%ld = x;\n", i);
    P("x += v0;\n");
    for (long i = 0; i < n; i += 1) P("}\n");
    P("    return x;\n}\n");
}

static void g_nest_parens(long n)
{
    P("int f(int x)\n{\n    return ");
    repeat("(", n);
    P("x");
    repeat(")", n);
    P(";\n}\n");
}

static void g_parens(long n)
{
    P("int f(int x)\n{\n");
    for (long i = 0; i < n; i += 1) P("    x = ((x) + ((%ld)));\n", i % 1000);
    P("    return x;\n}\n");
}

static void g_nest_if(long n)
{
    P("int f(int x)\n{\n");
    for (long i = 0; i < n; i += 1) P("if (x != %ld) {\n", i);
    P("x += 1;\n");
    for (long i = 0; i < n; i += 1) P("}\n");
    P("    return x;\n}\n");
}

static void g_else_if(long n)
{
    P("int f(int x)\n{\n    int y;\n    if (x == 0) y = 1;\n");
    for (long i = 1; i < n; i += 1) P("    else if (x == %ld) y = %ld;\n", i, i % 1000);
    P("    else y = 0;\n    return y;\n}\n");
}

static void g_ifs(long n)
{
    P("int f(int x)\n{\n");
    for (long i = 0; i < n; i += 1) P("    if (x > %ld) x -= 1;\n", i % 1000);
    P("    return x;\n}\n");
}

static void g_if_else(long n)
{
    P("int f(int x)\n{\n");
    for (long i = 0; i < n; i += 1) P("    if (x > %ld) { x -= 1; } else { x += 2; }\n", i % 1000);
    P("    return x;\n}\n");
}

static void g_if_and(long n)
{
    P("int f(int x, int y)\n{\n");
    for (long i = 0; i < n; i += 1) P("    if (x > %ld && y != 0 || x == y) x -= 1;\n", i % 1000);
    P("    return x;\n}\n");
}

static void g_ternary(long n)
{
    P("int f(int x, int y)\n{\n");
    for (long i = 0; i < n; i += 1) P("    x = x > %ld ? y : x + 1;\n", i % 1000);
    P("    return x;\n}\n");
}

static void g_ternary_chain(long n)
{
    P("int f(int x)\n{\n    return ");
    for (long i = 0; i < n; i += 1) P("x == %ld ? %ld :\n        ", i, i % 1000);
    P("0;\n}\n");
}

static void g_returns(long n)
{
    P("int f(int x)\n{\n");
    for (long i = 0; i < n; i += 1) P("    if (x == %ld) return %ld;\n", i, i % 1000);
    P("    return x;\n}\n");
}

static void g_goto_cleanup(long n)
{
    // Error paths that all jump forward to one of four labels.
    P("int g(int);\nint f(int x)\n{\n");
    for (long i = 0; i < n; i += 1) P("    if (g(x) < 0) goto fail%ld;\n", i % 4);
    P("    return 0;\nfail0: x += 1;\nfail1: x += 1;\nfail2: x += 1;\nfail3: return x;\n}\n");
}

static void g_goto_distinct(long n)
{
    // N forward gotos, each to a label of its own, the labels in reverse order.
    P("int f(int x)\n{\n");
    for (long i = 0; i < n; i += 1) P("    if (x == %ld) goto l%ld;\n", i, i);
    for (long i = n - 1; i >= 0; i -= 1) P("l%ld: x += 1;\n", i);
    P("    return x;\n}\n");
}

static void g_goto_back(long n)
{
    P("int f(int x)\n{\n");
    for (long i = 0; i < n; i += 1) P("l%ld: x += 1;\n", i);
    for (long i = 0; i < n; i += 1) P("    if (x == %ld) goto l%ld;\n", i, i);
    P("    return x;\n}\n");
}

static void g_loops(long n)
{
    P("int f(int x, int* p)\n{\n");
    for (long i = 0; i < n; i += 1) P("    for (int i = 0; i < x; i++) p[i] += %ld;\n", i % 1000);
    P("    return x;\n}\n");
}

static void g_while_loops(long n)
{
    P("int f(int x, int* p)\n{\n");
    for (long i = 0; i < n; i += 1) P("    while (x > %ld) { x--; if (p[x]) break; }\n", i % 1000);
    P("    return x;\n}\n");
}

static void g_do_loops(long n)
{
    P("int f(int x, int* p)\n{\n");
    for (long i = 0; i < n; i += 1) P("    do { x--; } while (p[x] > %ld);\n", i % 1000);
    P("    return x;\n}\n");
}

static void g_nest_loops(long n)
{
    P("int f(int x)\n{\n");
    for (long i = 0; i < n; i += 1) P("for (int i%ld = 0; i%ld < 2; i%ld++) {\n", i, i, i);
    P("x += 1;\n");
    for (long i = 0; i < n; i += 1) P("}\n");
    P("    return x;\n}\n");
}

static void g_breaks(long n)
{
    P("int f(int x)\n{\n    for (;;)\n    {\n");
    for (long i = 0; i < n; i += 1) P("        if (x == %ld) break;\n", i);
    P("        x += 1;\n    }\n    return x;\n}\n");
}

static void g_continues(long n)
{
    P("int f(int x)\n{\n    for (int i = 0; i < x; i++)\n    {\n");
    for (long i = 0; i < n; i += 1) P("        if (x == %ld) continue;\n", i);
    P("        x += 1;\n    }\n    return x;\n}\n");
}

static void g_small_switches(long n)
{
    P("int f(int x)\n{\n");
    for (long i = 0; i < n; i += 4)
    {
        P("    switch (x)\n    {\n    case 1: x += 1; break;\n    case 2: x += 2; break;\n    case 3: x += 3; break;\n    default: break;\n    }\n");
    }
    P("    return x;\n}\n");
}

static void g_switch_fall(long n)
{
    P("int f(int x)\n{\n    switch (x)\n    {\n");
    for (long i = 0; i < n; i += 1) P("    case %ld:\n", i);
    P("        return 1;\n    }\n    return 0;\n}\n");
}

static void g_switch_sparse(long n)
{
    P("int f(int x)\n{\n    switch (x)\n    {\n");
    for (long i = 0; i < n; i += 1) P("    case %ld: return %ld;\n", (i * 2654435761l) & 0x7fffffffl, i % 1000);
    P("    }\n    return 0;\n}\n");
}

static void g_switch_reverse(long n)
{
    P("int f(int x)\n{\n    switch (x)\n    {\n");
    for (long i = n - 1; i >= 0; i -= 1) P("    case %ld: return %ld;\n", i, i % 1000);
    P("    }\n    return 0;\n}\n");
}

static void g_calls4(long n)
{
    P("int g(int, int, int, int);\nint f(int x)\n{\n");
    for (long i = 0; i < n; i += 1) P("    x = g(x, %ld, x, 4);\n", i % 1000);
    P("    return x;\n}\n");
}

static void g_calls0(long n)
{
    P("void g(void);\nint f(int x)\n{\n");
    for (long i = 0; i < n; i += 1) P("    g();\n");
    P("    return x;\n}\n");
}

static void g_calls8(long n)
{
    P("int g(int, int, int, int, int, int, int, int);\nint f(int x)\n{\n");
    for (long i = 0; i < n; i += 1) P("    x = g(x, %ld, x, 4, 5, x, 7, 8);\n", i % 1000);
    P("    return x;\n}\n");
}

static void g_calls_double(long n)
{
    P("double g(double, double);\ndouble f(double x)\n{\n");
    for (long i = 0; i < n; i += 1) P("    x = g(x, x);\n");
    P("    return x;\n}\n");
}

static void g_calls_variadic(long n)
{
    P("int printf(const char*, ...);\nint f(int x, const char* s)\n{\n");
    for (long i = 0; i < n; i += 1) P("    printf(\"line\", x, s, %ld);\n", i % 1000);
    P("    return x;\n}\n");
}

static void g_calls_struct(long n)
{
    P("struct s { long a; long b; long c; };\nint g(struct s);\nint f(int x, struct s* p)\n{\n");
    for (long i = 0; i < n; i += 1) P("    x += g(*p);\n");
    P("    return x;\n}\n");
}

static void g_calls_struct_small(long n)
{
    P("struct s { int a; int b; };\nint g(struct s);\nint f(int x, struct s* p)\n{\n");
    for (long i = 0; i < n; i += 1) P("    x += g(*p);\n");
    P("    return x;\n}\n");
}

static void g_calls_struct_return(long n)
{
    P("struct s { long a; long b; long c; };\nstruct s g(int);\nint f(int x)\n{\n    struct s v;\n");
    for (long i = 0; i < n; i += 1) P("    v = g(x);\n");
    P("    return x + (int)v.a;\n}\n");
}

static void g_calls_pointer(long n)
{
    P("int f(int x, int (*g)(int))\n{\n");
    for (long i = 0; i < n; i += 1) P("    x = g(x);\n");
    P("    return x;\n}\n");
}

static void g_calls_member(long n)
{
    P("struct ops { int (*run)(void*, int); void* data; };\nint f(int x, struct ops* o)\n{\n");
    for (long i = 0; i < n; i += 1) P("    x = o->run(o->data, x);\n");
    P("    return x;\n}\n");
}

static void g_calls_nested(long n)
{
    P("int g(int, int);\nint f(int x)\n{\n");
    for (long i = 0; i < n; i += 1) P("    x = g(g(x, 1), g(2, x));\n");
    P("    return x;\n}\n");
}

static void g_call_args(long n)
{
    // One call of N arguments.
    P("int g(int, ...);\nint f(int x)\n{\n    return g(x");
    for (long i = 0; i < n; i += 1) P(", %ld", i % 1000);
    P(");\n}\n");
}

static void g_call_depth(long n)
{
    P("int g(int);\nint f(int x)\n{\n    return ");
    repeat("g(", n);
    P("x");
    repeat(")", n);
    P(";\n}\n");
}

static void g_calls_distinct(long n)
{
    // A call each of N distinct external functions, declared just before.
    for (long i = 0; i < n; i += 1) P("int external_%ld(int);\n", i);
    P("int f(int x)\n{\n");
    for (long i = 0; i < n; i += 1) P("    x = external_%ld(x);\n", i);
    P("    return x;\n}\n");
}

static void g_calls_static(long n)
{
    P("static int f0(int x) { return x; }\n");
    for (long i = 1; i < n; i += 1) P("static int f%ld(int x) { return f%ld(x) + 1; }\n", i, i - 1);
    P("int f(int x) { return f%ld(x); }\n", n - 1);
}

static void g_calls_forward(long n)
{
    // Calls of static functions defined later.
    for (long i = 0; i < n; i += 1) P("static int f%ld(int x);\n", i);
    P("int f(int x)\n{\n");
    for (long i = 0; i < n; i += 1) P("    x = f%ld(x);\n", i);
    P("    return x;\n}\n");
    for (long i = 0; i < n; i += 1) P("static int f%ld(int x) { return x + 1; }\n", i);
}

static void g_calls_implicit_convert(long n)
{
    P("long g(long, unsigned char, double);\nint f(int x, short y)\n{\n");
    for (long i = 0; i < n; i += 1) P("    x = (int)g(x, y, x);\n");
    P("    return x;\n}\n");
}

static void g_member_chain(long n)
{
    P("struct s { struct s* next; int v; };\nint f(struct s* p)\n{\n    return p");
    repeat("->next", n);
    P("->v;\n}\n");
}

static void g_members(long n)
{
    P("struct s { int a; int b; struct s* next; long c; };\nint f(int x, struct s* p)\n{\n");
    for (long i = 0; i < n; i += 1) P("    p->a = p->next->b + x;\n");
    P("    return x;\n}\n");
}

static void g_members_dot(long n)
{
    P("struct in { int a; int b; };\nstruct s { struct in u; struct in v; };\nint f(int x)\n{\n    struct s l;\n    l.u.a = x;\n    l.v.b = x;\n");
    for (long i = 0; i < n; i += 1) P("    l.u.a = l.v.b + x;\n");
    P("    return l.u.a;\n}\n");
}

static void g_array_index(long n)
{
    P("int f(int x, int* p, int* q)\n{\n");
    for (long i = 0; i < n; i += 1) P("    p[x] = q[x + 1] + %ld;\n", i % 1000);
    P("    return x;\n}\n");
}

static void g_array_2d(long n)
{
    P("int m[16][16];\nint f(int x, int y)\n{\n");
    for (long i = 0; i < n; i += 1) P("    m[x][y] = m[y][x] + %ld;\n", i % 1000);
    P("    return x;\n}\n");
}

static void g_deref(long n)
{
    P("int f(int x, int** p)\n{\n");
    for (long i = 0; i < n; i += 1) P("    **p = *p[1] + x;\n");
    P("    return x;\n}\n");
}

static void g_incdec(long n)
{
    P("int f(int x, char* p, char* q)\n{\n");
    for (long i = 0; i < n; i += 1) P("    *p++ = *q++;\n");
    P("    return x;\n}\n");
}

static void g_incs(long n)
{
    P("int f(int x)\n{\n");
    for (long i = 0; i < n; i += 1) P("    x++;\n");
    P("    return x;\n}\n");
}

static void g_compound_assign(long n)
{
    P("int f(int x, int y, unsigned z)\n{\n");
    for (long i = 0; i < n; i += 1) P("    x |= y << 3; z >>= 1; y ^= x;\n");
    P("    return x + y + z;\n}\n");
}

static void g_arith(long n)
{
    P("int f(int a, int b, int c, int d)\n{\n");
    for (long i = 0; i < n; i += 1) P("    a = (a + b) * (c - d) + (a ^ c);\n");
    P("    return a;\n}\n");
}

static void g_divide(long n)
{
    P("int f(int x, unsigned y)\n{\n");
    for (long i = 0; i < n; i += 1) P("    x = x / 10 + x %% 7; y = y / 3 + y %% 1000;\n");
    P("    return x + y;\n}\n");
}

static void g_divide_var(long n)
{
    P("int f(int x, int y)\n{\n");
    for (long i = 0; i < n; i += 1) P("    x = x / y + x %% y;\n");
    P("    return x;\n}\n");
}

static void g_long_arith(long n)
{
    P("long f(long a, unsigned long b, long long c)\n{\n");
    for (long i = 0; i < n; i += 1) P("    a = a * 31 + (long)(b >> 7) - c;\n");
    P("    return a;\n}\n");
}

static void g_mixed_width(long n)
{
    P("long f(char a, short b, int c, long d, unsigned char e)\n{\n");
    for (long i = 0; i < n; i += 1) P("    d += a + b * c - e; a = (char)d; b = (short)(c + e);\n");
    P("    return d;\n}\n");
}

static void g_unsigned_compare(long n)
{
    P("int f(unsigned a, int b, unsigned long c)\n{\n    int x = 0;\n");
    for (long i = 0; i < n; i += 1) P("    x += a < %ldu; x += b >= c; x += a == b;\n", i % 1000);
    P("    return x;\n}\n");
}

static void g_float_stmt(long n)
{
    P("double f(double a, double b, double c)\n{\n");
    for (long i = 0; i < n; i += 1) P("    a = a * b + c;\n");
    P("    return a;\n}\n");
}

static void g_float_single(long n)
{
    P("float f(float a, float b, float c)\n{\n");
    for (long i = 0; i < n; i += 1) P("    a = a * b + c;\n");
    P("    return a;\n}\n");
}

static void g_float_convert(long n)
{
    P("double f(double a, int b, float c, long d)\n{\n");
    for (long i = 0; i < n; i += 1) P("    a += b; c = (float)a; d = (long)c; b = (int)a;\n");
    P("    return a + d + b + c;\n}\n");
}

static void g_float_compare(long n)
{
    P("int f(double a, double b)\n{\n    int x = 0;\n");
    for (long i = 0; i < n; i += 1) P("    if (a < b) x += 1;\n");
    P("    return x;\n}\n");
}

static void g_long_double(long n)
{
    P("long double f(long double a, long double b)\n{\n");
    for (long i = 0; i < n; i += 1) P("    a = a * b + a;\n");
    P("    return a;\n}\n");
}

static void g_struct_copy(long n)
{
    P("struct s { long a; long b; long c; int d[5]; };\nint f(int x, struct s* p, struct s* q)\n{\n");
    for (long i = 0; i < n; i += 1) P("    *p = *q;\n");
    P("    return x;\n}\n");
}

static void g_struct_copy_big(long n)
{
    P("struct s { long a[100]; };\nint f(int x, struct s* p, struct s* q)\n{\n");
    for (long i = 0; i < n; i += 1) P("    *p = *q;\n");
    P("    return x;\n}\n");
}

static void g_bitfields(long n)
{
    P("struct s { unsigned a : 3; unsigned b : 5; int c : 7; unsigned d : 17; };\nint f(int x, struct s* p)\n{\n");
    for (long i = 0; i < n; i += 1) P("    p->a = x; x += p->c; p->d += 1;\n");
    P("    return x;\n}\n");
}

static void g_casts_ptr(long n)
{
    P("struct a { int v; };\nstruct b { int v; };\nint f(int x, void* p)\n{\n");
    for (long i = 0; i < n; i += 1) P("    x += ((struct a*)p)->v + ((struct b*)p)->v + *(char*)p;\n");
    P("    return x;\n}\n");
}

static void g_sizeofs(long n)
{
    P("struct s { int a; long b; };\nint f(int x)\n{\n");
    for (long i = 0; i < n; i += 1) P("    x += sizeof(struct s) + sizeof x + sizeof(int[4]);\n");
    P("    return x;\n}\n");
}

static void g_offsetof(long n)
{
    P("struct s { int a; long b; char c[3]; };\nint f(int x)\n{\n");
    for (long i = 0; i < n; i += 1) P("    x += __builtin_offsetof(struct s, b) + __builtin_offsetof(struct s, c[1]);\n");
    P("    return x;\n}\n");
}

static void g_comma(long n)
{
    P("int f(int x, int y)\n{\n");
    for (long i = 0; i < n; i += 1) P("    x++, y--, x += y;\n");
    P("    return x;\n}\n");
}

static void g_logical(long n)
{
    P("int f(int x, int y)\n{\n");
    for (long i = 0; i < n; i += 1) P("    x = x && y || !x;\n");
    P("    return x;\n}\n");
}

static void g_string_index(long n)
{
    P("int f(int x)\n{\n");
    for (long i = 0; i < n; i += 1) P("    x += \"0123456789abcdef\"[x & 15];\n");
    P("    return x;\n}\n");
}

static void g_address_of(long n)
{
    P("int g(int*);\nint f(int x)\n{\n    int y = 0;\n");
    for (long i = 0; i < n; i += 1) P("    x += g(&y);\n");
    P("    return x;\n}\n");
}

static void g_builtin_expect(long n)
{
    P("int f(int x)\n{\n");
    for (long i = 0; i < n; i += 1) P("    if (__builtin_expect(x == %ld, 0)) x += 1;\n", i % 1000);
    P("    return x;\n}\n");
}

static void g_builtin_memcpy(long n)
{
    P("int f(int x, char* p, char* q)\n{\n");
    for (long i = 0; i < n; i += 1) P("    __builtin_memcpy(p, q, 16);\n");
    P("    return x;\n}\n");
}

static void g_memcpy(long n)
{
    P("void* memcpy(void*, const void*, unsigned long);\nint f(int x, char* p, char* q)\n{\n");
    for (long i = 0; i < n; i += 1) P("    memcpy(p, q, 16);\n");
    P("    return x;\n}\n");
}

static void g_strlen_literal(long n)
{
    P("unsigned long strlen(const char*);\nint f(int x)\n{\n");
    for (long i = 0; i < n; i += 1) P("    x += strlen(\"hello\");\n");
    P("    return x;\n}\n");
}

static void g_bswap(long n)
{
    P("int f(unsigned x)\n{\n");
    for (long i = 0; i < n; i += 1) P("    x = __builtin_bswap32(x) + __builtin_popcount(x) + __builtin_clz(x | 1);\n");
    P("    return x;\n}\n");
}

static void g_void_cast(long n)
{
    P("int f(int x, int y)\n{\n");
    for (long i = 0; i < n; i += 1) P("    (void)x; (void)y;\n");
    P("    return x;\n}\n");
}

static void g_empty_stmt(long n)
{
    P("int f(int x)\n{\n");
    for (long i = 0; i < n; i += 1) P("    ;\n");
    P("    return x;\n}\n");
}

static void g_volatile(long n)
{
    P("volatile int v;\nint f(int x)\n{\n");
    for (long i = 0; i < n; i += 1) P("    v = v + x;\n");
    P("    return x;\n}\n");
}

static void g_global_rw(long n)
{
    P("int v;\nstatic int w;\nint f(int x)\n{\n");
    for (long i = 0; i < n; i += 1) P("    v = w + x; w = v;\n");
    P("    return x;\n}\n");
}

static void g_global_array(long n)
{
    P("int v[64];\nint f(int x)\n{\n");
    for (long i = 0; i < n; i += 1) P("    v[%ld] = v[x & 63] + 1;\n", i % 64);
    P("    return x;\n}\n");
}

static void g_thread_local(long n)
{
    P("_Thread_local int v;\nint f(int x)\n{\n");
    for (long i = 0; i < n; i += 1) P("    v += x;\n");
    P("    return x;\n}\n");
}

static void g_params8(long n)
{
    for (long i = 0; i < n; i += 1)
    {
        P("int f%ld(int a, int b, int c, int d, int e, int g, int h, int i)\n{\n    return a + i;\n}\n", i);
    }
}

static void g_params_struct(long n)
{
    P("struct s { long a; long b; long c; };\n");
    for (long i = 0; i < n; i += 1) P("long f%ld(struct s a, struct s* b)\n{\n    return a.a + b->c;\n}\n", i);
}

static void g_fn_void(long n)
{
    for (long i = 0; i < n; i += 1) P("void f%ld(void)\n{\n}\n", i);
}

static void g_fn_locals(long n)
{
    for (long i = 0; i < n; i += 1)
    {
        P("int f%ld(int a)\n{\n    int b = a + 1;\n    int c = b * 2;\n    long d = c;\n    char e = (char)d;\n    return b + c + e;\n}\n", i);
    }
}

static void g_fn_loop(long n)
{
    for (long i = 0; i < n; i += 1)
    {
        P("int f%ld(int* p, int n)\n{\n    int s = 0;\n    for (int i = 0; i < n; i++)\n    {\n        s += p[i];\n    }\n    return s;\n}\n", i);
    }
}

static void g_fn_static_local(long n)
{
    for (long i = 0; i < n; i += 1) P("int f%ld(void)\n{\n    static int count;\n    return ++count;\n}\n", i);
}

static void g_fn_knr(long n)
{
    for (long i = 0; i < n; i += 1) P("int f%ld()\n{\n    return %ld;\n}\n", i, i % 1000);
}

static void g_fn_attr(long n)
{
    for (long i = 0; i < n; i += 1)
    {
        P("__attribute__((noinline, unused)) static int f%ld(int a)\n{\n    return a + %ld;\n}\n", i, i % 1000);
    }
}

static void g_fn_big_frame(long n)
{
    for (long i = 0; i < n; i += 1) P("int g(char*);\nint f%ld(void)\n{\n    char buffer[4096];\n    return g(buffer);\n}\n", i);
}

static void g_recursion_names(long n)
{
    // Locals with the same names in every function.
    for (long i = 0; i < n; i += 1)
    {
        P("int f%ld(int count, int* data)\n{\n    int index = 0;\n    int total = 0;\n    while (index < count) total += data[index++];\n    return total;\n}\n", i);
    }
}


// ---- second round
#define DEFINE_KIND(name, text) \
    static void name(long n) \
    { \
        for (long i = 0; i < n; i += 1) { P("#define NAME_%ld", i); fputs(text, stdout); } \
        P("int x;\n"); \
    }
DEFINE_KIND(g_def_dec, " 12345\n")
DEFINE_KIND(g_def_small, " 7\n")
DEFINE_KIND(g_def_hex, " 0x1234\n")
DEFINE_KIND(g_def_hex8, " 0x80001234\n")
DEFINE_KIND(g_def_paren, " (12345)\n")
DEFINE_KIND(g_def_neg, " (-1)\n")
DEFINE_KIND(g_def_empty, "\n")
DEFINE_KIND(g_def_str, " \"text\"\n")
DEFINE_KIND(g_def_alias, " OTHER_NAME\n")
DEFINE_KIND(g_def_expr, " (1u << 5)\n")
DEFINE_KIND(g_def_cast, " ((unsigned)0x10)\n")
DEFINE_KIND(g_def_fn1, "(a) ((a) + 1)\n")
DEFINE_KIND(g_def_fn2, "(a, b) ((a) + (b))\n")
DEFINE_KIND(g_def_fn_call, "(a) other_function((a), 3)\n")
DEFINE_KIND(g_def_comment, " 7 /* seven */\n")
DEFINE_KIND(g_def_word, " int\n")

static void g_enum_plain(long n)
{
    P("enum e\n{\n");
    for (long i = 0; i < n; i += 1) P("    NAME_%ld,\n", i);
    P("};\n");
}

static void g_enum_valued(long n)
{
    P("enum e\n{\n");
    for (long i = 0; i < n; i += 1) P("    NAME_%ld = 12345,\n", i);
    P("};\n");
}

static void g_if_num(long n)
{
    P("#define VERSION 30000\n");
    for (long i = 0; i < n; i += 1) P("#if VERSION >= 12345\nint a%ld;\n#endif\n", i);
}

static void g_if_name(long n)
{
    P("#define VERSION 30000\n");
    for (long i = 0; i < n; i += 1) P("#if VERSION\nint a%ld;\n#endif\n", i);
}

static void g_if_defined(long n)
{
    P("#define VERSION 30000\n");
    for (long i = 0; i < n; i += 1) P("#if defined(VERSION)\nint a%ld;\n#endif\n", i);
}

static void g_ifdef_else(long n)
{
    P("#define VERSION 30000\n");
    for (long i = 0; i < n; i += 1) P("#ifdef VERSION\nint a%ld;\n#else\nint b%ld;\n#endif\n", i, i);
}

static void g_decl_only(long n)
{
    // What the conditional probes wrap.
    for (long i = 0; i < n; i += 1) P("int a%ld;\n", i);
}

#define STATEMENT_KIND(name, head, text) \
    static void name(long n) \
    { \
        fputs(head, stdout); \
        for (long i = 0; i < n; i += 1) fputs(text, stdout); \
        P("    return x;\n}\n"); \
    }
STATEMENT_KIND(g_null_cmp, "#define NULL ((void*)0)\nint f(int x, char* p)\n{\n", "    if (p == NULL) x += 1;\n")
STATEMENT_KIND(g_zero_cmp, "int f(int x, char* p)\n{\n", "    if (p == 0) x += 1;\n")
STATEMENT_KIND(g_not_cmp, "int f(int x, char* p)\n{\n", "    if (!p) x += 1;\n")
STATEMENT_KIND(g_null_assign, "#define NULL ((void*)0)\nint f(int x, char* p)\n{\n", "    p = NULL;\n")
STATEMENT_KIND(g_zero_assign, "int f(int x, char* p)\n{\n", "    p = 0;\n")
STATEMENT_KIND(g_null_arg, "#define NULL ((void*)0)\nint g(char*, int);\nint f(int x, char* p)\n{\n", "    x += g(NULL, x);\n")
STATEMENT_KIND(g_zero_arg, "int g(char*, int);\nint f(int x, char* p)\n{\n", "    x += g(0, x);\n")
STATEMENT_KIND(g_ptr_arg, "int g(char*, int);\nint f(int x, char* p)\n{\n", "    x += g(p, x);\n")
STATEMENT_KIND(g_str_arg, "int g(const char*, int);\nint f(int x, char* p)\n{\n", "    x += g(\"abc\", x);\n")
STATEMENT_KIND(g_str_assign, "int f(int x, const char* p)\n{\n", "    p = \"abc\";\n")
STATEMENT_KIND(g_str64_arg, "int g(const char*, int);\nint f(int x, char* p)\n{\n", "    x += g(\"the quick brown fox jumps over the lazy dog and the dog sleeps on\", x);\n")
STATEMENT_KIND(g_cast_typedef, "typedef unsigned int u32;\nint f(int x, long y)\n{\n", "    x += (u32)y;\n")
STATEMENT_KIND(g_cast_plain, "int f(int x, long y)\n{\n", "    x += (unsigned)y;\n")
STATEMENT_KIND(g_cast_none, "int f(int x, long y)\n{\n", "    x += y;\n")
STATEMENT_KIND(g_enum_use, "enum e { E_A, E_B, E_C };\nint f(int x)\n{\n", "    x += E_B;\n")
STATEMENT_KIND(g_const_use, "int f(int x)\n{\n", "    x += 1;\n")
STATEMENT_KIND(g_static_const_use, "static const int k = 1;\nint f(int x)\n{\n", "    x += k;\n")
STATEMENT_KIND(g_local_use, "int f(int x, int y)\n{\n", "    x += y;\n")
STATEMENT_KIND(g_assign_neg, "int f(int x)\n{\n", "    x = -1;\n")
STATEMENT_KIND(g_assign_pos, "int f(int x)\n{\n", "    x = 1;\n")
STATEMENT_KIND(g_ret_neg, "int f(int x)\n{\n", "    if (x) return -1;\n")
STATEMENT_KIND(g_ret_pos, "int f(int x)\n{\n", "    if (x) return 1;\n")
STATEMENT_KIND(g_ret_zero, "int f(int x)\n{\n", "    if (x) return 0;\n")
STATEMENT_KIND(g_cmp_neg, "int f(int x)\n{\n", "    if (x == -1) x = 0;\n")
STATEMENT_KIND(g_cmp_pos, "int f(int x)\n{\n", "    if (x == 1) x = 0;\n")
STATEMENT_KIND(g_cmp_lt0, "int f(int x)\n{\n", "    if (x < 0) x = 0;\n")
STATEMENT_KIND(g_for_c99, "int f(int x, int* p)\n{\n", "    for (int i = 0; i < x; i++) p[i] += 1;\n")
STATEMENT_KIND(g_for_c89, "int f(int x, int* p)\n{\n    int i;\n", "    for (i = 0; i < x; i++) p[i] += 1;\n")
STATEMENT_KIND(g_for_braces, "int f(int x, int* p)\n{\n    int i;\n", "    for (i = 0; i < x; i++) { p[i] += 1; }\n")
STATEMENT_KIND(g_while_plain, "int f(int x, int* p)\n{\n    int i = 0;\n", "    while (i < x) p[i++] += 1;\n")
STATEMENT_KIND(g_block_plain, "int f(int x)\n{\n", "    { x += 3; }\n")
STATEMENT_KIND(g_block_two, "int f(int x)\n{\n", "    { x += 3; x ^= 5; }\n")
STATEMENT_KIND(g_block_decl, "int f(int x)\n{\n", "    { int v = 3; x += v; }\n")
STATEMENT_KIND(g_no_block_two, "int f(int x)\n{\n", "    x += 3; x ^= 5;\n")
STATEMENT_KIND(g_if_block, "int f(int x)\n{\n", "    if (x > 3) { x -= 1; }\n")
STATEMENT_KIND(g_if_block_decl, "int f(int x)\n{\n", "    if (x > 3) { int v = x; x -= v; }\n")
STATEMENT_KIND(g_if_noblock, "int f(int x)\n{\n", "    if (x > 3) x -= 1;\n")
STATEMENT_KIND(g_sizeof_array, "int a[16];\nint f(int x)\n{\n", "    x += sizeof(a) / sizeof(a[0]);\n")
STATEMENT_KIND(g_bmemcpy_declared, "void* memcpy(void*, const void*, unsigned long);\nint f(int x, char* p, char* q)\n{\n", "    __builtin_memcpy(p, q, 16);\n")
STATEMENT_KIND(g_bmemset, "int f(int x, char* p, char* q)\n{\n", "    __builtin_memset(p, 0, 16);\n")
STATEMENT_KIND(g_bstrlen, "int f(int x, char* p, char* q)\n{\n", "    x += __builtin_strlen(p);\n")
STATEMENT_KIND(g_babs, "int f(int x, char* p, char* q)\n{\n", "    x = __builtin_abs(x);\n")
STATEMENT_KIND(g_bfabs, "double f(double x)\n{\n", "    x = __builtin_fabs(x);\n")
STATEMENT_KIND(g_bsqrt, "double f(double x)\n{\n", "    x = __builtin_sqrt(x);\n")
STATEMENT_KIND(g_bmemcmp, "int f(int x, char* p, char* q)\n{\n", "    x += __builtin_memcmp(p, q, 16);\n")
STATEMENT_KIND(g_bconstant_p, "int f(int x)\n{\n", "    x += __builtin_constant_p(x);\n")
STATEMENT_KIND(g_bunreachable, "int f(int x)\n{\n", "    if (x == 3) __builtin_unreachable();\n")
STATEMENT_KIND(g_bprintf, "int f(int x)\n{\n", "    __builtin_printf(\"x\");\n")
STATEMENT_KIND(g_printf_plain, "int printf(const char*, ...);\nint f(int x)\n{\n", "    printf(\"x\");\n")
STATEMENT_KIND(g_printf_d, "int printf(const char*, ...);\nint f(int x)\n{\n", "    printf(\"value %d\\n\", x);\n")
STATEMENT_KIND(g_puts_str, "int puts(const char*);\nint f(int x)\n{\n", "    puts(\"x\");\n")
STATEMENT_KIND(g_user_str, "int user(const char*);\nint f(int x)\n{\n", "    user(\"x\");\n")
STATEMENT_KIND(g_fprintf_stderr, "struct file;\nextern struct file* stderr;\nint fprintf(struct file*, const char*, ...);\nint f(int x)\n{\n", "    fprintf(stderr, \"error: %s: %d\\n\", \"name\", x);\n")
STATEMENT_KIND(g_strcmp_chain, "int strcmp(const char*, const char*);\nint f(int x, const char* s)\n{\n", "    if (strcmp(s, \"name\") == 0) x += 1;\n")
STATEMENT_KIND(g_user_cmp_chain, "int user(const char*, const char*);\nint f(int x, const char* s)\n{\n", "    if (user(s, \"name\") == 0) x += 1;\n")
STATEMENT_KIND(g_glibc_assert, "#include <assert.h>\nint f(int x)\n{\n", "    assert(x != 3);\n")
STATEMENT_KIND(g_musl_assert, "_Noreturn void __assert_fail(const char*, const char*, int, const char*);\n#define assert(x) ((void)((x) || (__assert_fail(#x, __FILE__, __LINE__, __func__),0)))\nint f(int x)\n{\n", "    assert(x != 3);\n")
STATEMENT_KIND(g_errno_use, "#include <errno.h>\nint f(int x)\n{\n", "    errno = 0;\n")
STATEMENT_KIND(g_bool_use, "#include <stdbool.h>\nint f(int x)\n{\n    bool b = false;\n", "    b = true; if (b) x += 1;\n")
STATEMENT_KIND(g_va_arg, "#include <stdarg.h>\nint f(int x, ...)\n{\n    va_list ap;\n    va_start(ap, x);\n", "    x += va_arg(ap, int);\n")
STATEMENT_KIND(g_ptr_diff, "long f(long x, int* p, int* q)\n{\n", "    x += p - q;\n")
STATEMENT_KIND(g_ptr_add, "long f(long x, int* p, int* q)\n{\n", "    p = q + x;\n")
STATEMENT_KIND(g_char_cmp, "int f(int x, int c)\n{\n", "    if (c == 'a') x += 1;\n")
STATEMENT_KIND(g_unsigned_suffix, "unsigned f(unsigned x)\n{\n", "    x += 1u;\n")
STATEMENT_KIND(g_hex_mask, "unsigned f(unsigned x)\n{\n", "    x &= 0xff;\n")
STATEMENT_KIND(g_not, "int f(int x)\n{\n", "    x = !x;\n")
STATEMENT_KIND(g_neg, "int f(int x)\n{\n", "    x = -x;\n")
STATEMENT_KIND(g_struct_local_desig, "struct s { int a; int b; long c; };\nint g(struct s*);\nint f(int x)\n{\n", "    { struct s v = { .a = 1, .b = x, .c = 3 }; x += g(&v); }\n")
STATEMENT_KIND(g_struct_local_zero, "struct s { int a; int b; long c; };\nint g(struct s*);\nint f(int x)\n{\n", "    { struct s v = { 0 }; x += g(&v); }\n")
STATEMENT_KIND(g_array_local_zero, "int g(char*);\nint f(int x)\n{\n", "    { char v[256] = { 0 }; x += g(v); }\n")
STATEMENT_KIND(g_array_local_plain, "int g(char*);\nint f(int x)\n{\n", "    { char v[256]; x += g(v); }\n")
STATEMENT_KIND(g_const_local, "int f(int x)\n{\n", "    { const int v = x * 2; x += v; }\n")
STATEMENT_KIND(g_two_decls, "int f(int x)\n{\n", "    { int u = x, v = 3; x += u + v; }\n")
STATEMENT_KIND(g_switch_enum, "enum e { E_A, E_B, E_C };\nint f(int x, enum e k)\n{\n", "    switch (k) { case E_A: x += 1; break; case E_B: x += 2; break; case E_C: x += 3; break; }\n")
STATEMENT_KIND(g_switch_int, "int f(int x, int k)\n{\n", "    switch (k) { case 0: x += 1; break; case 1: x += 2; break; case 2: x += 3; break; }\n")
STATEMENT_KIND(g_switch_char, "int f(int x, int k)\n{\n", "    switch (k) { case 'a': x += 1; break; case 'b': x += 2; break; case 'c': x += 3; break; }\n")
STATEMENT_KIND(g_switch_default, "int f(int x, int k)\n{\n", "    switch (k) { case 0: x += 1; break; default: x += 2; break; }\n")
STATEMENT_KIND(g_cond_call, "int g(int);\nint f(int x)\n{\n", "    if (g(x) && g(x + 1)) x += 1;\n")
STATEMENT_KIND(g_ternary_arg, "int g(int);\nint f(int x)\n{\n", "    x = g(x > 3 ? x : 3);\n")
STATEMENT_KIND(g_struct_assign_member, "struct in { int a; int b; };\nstruct s { struct in u; int k; };\nint f(int x, struct s* p, struct in* q)\n{\n", "    p->u = *q;\n")
STATEMENT_KIND(g_array_of_struct, "struct s { int a; int b; };\nint f(int x, struct s* p)\n{\n", "    p[x].b = p[x + 1].a;\n")
STATEMENT_KIND(g_uchar_index, "int f(int x, unsigned char* p)\n{\n", "    x = p[x & 255] ^ (x >> 8);\n")
STATEMENT_KIND(g_long_long, "long long f(long long x, int y)\n{\n", "    x = x * 1000003 + y;\n")
STATEMENT_KIND(g_size_t_loop, "typedef unsigned long size_t;\nint f(int x, char* p, size_t n)\n{\n", "    for (size_t i = 0; i < n; i++) x += p[i];\n")

static void g_elseif_at(long n, long arms)
{
    for (long i = 0; i < n; i += arms)
    {
        P("int f%ld(int x)\n{\n    int y;\n    if (x == 0) y = 1;\n", i);
        for (long j = 1; j < arms; j += 1) P("    else if (x == %ld) y = %ld;\n", j, j % 1000);
        P("    else y = 0;\n    return y;\n}\n");
    }
}

static void g_elseif250(long n)
{
    g_elseif_at(n, 250);
}

static void g_elseif260(long n)
{
    g_elseif_at(n, 260);
}

static void g_str_table_distinct(long n)
{
    P("const char* t[] =\n{\n");
    for (long i = 0; i < n; i += 1) P("    \"name%ld\",\n", i);
    P("};\n");
}

static void g_str_table_4(long n)
{
    P("const char* t[] =\n{\n");
    for (long i = 0; i < n; i += 4) P("    \"alpha\", \"beta\", \"gamma\", \"delta\",\n");
    P("};\n");
}

static void g_str_struct_table(long n)
{
    P("struct row { const char* name; int value; };\nstruct row t[] =\n{\n");
    for (long i = 0; i < n; i += 1) P("    { \"name%ld\", %ld },\n", i, i % 1000);
    P("};\n");
}

static void g_int_struct_table(long n)
{
    P("struct row { int key; int value; };\nstruct row t[] =\n{\n");
    for (long i = 0; i < n; i += 1) P("    { %ld, %ld },\n", i, i % 1000);
    P("};\n");
}

static void g_fnptr_table(long n)
{
    P("int target(int);\nint (*t[])(int) =\n{\n");
    for (long i = 0; i < n; i += 1) P("    target,\n");
    P("};\n");
}

static void g_addr_table(long n)
{
    P("extern int object;\nint* t[] =\n{\n");
    for (long i = 0; i < n; i += 1) P("    &object,\n");
    P("};\n");
}

static void g_enum_table(long n)
{
    P("enum e { E_A, E_B, E_C, E_D };\nint t[] =\n{\n");
    for (long i = 0; i < n; i += 4) P("    E_A, E_B, E_C, E_D,\n");
    P("};\n");
}

static void g_macro_table(long n)
{
    P("#define K_A 1\n#define K_B 2\n#define K_C 3\n#define K_D 4\nint t[] =\n{\n");
    for (long i = 0; i < n; i += 4) P("    K_A, K_B, K_C, K_D,\n");
    P("};\n");
}

static void g_uchar_table(long n)
{
    P("unsigned char t[] =\n{\n");
    for (long i = 0; i < n; i += 8) P("    0x00, 0x7f, 0x80, 0xff, 0x10, 0x20, 0x30, 0x40,\n");
    P("};\n");
}

static void g_double_table(long n)
{
    P("double t[] =\n{\n");
    for (long i = 0; i < n; i += 4) P("    0.5, 1.25, 3.14159, 1e-3,\n");
    P("};\n");
}

static void g_headers_tail(long n)
{
    // What a small unit pays for its headers: the usual five, then N statements.
    P("#include <stdio.h>\n#include <stdlib.h>\n#include <string.h>\n#include <stdint.h>\n#include <unistd.h>\nint f(int x)\n{\n");
    for (long i = 0; i < n; i += 1) P("    x += %ld;\n", i % 1000);
    P("    return x;\n}\n");
}

typedef struct
{
    const char* name;
    Generator* generate;
    long n;
} Kind;

static const Kind kinds[] =
{
    { "bigfunc", g_bigfunc, 100000 },
    { "funcs", g_funcs, 50000 },
    { "banner", g_banner, 50000 },
    { "boxcomment", g_boxcomment, 50000 },
    { "doccomment", g_doccomment, 100000 },
    { "linecomment", g_linecomment, 50000 },
    { "slashcomment", g_slashcomment, 50000 },
    { "trailcomment", g_trailcomment, 100000 },
    { "trailline", g_trailline, 100000 },
    { "blanklines", g_blanklines, 1000000 },
    { "spaces", g_spaces, 50000 },
    { "tabs", g_tabs, 100000 },
    { "oneline", g_oneline, 100000 },
    { "dense", g_dense, 100000 },
    { "longident", g_longident, 20000 },
    { "longident_use", g_longident_use, 50000 },
    { "ident_use", g_ident_use, 100000 },
    { "ident17_use", g_ident17_use, 100000 },
    { "ident33_use", g_ident33_use, 100000 },
    { "longstring", g_longstring, 10000 },
    { "adjacent", g_adjacent, 50000 },
    { "adjacent_many", g_adjacent_many, 80000 },
    { "bigstring", g_bigstring, 100000 },
    { "samestring", g_samestring, 50000 },
    { "widestring", g_widestring, 50000 },
    { "percent", g_percent, 50000 },
    { "objchain", g_objchain, 5000 },
    { "objchain_use", g_objchain_use, 50000 },
    { "obj_use", g_obj_use, 100000 },
    { "obj_expr_use", g_obj_expr_use, 100000 },
    { "defines", g_defines, 50000 },
    { "defines_fn", g_defines_fn, 50000 },
    { "defundef", g_defundef, 50000 },
    { "redefine_same", g_redefine_same, 50000 },
    { "define_between", g_define_between, 20000 },
    { "nodefine_between", g_nodefine_between, 20000 },
    { "ifdef", g_ifdef, 50000 },
    { "ifndef_skip", g_ifndef_skip, 50000 },
    { "if_expr", g_if_expr, 50000 },
    { "if_long", g_if_long, 20000 },
    { "elif", g_elif, 20000 },
    { "ifnest", g_ifnest, 100 },
    { "bigarg", g_bigarg, 50000 },
    { "manyargs", g_manyargs, 50000 },
    { "fn_use", g_fn_use, 50000 },
    { "fn_nested_def", g_fn_nested_def, 20000 },
    { "fn_arg_macro", g_fn_arg_macro, 50000 },
    { "line_directive", g_line_directive, 50000 },
    { "line_plain", g_line_plain, 50000 },
    { "pragma_pack", g_pragma_pack, 20000 },
    { "pragma_unknown", g_pragma_unknown, 50000 },
    { "pragma_diag", g_pragma_diag, 20000 },
    { "skipped", g_skipped, 100000 },
    { "skipped_nested", g_skipped_nested, 50000 },
    { "has_include", g_has_include, 20000 },
    { "counter", g_counter, 100000 },
    { "file_macro", g_file_macro, 50000 },
    { "func_name", g_func_name, 20000 },
    { "paste_use", g_paste_use, 50000 },
    { "assert_like", g_assert_like, 20000 },
    { "va_opt", g_va_opt, 50000 },
    { "do_while0", g_do_while0, 20000 },
    { "protos", g_protos, 50000 },
    { "protos_unnamed", g_protos_unnamed, 50000 },
    { "protos_extern", g_protos_extern, 50000 },
    { "protos_attr", g_protos_attr, 50000 },
    { "protos_void", g_protos_void, 50000 },
    { "protos_8", g_protos_8, 50000 },
    { "protos_typedef", g_protos_typedef, 50000 },
    { "protos_fnptr", g_protos_fnptr, 50000 },
    { "redeclare", g_redeclare, 50000 },
    { "extern_redeclare", g_extern_redeclare, 100000 },
    { "tentative", g_tentative, 100000 },
    { "externs", g_externs, 100000 },
    { "typedefs", g_typedefs, 100000 },
    { "typedef_chain", g_typedef_chain, 50000 },
    { "typedef_same", g_typedef_same, 50000 },
    { "typedef_use", g_typedef_use, 100000 },
    { "structs", g_structs, 20000 },
    { "structs_typedef", g_structs_typedef, 20000 },
    { "structs_anon", g_structs_anon, 20000 },
    { "struct_forward", g_struct_forward, 100000 },
    { "struct_nest", g_struct_nest, 20000 },
    { "struct_ptr_members", g_struct_ptr_members, 20000 },
    { "unions", g_unions, 20000 },
    { "enums", g_enums, 20000 },
    { "enum_dep", g_enum_dep, 50000 },
    { "enum_flags", g_enum_flags, 50000 },
    { "ptr_types", g_ptr_types, 50000 },
    { "array_types", g_array_types, 50000 },
    { "fn_types", g_fn_types, 50000 },
    { "ptr_depth", g_ptr_depth, 200 },
    { "dims", g_dims, 100 },
    { "globals", g_globals, 100000 },
    { "globals_static", g_globals_static, 100000 },
    { "globals_zero", g_globals_zero, 100000 },
    { "globals_use", g_globals_use, 50000 },
    { "local_statics", g_local_statics, 20000 },
    { "sections", g_sections, 5000 },
    { "section_same", g_section_same, 20000 },
    { "weak", g_weak, 20000 },
    { "alias", g_alias, 20000 },
    { "static_assert", g_static_assert, 50000 },
    { "static_inline", g_static_inline, 50000 },
    { "static_unused", g_static_unused, 50000 },
    { "const_tables", g_const_tables, 50000 },
    { "string_globals", g_string_globals, 50000 },
    { "char_arrays", g_char_arrays, 50000 },
    { "struct_globals", g_struct_globals, 50000 },
    { "struct_designated", g_struct_designated, 50000 },
    { "fnptr_globals", g_fnptr_globals, 50000 },
    { "init_reverse", g_init_reverse, 50000 },
    { "init_forward", g_init_forward, 50000 },
    { "init_range", g_init_range, 100000 },
    { "init_sparse", g_init_sparse, 100000 },
    { "init_zero", g_init_zero, 100000 },
    { "bss", g_bss, 100000 },
    { "init_nested", g_init_nested, 200000 },
    { "init_flat2d", g_init_flat2d, 200000 },
    { "init_structs_nested", g_init_structs_nested, 50000 },
    { "init_structs_desig", g_init_structs_desig, 50000 },
    { "init_union", g_init_union, 50000 },
    { "init_chars", g_init_chars, 50000 },
    { "init_local_array", g_init_local_array, 20000 },
    { "init_local_struct", g_init_local_struct, 20000 },
    { "init_local_big", g_init_local_big, 100000 },
    { "init_local_string", g_init_local_string, 20000 },
    { "compound_literal", g_compound_literal, 20000 },
    { "float_table", g_float_table, 200000 },
    { "bool_table", g_bool_table, 200000 },
    { "ptr_table_null", g_ptr_table_null, 200000 },
    { "sizeof_table", g_sizeof_table, 100000 },
    { "addr_offset_table", g_addr_offset_table, 50000 },
    { "string_table_same", g_string_table_same, 100000 },
    { "locals", g_locals, 20000 },
    { "locals_use", g_locals_use, 20000 },
    { "blocks", g_blocks, 50000 },
    { "blocks_shadow", g_blocks_shadow, 50000 },
    { "nest_blocks", g_nest_blocks, 100 },
    { "nest_parens", g_nest_parens, 100 },
    { "parens", g_parens, 50000 },
    { "nest_if", g_nest_if, 100 },
    { "else_if", g_else_if, 20000 },
    { "ifs", g_ifs, 50000 },
    { "if_else", g_if_else, 50000 },
    { "if_and", g_if_and, 50000 },
    { "ternary", g_ternary, 50000 },
    { "ternary_chain", g_ternary_chain, 100 },
    { "returns", g_returns, 50000 },
    { "goto_cleanup", g_goto_cleanup, 50000 },
    { "goto_distinct", g_goto_distinct, 20000 },
    { "goto_back", g_goto_back, 20000 },
    { "loops", g_loops, 20000 },
    { "while_loops", g_while_loops, 20000 },
    { "do_loops", g_do_loops, 20000 },
    { "nest_loops", g_nest_loops, 50 },
    { "breaks", g_breaks, 50000 },
    { "continues", g_continues, 50000 },
    { "small_switches", g_small_switches, 40000 },
    { "switch_fall", g_switch_fall, 50000 },
    { "switch_sparse", g_switch_sparse, 20000 },
    { "switch_reverse", g_switch_reverse, 20000 },
    { "calls4", g_calls4, 50000 },
    { "calls0", g_calls0, 100000 },
    { "calls8", g_calls8, 50000 },
    { "calls_double", g_calls_double, 50000 },
    { "calls_variadic", g_calls_variadic, 50000 },
    { "calls_struct", g_calls_struct, 50000 },
    { "calls_struct_small", g_calls_struct_small, 50000 },
    { "calls_struct_return", g_calls_struct_return, 50000 },
    { "calls_pointer", g_calls_pointer, 50000 },
    { "calls_member", g_calls_member, 50000 },
    { "calls_nested", g_calls_nested, 20000 },
    { "call_args", g_call_args, 100 },
    { "call_depth", g_call_depth, 50 },
    { "calls_distinct", g_calls_distinct, 20000 },
    { "calls_static", g_calls_static, 20000 },
    { "calls_forward", g_calls_forward, 20000 },
    { "calls_implicit_convert", g_calls_implicit_convert, 50000 },
    { "member_chain", g_member_chain, 100 },
    { "members", g_members, 50000 },
    { "members_dot", g_members_dot, 50000 },
    { "array_index", g_array_index, 50000 },
    { "array_2d", g_array_2d, 50000 },
    { "deref", g_deref, 50000 },
    { "incdec", g_incdec, 50000 },
    { "incs", g_incs, 100000 },
    { "compound_assign", g_compound_assign, 30000 },
    { "arith", g_arith, 50000 },
    { "divide", g_divide, 30000 },
    { "divide_var", g_divide_var, 50000 },
    { "long_arith", g_long_arith, 50000 },
    { "mixed_width", g_mixed_width, 30000 },
    { "unsigned_compare", g_unsigned_compare, 30000 },
    { "float_stmt", g_float_stmt, 50000 },
    { "float_single", g_float_single, 50000 },
    { "float_convert", g_float_convert, 30000 },
    { "float_compare", g_float_compare, 50000 },
    { "long_double", g_long_double, 50000 },
    { "struct_copy", g_struct_copy, 50000 },
    { "struct_copy_big", g_struct_copy_big, 50000 },
    { "bitfields", g_bitfields, 30000 },
    { "casts_ptr", g_casts_ptr, 30000 },
    { "sizeofs", g_sizeofs, 30000 },
    { "offsetof", g_offsetof, 30000 },
    { "comma", g_comma, 50000 },
    { "logical", g_logical, 50000 },
    { "string_index", g_string_index, 50000 },
    { "address_of", g_address_of, 50000 },
    { "builtin_expect", g_builtin_expect, 50000 },
    { "builtin_memcpy", g_builtin_memcpy, 50000 },
    { "memcpy", g_memcpy, 50000 },
    { "strlen_literal", g_strlen_literal, 50000 },
    { "bswap", g_bswap, 30000 },
    { "void_cast", g_void_cast, 50000 },
    { "empty_stmt", g_empty_stmt, 100000 },
    { "volatile", g_volatile, 50000 },
    { "global_rw", g_global_rw, 50000 },
    { "global_array", g_global_array, 50000 },
    { "thread_local", g_thread_local, 50000 },
    { "params8", g_params8, 20000 },
    { "params_struct", g_params_struct, 20000 },
    { "fn_void", g_fn_void, 50000 },
    { "fn_locals", g_fn_locals, 20000 },
    { "fn_loop", g_fn_loop, 20000 },
    { "fn_static_local", g_fn_static_local, 20000 },
    { "fn_knr", g_fn_knr, 50000 },
    { "fn_attr", g_fn_attr, 20000 },
    { "fn_big_frame", g_fn_big_frame, 20000 },
    { "recursion_names", g_recursion_names, 20000 },
    { "def_dec", g_def_dec, 20000 },
    { "def_small", g_def_small, 20000 },
    { "def_hex", g_def_hex, 20000 },
    { "def_hex8", g_def_hex8, 20000 },
    { "def_paren", g_def_paren, 20000 },
    { "def_neg", g_def_neg, 20000 },
    { "def_empty", g_def_empty, 20000 },
    { "def_str", g_def_str, 20000 },
    { "def_alias", g_def_alias, 20000 },
    { "def_expr", g_def_expr, 20000 },
    { "def_cast", g_def_cast, 20000 },
    { "def_fn1", g_def_fn1, 20000 },
    { "def_fn2", g_def_fn2, 20000 },
    { "def_fn_call", g_def_fn_call, 20000 },
    { "def_comment", g_def_comment, 20000 },
    { "def_word", g_def_word, 20000 },
    { "enum_plain", g_enum_plain, 20000 },
    { "enum_valued", g_enum_valued, 20000 },
    { "if_num", g_if_num, 20000 },
    { "if_name", g_if_name, 20000 },
    { "if_defined", g_if_defined, 20000 },
    { "ifdef_else", g_ifdef_else, 20000 },
    { "decl_only", g_decl_only, 20000 },
    { "null_cmp", g_null_cmp, 50000 },
    { "zero_cmp", g_zero_cmp, 50000 },
    { "not_cmp", g_not_cmp, 50000 },
    { "null_assign", g_null_assign, 50000 },
    { "zero_assign", g_zero_assign, 50000 },
    { "null_arg", g_null_arg, 50000 },
    { "zero_arg", g_zero_arg, 50000 },
    { "ptr_arg", g_ptr_arg, 50000 },
    { "str_arg", g_str_arg, 50000 },
    { "str_assign", g_str_assign, 50000 },
    { "str64_arg", g_str64_arg, 50000 },
    { "cast_typedef", g_cast_typedef, 50000 },
    { "cast_plain", g_cast_plain, 50000 },
    { "cast_none", g_cast_none, 50000 },
    { "enum_use", g_enum_use, 50000 },
    { "const_use", g_const_use, 50000 },
    { "static_const_use", g_static_const_use, 50000 },
    { "local_use", g_local_use, 50000 },
    { "assign_neg", g_assign_neg, 50000 },
    { "assign_pos", g_assign_pos, 50000 },
    { "ret_neg", g_ret_neg, 50000 },
    { "ret_pos", g_ret_pos, 50000 },
    { "ret_zero", g_ret_zero, 50000 },
    { "cmp_neg", g_cmp_neg, 50000 },
    { "cmp_pos", g_cmp_pos, 50000 },
    { "cmp_lt0", g_cmp_lt0, 50000 },
    { "for_c99", g_for_c99, 20000 },
    { "for_c89", g_for_c89, 20000 },
    { "for_braces", g_for_braces, 20000 },
    { "while_plain", g_while_plain, 20000 },
    { "block_plain", g_block_plain, 50000 },
    { "block_two", g_block_two, 50000 },
    { "block_decl", g_block_decl, 50000 },
    { "no_block_two", g_no_block_two, 50000 },
    { "if_block", g_if_block, 50000 },
    { "if_block_decl", g_if_block_decl, 50000 },
    { "if_noblock", g_if_noblock, 50000 },
    { "sizeof_array", g_sizeof_array, 50000 },
    { "bmemcpy_declared", g_bmemcpy_declared, 50000 },
    { "bmemset", g_bmemset, 50000 },
    { "bstrlen", g_bstrlen, 50000 },
    { "babs", g_babs, 50000 },
    { "bfabs", g_bfabs, 50000 },
    { "bsqrt", g_bsqrt, 50000 },
    { "bmemcmp", g_bmemcmp, 50000 },
    { "bconstant_p", g_bconstant_p, 50000 },
    { "bunreachable", g_bunreachable, 50000 },
    { "bprintf", g_bprintf, 50000 },
    { "printf_plain", g_printf_plain, 50000 },
    { "printf_d", g_printf_d, 50000 },
    { "puts_str", g_puts_str, 50000 },
    { "user_str", g_user_str, 50000 },
    { "fprintf_stderr", g_fprintf_stderr, 50000 },
    { "strcmp_chain", g_strcmp_chain, 50000 },
    { "user_cmp_chain", g_user_cmp_chain, 50000 },
    { "glibc_assert", g_glibc_assert, 20000 },
    { "musl_assert", g_musl_assert, 20000 },
    { "errno_use", g_errno_use, 50000 },
    { "bool_use", g_bool_use, 50000 },
    { "va_arg", g_va_arg, 50000 },
    { "ptr_diff", g_ptr_diff, 50000 },
    { "ptr_add", g_ptr_add, 50000 },
    { "char_cmp", g_char_cmp, 50000 },
    { "unsigned_suffix", g_unsigned_suffix, 50000 },
    { "hex_mask", g_hex_mask, 50000 },
    { "not", g_not, 50000 },
    { "neg", g_neg, 50000 },
    { "struct_local_desig", g_struct_local_desig, 20000 },
    { "struct_local_zero", g_struct_local_zero, 20000 },
    { "array_local_zero", g_array_local_zero, 20000 },
    { "array_local_plain", g_array_local_plain, 20000 },
    { "const_local", g_const_local, 50000 },
    { "two_decls", g_two_decls, 50000 },
    { "switch_enum", g_switch_enum, 20000 },
    { "switch_int", g_switch_int, 20000 },
    { "switch_char", g_switch_char, 20000 },
    { "switch_default", g_switch_default, 20000 },
    { "cond_call", g_cond_call, 50000 },
    { "ternary_arg", g_ternary_arg, 50000 },
    { "struct_assign_member", g_struct_assign_member, 50000 },
    { "array_of_struct", g_array_of_struct, 50000 },
    { "uchar_index", g_uchar_index, 50000 },
    { "long_long", g_long_long, 50000 },
    { "size_t_loop", g_size_t_loop, 20000 },
    { "elseif250", g_elseif250, 50000 },
    { "elseif260", g_elseif260, 52000 },
    { "str_table_distinct", g_str_table_distinct, 50000 },
    { "str_table_4", g_str_table_4, 100000 },
    { "str_struct_table", g_str_struct_table, 50000 },
    { "int_struct_table", g_int_struct_table, 50000 },
    { "fnptr_table", g_fnptr_table, 50000 },
    { "addr_table", g_addr_table, 50000 },
    { "enum_table", g_enum_table, 100000 },
    { "macro_table", g_macro_table, 100000 },
    { "uchar_table", g_uchar_table, 200000 },
    { "double_table", g_double_table, 100000 },
    { "headers_tail", g_headers_tail, 20000 },
};

int main(int argc, char** argv)
{
    int result = 1;
    long count = (long)(sizeof kinds / sizeof kinds[0]);
    if (argc == 2 && strcmp(argv[1], "list") == 0)
    {
        for (long i = 0; i < count; i += 1) printf("%s %ld\n", kinds[i].name, kinds[i].n);
        result = 0;
    }
    else if (argc == 3)
    {
        long n = strtol(argv[2], 0, 10);
        for (long i = 0; i < count; i += 1)
        {
            if (strcmp(argv[1], kinds[i].name) == 0)
            {
                static char buffer[1 << 20];
                setvbuf(stdout, buffer, _IOFBF, sizeof buffer);
                kinds[i].generate(n);
                result = 0;
            }
        }
    }
    if (result != 0) fprintf(stderr, "usage: gen list | gen KIND N\n");
    return result;
}
