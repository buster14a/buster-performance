// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Compile a shared header with two different meanings for its prerequisites.
// Usage from an empty output directory: contexts /path/to/parent /path/to/head
#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

typedef struct
{
    const char* name;
    const char* good;
    const char* bad;
    const char* header;
} Probe;

static const Probe tests[] = {
    { "object", "typedef int T;", "typedef double T;", "extern T *no_use;\nextern int *no_use;" },
    { "assert", "typedef int T;", "typedef double T;", "_Static_assert(sizeof(T)==4, \"unexpected type\");" },
    { "callback", "typedef int T;", "typedef double T;", "typedef T (*F)(int);\nextern F handler;\nextern int (*handler)(int);" },
    { "incomplete", "typedef struct S { int i; } T;", "typedef struct S T;", "struct Other { T v; };" },
    { "bitfield", "typedef int T;", "typedef unsigned char T;", "struct Other { T v:12; };" },
    { "bound", "enum { N = 2 };", "enum { N = -1 };", "extern int array[N];" },
    { "pack", "#pragma pack(1)", "#pragma pack(4)", "struct S { char c; int v; };\n_Static_assert(sizeof(struct S)==5, \"unexpected size\");" },
    { "element", "typedef int T;", "typedef void T;", "extern T array[5];" },
    { "transitive", "typedef struct S { int x; } T;", "typedef struct S { char x; } T;", "typedef T Item;\nstruct Holder { Item item; };\n_Static_assert(sizeof(struct Holder)==4, \"unexpected layout\");" },
    { "nested", "enum { N = 2 };", "enum { N = 3 };", "typedef int A[N];\nextern A *p;\nextern int (*p)[2];" },
    { "prior", "extern int array[2];", "extern int array[3];", "extern int array[2];" },
    { "enum", "enum { zero = 0 };", "enum { one = 1 };", "enum { one = 1 };" },
};

static void check(bool ok, const char* cause)
{
    if (!ok)
    {
        fprintf(stderr, "context control failed: %s\n", cause);
        exit(2);
    }
}

static void emit(const char* file, const char* text, bool unit)
{
    FILE* f = fopen(file, "wx");
    check(f != NULL, file);
    fprintf(f, "%s\n", text);
    if (unit)
    {
        fputs("#include \"shared.h\"\nint never_use(void) { return 1; }\n", f);
    }
    check(!ferror(f) && fclose(f) == 0, file);
}

static int compile(const Probe* probe, const char* dir, const char* bin, unsigned seq, const char* level, const char* tile)
{
    const char* first = (seq & 1u) ? "bad.c" : "good.c";
    const char* second = seq == 2u ? "bad.c" : seq == 3u ? "good.c" : NULL;
    check(!mkdir(dir, 0700) && !chdir(dir), dir);
    emit("good.c", probe->good, true);
    emit("bad.c", probe->bad, true);
    emit("shared.h", probe->header, false);
    const pid_t pid = fork();
    check(pid >= 0, "fork");
    if (!pid)
    {
        if (!freopen("diagnostic", "w", stderr)) _exit(125);
        if (tile)
            execl(bin, bin, "-std=c17", "-Werror", "-pedantic-errors", level, "--tile-target", tile,
                  "-c", first, second, (char*)NULL);
        else
            execlp(bin, bin, "-std=c17", "-Werror", "-pedantic-errors", level, "-c", first, (char*)NULL);
        _exit(125);
    }
    int status = 0;
    check(waitpid(pid, &status, 0) == pid && WIFEXITED(status) && WEXITSTATUS(status) <= 1, bin);
    check(!chdir(".."), "chdir");
    return WEXITSTATUS(status);
}

static bool exists(const char* name)
{
    if (!access(name, F_OK)) return true;
    check(errno == ENOENT, name);
    return false;
}

static void identical(const char* a, const char* b)
{
    FILE* f = fopen(a, "rb");
    FILE* g = fopen(b, "rb");
    check(f && g, b);
    int x;
    do
    {
        x = fgetc(f);
        check(fgetc(g) == x, b);
    } while (x != EOF);
    check(!ferror(f) && !ferror(g) && !fclose(f) && !fclose(g), a);
}

int main(int argc, char** argv)
{
    check(argc == 3 && argv[1][0] == '/' && argv[2][0] == '/', "supply two absolute paths");
    const char* shape[] = { "good", "bad", "good_bad", "bad_good" };
    puts("case\tlevel\ttile\torder\tparent\thead\tgood_object\tbad_object\tmatching_diagnostic");
    for (unsigned k = 0; k < sizeof(tests)/sizeof(*tests); ++k)
    {
        const Probe* p = tests + k;
        check(!mkdir(p->name, 0700) && !chdir(p->name), p->name);
        for (unsigned s = 0; s < 2; ++s)
        {
            check(compile(p, s ? "gcc-bad" : "gcc-good", "gcc", s, "-O2", NULL) == (int)s, "GCC");
            check(compile(p, s ? "clang-bad" : "clang-good", "clang", s, "-O2", NULL) == (int)s, "Clang");
        }
        int first_error = -1;
        for (unsigned l = 1; l <= 2; ++l)
        {
            for (unsigned t = 0; t <= 64; t += 64)
            {
                const char* level = l == 1 ? "-O1" : "-O2";
                const char* tile = t ? "64" : "0";
                char dir[64];
                snprintf(dir, sizeof(dir), "level%u-tile%u", l, t);
                check(!mkdir(dir, 0700) && !chdir(dir), dir);
                for (unsigned s = 0; s < 4; ++s)
                {
                    check(!mkdir(shape[s], 0700) && !chdir(shape[s]), shape[s]);
                    const int a = compile(p, "base", argv[1], s, level, tile);
                    const int b = compile(p, "head", argv[2], s, level, tile);
                    if (first_error == -1 && s == 1) first_error = a;
                    check(b == a && a == (s ? first_error : 0), "unexpected exit");
                    identical("base/diagnostic", "head/diagnostic");
                    struct stat st;
                    check(!stat("head/diagnostic", &st) && (st.st_size > 0) == (b != 0), "diagnostic");
                    if (s >= 2) identical("../bad/base/diagnostic", "head/diagnostic");
                    const bool good = exists("base/good.o");
                    const bool bad = exists("base/bad.o");
                    check(good == exists("head/good.o") && bad == exists("head/bad.o"), "object set");
                    check((s == 3 && b) || good == (s != 1), "good object");
                    check(bad == (s != 0 && b == 0), "bad object");
                    if (good)
                    {
                        identical("base/good.o", "head/good.o");
                        identical("../good/base/good.o", "head/good.o");
                    }
                    if (bad)
                    {
                        identical("base/bad.o", "head/bad.o");
                        identical("../bad/base/bad.o", "head/bad.o");
                    }
                    printf("%s\t%u\t%u\t%s\t%d\t%d\t%u\t%u\t1\n", p->name, l, t, shape[s], a, b,
                           (unsigned)good, (unsigned)bad);
                    check(!chdir(".."), "from sequence");
                }
                check(!chdir(".."), "from level");
            }
        }
        check(!chdir(".."), "from case");
    }
    return ferror(stdout) ? 2 : 0;
}
