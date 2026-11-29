// gen_main.c: the tape generator alone, on already preprocessed text (clang -E -P): the scalar test front lexes the
// file (untimed), then tape_cc_compile runs with perf counters around it.
//   gen_main FILE.i [-o OUT.o] [--repeat N] [--window TOKENS] [--counters] [--no-pic] [--quiet]
#define _GNU_SOURCE
#define BUSTER_TAPE_DEBUG_BAIL 1
#define BUSTER_TAPE_DEBUG_STATS 1
#include "buster/compiler/c_tape_scalar_front.c"
#include "buster/compiler/c_tape_cc.c"

#include <linux/perf_event.h>
#include <stdio.h>
#include <sys/syscall.h>
#include <time.h>

static double now_ms(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec * 1e3 + (double)ts.tv_nsec / 1e6;
}

#define COUNTERS 4
static const char* const counter_names[COUNTERS] = { "cycles", "instructions", "branch-misses", "branches" };
static int counter_fds[COUNTERS] = { -1, -1, -1, -1 };
static void counters_open(void)
{
    static const uint64_t configs[COUNTERS] = { PERF_COUNT_HW_CPU_CYCLES, PERF_COUNT_HW_INSTRUCTIONS, PERF_COUNT_HW_BRANCH_MISSES, PERF_COUNT_HW_BRANCH_INSTRUCTIONS };
    for (uint32_t i = 0; i < COUNTERS; i += 1)
    {
        struct perf_event_attr attr;
        memset(&attr, 0, sizeof(attr));
        attr.type = PERF_TYPE_HARDWARE;
        attr.size = sizeof(attr);
        attr.config = configs[i];
        attr.exclude_kernel = 1;
        attr.exclude_hv = 1;
        counter_fds[i] = (int)syscall(SYS_perf_event_open, &attr, 0, -1, -1, 0);
    }
}
static void counters_read(uint64_t* values)
{
    for (uint32_t i = 0; i < COUNTERS; i += 1)
    {
        values[i] = 0;
        if (counter_fds[i] >= 0 && read(counter_fds[i], &values[i], 8) != 8) { values[i] = 0; }
    }
}

static int compare_u64(const void* a, const void* b)
{
    const uint64_t x = *(const uint64_t*)a;
    const uint64_t y = *(const uint64_t*)b;
    return x < y ? -1 : x > y;
}
static int compare_double(const void* a, const void* b)
{
    const double x = *(const double*)a;
    const double y = *(const double*)b;
    return x < y ? -1 : x > y;
}

int main(int argc, char** argv)
{
    const char* input = NULL;
    const char* output = NULL;
    uint32_t repeat = 1;
    uint32_t window = 0;
    bool counters = false;
    bool pic = true;
    bool quiet = false;
    for (int i = 1; i < argc; i += 1)
    {
        if (strcmp(argv[i], "-o") == 0) { output = argv[++i]; }
        else if (strcmp(argv[i], "--repeat") == 0) { repeat = (uint32_t)atoi(argv[++i]); }
        else if (strcmp(argv[i], "--window") == 0) { window = (uint32_t)atoi(argv[++i]); }
        else if (strcmp(argv[i], "--counters") == 0) { counters = true; }
        else if (strcmp(argv[i], "--no-pic") == 0) { pic = false; }
        else if (strcmp(argv[i], "--quiet") == 0) { quiet = true; }
        else { input = argv[i]; }
    }
    if (input == NULL) { fprintf(stderr, "usage: gen_main FILE.i [-o OUT.o] [--repeat N] [--window TOKENS] [--counters] [--no-pic]\n"); return 2; }
    if (counters) { counters_open(); }
    static uint64_t samples[COUNTERS][4096];
    static double times[4096];
    static double write_times[4096];
    int status = 0;
    uint64_t tokens = 0;
    uint64_t text_bytes = 0;
    if (repeat > 4096) { repeat = 4096; }
    for (uint32_t r = 0; r < repeat && status == 0; r += 1)
    {
        TapeArena arena;
        if (!tape_arena_init(&arena, UINT64_C(12) << 30)) { fprintf(stderr, "no reservation\n"); return 2; }
        Tape tape;
        TapeCompiled compiled;
        const CDirectRequest request = { .input_path = input, .output_path = output, .pic = pic, .unwind_tables = true };
        if (!tape_scalar_open(&tape, &arena, input, window, false))
        {
            fprintf(stderr, "front: %s\n", tape.bail != NULL ? tape.bail : "can't read the input");
            status = 1;
        }
        else
        {
            uint64_t before[COUNTERS];
            uint64_t after[COUNTERS];
            counters_read(before);
            const double t0 = now_ms();
            const bool ok = tape_cc_compile(&tape, &arena, &request, &compiled);
            const double t1 = now_ms();
            counters_read(after);
            times[r] = t1 - t0;
            for (uint32_t c = 0; c < COUNTERS; c += 1) { samples[c][r] = after[c] - before[c]; }
            tokens = tape.tokens;
            if (!ok)
            {
                fprintf(stderr, "bail: %s\n", tape.bail != NULL ? tape.bail : "(no reason)");
                if (window == 0 && getenv("BAIL_CONTEXT") != NULL)
                {
                    const uint32_t at = tape_cc_debug_bail_pos;
                    fprintf(stderr, "  at token %u:", at);
                    for (uint32_t t = at > 24 ? at - 24 : 0; t < at + 8 && t < tape.count; t += 1)
                    {
                        const uint32_t kind = tape.kinds[t];
                        if (t == at) { fprintf(stderr, " <<<"); }
                        if (kind == TAPE_IDENT) { fprintf(stderr, " %s", tape_ident_text(&tape.idents, tape.data[t])); }
                        else if (kind == TAPE_INT) { fprintf(stderr, " %u", tape.data[t]); }
                        else if (kind < TAPE_KIND_COUNT) { fprintf(stderr, " %s", tape_kind_spellings[kind]); }
                        if (t == at) { fprintf(stderr, " >>>"); }
                    }
                    fprintf(stderr, "\n");
                }
                status = 1;
            }
            else
            {
                text_bytes = compiled.sections[TAPE_SECTION_TEXT].used;
                if (r == 0 && getenv("TABLE_SIZES") != NULL)
                {
                    const TapeCC* const cc = tape_cc_debug_last;
                    fprintf(stderr, "tables (written bytes): bindings %lu tags %lu globals %lu (idents %u), types %lu classes %u, members %lu, member slots %lu (other %lu), params %lu, undo-max ? labels ? cases ?\n",
                            (unsigned long)tape.idents.count * 16ul, (unsigned long)tape.idents.count * 4ul, (unsigned long)tape.idents.count * 4ul, tape.idents.count,
                            (unsigned long)cc->type_count * sizeof(TapeType), cc->type_count, (unsigned long)cc->member_count * sizeof(TapeMember),
                            (unsigned long)(cc->member_slot_mask + 1ul) * sizeof(TapeMemberSlot), (unsigned long)cc->member_slots_other_used * sizeof(TapeMemberSlot), (unsigned long)cc->param_count * 4ul);
                    static const char* const names[TAPE_SECTION_COUNT] = { 0 };
                    (void)names;
                    for (uint32_t s = 0; s < TAPE_SECTION_COUNT; s += 1)
                    {
                        fprintf(stderr, "  section %u: %lu bytes, %u relocations (%lu bytes of TapeReloc)\n", s, (unsigned long)compiled.sections[s].used, compiled.reloc_counts[s], (unsigned long)compiled.reloc_counts[s] * sizeof(TapeReloc));
                    }
                    fprintf(stderr, "  symbols %u (%lu bytes), fixups %u (%lu bytes), functions %u (%lu bytes), names %u bytes, sizeof TapeCC %lu, TapeMember %lu, TapeMemberSlot %lu, TapeReloc %lu\n",
                            compiled.sym_count, (unsigned long)compiled.sym_count * sizeof(TapeObjSym), compiled.fixup_count, (unsigned long)compiled.fixup_count * sizeof(TapeReloc),
                            compiled.function_count, (unsigned long)compiled.function_count * sizeof(TapeFunctionRange), compiled.names_used, (unsigned long)sizeof(TapeCC), (unsigned long)sizeof(TapeMember), (unsigned long)sizeof(TapeMemberSlot), (unsigned long)sizeof(TapeReloc));
                }
                if (output != NULL)
                {
                    const double w0 = now_ms();
                    if (tape_object_write(&compiled, output) != 0) { fprintf(stderr, "can't write %s\n", output); status = 2; }
                    write_times[r] = now_ms() - w0;
                }
            }
        }
        tape_arena_destroy(&arena);
    }
    if (status == 0 && !quiet)
    {
        qsort(times, repeat, sizeof(double), compare_double);
        qsort(write_times, repeat, sizeof(double), compare_double);
        printf("tokens %llu text %llu median-ms compile %.3f write %.3f best %.3f runs %u\n", (unsigned long long)tokens, (unsigned long long)text_bytes, times[repeat / 2], write_times[repeat / 2], times[0], repeat);
        if (counters)
        {
            for (uint32_t c = 0; c < COUNTERS; c += 1)
            {
                qsort(samples[c], repeat, sizeof(uint64_t), compare_u64);
                printf("median %s %llu (%.2f a token)\n", counter_names[c], (unsigned long long)samples[c][repeat / 2], (double)samples[c][repeat / 2] / (double)tokens);
            }
        }
    }
    return status;
}
