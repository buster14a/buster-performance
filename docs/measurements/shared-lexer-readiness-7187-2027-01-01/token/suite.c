// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Check every driver/fixture outcome and the first mismatching token. Exercise
// errors separately so broken commands, references and traces cannot "kill" the
// mutant. Run in a fresh build directory. All file arguments are fixed below.
#define main wf_tokfuzz_main
#include "tokfuzz.c"
#undef main

static void require(bool ok, const char* what)
{
    if (!ok)
    {
        fprintf(stderr, "failed: %s\n", what);
        exit(2);
    }
}

static char* read_text(const char* path)
{
    size_t size;
    char* const text = tf_read_file(path, 1024 * 1024, &size, NULL);
    require(text != NULL && strlen(text) == size, path);
    return text;
}

static void check_equal(const char* a, const char* b)
{
    char* const x = read_text(a);
    char* const y = read_text(b);
    require(strcmp(x, y) == 0, a);
    free(x);
    free(y);
}

static void check_input(const char* name, bool opt, bool fault, char* tile)
{
    char output[128];
    char source[128];
    char driver[128];
    const char* const mode = opt ? "opt" : "cc";
    const char* const variant = fault ? "lost" : "sound";
    snprintf(output, sizeof(output), "raw/%s-%s-%s-%s", variant, mode, name, tile ? tile : "default");
    snprintf(source, sizeof(source), "../../inputs/%s.c", name);
    snprintf(driver, sizeof(driver), "../../bin/%s-%s", variant, mode);
    require(mkdir(output, 0700) == 0 && chdir(output) == 0, output);
    char* command[] = {
        "../../bin/run",
        opt ? "-O2" : "-O0",
        source,
        "clang",
        "gcc",
        driver,
        tile ? "--tile-target" : NULL,
        tile,
        NULL,
    };
    const int rc = tf_exec(command, "verdict", 90);
    const bool multiple = !strcmp(name, "multiline");
    const bool witness = !strcmp(name, "lost-space") || !strcmp(name, "cross") || multiple;
    const bool changed = fault && witness;
    char* const text = read_text("verdict");
    printf("%s\t%s\t%s\t%s\t%d\t%s", variant, mode, name, tile ? tile : "default", rc, text);
    require(rc == (int)changed, output);
    if (changed)
    {
        const char* const expected = multiple ? "expected=[S\t\"alpha beta\"] actual=[S\t\"alphabeta\"]" :
                                               "expected=[S\t\"left right\"] actual=[S\t\"leftright\"]";
        require(strncmp(text, "MISMATCH ", 9) == 0 && strstr(text, "clang=different gcc=different token=7 ") && strstr(text, expected), output);
    }
    else
    {
        require(strncmp(text, "PASS ", 5) == 0 && strstr(text, "clang=equal gcc=equal"), output);
    }
    free(text);
    char* const diagnostic = read_text("buster.err");
    require(!diagnostic[0], output);
    free(diagnostic);
    require(chdir("../..") == 0, "return to root");
}

static void negative(const char* name, int expected, char* const words[], const char* explanation)
{
    require(mkdir(name, 0700) == 0 && chdir(name) == 0, name);
    const int rc = tf_exec(words, "verdict", 90);
    char* const text = read_text("verdict");
    printf("reader\t%s\t%d\t%s", name, rc, text);
    require(rc == expected && strstr(text, explanation), name);
    free(text);
    require(chdir("..") == 0, "negative");
}

static void reader_cases(void)
{
    char* reference = "../raw/sound-cc-single-default/clang.i";
    char* trace = "../raw/sound-cc-single-default/buster.trace";
    char* difference = "../raw/sound-cc-numbers-default/gcc.i";
    char* oracle[] = { "../bin/judge", reference, difference, trace, NULL };
    negative("disagreement", 2, oracle, "TRIAGE clang/gcc");
    char* missing[] = { "../bin/judge", reference, "../absent", trace, NULL };
    negative("missing", 2, missing, "INVALID REFERENCE");
    char* const input = "../inputs/single.c";
    char* failed[] = { "../bin/run", "-O0", input, "clang", "false", "../bin/sound-cc", NULL };
    negative("reference-failure", 2, failed, "TRIAGE reference rejection");
    char* crashed[] = { "../bin/run", "-O0", input, "clang", "gcc", "false", NULL };
    negative("buster-failure", 2, crashed, "BUSTER FAILED");
    char* const altered = "../altered";
    char* command[] = { "../bin/judge", reference, reference, altered, NULL };
    const char* const cases[] = {
        "PP1\nI\tint\nI\tx\nP\t;\n",
        "PP1\nI\tint\nP\t;\nEND\n",
        "PP1\nI\tint\nI\tx\nP\t;\nP\t;\nEND\n",
        "PP1\nI\tintx\nP\t;\nEND\n",
        "PP1\nI\tint\nN\tx\nP\t;\nEND\n",
    };
    const char* const names[] = { "truncated", "delete", "extra", "joined", "class" };
    for (unsigned i = 0; i < sizeof(cases) / sizeof(*cases); i += 1)
    {
        require(tf_write_file("altered", cases[i], strlen(cases[i])), "altered");
        negative(names[i], i == 0 ? 2 : 1, command, i == 0 ? "INVALID TRACE" : "MISMATCH");
    }
}

int main(void)
{
    static const char* const names[] = {
        "align",
        "boundaries",
        "branch",
        "conditional",
        "cross",
        "digraph",
        "ellipsis",
        "includes",
        "line",
        "lost-space",
        "mode",
        "multiline",
        "nesting",
        "nojoin",
        "numbers",
        "paste",
        "phase2",
        "punctuation",
        "quotes",
        "rescan",
        "separation",
        "single",
        "spelling",
    };
    require(mkdir("raw", 0700) == 0, "fresh raw directory");
    for (int planted = 0; planted <= 1; planted += 1)
    {
        for (int opt = 0; opt <= 1; opt += 1)
        {
            for (size_t i = 0; i < sizeof(names) / sizeof(*names); i += 1)
            {
                check_input(names[i], opt, planted, NULL);
            }
            check_input("align", opt, planted, "127");
            check_input("align", opt, planted, "256");
        }
    }
    check_equal("raw/lost-cc-lost-space-default/buster.trace", "raw/lost-opt-lost-space-default/buster.trace");
    check_equal("raw/lost-cc-cross-default/buster.trace", "raw/lost-opt-cross-default/buster.trace");
    check_equal("raw/lost-cc-multiline-default/buster.trace", "raw/lost-opt-multiline-default/buster.trace");
    reader_cases();
    puts("PASS: 50 clean, 44 unaffected, 6 common errors detected, 9 reader controls");
    return ferror(stdout) ? 2 : 0;
}
