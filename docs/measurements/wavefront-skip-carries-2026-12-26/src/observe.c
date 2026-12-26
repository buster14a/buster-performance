// One diagnostic pass over the existing wavefront corpus definitions. No timed wall comparisons here.
#define main wf_bench_original_main
#include "wf_bench.c"
#undef main

static void run_child(WfbWords words)
{
    pid_t pid;
    int status;
    fflush(NULL);
    if (posix_spawnp(&pid, words.items[0], NULL, NULL, words.items, environ) != 0 ||
        waitpid(pid, &status, 0) != pid || !WIFEXITED(status) || WEXITSTATUS(status) != 0)
    {
        wfb_corpora_die("%s failed", words.items[0]);
    }
    free(words.items);
}

int main(int argc, char** argv)
{
    if (argc != 4)
    {
        wfb_corpora_die("observe mode build-dir results-dir");
    }
    const char* const mode = argv[1];
    const bool stage = strcmp(mode, "stages") == 0;
    const bool census = strcmp(mode, "census") == 0;
    const bool core = strcmp(mode, "core") == 0;
    const bool cache = strcmp(mode, "cache") == 0;
    const bool deps = strcmp(mode, "deps") == 0;
    const bool profile = strcmp(mode, "profile") == 0;
    char* const root = getcwd(NULL, 0);
    const WfCorporaRoots paths = wfb_corpora_roots();
    const char* const only = wfb_corpora_setting("BENCH_WAVEFRONT_ONLY", "sqlite3,shell,lua33,musl1336,ctest220,raddbg,radbin,lnk");
    const char* const compiler = wfb_text("%s/%s/%s", root, argv[2], census || stage ? "buster-wf" : "buster-wf-cc");
    const char* const result = wfb_text("%s/%s", root, argv[3]);
    if (mkdir(result, 0700) != 0 && errno != EEXIST)
    {
        wfb_corpora_die("mkdir %s", result);
    }
    for (uint32_t i = 0u; i < WF_CORPORA; i += 1u)
    {
        const WfCorpus corp = wf_corpora_load(&paths, i);
        const char* const label = corp.kind->label;
        if ((stage && corp.units.count > 1u) || !wfb_corpora_named(only, label))
        {
            continue;
        }
        if (!wfb_corpora_is_right(&corp, false))
        {
            wfb_corpora_die("wrong inputs");
        }
        const char* const out = wfb_text("%s/%s", result, label);
        const char* const here = corp.directory != NULL ? corp.directory : out;
        if ((mkdir(out, 0700) != 0 && errno != EEXIST) ||
            (mkdir(here, 0700) != 0 && errno != EEXIST) || chdir(here) != 0)
        {
            wfb_corpora_die("directory %s", here);
        }
        WfbWords cmd = { 0 };
        if (core || cache)
        {
            const char* const events = core ? "cycles:u,instructions:u,branch-misses:u,cycles:k" :
                "ic_tag_hit_miss.instruction_cache_miss:u,r20000048f:u,l2_cache_req_stat.ls_rd_blk_c:u,cycles:u";
            wfb_words(&cmd, "perf", "stat", "-x", ",", "-r", "9", "-e", events, "--", NULL);
        }
        if (profile)
        {
            wfb_words(&cmd, "perf", "record", "-B", "-N", "--no-buildid-mmap", "-e", "cycles:u", "-c", "10003", "-o",
                      wfb_text("%s/%s.perf", result, label), "--", NULL);
        }
        wfb_word(&cmd, compiler);
        if (stage)
        {
            wfb_words(&cmd, "--perf-stages", "7", corp.units.items[0], wfb_text("%s/%s.o", out, label), NULL);
        }
        if (census)
        {
            wfb_words(&cmd, "--census-json", wfb_text("%s/%s.json", result, label), "--no-write", NULL);
        }
        if (deps)
        {
            wfb_word(&cmd, "-MD");
        }
        for (uint32_t j = 0; j < corp.flags.count; j += 1u)
        {
            wfb_word(&cmd, corp.flags.items[j]);
        }
        if (getenv("LOCAL_INCLUDE") != NULL && i < WF_CORPUS_RADDBG && i != WF_CORPUS_MUSL1336)
        {
            wfb_words(&cmd, "-isystem", getenv("LOCAL_INCLUDE"), NULL);
        }
        if (!stage)
        {
            for (uint32_t j = 0; j < corp.units.count; j += 1u)
            {
                wfb_word(&cmd, corp.units.items[j]);
            }
            if (corp.units.count == 1u)
            {
                wfb_words(&cmd, "-o", wfb_text("%s/%s.o", out, label), NULL);
            }
        }
        run_child(cmd);
        if (chdir(root) != 0)
        {
            wfb_corpora_die("directory %s", root);
        }
    }
    return 0;
}
