// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Run from an empty scratch directory. Use absolute paths to the inputs.
#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

static void require(bool ok, const char* reason)
{
    if (!ok)
    {
        fprintf(stderr, "diagnostics control: %s\n", reason);
        exit(2);
    }
}

static int compile(const char* driver, const char* level, const char* tile, const char* obj, const char* log)
{
    require(access(obj, F_OK) != 0 && errno == ENOENT, "expected a fresh output path");
    pid_t child = fork();
    require(child >= 0, "fork");
    if (!child)
    {
        if (freopen(log, "w", stderr))
        {
            execl(driver, driver, "-std=c17", level, "--tile-target", tile, "-w", "-c", "probe.c", "-o", obj, (char*)0);
        }
        _exit(125);
    }
    int status = 0;
    require(waitpid(child, &status, 0) == child && WIFEXITED(status) && WEXITSTATUS(status) <= 1, driver);
    int error = WEXITSTATUS(status);
    if (error)
    {
        require(access(obj, F_OK) != 0 && errno == ENOENT, "error left an object");
    }
    return error;
}

static bool identical(const char* a, const char* b, const char* message)
{
    static char x[65536], y[65536];
    FILE* f = fopen(a, "rb");
    FILE* g = fopen(b, "rb");
    require(f && g, "missing output");
    size_t n = fread(x, 1, sizeof(x)-1u, f);
    size_t m = fread(y, 1, sizeof(y)-1u, g);
    require(feof(f) && feof(g) && !ferror(f) && !ferror(g) && !fclose(f) && !fclose(g), "output too large or read error");
    x[n] = 0;
    return n == m && !memcmp(x, y, n) && (message ? strstr(x, message) != NULL : n > 0u);
}

// Keep the pinned manifest size explicit for both archived comparisons.
#ifndef EXPECTED_PAIRS
#define EXPECTED_PAIRS 53u
#endif

int main(int argc, char* argv[])
{
    require(argc == 4, "pairs CLAUSES PARENT HEAD");
    FILE* manifest = fopen(argv[1], "r");
    require(manifest && access("probe.c", F_OK) != 0 && errno == ENOENT, "check manifest and use a new directory");
    FILE* c = fopen("probe.c", "w");
    require(c != NULL, "create source");
    for (unsigned i = 0; i < 18; ++i)
    {
        fprintf(c, "extern int pad_%u;\n", i);
    }
    fputs("#include \"pair.h\"\nint unrelated(void) { return 0; }\n", c);
    require(!ferror(c) && fclose(c) == 0, "write source");
    unsigned pairs = 0u, failures = 0u;
    char line[8192];
    puts("clause\tcase\tlevel\ttile\tbad_parent\tbad_head\tdiagnostic_equal\tgood_parent\tgood_head\tobject_equal");
    while (fgets(line, sizeof(line), manifest))
    {
        require(strchr(line, '\n') != NULL, "long line");
        if (strncmp(line, "6.7", 3) != 0)
        {
            continue;
        }
        ++pairs;
        char* tokens[5];
        for (unsigned j = 0; j < 5; ++j)
        {
            tokens[j] = strtok(j == 0 ? line : NULL, "|\n");
            require(tokens[j] && !strchr(tokens[j], '\\'), "unexpected input field");
        }
        require(strtok(NULL, "|\n") == NULL, "extra field");
        for (unsigned i = 0; i < 4; ++i)
        {
            const char* level = i < 2 ? "-O1" : "-O2";
            const char* tile = i % 2 == 0 ? "0" : "64";
            printf("%s\t%s\t%s\t%s", tokens[0], tokens[1], level, tile);
            for (unsigned good = 0; good < 2; ++good)
            {
                FILE* include = fopen("pair.h", "w");
                require(include && fprintf(include, "%s\n", tokens[3+good]) > 0 && !fclose(include), "write header");
                int a = compile(argv[2], level, tile, "a.o", "a.log");
                int b = compile(argv[3], level, tile, "b.o", "b.log");
                bool same = a == b && a == !good && (good ? identical("a.o", "b.o", NULL)
                                                             : identical("a.log", "b.log", tokens[2]));
                printf("\t%d\t%d\t%d", a, b, same);
                if (!same)
                {
                    fprintf(stderr, "%s %s tile %s %s differs\n", tokens[1], level, tile, good ? "valid" : "invalid");
                    ++failures;
                }
                require((a || !unlink("a.o")) && (b || !unlink("b.o")), "remove scratch objects");
            }
            putchar('\n');
        }
    }
    require(feof(manifest) && !ferror(manifest) && fclose(manifest) == 0 && pairs == EXPECTED_PAIRS, "wrong manifest");
    fprintf(stderr, "%u pairs, %u comparisons, %u failures\n", pairs, pairs*8u, failures);
    return failures || ferror(stdout) ? 1 : 0;
}
