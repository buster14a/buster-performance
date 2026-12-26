// Single locked comparison of fresh-process wall times on the eight physical 9700X cores.
#define main wf_bench_cli_main
#include "wf_bench.c"
#undef main
#include <sys/prctl.h>

static char paths[8][8][4096];
static char work[] = "/dev/shm/wf-load-6512.XXXXXX";
static uint64_t start;

static int load_worker(int cpu, int workers, int phase)
{
    char sib[64];
    int sibling = -1;
    char out[1024];
    char log[64];
    snprintf(out, sizeof(out), "%s/%d.o", work, cpu);
    snprintf(log, sizeof(log), "times-%d.tsv", cpu);
    FILE* file = fopen(log, "a");
    bool ok = file != NULL && wfb_pin_cpu(cpu, sib, sizeof(sib), &sibling);
    char* sql[] = { NULL, "-w", "-c", "-DSQLITE_THREADSAFE=0", "-DSQLITE_OMIT_LOAD_EXTENSION", "-I.", "sqlite3.c", "-o", out, NULL };
    char* shell[] = { NULL, "-w", "-c", "-I.", "shell.c", "-o", out, NULL };
    for (int project = 0; ok && project < 2; project += 1)
    {
        char** argv = project ? shell : sql;
        uint64_t ns[26][16];
        WfbSibling sw;
        wfb_sibling_begin(&sw, sibling);
        for (int r = -1; ok && r <= 25; r += 1)
        {
            for (int slot = 0; ok && slot < (r < 0 ? 8 : 16); slot += 1)
            {
                const int unit = r < 0 ? slot : slot / 2;
                argv[0] = paths[cpu][unit];
                WfbRun run;
                ok = wfb_spawn_wait4(argv, &run);
                if (ok && r >= 0)
                {
                    ns[r][slot] = run.wall_ns;
                }
            }
        }
        const double busy = wfb_sibling_end(&sw);
        for (int r = 1; ok && r <= 25; r += 1)
        {
            fprintf(file, "%d\t%d\t%d\t%s\t%d\t%.3f", phase, workers, cpu, project ? "shell" : "sqlite3", r, busy);
            for (int slot = 0; slot < 16; slot += 1)
            {
                fprintf(file, "\t%llu", (unsigned long long)ns[r][slot]);
            }
            ok = fprintf(file, "\n") > 0;
        }
    }
    unlink(out);
    return file != NULL && fclose(file) == 0 && ok ? 0 : 1;
}

static bool load_group(int first, int workers, int phase)
{
    const uint64_t begin = wfb_now_ns();
    int made = 0;
    bool ok = true;
    fflush(NULL);
    for (int i = 0; ok && i < workers; i += 1)
    {
        const pid_t child = fork();
        if (child == 0)
        {
            prctl(PR_SET_PDEATHSIG, SIGTERM);
            _exit(load_worker((first + i * (8 / workers)) % 8, workers, phase));
        }
        ok = child > 0;
        made += ok;
    }
    for (int i = 0; i < made; i += 1)
    {
        int status = 0;
        ok = wait(&status) > 0 && WIFEXITED(status) && WEXITSTATUS(status) == 0 && ok;
    }
    printf("group %d %d %d %.5f elapsed %.5f\n", phase, workers, first, 1.e-9 * (wfb_now_ns() - begin), 1.e-9 * (wfb_now_ns() - start));
    fflush(stdout);
    return ok;
}

int main(void)
{
    start = wfb_now_ns();
    bool ok = mkdtemp(work) != NULL;
    const WfScratch scratch = ok ? wf_scratch_watch(work,false) : (WfScratch){ .fd=-1, .watcher=-1 };
    const char* const source[] = { "./buster-wf-cc", "./buster-wf-cc", "./buster-wf-cc", "./buster-wf-cc" };
    int made = 0;
    for (int cpu = 0; ok && cpu < 8; cpu += 1)
    {
        char dir[1024];
        snprintf(dir,sizeof(dir),"%s/%d",work,cpu);
        ok = mkdir(dir,0700) == 0 && wfb_make_copies(dir,source,4,2,paths[cpu]);
        made += ok;
    }
    const int seq[] = { 2, 5, 0, 7, 3, 6, 1, 4 };
    for (int i = 0; ok && i < 8; i += 1)
    {
        ok = load_group(seq[i],1,0);
    }
    for (int width = 8; ok && width >= 2; width /= 2)
    {
        for (int first = 0; ok && first < 8 / width; first += 1)
        {
            ok = load_group(first,width,1);
        }
    }
    for (int i = 0; ok && i < 2 && wfb_now_ns() - start < 100000000000ull; i += 1)
    {
        ok = load_group(seq[i],1,2);
    }
    for (int i = 0; i < made; i += 1)
    {
        wfb_remove_copies(paths[i],8);
    }
    if (scratch.fd >= 0)
    {
        (void)wf_scratch_end(scratch,work);
    }
    return ok ? 0 : 1;
}
