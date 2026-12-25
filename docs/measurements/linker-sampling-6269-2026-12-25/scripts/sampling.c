// Three ways of sampling a small link on one lane, by turns in the same hold: sampling BUILDS INPUTS SECONDS SEED
//
//   0: main, head, main          what wf_bench --linker did until buster 3b016c3b1
//   1: main, head, head
//   2: main, head, main, head    what it does since
//
// BUILDS has base/p0 to p3 and head/p0 to p3, as `wf_bench --linker build` makes them, and INPUTS the inputs of that command. A
// block has eleven rounds of each way, in a new order, from fresh copies, of which the first round doesn't count. A round has every
// arm at four places of its code, each once, in a new order. Everything else is as the tool does it, by its own functions: the pause
// of 4 ms, the output files by turns, CPU 2 for the link and another core for this process.
//
// Prints a line for each link: way, block, round, arm, place, wall time in ns, cycles, instructions and mispredicted branches, the
// last two in user mode. Build it in a tree of buster: clang -O2 -D_GNU_SOURCE -Itools/wavefront sampling.c -lm
#define main wf_bench_main
#include "wf_bench.c"
#undef main
#include <linux/perf_event.h>
#include <sys/syscall.h>

enum { WAYS = 3, ROUNDS = 10, EVENTS = 3 };
static const char* const ways[WAYS][4] = { { "base", "head", "base", NULL }, { "base", "head", "head", NULL }, { "base", "head", "base", "head" } };

// Says what failed, once.
static bool step(bool good, const char* what)
{
    static bool said;
    if (!good && !said) fprintf(stderr, "sampling: %s: %s\n", what, strerror(errno));
    said = said || !good;
    return good;
}

// Runs a link on CPU 2 as linker_link does, with counters that begin with the program and take in all that it starts.
static uint64_t counted_link(char* const* command, const cpu_set_t* all, uint64_t counts[EVENTS])
{
    static const struct { uint64_t config; bool kernel; } events[EVENTS] = { { PERF_COUNT_HW_CPU_CYCLES, true }, { PERF_COUNT_HW_INSTRUCTIONS, false }, { PERF_COUNT_HW_BRANCH_MISSES, false } };
    cpu_set_t here, others = *all;
    CPU_ZERO(&here);
    CPU_SET(BUSTER_LINKER_CPU, &here);
    CPU_CLR(BUSTER_LINKER_CPU, &others);
    CPU_CLR(BUSTER_LINKER_CPU + 8, &others);
    int gate[2] = { -1, -1 }, files[EVENTS] = { -1, -1, -1 }, status = -1;
    bool good = step(pipe2(gate, O_CLOEXEC) == 0 && linker_pin(&others), "pipe or CPUs");
    fflush(NULL);
    const pid_t child = good ? fork() : -1;
    if (child == 0)
    {
        char go = 0;
        const int nowhere = open("/dev/null", O_WRONLY);
        if (sched_setaffinity(0, sizeof here, &here) == 0 && dup2(nowhere, 1) == 1 && dup2(nowhere, 2) == 2 && read(gate[0], &go, 1) == 1) execv(command[0], command);
        _exit(127);
    }
    for (int e = 0; good && e < EVENTS; e++)
    {
        const bool none = getenv("SAMPLING_WITHOUT_COUNTERS") != NULL; // to try the rest elsewhere
        struct perf_event_attr a = { .type = none ? PERF_TYPE_SOFTWARE : PERF_TYPE_HARDWARE, .size = sizeof a, .config = none ? PERF_COUNT_SW_TASK_CLOCK : events[e].config, .disabled = 1, .enable_on_exec = 1, .inherit = 1, .exclude_kernel = !events[e].kernel, .exclude_hv = 1,
                                     .read_format = PERF_FORMAT_TOTAL_TIME_ENABLED | PERF_FORMAT_TOTAL_TIME_RUNNING };
        files[e] = (int)syscall(SYS_perf_event_open, &a, child, -1, -1, PERF_FLAG_FD_CLOEXEC);
        good = step(files[e] >= 0, "perf_event_open");
    }
    const uint64_t begin = wfb_now_ns();
    good = step(write(gate[1], "x", 1) == 1, "write") && good;
    good = step(child > 0 && waitpid(child, &status, 0) == child && status == 0, wfb_text("the link's status %x", (unsigned)status)) && good;
    const uint64_t end = wfb_now_ns();
    for (int e = 0; e < EVENTS; e++)
    {
        uint64_t v[3] = { 0, 1, 2 };
        good = step(files[e] >= 0 && read(files[e], v, sizeof v) == sizeof v && v[1] == v[2], wfb_text("counter %d ran for %llu of %llu ns", e, (unsigned long long)v[2], (unsigned long long)v[1])) && good;
        counts[e] = v[0];
        if (files[e] >= 0) close(files[e]);
    }
    close(gate[0]);
    close(gate[1]);
    return good ? end - begin : 0u;
}

int main(int argc, char** argv)
{
    bool good = argc == 5;
    const char* builds = good ? argv[1] : ""; const char* inputs = good ? argv[2] : "";
    const uint64_t length = good ? strtoull(argv[3], NULL, 10) * 1000000000ull : 0u;
    uint64_t random = good ? strtoull(argv[4], NULL, 10) * 0x9E3779B97F4A7C15ull | 1u : 1u;
    char room[] = "/dev/shm/sampling-XXXXXX";
    cpu_set_t all;
    good = good && mkdtemp(room) != NULL && chdir(inputs) == 0 && linker_cpus(&all);
    const WfbWords line = good ? linker_line(inputs, "hello_pie") : (WfbWords){ 0 };
    const uint64_t start = wfb_now_ns();
    for (int block = 0; good && wfb_now_ns() - start < length; block++)
    {
        uint32_t turns[WAYS];
        linker_shuffle(turns, WAYS, &random);
        for (int turn = 0; good && turn < WAYS; turn++)
        {
            const uint32_t way = turns[turn], arms = ways[way][3] != NULL ? 4u : 3u, runs = arms * 4u;
            char* copies[16]; WfbWords commands[16]; size_t outputs[16]; uint32_t order[16];
            linker_shuffle(order, runs, &random);
            for (uint32_t i = 0; i < runs; i++) unlink(wfb_text("%s/buster-ld-%02u", room, i));
            for (uint32_t i = 0; good && i < runs; i++)
            {
                const uint32_t run = order[i];
                copies[run] = wfb_text("%s/buster-ld-%02u", room, run);
                good = step(wfb_copy_file(wfb_text("%s/%s/p%u/buster-ld", builds, ways[way][run / 4u], run % 4u), copies[run]), "copy");
                commands[run] = linker_command(copies[run], &line, "--lanes=1", &outputs[run]);
            }
            for (int round = -1; good && round < ROUNDS; round++)
            {
                linker_shuffle(order, runs, &random);
                for (uint32_t slot = 0; good && slot < runs; slot++)
                {
                    const uint32_t run = order[slot]; uint64_t counts[EVENTS] = { 0 };
                    commands[run].items[outputs[run]] = wfb_text("%s/output-%u", room, slot % 4u);
                    linker_pause(4);
                    const uint64_t wall = counted_link(commands[run].items, &all, counts);
                    good = wall != 0u;
                    if (good && round >= 0) printf("%u %d %d %u %u %llu %llu %llu %llu\n", way, block, round, run / 4u, run % 4u, (unsigned long long)wall, (unsigned long long)counts[0], (unsigned long long)counts[1], (unsigned long long)counts[2]);
                }
            }
        }
    }
    (void)wfs_shell("rm -rf '%s'", room);
    return step(good, "failed") ? 0 : 1;
}
