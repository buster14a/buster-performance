// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// C2, #5715. Observe the actual link inputs of wf_vl_unit before the suite unlinks them.
// Every other invocation, and every argument, passes straight through to the pinned clang.
#include <errno.h>
#include <limits.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static const char* leaf(const char* path)
{
    const char* const slash = strrchr(path, '/');
    return slash != NULL ? slash + 1 : path;
}

static bool ends(const char* s, const char* suffix)
{
    const size_t n = strlen(s);
    const size_t m = strlen(suffix);
    return n > m && strcmp(s + n - m, suffix) == 0;
}

static void preserve(const char* path)
{
    char output[PATH_MAX];
    const char* const root = getenv("C2_OUT");
    const int size = root != NULL ? snprintf(output, sizeof(output), "%s/%s", root, leaf(path)) : -1;
    FILE* const in = fopen(path, "rb");
    FILE* const out = size > 0 && (size_t)size < sizeof(output) ? fopen(output, "wbx") : NULL;
    bool ok = in != NULL && out != NULL;
    unsigned char bytes[32768];
    size_t total = 0;
    while (ok && !feof(in))
    {
        const size_t n = fread(bytes, 1, sizeof(bytes), in);
        ok = !ferror(in) && fwrite(bytes, 1, n, out) == n;
        total += n;
    }
    if (in != NULL)
    {
        ok = fclose(in) == 0 && ok;
    }
    if (out != NULL)
    {
        ok = fclose(out) == 0 && ok;
    }
    if (!ok || total == 0)
    {
        fprintf(stderr, "C2 capture error for %s (%s)\n", path, strerror(errno));
        exit(125);
    }
}

int main(int argc, char** argv)
{
    if (argc == 7 && strcmp(argv[1], "-pthread") == 0 && ends(argv[2], "-main.o") &&
        strcmp(argv[4], "-lm") == 0 && strcmp(argv[5], "-o") == 0)
    {
        if (ends(argv[3], "-wf.o") && strcmp(leaf(argv[6]), "wf") == 0)
        {
            preserve(argv[2]);
            preserve(argv[3]);
        }
        else if (ends(argv[3], "-clang.o") && strcmp(leaf(argv[6]), "clang") == 0)
        {
            preserve(argv[3]);
        }
    }
    argv[0] = "clang";
    execvp(argv[0], argv);
    perror("C2 clang");
    return 125;
}
