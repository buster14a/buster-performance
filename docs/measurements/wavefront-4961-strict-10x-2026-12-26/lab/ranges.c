// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Untimed adversarial input for tests of the source/header arena and
// first-use table layouts. Run in an empty scratch subdirectory.
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void check(int ok)
{
    if (!ok)
    {
        fputs("range generator failed\n", stderr);
        exit(1);
    }
}

static FILE* create(const char* name)
{
    FILE* f = fopen(name, "wb");
    check(f != NULL);
    return f;
}

static void pad(FILE* f, long size)
{
    long count = size - ftell(f);
    check(count >= 5);
    fputs("/*", f);
    for (long i = 0; i < count - 5; ++i)
    {
        fputc('p', f);
    }
    fputs("*/\n", f);
    check(ftell(f) == size);
    check(fclose(f) == 0);
}

static void define_types(FILE* f, int first, int count)
{
    for (int k = first; k < first + count; ++k)
    {
        fprintf(f, "#define VALUE_BETWEEN_THE_FILES_%06d (%du)\n", k, 1 + k);
        fprintf(f, "struct pending_decl_in_header_number_%06d {"
                   "int member_at_the_beginning_%06d; "
                   "long member_in_the_middle_of_the_structure_%06d;"
                   "unsigned short j%d,a,b,c,d,e; };\n", k, k, k, k);
    }
    for (int k = first + count - 1; k >= first; --k)
    {
        fprintf(f, "#if !defined(VALUE_BETWEEN_THE_FILES_%06d) || VALUE_BETWEEN_THE_FILES_%06d != %d\n"
                   "#error missing\n#endif\n", k, k, k + 1);
    }
}

static void inspect(FILE* f, int k, int each)
{
    fprintf(f, "{struct pending_decl_in_header_number_%06d s = { -%d, VALUE_BETWEEN_THE_FILES_%06d, %d,1,2,3,4,5 };"
               " sum += s.member_at_the_beginning_%06d + s.member_in_the_middle_of_the_structure_%06d + s.j%d + s.e - s.a - 4;"
               "if (remote_%02d(&s,%d)!=%d) return -1;}\n",
            k, k, k, k, k, k, k, k / each, k % each, k + 1);
}

static void primary(int n, int each, int cut, long size)
{
    char name[64];
    snprintf(name, sizeof(name), "u%d_%ld.c", n, size);
    FILE* f = create(name);
    // Hide the include directive from the size guess in the driver with
    // a valid line splice. A size hint is never a capacity guarantee.
    fprintf(f, "#%s \"cascade%d.h\"\n", cut ? "inc\\\nlude" : "include", n);
    fprintf(f, "#line 301 \"spelling_test.c\"\n"
               "int main(void){ if (__LINE__!=301||__FILE__[0]!='s') return 1;\n"
               "long sum = ledger(); return sum != %ldL; }\n",
            (long)n * (each * (long)n + 1) * each / 2);
    pad(f, size);
}

static void write_headers(int n, int each)
{
    char name[64];
    snprintf(name, sizeof(name), "cascade%d.h", n);
    FILE* all = create(name);
    for (int i = 0; i < n; ++i)
    {
        snprintf(name, sizeof(name), "layer%02d.h", i);
        FILE* f = create(name);
        fprintf(f, "#ifndef SEEN_LAYER%02d\n#define SEEN_LAYER%02d\n", i, i);
        define_types(f, i * each, each);
        fprintf(f, "#line %d \"virtual_layer%d.h\"\n"
                   "static int check_%d(void) {return __FILE__[0]!='v'||__LINE__!=%d;}\n"
                   "#endif\n", 300 + i, i, i, 300 + i);
        pad(f, 65535 - (i % 5));
        fprintf(all, "#include \"%s\"\n", name);
        if (i == n / 2)
        {
            fputs("#include \"mapped.h\"\n", all);
        }
    }
    // Touch fields across unrelated declaring types before the definitions
    // of the other functions. A hit in a tiny recent cache masks the change
    // to the larger member directory.
    for (int i = 0; i < n; ++i)
    {
        fprintf(all, "long remote_%02d(void* base, int k){\n", i);
        for (int j = 0; j < each; ++j)
        {
            int k = i * each + j;
            fprintf(all, "if(k==%d)return ((struct pending_decl_in_header_number_%06d*)base)->member_in_the_middle_of_the_structure_%06d;\n",
                    j, k, k);
        }
        fputs("return -1;}\n", all);
    }
    // Read the long names in a different order well after insertion.
    for (int i = n - 1; i >= 0; --i)
    {
        fprintf(all, "#include \"layer%02d.h\"\n", i);
    }
    for (int i = n - 1; i >= 0; --i)
    {
        fprintf(all, "static long part_%d(void) {long sum = 0; if (check_%d()) return -1;\n", i, i);
        for (int j = 0; j < each; j += 1)
        {
            inspect(all, i * each + (j * 47) % each, each);
        }
        int k = i * each + 2;
        fprintf(all, "#undef VALUE_BETWEEN_THE_FILES_%06d\n"
                     "#ifdef VALUE_BETWEEN_THE_FILES_%06d\n#error leftover\n#endif\n"
                     "#define VALUE_BETWEEN_THE_FILES_%06d (17)\n"
                     "if (VALUE_BETWEEN_THE_FILES_%06d != 17) return -1; return sum;}\n", k, k, k, k);
    }
    fputs("static long ledger(void) {long sum = 0;\n", all);
    for (int i = 0; i < n; ++i)
    {
        fprintf(all, "sum += part_%d();\n", i);
    }
    fputs("return sum + mapped_check();}\n", all);
    check(fclose(all) == 0);
    primary(n, each, 1, 512L);
    primary(n, each, 0, 16383L);
    primary(n, each, 0, 16384L);
    primary(n, each, 0, 65535L);
    primary(n, each, 0, 65536L);
    primary(n, each, 0, 65537L);
}

int main(void)
{
    FILE* f = create("mapped.h");
    fputs("#line 801 \"mapped_sentinel.h\"\n"
          "static long mapped_check(void) {return __FILE__[0]!='m'||__LINE__!=801;}\n", f);
    pad(f, 262143L);
    write_headers(1, 120);
    write_headers(6, 120);
    write_headers(26, 120);
    write_headers(60, 120);
    return 0;
}
