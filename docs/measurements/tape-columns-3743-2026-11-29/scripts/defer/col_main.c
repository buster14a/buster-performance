// col_main.c: the tape generator alone on preprocessed text (clang -E -P), with marks at every file-scope
// declaration and every statement (col_trace.c).
//   col_main FILE.i --dump DIR                    one compile; the marks, the tokens, each identifier token's binding,
//                                                 each member token's resolution, every interval's code and the
//                                                 generator's tables go to DIR
//   col_main FILE.i --time EVENT --repeat N --out FILE
//                                                 N compiles; EVENT (cycles, instructions, misses, branches) read by
//                                                 rdpmc at every mark; FILE gets a line a mark: the interval's mean
//   col_main FILE.i --plain --repeat N            N compiles without marks' work, the four counters around each (read
//                                                 by the system call)
#define _GNU_SOURCE
#define BUSTER_TAPE_DEBUG_BAIL 1
#define BUSTER_TAPE_DEBUG_STATS 1
#define BUSTER_TAPE_TRACE 1
#include "buster/compiler/c_tape_scalar_front.c"
#include "buster/compiler/c_tape_cc.c"

#include <time.h>

static double now_ms(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec * 1e3 + (double)ts.tv_nsec / 1e6;
}

#define COUNTERS 4
static const char* const counter_names[COUNTERS] = { "cycles", "instructions", "misses", "branches" };
static const uint64_t counter_configs[COUNTERS] = { PERF_COUNT_HW_CPU_CYCLES, PERF_COUNT_HW_INSTRUCTIONS, PERF_COUNT_HW_BRANCH_MISSES, PERF_COUNT_HW_BRANCH_INSTRUCTIONS };
static int counter_fds[COUNTERS] = { -1, -1, -1, -1 };
static void counters_open(void)
{
    for (uint32_t i = 0; i < COUNTERS; i += 1)
    {
        struct perf_event_attr attr;
        memset(&attr, 0, sizeof(attr));
        attr.type = PERF_TYPE_HARDWARE;
        attr.size = sizeof(attr);
        attr.config = counter_configs[i];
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

static bool dump(const char* dir, const char* name, const void* bytes, uint64_t size)
{
    char path[4096];
    snprintf(path, sizeof(path), "%s/%s", dir, name);
    FILE* const f = fopen(path, "wb");
    bool ok = f != NULL;
    if (ok)
    {
        ok = size == 0 || fwrite(bytes, 1, size, f) == size;
        ok = fclose(f) == 0 && ok;
    }
    if (!ok) { fprintf(stderr, "can't write %s\n", path); }
    return ok;
}

int main(int argc, char** argv)
{
    const char* input = NULL;
    const char* dump_dir = NULL;
    const char* out = NULL;
    const char* event = NULL;
    uint32_t repeat = 1;
    bool plain = false;
    for (int i = 1; i < argc; i += 1)
    {
        if (strcmp(argv[i], "--dump") == 0) { dump_dir = argv[++i]; }
        else if (strcmp(argv[i], "--time") == 0) { event = argv[++i]; }
        else if (strcmp(argv[i], "--out") == 0) { out = argv[++i]; }
        else if (strcmp(argv[i], "--repeat") == 0) { repeat = (uint32_t)atoi(argv[++i]); }
        else if (strcmp(argv[i], "--plain") == 0) { plain = true; }
        else if (strcmp(argv[i], "--defer") == 0) { col_defer.mode = 1; col_defer.batch = (uint32_t)atoi(argv[++i]); col_defer.sorted = 1; col_defer.ifs = 1; col_defer.second = 1; col_defer.key_tokens = 8; }
        else if (strcmp(argv[i], "--defer-source") == 0) { col_defer.sorted = 0; }
        else if (strcmp(argv[i], "--defer-no-ifs") == 0) { col_defer.ifs = 0; }
        else if (strcmp(argv[i], "--defer-first") == 0) { col_defer.second = 0; }
        else if (strcmp(argv[i], "--defer-prefetch") == 0) { col_defer.prefetch = (uint32_t)atoi(argv[++i]); }
        else if (strcmp(argv[i], "--defer-order") == 0) { col_defer.order = (uint32_t)atoi(argv[++i]); }
        else if (strcmp(argv[i], "--defer-key") == 0) { col_defer.key_tokens = (uint32_t)atoi(argv[++i]); }
        else if (strcmp(argv[i], "--defer-dump") == 0) { col_defer.dump = fopen(argv[++i], "w"); }
        else { input = argv[i]; }
    }
    if (input == NULL || (dump_dir == NULL && event == NULL && !plain)) { fprintf(stderr, "usage: col_main FILE.i (--dump DIR | --time EVENT --repeat N --out FILE | --plain --repeat N)\n"); return 2; }
    ColTrace* const t = &col_trace;
    t->marks = (ColMark*)calloc(COL_MARKS_MAX, sizeof(ColMark));
    t->sums = (uint64_t*)calloc(COL_MARKS_MAX, sizeof(uint64_t));
    uint64_t overhead = 0;
    if (dump_dir != NULL)
    {
        t->mode = 1;
        t->snap = (uint8_t*)malloc(COL_SNAP_MAX);
        t->bindings = (TapeValue*)calloc(COL_TOKENS_MAX, sizeof(TapeValue));
        col_members = (ColMember*)calloc(COL_TOKENS_MAX, sizeof(ColMember));
        repeat = 1;
    }
    else if (event != NULL)
    {
        uint32_t which = COUNTERS;
        for (uint32_t i = 0; i < COUNTERS; i += 1) { if (strcmp(event, counter_names[i]) == 0) { which = i; } }
        if (which == COUNTERS || !col_counter_open(PERF_TYPE_HARDWARE, counter_configs[which])) { fprintf(stderr, "no counter for %s by rdpmc\n", event); return 2; }
        t->mode = 2;
        // What a read costs in its own unit: 4,096 reads one after another, the median of the differences.
        static uint64_t gaps[4096];
        uint64_t last = col_counter();
        for (uint32_t i = 0; i < 4096; i += 1) { const uint64_t now = col_counter(); gaps[i] = now - last; last = now; }
        qsort(gaps, 4096, sizeof(uint64_t), compare_u64);
        overhead = gaps[2048];
    }
    else
    {
        counters_open();
        if (col_defer.mode != 0 && !col_counter_open(PERF_TYPE_HARDWARE, PERF_COUNT_HW_CPU_CYCLES)) { fprintf(stderr, "no cycle counter by rdpmc for the flush's parts\n"); }
    }
    static uint64_t samples[COUNTERS][4096];
    static uint64_t totals[4096];
    static double times[4096];
    int status = 0;
    uint64_t tokens = 0;
    uint32_t marks = 0;
    if (repeat > 4096) { repeat = 4096; }
    for (uint32_t r = 0; r < repeat && status == 0; r += 1)
    {
        TapeArena arena;
        if (!tape_arena_init(&arena, UINT64_C(12) << 30)) { fprintf(stderr, "no reservation\n"); return 2; }
        Tape tape;
        TapeCompiled compiled;
        const CDirectRequest request = { .input_path = input, .output_path = NULL, .pic = true, .unwind_tables = true };
        if (!tape_scalar_open(&tape, &arena, input, 0, false))
        {
            fprintf(stderr, "front: %s\n", tape.bail != NULL ? tape.bail : "can't read the input");
            status = 1;
        }
        else
        {
            uint64_t before[COUNTERS] = { 0 };
            uint64_t after[COUNTERS] = { 0 };
            t->count = 0;
            if (plain) { counters_read(before); }
            const double t0 = now_ms();
            if (t->mode == 2) { t->last = col_counter(); }
            const uint64_t first = t->last;
            const bool ok = tape_cc_compile(&tape, &arena, &request, &compiled);
            totals[r] = t->last - first;
            const double t1 = now_ms();
            if (plain) { counters_read(after); }
            times[r] = t1 - t0;
            for (uint32_t c = 0; c < COUNTERS; c += 1) { samples[c][r] = after[c] - before[c]; }
            tokens = tape.tokens;
            if (r == 0) { marks = t->count; }
            if (!ok) { fprintf(stderr, "bail: %s\nbail at token %u\n", tape.bail != NULL ? tape.bail : "(no reason)", tape_cc_debug_bail_pos); status = 1; }
            else if (t->count != marks) { fprintf(stderr, "run %u has %u marks, the first had %u\n", r, t->count, marks); status = 1; }
            else if (dump_dir != NULL)
            {
                const TapeCC* const cc = tape_cc_debug_last;
                bool ok2 = dump(dump_dir, "marks.bin", t->marks, (uint64_t)t->count * sizeof(ColMark));
                ok2 = dump(dump_dir, "snap.bin", t->snap, t->snap_used) && ok2;
                ok2 = dump(dump_dir, "kinds.bin", tape.kinds, tape.count) && ok2;
                ok2 = dump(dump_dir, "data.bin", tape.data, (uint64_t)tape.count * 4u) && ok2;
                ok2 = dump(dump_dir, "bindings.bin", t->bindings, (uint64_t)tape.count * sizeof(TapeValue)) && ok2;
                ok2 = dump(dump_dir, "members.bin", col_members, (uint64_t)tape.count * sizeof(ColMember)) && ok2;
                ok2 = dump(dump_dir, "numbers.bin", tape.numbers, (uint64_t)tape.number_count * sizeof(TapeNumber)) && ok2;
                ok2 = dump(dump_dir, "strings.bin", tape.strings, (uint64_t)tape.string_count * sizeof(TapeString)) && ok2;
                ok2 = dump(dump_dir, "strbytes.bin", tape.string_bytes, tape.string_bytes_used) && ok2;
                ok2 = dump(dump_dir, "types.bin", cc->types, (uint64_t)cc->type_count * sizeof(TapeType)) && ok2;
                ok2 = dump(dump_dir, "classes.bin", cc->type_classes, cc->type_count) && ok2;
                ok2 = dump(dump_dir, "syms.bin", compiled.syms, (uint64_t)compiled.sym_count * sizeof(TapeObjSym)) && ok2;
                ok2 = dump(dump_dir, "relocs.bin", compiled.relocs[TAPE_SECTION_TEXT], (uint64_t)compiled.reloc_counts[TAPE_SECTION_TEXT] * sizeof(TapeReloc)) && ok2;
                ok2 = dump(dump_dir, "fixups.bin", compiled.fixups, (uint64_t)compiled.fixup_count * sizeof(TapeReloc)) && ok2;
                ok2 = dump(dump_dir, "text.bin", compiled.sections[TAPE_SECTION_TEXT].bytes, compiled.sections[TAPE_SECTION_TEXT].used) && ok2;
                // The identifiers' names, a line each from id 1.
                char path[4096];
                snprintf(path, sizeof(path), "%s/idents.txt", dump_dir);
                FILE* const f = fopen(path, "w");
                if (f != NULL)
                {
                    for (uint32_t id = 1; id <= tape.idents.count; id += 1) { fprintf(f, "%s\n", tape_ident_text(&tape.idents, id)); }
                    fclose(f);
                }
                snprintf(path, sizeof(path), "%s/kinds.txt", dump_dir);
                FILE* const g = fopen(path, "w");
                if (g != NULL)
                {
                    for (uint32_t k = 0; k < TAPE_KIND_COUNT; k += 1) { fprintf(g, "%u %s\n", k, tape_kind_spellings[k] != NULL ? tape_kind_spellings[k] : "?"); }
                    fclose(g);
                }
                printf("dumped %u marks, %u tokens, %u bytes of code in the snapshot (.text %llu), %u types, %u symbols, %u relocations, %u fixups\n", t->count, tape.count, t->snap_used,
                       (unsigned long long)compiled.sections[TAPE_SECTION_TEXT].used, cc->type_count, compiled.sym_count, compiled.reloc_counts[TAPE_SECTION_TEXT], compiled.fixup_count);
                status = ok2 ? 0 : 2;
            }
        }
        tape_arena_destroy(&arena);
    }
    if (status == 0 && event != NULL)
    {
        qsort(totals, repeat, sizeof(uint64_t), compare_u64);
        printf("%s: %u marks, a read costs %llu, median total %llu, %u runs, %llu tokens\n", event, marks, (unsigned long long)overhead, (unsigned long long)totals[repeat / 2], repeat, (unsigned long long)tokens);
        if (out != NULL)
        {
            FILE* const f = fopen(out, "w");
            if (f == NULL) { fprintf(stderr, "can't write %s\n", out); return 2; }
            fprintf(f, "# %s by rdpmc: a line a mark, the interval from it to the next, the mean of %u runs; a read costs %llu\n", event, repeat, (unsigned long long)overhead);
            for (uint32_t i = 0; i + 1u < marks; i += 1) { fprintf(f, "%.2f\n", (double)t->sums[i + 1u] / (double)repeat); }
            fclose(f);
        }
    }
    if (status == 0 && plain)
    {
        qsort(times, repeat, sizeof(double), (int (*)(const void*, const void*))compare_u64);
        printf("plain: tokens %llu runs %u\n", (unsigned long long)tokens, repeat);
        for (uint32_t c = 0; c < COUNTERS; c += 1)
        {
            qsort(samples[c], repeat, sizeof(uint64_t), compare_u64);
            printf("median %s %llu (%.2f a token)\n", counter_names[c], (unsigned long long)samples[c][repeat / 2], (double)samples[c][repeat / 2] / (double)tokens);
        }
    }
    if (status == 0 && col_defer.mode != 0)
    {
        const ColDefer* const d = &col_defer;
        // (The counts are the last compile's; the flush's parts' cycles are the last compile's too.)
        printf("defer: batch %u sorted %u ifs %u second %u: %llu statements and %llu if heads set aside (%llu tokens, %llu names), %llu statements and %llu if heads kept in place, %llu flushes\n", d->batch, d->sorted, d->ifs,
               d->second, (unsigned long long)d->statements, (unsigned long long)d->if_heads, (unsigned long long)d->tokens, (unsigned long long)d->names, (unsigned long long)d->refused, (unsigned long long)d->refused_ifs,
               (unsigned long long)d->flushes);
        printf("defer: %llu bytes of fragments, %llu jumps and %llu relocations and fixups linked, %u bytes gathered; cycles: sort %llu, second pass %llu, link %llu\n", (unsigned long long)d->fragment_bytes,
               (unsigned long long)d->jumps_linked, (unsigned long long)d->relocs_linked, d->linked_used, (unsigned long long)d->cycles_sort, (unsigned long long)d->cycles_second, (unsigned long long)d->cycles_link);
    }
    return status;
}
