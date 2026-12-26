// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Untimed. Each family/seed gets a C17 witness computed independently by
// gcc and clang, and a reference object. A different object is reported
// even if it computes the right answer. Use an empty personal working dir.
#define BUSTER_PAIR 1
static void pair_digest(const char* x) { (void)x; }
#include "sample.c"
#undef main

static int child(const char* out, char* const argv[])
{
    posix_spawn_file_actions_t actions;
    require(!posix_spawn_file_actions_init(&actions), "init");
    if (out)
    {
        require(!posix_spawn_file_actions_addopen(&actions, 1, out, O_WRONLY | O_NOFOLLOW | O_TRUNC | O_CREAT, 0600), "capture");
    }
    pid_t pid;
    const int error = posix_spawnp(&pid, argv[0], &actions, NULL, argv, environ);
    require(!error, argv[0]);
    posix_spawn_file_actions_destroy(&actions);
    int status;
    require(waitpid(pid, &status, 0) == pid, "wait");
    return WIFEXITED(status) ? WEXITSTATUS(status) : 128 + WTERMSIG(status);
}

static uint64_t value(void)
{
    uint64_t result = UINT64_MAX;
    if (!child(NULL, (char*[]){ "clang", "-no-pie", "oracle.o", "probe.o", "-o", "out", NULL }) &&
        !child("result", (char*[]){ "timeout", "8", "./out", NULL }))
    {
        FILE* f = fopen("result", "r");
        require(f && fscanf(f, "%lu", &result) == 1, "read result");
        fclose(f);
    }
    return result;
}

static uint64_t reference(char* compiler, char* path)
{
    require(!child(NULL, (char*[]){compiler, "-std=c17", "-w", "-c", path, "-o", "probe.o", NULL}), compiler);
    return value();
}

static int compile(char* compiler, char* input, char* cut, char* sha)
{
    const int status = cut ? child(NULL, (char*[]){ compiler, "-w", "--tile-target", cut, "-c", input, "-o", "probe.o", NULL })
                           : child(NULL, (char*[]){ compiler, "-w", "-c", input, "-o", "probe.o", NULL });
    if (status == 0)
    {
        require(wf_corpora_file("probe.o", sha), "digest");
    }
    else
    {
        strcpy(sha, "failed");
    }
    return status;
}

static unsigned proof(int count, char** arms, char* test, char* size, char* seed,
                      char* input, const char* source, char* cut, uint64_t clang, uint64_t gcc)
{
    char base[65];
    const int rc = compile(arms[0], input, cut, base);
    const uint64_t b = rc == 0 ? value() : UINT64_MAX;
    const char* label = cut ? cut : "normal";
    unsigned differences = 0;
    for (int i = 1; i < count; ++i)
    {
        char sha[65];
        const int h = compile(arms[i], input, cut, sha);
        const bool same = rc == h && !strcmp(sha, base);
        uint64_t got = same ? b : (h == 0 ? value() : UINT64_MAX);
        const char* verdict = "OK";
        if (!same)
        {
            verdict = "different";
            ++differences;
        }
        else if (clang != gcc || b != clang || rc)
        {
            verdict = "reference";
        }
        printf("%s\t%s\t%s\t%s\t%s\t%s\t%lu\t%lu\t%lu\t%lu\t%d\t%d\t%s\t%s\t%s\n",
               test, size, seed, label, wf_corpora_name(arms[i]), verdict, clang, gcc, b, got, rc, h, source, base, sha);
    }
    fflush(stdout);
    return differences;
}

int main(int argc, char** argv)
{
    require(argc >= 4, "prove EMPTY_DIR BIN_MAIN BIN_HEAD [MORE...]");
#if BUSTER_LATE
    char* generator = realpath("bin/late", NULL);
#elif BUSTER_SPELL
    char* generator = realpath("bin/spelltest", NULL);
#elif BUSTER_NESTED
    char* generator = realpath("bin/nested", NULL);
#else
    char* generator = realpath("bin/challenges", NULL);
#endif
    char* helper = realpath("lab/oracle.c", NULL);
    require(generator && helper, "challenges and oracle");
    for (int i = 2; i < argc; ++i)
    {
        argv[i] = realpath(argv[i], NULL);
        require(argv[i] != NULL && !access(argv[i], X_OK), "driver");
    }
    require(!chdir(argv[1]), "proof directory");
    require(!child(NULL, (char*[]){ "clang", "-std=c17", "-c", helper, "-o", "oracle.o", NULL }), "bridge");
    FILE* f = fopen("growth.c", "w");
    require(f != NULL, "header reader");
    fprintf(f, "#include \"growth.h\"\n");
    fclose(f);
#if BUSTER_LATE
    char* tests[] = { "dense", "rebind", "growth" };
    char* sizes[][3] = { { "21", "24", "30" }, { "300", "330", "710" }, { "1143", "997", "2801" } };
#elif BUSTER_SPELL
    char* tests[] = { "collision", "near", "flip" };
    char* sizes[][3] = { { "10", "9", "8" }, { "300", "510", "53" }, { "1337", "1700", "263" } };
#elif BUSTER_NESTED
    char* tests[] = { "arithmetic", "control", "index", "call" };
    char* sizes[][4] = {
        { "6", "5", "4", "3" },
        { "17", "21", "18", "9" },
        { "61", "52", "44", "24" }
    };
#else
    char* tests[] = { "columns", "guards", "names", "growth", "phases" };
    char* sizes[][5] = {
        { "6", "67", "131", "256", "79" },
        { "72", "612", "4099", "8371", "621" },
        { "110", "1024", "5709", "12377", "1321" }
    };
#endif
    char* seeds[] = { "20261226", "1", "97937", "1729145837" };
    char* cuts[] = { "1", "31", "54", "63", "77", "128", "255", "512", "2048", "16383" };
    unsigned different = 0;
    printf("test\tsize\tseed\ttile\tcandidate\tstatus\tclang\tgcc\tmain\thead\tmain_exit\thead_exit\tsource_sha\tmain_sha\thead_sha\n");
    for (unsigned tier = 0; tier < sizeof(sizes) / sizeof(*sizes); ++tier)
    {
        for (unsigned k = 0; k < sizeof(seeds) / sizeof(*seeds); ++k)
        {
            for (unsigned j = 0; j < sizeof(tests) / sizeof(*tests); ++j)
            {
                char* input = wfb_text("%s.c", tests[j]);
                char* to = !strcmp(tests[j], "growth") ? "growth.h" : input;
                char* scale = sizes[tier][j];
                require(!child(to, (char*[]){ generator, tests[j], seeds[k], scale, NULL }), "generate");
                char source[65];
                require(wf_corpora_file(to, source), "source digest");
                const uint64_t a = reference("clang", input);
                const uint64_t b = reference("gcc", input);
                require(a == b && a != UINT64_MAX, "oracles differ");
                different += proof(argc - 2, argv + 2, tests[j], scale, seeds[k], input, source, NULL, a, b);
                if (tier == 0 && k == 0)
                {
                    for (unsigned c = 0; c < sizeof(cuts) / sizeof(*cuts); ++c)
                    {
                        different += proof(argc - 2, argv + 2, tests[j], scale, seeds[k], input, source, cuts[c], a, b);
                    }
                }
            }
        }
    }
    return different != 0u;
}
