// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Run the same independent checker through the two entry routes of one
// instrumented program. The sole mutation lives in the shared lexer object.
#define main wf_tokfuzz_main
#include "tokfuzz.c"
#undef main

static void require(bool ok, const char* message)
{
    if (!ok)
    {
        fprintf(stderr, "combined token check failed: %s\n", message);
        exit(2);
    }
}

static char* result(const char* path)
{
    size_t size;
    char* const text = tf_read_file(path, 1024 * 1024, &size, NULL);
    require(text != NULL && !memchr(text, 0, size), path);
    return text;
}

static void check(const char* name, bool mutant)
{
    const bool witness = !strcmp(name, "relation") || !strcmp(name, "punctuation");
    const bool wrong = mutant && witness;
    char* const driver = mutant ? "../../bin/mutant" : "../../bin/good";
    char source[128];
    snprintf(source, sizeof(source), "../../inputs/%s.c", name);
    char* traces[2];
    for (unsigned route = 0; route <= 1; route += 1)
    {
        char dir[128];
        snprintf(dir, sizeof(dir), "data/%s-%s-%s", mutant ? "mutant" : "good", route ? "opt" : "cc", name);
        require(mkdir(dir, 0700) == 0 && chdir(dir) == 0, dir);
        char* argv[] = {
            "../../bin/run",
            route ? "-O2" : "-O0",
            source,
            "clang",
            "gcc",
            driver,
            route ? "--wf-opt" : NULL,
            NULL,
        };
        const int rc = tf_exec(argv, "verdict", 90);
        char* const text = result("verdict");
        printf("%s\t%d\t%s", dir, rc, text);
        require(rc == (int)wrong, dir);
        if (wrong)
        {
            require(strstr(text, "MISMATCH ") == text && strstr(text, "clang=different gcc=different ") &&
                    strstr(text, "expected=[P\t<=] actual=[P\t>=]"), dir);
        }
        else
        {
            require(strstr(text, "PASS ") == text && strstr(text, "clang=equal gcc=equal"), dir);
        }
        free(text);
        char* const err = result("buster.err");
        require(!*err, dir);
        free(err);
        traces[route] = result("buster.trace");
        require(!chdir("../.."), "cwd");
    }
    if (witness)
    {
        require(!strcmp(traces[0], traces[1]), "driver disagreement");
    }
    free(traces[0]);
    free(traces[1]);
}

int main(int argc, char** argv)
{
    require(argc == 25, "expected 24 source paths");
    for (int i = 1; i < argc; i += 1)
    {
        char* const name = strrchr(argv[i], '/');
        char* const ext = strrchr(argv[i], '.');
        require(name && ext && !strcmp(ext, ".c") && name + 1 < ext && ext - name < 80, argv[i]);
        *ext = 0;
        check(name + 1, false);
        check(name + 1, true);
    }
    puts("PASS 48 clean, 44 unaffected, 4 detected shared table errors");
    return ferror(stdout) ? 2 : 0;
}
