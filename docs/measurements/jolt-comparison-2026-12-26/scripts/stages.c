// Jolt's stages with hardware counters, as buster-wf --perf-stages has them for buster: user mode, one process that builds
// the same file again and again, four counters at a time and never multiplexed.
//   stages FILE.jt OUT REPS
#define main jolt_entry
#include "../gen/jolt.c"
#undef main
#include <linux/perf_event.h>
#include <sys/syscall.h>

i32 printf(const char*, ...);
long syscall(long, ...);
int ioctl(int, unsigned long, ...);
void* memset(void*, int, unsigned long);

enum { STAGES = 7, EVENTS = 4, PASSES = 2 };
static const char* const stage_names[STAGES] = {"read", "lex", "parse+types", "codegen", "image", "sign", "publish"};
static const char* const event_names[PASSES][EVENTS] = {
    {"cycles", "instructions", "branches", "branch-misses"}, {"L1D-loads", "L1D-misses", "L1I-misses", "dTLB-misses"}};
static int group[EVENTS];
static unsigned long last[3 + EVENTS], sums[PASSES][STAGES][EVENTS];

static void open_group(int pass)
{
    unsigned long cache = PERF_COUNT_HW_CACHE_OP_READ << 8;
    unsigned long miss = cache | (PERF_COUNT_HW_CACHE_RESULT_MISS << 16);
    unsigned long configs[PASSES][EVENTS] = {
        {PERF_COUNT_HW_CPU_CYCLES, PERF_COUNT_HW_INSTRUCTIONS, PERF_COUNT_HW_BRANCH_INSTRUCTIONS, PERF_COUNT_HW_BRANCH_MISSES},
        {PERF_COUNT_HW_CACHE_L1D | cache, PERF_COUNT_HW_CACHE_L1D | miss, PERF_COUNT_HW_CACHE_L1I | miss, PERF_COUNT_HW_CACHE_DTLB | miss}};
    for (int i = 0; i < EVENTS; i += 1)
    {
        struct perf_event_attr attr;
        memset(&attr, 0, sizeof attr);
        attr.size = sizeof attr;
        attr.type = pass ? PERF_TYPE_HW_CACHE : PERF_TYPE_HARDWARE;
        attr.config = configs[pass][i];
        attr.disabled = i == 0;
        attr.exclude_kernel = 1;
        attr.exclude_hv = 1;
        attr.read_format = PERF_FORMAT_GROUP | PERF_FORMAT_TOTAL_TIME_ENABLED | PERF_FORMAT_TOTAL_TIME_RUNNING;
        group[i] = (int)syscall(SYS_perf_event_open, &attr, 0, -1, i ? group[0] : -1, 0);
        if (group[i] < 0)
        {
            printf("no counter %s\n", event_names[pass][i]);
            exit(1);
        }
    }
    ioctl(group[0], PERF_EVENT_IOC_RESET, PERF_IOC_FLAG_GROUP);
    ioctl(group[0], PERF_EVENT_IOC_ENABLE, PERF_IOC_FLAG_GROUP);
}

static void mark(int pass, int stage)
{
    unsigned long now[3 + EVENTS];
    read(group[0], now, sizeof now);
    if (now[1] != now[2])
    {
        printf("counters were shared\n");
        exit(1);
    }
    for (int i = 0; stage >= 0 && i < EVENTS; i += 1)
    {
        sums[pass][stage][i] += now[3 + i] - last[3 + i];
    }
    memcpy(last, now, sizeof now);
}

int main(int argc, char** argv)
{
    if (argc != 4)
    {
        return 2;
    }
    unsigned long reps = strtod((str)argv[3], 0);
    unsigned long tokens = 0;
    unsigned long bytes = 0;
    for (int pass = 0; pass < PASSES; pass += 1)
    {
        open_group(pass);
        for (unsigned long rep = 0; rep < reps + 2; rep += 1)
        {
            if (rep == 2)
            {
                memset(sums[pass], 0, sizeof sums[pass]);
            }
            static Unit c;
            memset(&c, 0, sizeof c);
            c.path = (str)argv[1];
            c.inputFd = -1;
            if (_setjmp(&c.bailout[0]))
            {
                return 1;
            }
            Status st = {0};
            Image im = {0};
            File file = {0};
            mark(pass, -1);
            source(&c, &st);
            mark(pass, 0);
            lex(&c);
            mark(pass, 1);
            for (tokens = 0; c.tokens[tokens].k; tokens += 1)
            {
            }
            bytes = c.size;
            mark(pass, -1);
            parse(&c);
            mark(pass, 2);
            generate(&c, &im);
            mark(pass, 3);
            planFile(&c, &im, &file);
            header(&im, &file);
            relocate(&im, &file);
            linkedit(&im, &file);
            mark(pass, 4);
            sign(&file);
            mark(pass, 5);
            publish(&c, &st, &file, (str)argv[2]);
            release(&c.mem);
            mark(pass, 6);
        }
        for (int i = 0; i < EVENTS; i += 1)
        {
            close(group[i]);
        }
    }
    printf("file\t%s\ntokens\t%lu\nbytes\t%lu\nstage", argv[1], tokens, bytes);
    for (int pass = 0; pass < PASSES; pass += 1)
    {
        for (int i = 0; i < EVENTS; i += 1)
        {
            printf("\t%s", event_names[pass][i]);
        }
    }
    printf("\tinsns/tok\tbmiss/tok\tcyc/tok\n");
    unsigned long total[PASSES][EVENTS] = {0};
    for (int s = 0; s <= STAGES; s += 1)
    {
        printf("%s", s < STAGES ? stage_names[s] : "sum");
        for (int pass = 0; pass < PASSES; pass += 1)
        {
            for (int i = 0; i < EVENTS; i += 1)
            {
                unsigned long v = s < STAGES ? sums[pass][s][i] / reps : total[pass][i];
                total[pass][i] += s < STAGES ? v : 0;
                printf("\t%lu", v);
            }
        }
        double t = tokens;
        unsigned long* row = s < STAGES ? sums[0][s] : total[0];
        double scale = s < STAGES ? reps : 1;
        printf("\t%.1f\t%.3f\t%.1f\n", row[1] / scale / t, row[3] / scale / t, row[0] / scale / t);
    }
    return 0;
}
