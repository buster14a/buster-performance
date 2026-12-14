// front_main.c: a harness around the tape path's front (#3743): the request the driver builds for `-c FILE` with
// --predefines FILE, -isystem/-I directories and -D/-U macros; pulls windows to the unit's end and counts or dumps
// the tokens. --dump prints one normalized token a line (the oracle script compares it with clang -E's).
#define _GNU_SOURCE
#include "buster/compiler/c_tape_front.c"

#include <linux/perf_event.h>
#include <sys/syscall.h>

static double now_ms(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec * 1e3 + (double)ts.tv_nsec / 1e6;
}

#define COUNTERS 6
static const char* const counter_names[COUNTERS] = { "cycles", "instructions", "branch-misses", "l1d-read-misses", "stalled-frontend", "kernel-cycles" };
static int counter_fds[COUNTERS] = { -1, -1, -1, -1, -1, -1 };
static bool counters_on;
static void counters_open(void)
{
    static const uint32_t types[COUNTERS] = { PERF_TYPE_HARDWARE, PERF_TYPE_HARDWARE, PERF_TYPE_HARDWARE, PERF_TYPE_HW_CACHE, PERF_TYPE_HARDWARE, PERF_TYPE_HARDWARE };
    static const uint64_t configs[COUNTERS] = { PERF_COUNT_HW_CPU_CYCLES, PERF_COUNT_HW_INSTRUCTIONS, PERF_COUNT_HW_BRANCH_MISSES,
                                                PERF_COUNT_HW_CACHE_L1D | (PERF_COUNT_HW_CACHE_OP_READ << 8) | (PERF_COUNT_HW_CACHE_RESULT_MISS << 16),
                                                PERF_COUNT_HW_STALLED_CYCLES_FRONTEND, PERF_COUNT_HW_CPU_CYCLES };
    for (uint32_t i = 0; i < COUNTERS; i += 1)
    {
        struct perf_event_attr attr;
        memset(&attr, 0, sizeof(attr));
        attr.type = types[i];
        attr.size = sizeof(attr);
        attr.config = configs[i];
        attr.exclude_kernel = i != 5;
        attr.exclude_user = i == 5;
        attr.exclude_hv = 1;
        counter_fds[i] = (int)syscall(SYS_perf_event_open, &attr, 0, -1, -1, 0);
    }
    counters_on = true;
}
static void counters_read(uint64_t* values)
{
    for (uint32_t i = 0; i < COUNTERS; i += 1)
    {
        values[i] = 0;
        if (counter_fds[i] >= 0 && read(counter_fds[i], &values[i], 8) != 8) { values[i] = 0; }
    }
}

// The driver's answers (pp_feature), from a table: FEATURES names a file of lines "QUERY NAME VALUE"; a query it
// lacks is logged (FEATURE_LOG) and answered 0.
static struct { uint32_t query; char name[64]; uint32_t value; } feature_rows[4096];
static uint32_t feature_count;
static bool feature_log;
static uint32_t feature_query(void* context, uint32_t query, const uint8_t* name, uint32_t length)
{
    (void)context;
    for (uint32_t i = 0; i < feature_count; i += 1)
    {
        if (feature_rows[i].query == query && strlen(feature_rows[i].name) == length && memcmp(feature_rows[i].name, name, length) == 0) { return feature_rows[i].value; }
    }
    if (feature_log) { fprintf(stderr, "feature-query %u %.*s\n", query, (int)length, (const char*)name); }
    if (feature_count < 4096u && length < 64u)
    {
        feature_rows[feature_count].query = query; memcpy(feature_rows[feature_count].name, name, length); feature_rows[feature_count].name[length] = 0;
        feature_rows[feature_count].value = 0; feature_count += 1;
    }
    return 0;
}

// A sampling profile without a performance counter (--sample FILE): SIGPROF every 200 us of CPU time, the interrupted
// instruction's address recorded; the addresses are written at the end, for addr2line.
#include <signal.h>
#include <sys/time.h>
#include <ucontext.h>
static uint64_t sample_addresses[1u << 20];
static uint32_t sample_count;
static void sample_handler(int signal_number, siginfo_t* info, void* context)
{
    (void)signal_number;
    (void)info;
    const ucontext_t* const user = (const ucontext_t*)context;
    if (sample_count < (1u << 20)) { sample_addresses[sample_count] = (uint64_t)user->uc_mcontext.gregs[REG_RIP]; sample_count += 1; }
}
static void sample_start(void)
{
    struct sigaction action;
    memset(&action, 0, sizeof(action));
    action.sa_sigaction = sample_handler;
    action.sa_flags = SA_SIGINFO | SA_RESTART;
    sigaction(SIGPROF, &action, NULL);
    const struct itimerval interval = { .it_interval = { .tv_sec = 0, .tv_usec = 200 }, .it_value = { .tv_sec = 0, .tv_usec = 200 } };
    setitimer(ITIMER_PROF, &interval, NULL);
}

static const char* const number_types[] = { "int", "uint", "long", "ulong", "llong", "ullong", "float", "double", "ldouble", "float16" };

static void dump_tokens(FILE* out, const Tape* tape, uint32_t from, uint32_t to)
{
    for (uint32_t i = from; i < to; i += 1)
    {
        const uint32_t kind = tape->kinds[i];
        const uint32_t data = tape->data[i];
        if (kind == TAPE_IDENT) { fprintf(out, "I:%s\n", tape_ident_text(&tape->idents, data)); }
        else if (kind == TAPE_INT) { fprintf(out, "N:int:%u\n", data); }
        else if (kind == TAPE_NUMBER)
        {
            const TapeNumber number = tape->numbers[data];
            if (number.type <= TAPE_NUMBER_ULLONG) { fprintf(out, "N:%s:%llu\n", number_types[number.type], (unsigned long long)number.bits); }
            else { fprintf(out, "N:%s:%016llx\n", number_types[number.type], (unsigned long long)number.bits); }
        }
        else if (kind == TAPE_STRING)
        {
            const TapeString string = tape->strings[data];
            fputs("S:", out);
            if (string.prefix != 0) { fprintf(out, "%c:", string.prefix); }
            for (uint32_t b = 0; b < string.length; b += 1) { fprintf(out, "%02x", tape->string_bytes[string.offset + b]); }
            fputc('\n', out);
        }
        else if (kind == TAPE_EOF) { }
        else if (kind < TAPE_KIND_COUNT && tape_kind_spellings[kind] != NULL) { fprintf(out, "%s%s\n", kind >= TAPE_KW_FIRST ? "K:" : "P:", tape_kind_spellings[kind]); }
        else { fprintf(out, "?:%u\n", kind); }
    }
}

static int compare_u64(const void* a, const void* b)
{
    const uint64_t x = *(const uint64_t*)a;
    const uint64_t y = *(const uint64_t*)b;
    return x < y ? -1 : x > y ? 1 : 0;
}

int main(int argc, char** argv)
{
    {
        const char* path = getenv("FEATURES");
        feature_log = getenv("FEATURE_LOG") != NULL;
        FILE* f = path != NULL ? fopen(path, "r") : NULL;
        if (f != NULL)
        {
            while (feature_count < 4096u && fscanf(f, "%u %63s %u", &feature_rows[feature_count].query, feature_rows[feature_count].name, &feature_rows[feature_count].value) == 3) { feature_count += 1; }
            fclose(f);
        }
    }
    const char* dirs[64];
    uint8_t sys[64];
    uint32_t dir_count = 0;
    uint32_t quote_count = 0;
    const char* macros[512];
    uint32_t macro_count = 0;
    const char* includes[16];
    uint32_t include_count = 0;
    const char* input = NULL;
    const char* predefines = NULL;
    uint32_t repeat = 1;
    uint32_t window = 0;
    uint32_t segment = 0;
    uint32_t keep_back = 0;
    bool dump = false;
    bool summary = false;
    bool unsigned_char = false;
    bool c23 = false;
    bool strict = false;
    bool any_pragma = false;
    const char* sample_path = NULL;
    for (int pass = 0; pass < 2; pass += 1)
    {
        for (int i = 1; i < argc; i += 1)
        {
            if (strncmp(argv[i], "-I", 2) == 0) { if (pass == 0) { dirs[dir_count] = argv[i] + 2; sys[dir_count] = 0; dir_count += 1; quote_count += 1; } }
            else if (strcmp(argv[i], "-isystem") == 0) { if (pass == 1) { dirs[dir_count] = argv[i + 1]; sys[dir_count] = 1; dir_count += 1; } i += 1; }
            else if (strncmp(argv[i], "-D", 2) == 0) { if (pass == 0) { char* m = malloc(strlen(argv[i]) + 1); m[0] = 'D'; strcpy(m + 1, argv[i] + 2); macros[macro_count++] = m; } }
            else if (strncmp(argv[i], "-U", 2) == 0) { if (pass == 0) { char* m = malloc(strlen(argv[i]) + 1); m[0] = 'U'; strcpy(m + 1, argv[i] + 2); macros[macro_count++] = m; } }
            else if (strcmp(argv[i], "--predefines") == 0) { predefines = argv[i + 1]; i += 1; }
            else if (strcmp(argv[i], "-include") == 0) { if (pass == 0) { includes[include_count++] = argv[i + 1]; } i += 1; }
            else if (strcmp(argv[i], "--repeat") == 0) { repeat = (uint32_t)atoi(argv[i + 1]); i += 1; }
            else if (strcmp(argv[i], "--window") == 0) { window = (uint32_t)atoi(argv[i + 1]); i += 1; }
            else if (strcmp(argv[i], "--segment") == 0) { segment = (uint32_t)atoi(argv[i + 1]); i += 1; }
            else if (strcmp(argv[i], "--keep") == 0) { keep_back = (uint32_t)atoi(argv[i + 1]); i += 1; }
            else if (strcmp(argv[i], "--dump") == 0) { dump = true; }
            else if (strcmp(argv[i], "--summary") == 0) { summary = true; }
            else if (strcmp(argv[i], "--counters") == 0) { if (pass == 0) { counters_open(); } }
            else if (strcmp(argv[i], "-funsigned-char") == 0) { unsigned_char = true; }
            else if (strcmp(argv[i], "--c23") == 0) { c23 = true; }
            else if (strcmp(argv[i], "--strict") == 0) { strict = true; }
            else if (strcmp(argv[i], "--any-pragma") == 0) { any_pragma = true; }
            else if (strcmp(argv[i], "--sample") == 0) { sample_path = argv[i + 1]; i += 1; }
            else if (strcmp(argv[i], "--keywords") == 0)
            {
                if (pass == 0)
                {
                    for (uint32_t k = 0; k < BUSTER_TAPE_KEYWORD_SPELLINGS; k += 1) { printf("%s %s %u\n", tape_keywords[k].text, tape_kind_spellings[tape_keywords[k].kind], tape_keywords[k].when); }
                }
            }
            else if (argv[i][0] != '-') { if (pass == 0) { input = argv[i]; } }
        }
    }
    if (input == NULL) { return 0; }
    const CDirectRequest request = {
        .input_path = input,
        .predefines_path = predefines,
        .directories = dirs,
        .directory_system = sys,
        .directory_count = dir_count,
        .angled_first = 0,
        .macros = macros,
        .macro_count = macro_count,
        .includes = includes,
        .include_count = include_count,
        .unsigned_char = unsigned_char,
        .c23 = c23,
        .strict_iso = strict,
        .no_gnu_keywords = strict,
        .raw_strings = strict ? 0 : 2,
        .feature_query = feature_query,
    };
    (void)quote_count;
    static uint64_t samples[COUNTERS][4096];
    static double times[4096];
    int status = 0;
    uint64_t tokens = 0;
    const char* bail = NULL;
#ifdef BUSTER_FRONT_CLOCK
    front_clock_last = __rdtsc();
#endif
    if (sample_path != NULL) { sample_start(); }
    for (uint32_t r = 0; r < repeat && r < 4096u; r += 1)
    {
        uint64_t before[COUNTERS];
        uint64_t after[COUNTERS];
        if (counters_on) { counters_read(before); }
        const double t0 = now_ms();
        TapeArena arena;
        Tape tape;
        if (!tape_arena_init(&arena, UINT64_C(4) << 30)) { fprintf(stderr, "arena\n"); return 2; }
        arena.huge = true;   // as c_tape.c sets it for a large unit
        const bool opened = tape_front_open(&tape, &arena, &request);
        tokens = 0;
        if (opened)
        {
            if (window != 0 || segment != 0 || any_pragma) { tape_front_window(&tape, window != 0 ? window : BUSTER_FRONT_WINDOW_TOKENS, segment != 0 ? segment : BUSTER_FRONT_SEGMENT_TOKENS, any_pragma); }
            uint32_t pos = 0;   // the window's tokens before it are consumed
            bool more = true;
            while (more)
            {
                const uint32_t count = tape_refill(&tape, pos);
                more = count == 0 || tape.kinds[count - 1u] != TAPE_EOF;
                // A reader that holds back a few tokens each time: the stream must be the same.
                uint32_t upto = count;
                if (more && keep_back != 0) { upto = count > keep_back ? count - keep_back : count != 0 ? 1u : 0u; }
                if (dump && r == 0) { dump_tokens(stdout, &tape, 0, upto); }
                tokens += upto - (upto != 0 && tape.kinds[upto - 1u] == TAPE_EOF ? 1u : 0u);
                pos = upto;
            }
        }
        bail = tape.bail;
        const TapeFront* const F = opened ? tape_front_of(&tape) : NULL;
        const double t1 = now_ms();
        if (counters_on) { counters_read(after); for (uint32_t i = 0; i < COUNTERS; i += 1) { samples[i][r] = after[i] - before[i]; } }
        times[r] = t1 - t0;
        if (r + 1u == repeat && summary && F != NULL)
        {
            fprintf(stderr, "tokens %llu idents %u (capacity %u) macros %u body-tokens %u strings %u (%u bytes) numbers %u files %u heap %llu KB segments %llu expansions %llu fast %llu\n",
                    (unsigned long long)tokens, tape.idents.count, tape.idents.capacity, F->macro_count, F->body_count, tape.string_count, tape.string_bytes_used, tape.number_count, F->info_count,
                    (unsigned long long)((F->heap_used - (uint64_t)(((uint8_t*)F) - F->text)) >> 10), (unsigned long long)F->segments, (unsigned long long)F->expansions, (unsigned long long)F->fast_expansions);
        }
#ifdef BUSTER_FRONT_CENSUS
        if (F != NULL && r + 1u == repeat)
        {
            static const char* const count_names[31] = { "text-blocks", "line-blocks", "text-tokens", "line-tokens", "names", "numbers", "comment-blocks", "blocks-with-event", "irregular",
                                                         "number-more", "slash-events", "literals", "splices", "hashes", "line-ends", "text-calls", "line-calls", "slow-idents", "slow-long",
                                                         "skip-blocks", "skip-odd", "skip-directives", "budget-stops", "skip-bytes", "skips", "unused-arg-tokens", "unused-arg-calls", "plans-made", "plans-refused", "plan-uses", "plan-uses-refused" };
            for (uint32_t i = 0; i < 31; i += 1) { fprintf(stderr, "count %-20s %llu\n", count_names[i], (unsigned long long)front_counts[i]); }
            for (uint32_t top = 0; top < 60; top += 1)
            {
                uint32_t best = 0;
                for (uint32_t m = 1; m < F->macro_count && m < 65536u; m += 1) { if (front_census[m] > front_census[best]) { best = m; } }
                if (front_census[best] == 0) { break; }
                const FrontMacro* const macro = F->macros + best;
                fprintf(stderr, "census %6u %-28s flags %02x params %u body %u plain %x used %x\n", front_census[best], tape_ident_text(&tape.idents, macro->ident), macro->flags, macro->parameter_count, macro->body_count, macro->plain, macro->used);
                front_census[best] = 0;
            }
        }
#endif
        if (opened) { tape_front_close(&tape); }
        tape_arena_destroy(&arena);
        if (bail != NULL) { status = 1; }
    }
#ifdef BUSTER_FRONT_CLOCK
    {
        static const char* const names[BUSTER_FRONT_CLOCK_COUNT] = { "other", "lex", "resolve", "engine", "define", "condition", "skip", "include", "directive" };
        (void)front_clock(BUSTER_FRONT_CLOCK_OTHER);
        uint64_t total = 0;
        for (uint32_t i = 0; i < BUSTER_FRONT_CLOCK_COUNT; i += 1) { total += front_clock_ticks[i]; }
        fprintf(stderr, "clock (ticks a compile, %% of them):");
        for (uint32_t i = 0; i < BUSTER_FRONT_CLOCK_COUNT; i += 1) { fprintf(stderr, " %s %llu (%.1f%%)", names[i], (unsigned long long)(front_clock_ticks[i] / repeat), 100.0 * (double)front_clock_ticks[i] / (double)total); }
        fputc('\n', stderr);
    }
#endif
    if (sample_path != NULL)
    {
        const struct itimerval off = { 0 };
        setitimer(ITIMER_PROF, &off, NULL);
        FILE* const f = fopen(sample_path, "w");
        if (f != NULL)
        {
            for (uint32_t i = 0; i < sample_count; i += 1) { fprintf(f, "0x%llx\n", (unsigned long long)sample_addresses[i]); }
            fclose(f);
        }
    }
    if (bail != NULL) { fprintf(stderr, "bail: %s\n", bail); }
    if (summary)
    {
        double best = 1e30;
        for (uint32_t r = 0; r < repeat; r += 1) { best = times[r] < best ? times[r] : best; }
        fprintf(stderr, "status %d, best %.3f ms, %llu tokens\n", status, best, (unsigned long long)tokens);
        if (counters_on)
        {
            fprintf(stderr, "median-counters front");
            for (uint32_t i = 0; i < COUNTERS; i += 1)
            {
                qsort(samples[i], repeat, sizeof(uint64_t), compare_u64);
                fprintf(stderr, " %s %llu", counter_names[i], (unsigned long long)samples[i][repeat / 2u]);
            }
            fputc('\n', stderr);
        }
    }
    return status;
}
