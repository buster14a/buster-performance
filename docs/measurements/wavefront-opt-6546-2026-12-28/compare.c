// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Each invocation writes one arm. One process per unit, with the corpora and flags of wf_bench
// and the same fixed clock as gates_objcheck.c. Read the actual binary dumps, including their CRCs.
#define _GNU_SOURCE
#include <buster/tools/dev/corpora.h>
#include <spawn.h>
#if defined(BUSTER_WF_RESOURCE_USAGE)
#include <sys/resource.h>
#endif

static bool run(char** args, const char* dir, const char* log, const char* output)
{
    posix_spawn_file_actions_t actions;
    pid_t pid;
    int status;
#if defined(BUSTER_WF_RESOURCE_USAGE)
    struct rusage usage;
#endif
    const bool ready = posix_spawn_file_actions_init(&actions) == 0;
    const bool ok = ready && (dir == NULL || posix_spawn_file_actions_addchdir_np(&actions, dir) == 0) &&
                    posix_spawn_file_actions_addopen(&actions, 1, log, O_WRONLY | O_CREAT | O_TRUNC, 0600) == 0 &&
                    posix_spawn_file_actions_adddup2(&actions, 1, 2) == 0 && posix_spawn(&pid, args[0], &actions, NULL, args, environ) == 0 &&
#if defined(BUSTER_WF_RESOURCE_USAGE)
                    wait4(pid, &status, 0, &usage) == pid && status == 0;
    if (ok)
    {
        const char* const name = strrchr(log, '/');
        printf("%s\t%ld\t%ld\t%ld\n", name == NULL ? log : name + 1, usage.ru_maxrss, usage.ru_minflt, usage.ru_majflt);
    }
#else
                    waitpid(pid, &status, 0) == pid && status == 0;
#endif
    if (ready)
    {
        posix_spawn_file_actions_destroy(&actions);
    }
    struct stat st;
    return ok && (output == NULL || (stat(output, &st) == 0 && st.st_size > 0));
}

static bool compile(const WfCorpus* corpus, unsigned unit, const char* drivers, const char* dest, bool ir)
{
    char* const base = wf_corpora_text("%s/%s-%04u.%s", dest, corpus->kind->label, unit, ir ? "ir" : "o");
    char* const log = wf_corpora_text("%s.log", base);
    char* const driver = wf_corpora_text("%s/%s", drivers, ir ? "wf_opt_b1_test" : "buster-opt");
    char* args[96];
    unsigned n = 0u;
    args[n++] = driver;
    if (ir)
    {
        args[n++] = "--file";
        args[n++] = corpus->units.items[unit];
        args[n++] = "--dump-bin";
        args[n++] = base;
        if (corpus->directory != NULL)
        {
            args[n++] = "--unity-lazy";
        }
    }
    for (unsigned j = 0u; j < corpus->flags.count; ++j)
    {
        char* const flag = corpus->flags.items[j];
        if (strcmp(flag, "-c") != 0 && strcmp(flag, "-O0") != 0)
        {
            args[n++] = flag;
        }
    }
    if (corpus->directory == NULL && corpus->kind != &wf_corpus_kinds[WF_CORPUS_MUSL1336])
    {
        for (unsigned j = 0u; j < corpus->roots->header_count; j += 1)
        {
            args[n++] = corpus->roots->headers[j];
        }
    }
    args[n++] = "-D__TIME__=\"12:34:56\"";
    args[n++] = "-D__DATE__=\"Dec 24 2026\"";
    if (!ir)
    {
        args[n++] = "--wf-opt";
        args[n++] = "-O2";
        if (getenv("QUIET") == NULL)
        {
            args[n++] = "--opt-capture-stats";
            args[n++] = "--opt-report";
        }
        args[n++] = "-c";
        args[n++] = corpus->units.items[unit];
        args[n++] = "-o";
        args[n++] = base;
    }
    args[n] = NULL;
    if (access(base, F_OK) == 0)
    {
        fprintf(stderr, "output already exists %s\n", base);
        exit(2);
    }
    const bool ok = run(args, corpus->directory, log, base);
    if (!ok)
    {
        fprintf(stderr, "failed %s %s\n", corpus->units.items[unit], log);
    }
    free(base);
    free(log);
    free(driver);
    return ok;
}

// As wf_bench issues them, one driver process over all units in a corpus.
static bool batch(const WfCorpus* corpus, const char* drivers, const char* result)
{
    char* const dir = wf_corpora_text("%s/%s", result, corpus->kind->label);
    char* const log = wf_corpora_text("%s.log", dir);
    char* const driver = wf_corpora_text("%s/buster-opt", drivers);
    char* const obj = wf_corpora_text("%s/unit.o", dir);
    char* args[2048];
    unsigned n = 0u;
    if (mkdir(dir, 0700) != 0 || corpus->units.count > 1900u)
    {
        exit(2);
    }
    args[n++] = driver;
    for (unsigned j = 0u; j < corpus->flags.count; j += 1u)
    {
        args[n++] = corpus->flags.items[j];
    }
    if (corpus->directory == NULL && corpus->kind != &wf_corpus_kinds[WF_CORPUS_MUSL1336])
    {
        for (unsigned j = 0u; j < corpus->roots->header_count; j += 1u)
        {
            args[n++] = corpus->roots->headers[j];
        }
    }
    args[n++] = "-D__TIME__=\"12:34:56\"";
    args[n++] = "-D__DATE__=\"Dec 24 2026\"";
    for (unsigned i = 0u; i < corpus->units.count; i += 1u)
    {
        args[n++] = corpus->units.items[i];
    }
    if (corpus->units.count == 1u)
    {
        args[n++] = "-o";
        args[n++] = obj;
    }
    args[n++] = "-O2";
    args[n] = NULL;
    const bool success = run(args, corpus->directory != NULL ? corpus->directory : dir, log, corpus->units.count == 1u ? obj : NULL);
    free(dir);
    free(log);
    free(driver);
    free(obj);
    return success;
}

int main(int argc, char** argv)
{
    if (argc < 5)
    {
        fprintf(stderr, "usage: compare ABS_INPUTS ABS_DRIVERS ABS_NEW_OUTPUT all|ir|obj|batch [system include options...]\n");
        exit(2);
    }
    const WfCorporaRoots roots = {
        .corpus = wf_corpora_text("%s/corpus", argv[1]),
        .lua = wf_corpora_text("%s/lua/src", argv[1]),
        .ctest = wf_corpora_text("%s/c-testsuite/tests/single-exec", argv[1]),
        .rad = wf_corpora_text("%s/raddebugger", argv[1]),
        .headers = argv + 5,
        .header_count = argc - 5,
    };
    unsigned failed = 0u;
    bool ir = strcmp(argv[4], "obj") != 0;
    bool obj = strcmp(argv[4], "ir") != 0;
    const bool batched = strcmp(argv[4], "batch") == 0;
    const char* const only = getenv("CORPUS");
    if (argc > 35 || mkdir(argv[3], 0700) != 0 || (!batched && ir && obj && strcmp(argv[4], "all") != 0))
    {
        exit(2);
    }
    for (unsigned c = 0; c < WF_CORPORA; c += 1)
    {
        if (only != NULL && strcmp(only, wf_corpus_kinds[c].label) != 0)
        {
            continue;
        }
        WfCorpus corpus = wf_corpora_load(&roots, c);
        char hash[17];
        char* const wrong = wf_corpora_check(&corpus, hash);
        if (wrong != NULL)
        {
            fprintf(stderr, "%s\n", wrong);
            exit(2);
        }
        fprintf(stderr, "%s %s %u units\n", corpus.kind->label, hash, corpus.units.count);
        if (batched)
        {
            failed += !batch(&corpus, argv[2], argv[3]);
            continue;
        }
        for (unsigned u = 0; u < corpus.units.count; ++u)
        {
            printf("%s-%04u\t%s\n", corpus.kind->label, u, corpus.units.items[u]);
            failed += ir && !compile(&corpus, u, argv[2], argv[3], true);
            failed += obj && !compile(&corpus, u, argv[2], argv[3], false);
        }
    }
    fprintf(stderr, "failures %u\n", failed);
    return failed != 0u;
}
