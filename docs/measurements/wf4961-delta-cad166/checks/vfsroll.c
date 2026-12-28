// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md in Buster.
// Supply absolute executable paths. Each run creates a private fixture directory.
#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

static void check(bool valid)
{
    if (!valid)
    {
        fprintf(stderr, "fixture failed, errno %d\n", errno);
        exit(2);
    }
}

static void write_header(const char* path, unsigned slot, unsigned value)
{
    FILE* const file = fopen(path, "wb");
    check(file != NULL);
    fprintf(file, "#pragma once\nstatic const int h%u = %u;\n", slot, value);
    check(fclose(file) == 0);
}

static char paths[64][16];

static void setup(void)
{
    char path[160];
    for (unsigned d = 0; d < 64; d += 1)
    {
        snprintf(paths[d], sizeof(paths[d]), "path-%02u", d);
        check(mkdir(paths[d], 0700) == 0);
        check(chdir(paths[d]) == 0);
        check(mkdir("deep", 0700) == 0);
        check(mkdir("dir.h", 0700) == 0);
        snprintf(path, sizeof(path), "hit-%u.h", d);
        write_header(path, 100 + d, d);
        write_header("target.h", 1, d);
        check(symlink("target.h", "alias.h") == 0);
        write_header("deep/more.h", 2, d + 128);
        write_header(".hidden.h", 3, d + 512);
        if (d % 5 == 0)
        {
            FILE* const file = fopen("bridge.h", "wb");
            check(file != NULL);
            fprintf(file, "enum { bridge%u = %u };\n", d, d);
            for (unsigned i = 0; i < 6; i += 1)
            {
                fprintf(file, "#if __has_include(\"cur-%u.h\")\n#error unexpected\n#endif\n", i);
            }
            fputs("#if __has_include_next(<bridge.h>)\n#include_next <bridge.h>\n#endif\n", file);
            check(fclose(file) == 0);
        }
        if (d % 3 == 1)
        {
            write_header("fall.h", 4, d);
        }
        else
        {
            check(mkdir("fall.h", 0700) == 0);
        }
        for (unsigned i = 0; i < d * 2; i += 1)
        {
            snprintf(path, sizeof(path), "filler-%03u-suffix-with-long-spelling.h", i);
            write_header(path, 500 + i, i);
        }
        check(chdir("..") == 0);
    }
    for (unsigned i = 0u; i < 160u; i += 1u)
    {
        char target[120];
        snprintf(target, sizeof(target), "common-%03u.h", i);
        FILE* const file = fopen(target, "wb");
        check(file != NULL);
        if (i % 3u == 1u)
        {
            fputs("#pragma once\n", file);
        }
        else
        {
            fprintf(file, "#ifndef GLOBAL_%u\n#define GLOBAL_%u\n", i, i);
        }
        fprintf(file, "enum {member%u = %u};\n", i, i);
        if (i % 9u == 4u)
        {
            fprintf(file, "#include \"common-%03u.h\"\n", i-1u);
        }
        if (i % 3u != 1u)
        {
            fputs("#endif\n",file);
        }
        check(fclose(file) == 0);
        snprintf(path, sizeof(path), "copy-%03u.h", i);
        check(symlink(target, path) == 0);
    }
}

static unsigned prepare(char** args, unsigned index)
{
    static const unsigned sizes[] = { 1, 2, 4, 7, 8, 9, 15, 16, 20, 31, 32, 33, 40, 55, 62, 63, 64 };
    const unsigned n = sizes[index % 17];
    const unsigned shift = (index / 17) % 64;
    const unsigned q = index % 4 == 0 ? n / 4 : 0;
    unsigned k = 1;
    args[k++] = "-c";
    args[k++] = "-std=gnu11";
    args[k++] = "-nostdinc";
    args[k++] = "-MD";
    args[k++] = "-MF";
    args[k++] = "unit.d";
    for (unsigned i = 0; i < n; i += 1)
    {
        const unsigned d = (shift + 13 * i) % 64;
        args[k++] = i < q ? "-iquote" : i < n / 2 ? "-I" : i < (n * 3 + 3) / 4 ? "-isystem" : "-idirafter";
        args[k++] = i + 1 < n && (index + i) % 43 == 7 ? "absent-path" : paths[d];
    }
    args[k++] = "unit.c";
    args[k++] = "-o";
    args[k++] = "unit.o";
    args[k] = NULL;
    FILE* const file = fopen("unit.c", "wb");
    check(file != NULL);
    for (unsigned j = 0; j < (index % 12); j += 1)
    {
        fprintf(file, "#if __has_include(<absent-%u.h>)\n#error absent\n#endif\n", j);
    }
    const unsigned headers = index%11u == 5u ? 160u : 39u + (index%53u);
    for (unsigned i = 0; i < headers; i += 1u)
    {
        const unsigned which = (i*37u + index)%160u;
        fprintf(file, "#include \"%s-%03u.h\"\n", (index+i)%5u ? "common" : "copy", which);
    }
    const unsigned first = index%160u;
    fprintf(file, "#include \"common-%03u.h\"\n#include \"copy-%03u.h\"\n", first, first);
    fprintf(file, "int member(void) {return member%u;}\n",first);
    const unsigned last = (shift + 13 * (n - 1)) % 64;
    fprintf(file, "#include <hit-%u.h>\n", last);
    fputs("#if __has_include(<bridge.h>)\n#include <bridge.h>\n#endif\n", file);
    fputs("#if __has_include(<fall.h>)\n#include <fall.h>\n#endif\n", file);
    if ((index & 1) != 0)
    {
        fputs("#include \"target.h\"\n#include \"alias.h\"\n", file);
    }
    else
    {
        fputs("#include <target.h>\n#include <alias.h>\n", file);
    }
    fputs("#include <deep/more.h>\n#include <./.hidden.h>\n", file);
    fprintf(file, "int f(void) {return h%u + h1 + h2 + h3;}\n", last + 100);
    if (index % 9 == 4)
    {
        fputs("#include <dir.h>\n", file);
    }
    if (index % 13 == 0)
    {
        fputs("#include \"nosuch-include.h\"\n", file);
    }
    check(fclose(file) == 0);
    return n;
}

static int compile(char** args)
{
    int status = 0;
    const pid_t child = fork();
    check(child >= 0);
    if (child == 0)
    {
        const int file = open("unit.err", O_WRONLY | O_TRUNC | O_CREAT, 0600);
        if (file < 0 || dup2(file, 2) != 2 || dup2(file, 1) != 1)
        {
            _exit(126);
        }
        close(file);
        alarm(5);
        execv(args[0], args);
        _exit(127);
    }
    check(waitpid(child, &status, 0) == child && WIFEXITED(status) && WEXITSTATUS(status) <= 1);
    return WEXITSTATUS(status);
}

static bool same(const char* a, const char* b)
{
    FILE* const left = fopen(a, "rb");
    FILE* const right = fopen(b, "rb");
    bool equal = (left == NULL) == (right == NULL);
    if (equal && left != NULL)
    {
        int c;
        do
        {
            c = getc(left);
            equal = getc(right) == c;
        } while (equal && c != EOF);
        equal = equal && !ferror(left) && !ferror(right);
    }
    if (left != NULL)
    {
        check(fclose(left) == 0);
    }
    if (right != NULL)
    {
        check(fclose(right) == 0);
    }
    return equal;
}

int main(int argc, char** argv)
{
    check(argc == 4 && argv[1][0] == '/' && argv[2][0] == '/');
    const unsigned total = (unsigned)strtoul(argv[3], NULL, 10);
    char path[] = "includes.XXXXXX";
    check(mkdtemp(path) != NULL && chdir(path) == 0);
    setup();
    unsigned accepted = 0;
    const char* const files[] = { "unit.o", "unit.d", "unit.err" };
    const char* const copies[] = { "ref.o", "ref.d", "ref.err" };
    for (unsigned i = 0; i < total; i += 1)
    {
        char* args[156];
        const unsigned n = prepare(args, i);
        args[0] = argv[1];
        const int a = compile(args);
        for (unsigned j = 0; j < 3; j += 1)
        {
            check(rename(files[j], copies[j]) == 0 || (a != 0 && errno == ENOENT));
        }
        args[0] = argv[2];
        const int b = compile(args);
        for (unsigned j = 0; j < 3; j += 1)
        {
            if (a != b || !same(files[j], copies[j]))
            {
                fprintf(stderr, "Mismatch %s case %u dirs %u %s status %d/%d\n", path, i, n, files[j], a, b);
                exit(1);
            }
            check(unlink(files[j]) == 0 || errno == ENOENT);
            check(unlink(copies[j]) == 0 || errno == ENOENT);
        }
        accepted += a == 0;
    }
    printf("vfsroll %u units, %u accepted %u diagnosed, all identical\n", total, accepted, total - accepted);
    return 0;
}
