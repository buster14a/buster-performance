// More of wf_bench --linker's patched relinks, by its own functions: relinks BUILDS INPUTS SECONDS SEED INPUT:EDIT...
// Every set starts four fresh daemons, main, head, main and head, in a new order and at one of the four places, and then
// has 10 rounds of one relink through each, in a new order. Prints each relink's wall time, and what the daemon's threads
// ran for it: instructions and cycles in user mode, and cycles in the kernel.
#define main wf_bench_main
#include "wf_bench.c"
#undef main
#include <dirent.h>
#include <linux/perf_event.h>
#include <sys/syscall.h>
enum { ARMS = 4, SET_ROUNDS = 10, THREADS = 64, EVENTS = 3 };
typedef struct { int fd[THREADS][EVENTS]; int threads; } Counters;

static bool counters_open(Counters* c, pid_t process)
{
    c->threads = 0;
    DIR* tasks = opendir(wfb_text("/proc/%d/task", (int)process));
    bool good = tasks != NULL;
    for (struct dirent* d; good && (d = readdir(tasks)) != NULL;)
    {
        if (d->d_name[0] == '.') continue;
        for (int e = 0; good && e < EVENTS; e++)
        {
            struct perf_event_attr a = { .type = PERF_TYPE_HARDWARE, .size = sizeof a, .config = e == 0 ? PERF_COUNT_HW_INSTRUCTIONS : PERF_COUNT_HW_CPU_CYCLES, .inherit = 1, .exclude_user = e == 2,
                                         .exclude_kernel = e != 2, .exclude_hv = 1, .read_format = PERF_FORMAT_TOTAL_TIME_ENABLED | PERF_FORMAT_TOTAL_TIME_RUNNING };
            c->fd[c->threads][e] = (int)syscall(SYS_perf_event_open, &a, atoi(d->d_name), -1, -1, PERF_FLAG_FD_CLOEXEC);
            good = c->fd[c->threads][e] >= 0 && c->threads < THREADS - 1;
        }
        c->threads++;
    }
    if (tasks != NULL) closedir(tasks);
    return good && c->threads != 0;
}

static bool counters_read(const Counters* c, uint64_t sums[EVENTS])
{
    bool good = true;
    memset(sums, 0, EVENTS * sizeof(uint64_t));
    for (int t = 0; t < c->threads; t++)
        for (int e = 0; e < EVENTS; e++)
        {
            uint64_t v[3];
            good = read(c->fd[t][e], v, sizeof v) == sizeof v && v[1] == v[2] && good;
            sums[e] += v[0];
        }
    return good;
}

int main(int argc, char** argv)
{
    static const char* const arms[ARMS] = { "base", "head", "base", "head" };
    const char* builds = argv[1]; const char* inputs = argv[2];
    const uint64_t length = strtoull(argv[3], NULL, 10) * 1000000000ull;
    uint64_t random = strtoull(argv[4], NULL, 10) * 0x9E3779B97F4A7C15ull | 1u;
    char room_name[] = "/dev/shm/relinks-XXXXXX";
    const char* room = mkdtemp(room_name);
    cpu_set_t all;
    bool good = room != NULL && chdir(inputs) == 0 && linker_cpus(&all);
    for (int k = 5; good && k < argc; k++)
    {
        const uint32_t input = (uint32_t)(argv[k][0] - '0'), edit = (uint32_t)(argv[k][2] - '0');
        const WfbWords line = linker_line(inputs, linker_edited[input]);
        const LinkerStrings strings = linker_all_strings(inputs, &line);
        size_t where = 0;
        LinkerObject versions[2] = { 0 };
        good = linker_edit(inputs, &line, &strings, linker_edits[edit].name, 0, wfb_text("%s/versions", room), &where) && linker_object(wfb_text("%s/versions/a.o", room), &versions[0]) &&
               linker_object(wfb_text("%s/versions/b.o", room), &versions[1]);
        const uint64_t start = wfb_now_ns();
        for (uint32_t set = 0; good && wfb_now_ns() - start < length; set++)
        {
            LinkerDaemon daemons[ARMS] = { 0 }; Counters counters[ARMS]; const char* binaries[ARMS]; uint32_t order[ARMS]; bool patched = true;
            linker_shuffle(order, ARMS, &random);
            for (uint32_t i = 0; good && i < ARMS; i++)
            {
                const uint32_t arm = order[i];
                binaries[arm] = wfb_text("%s/buster-ld-%u", room, arm);
                (void)unlink(binaries[arm]);
                good = wfb_copy_file(wfb_text("%s/%s/p%u/buster-ld", builds, arms[arm], set % 4u), binaries[arm]) && linker_daemon_start(&daemons[arm], binaries[arm], room, arm, &line, where, false);
                for (uint32_t version = 0; good && version < 3; version++) good = linker_daemon_edit(&daemons[arm], &versions[version % 2]) && linker_daemon_patches(&daemons[arm], room, &patched) && (version == 0 || patched);
                good = good && counters_open(&counters[arm], daemons[arm].process);
            }
            for (int round = -2; good && round < SET_ROUNDS; round++)
            {
                linker_shuffle(order, ARMS, &random);
                for (uint32_t slot = 0; good && slot < ARMS; slot++)
                {
                    const uint32_t arm = order[slot]; uint64_t before[EVENTS], after[EVENTS];
                    good = linker_daemon_edit(&daemons[arm], &versions[(uint32_t)(round + 3) % 2]);
                    linker_pause(2);
                    const bool whole = counters_read(&counters[arm], before);
                    const uint64_t wall = good ? linker_link(daemons[arm].command.items, daemons[arm].environment, &all, false) : 0;
                    linker_pause(1); // what the daemon still does after its answer
                    const bool complete = counters_read(&counters[arm], after) && whole;
                    good = wall != 0;
                    if (good && round >= 0) printf("%u %u %u %d %u %llu %llu %llu %llu\n", input, edit, set, round, arm, (unsigned long long)wall, complete ? (unsigned long long)(after[0] - before[0]) : 0ull, complete ? (unsigned long long)(after[1] - before[1]) : 0ull, complete ? (unsigned long long)(after[2] - before[2]) : 0ull);
                }
            }
            for (uint32_t arm = 0; arm < ARMS; arm++)
            {
                for (int t = 0; good && t < counters[arm].threads; t++) for (int e = 0; e < EVENTS; e++) close(counters[arm].fd[t][e]);
                linker_daemon_stop(&daemons[arm], binaries[arm]);
            }
            fflush(stdout);
        }
        if (!good) fprintf(stderr, "relinks: failed on %s, %s\n", linker_edited[input], linker_edits[edit].title);
    }
    (void)wfs_shell("rm -rf '%s'", room);
    return good ? 0 : 1;
}
