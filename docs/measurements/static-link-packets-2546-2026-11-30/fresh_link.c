// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Original measurement harness for buster issue #2546. See README.md beside this file.
#define _GNU_SOURCE
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <fcntl.h>
#include <sched.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#define BUSTER_ARRAY_LENGTH(x) (sizeof(x) / sizeof((x)[0]))
#include "buster/compiler/string8.h"
#include "buster/compiler/lane.c"
#include "buster/compiler/x86_64_encoder.c"
#include "buster/compiler/link.c"
#include "buster/compiler/object_writer.c"
#include "buster/compiler/import.c"
#include "buster/compiler/runtime.c"
#include "buster/compiler/bind.c"
#include "buster/compiler/executable.c"
#include "buster/compiler/dynamic.c"
#include "buster/compiler/snapshot.c"

typedef struct Settings Settings;
struct Settings
{
    const char* object;
    const char* cache;
    const char* output;
    RuntimeKind kind;
    uint32_t runs;
    uint32_t cpu;
    bool cpu_given;
    bool prime;
};

typedef struct Stamp Stamp;
struct Stamp
{
    uint64_t nanoseconds;
    struct rusage usage;
};

typedef struct Cost Cost;
struct Cost
{
    uint64_t nanoseconds;
    uint64_t minor_faults;
    uint64_t major_faults;
    uint64_t rss_growth_kib;
};

typedef struct Input Input;
struct Input
{
    String8 bytes;
    String8* undefined;
    uint32_t undefined_count;
    LinkCapacity capacity;
};

typedef struct Work Work;
struct Work
{
    Arena tables;
    Arena names;
    Arena bytes;
    Arena scratch;
    Arena binding;
    char* object;
    Link link;
    Bind bind;
    ExecutableDynamic dynamic;
    ExecutableRuntime static_inputs;
};

static uint64_t measure_now(void)
{
    struct timespec time;
    const bool read = clock_gettime(CLOCK_MONOTONIC, &time) == 0;
    if (!read)
    {
        perror("clock_gettime");
        exit(1);
    }
    return (uint64_t)time.tv_sec * UINT64_C(1000000000) + (uint64_t)time.tv_nsec;
}

// Keep getrusage outside the nanosecond interval. Its own faults, if any, are
// included in the counter difference; the counters are diagnostic, not sampled.
static Stamp measure_begin(void)
{
    Stamp result = { 0 };
    if (getrusage(RUSAGE_SELF, &result.usage) != 0)
    {
        perror("getrusage");
        exit(1);
    }
    result.nanoseconds = measure_now();
    return result;
}

static Cost measure_end(Stamp first)
{
    const uint64_t end = measure_now();
    struct rusage usage;
    if (getrusage(RUSAGE_SELF, &usage) != 0)
    {
        perror("getrusage");
        exit(1);
    }
    const Cost result = {
        .nanoseconds = end - first.nanoseconds,
        .minor_faults = (uint64_t)(usage.ru_minflt - first.usage.ru_minflt),
        .major_faults = (uint64_t)(usage.ru_majflt - first.usage.ru_majflt),
        .rss_growth_kib = (uint64_t)(usage.ru_maxrss - first.usage.ru_maxrss),
    };
    return result;
}

static bool measure_number(const char* text, uint32_t* value)
{
    char* end = NULL;
    errno = 0;
    const unsigned long long parsed = strtoull(text, &end, 10);
    const bool valid = text[0] >= '0' && text[0] <= '9' && end != text && *end == 0 && errno == 0 && parsed <= UINT32_MAX;
    *value = valid ? (uint32_t)parsed : *value;
    return valid;
}

static bool measure_arguments(Settings* settings, int count, char** arguments)
{
    *settings = (Settings){ .kind = RUNTIME_KIND_STATIC, .runs = 1 };
    bool valid = true;
    for (int i = 1; valid && i < count; i += 1)
    {
        if (strcmp(arguments[i], "--prime") == 0)
        {
            settings->prime = true;
        }
        else if (i + 1 == count)
        {
            valid = false;
        }
        else if (strcmp(arguments[i], "--object") == 0)
        {
            settings->object = arguments[++i];
        }
        else if (strcmp(arguments[i], "--cache") == 0)
        {
            settings->cache = arguments[++i];
        }
        else if (strcmp(arguments[i], "--output") == 0)
        {
            settings->output = arguments[++i];
        }
        else if (strcmp(arguments[i], "--runs") == 0)
        {
            valid = measure_number(arguments[++i], &settings->runs) && settings->runs > 0 && settings->runs <= 100000;
        }
        else if (strcmp(arguments[i], "--cpu") == 0)
        {
            valid = measure_number(arguments[++i], &settings->cpu) && settings->cpu < CPU_SETSIZE;
            settings->cpu_given = true;
        }
        else if (strcmp(arguments[i], "--kind") == 0)
        {
            i += 1;
            valid = strcmp(arguments[i], "static") == 0 || strcmp(arguments[i], "dynamic") == 0 || strcmp(arguments[i], "static-pie") == 0;
            settings->kind = strcmp(arguments[i], "dynamic") == 0 ? RUNTIME_KIND_DYNAMIC :
                             strcmp(arguments[i], "static-pie") == 0 ? RUNTIME_KIND_STATIC_PIE : RUNTIME_KIND_STATIC;
        }
        else
        {
            valid = false;
        }
    }
    return valid && settings->cache != NULL && (settings->prime || (settings->object != NULL && settings->output != NULL));
}

// Pin the only thread to one permitted CPU. This harness never starts lanes.
static bool measure_pin(Settings* settings)
{
    cpu_set_t permitted;
    CPU_ZERO(&permitted);
    bool valid = sched_getaffinity(0, sizeof(permitted), &permitted) == 0;
    if (valid && !settings->cpu_given)
    {
        uint32_t first = 0;
        while (first < CPU_SETSIZE && !CPU_ISSET(first, &permitted))
        {
            first += 1;
        }
        settings->cpu = first;
    }
    valid = valid && settings->cpu < CPU_SETSIZE && CPU_ISSET(settings->cpu, &permitted);
    if (valid)
    {
        cpu_set_t selected;
        CPU_ZERO(&selected);
        CPU_SET(settings->cpu, &selected);
        valid = sched_setaffinity(0, sizeof(selected), &selected) == 0;
    }
    return valid;
}

static SnapshotResult measure_open(Runtime* runtime, const Settings* settings)
{
    return settings->kind == RUNTIME_KIND_STATIC ? runtime_open_static(runtime, settings->cache) :
           settings->kind == RUNTIME_KIND_STATIC_PIE ? runtime_open_static_pie(runtime, settings->cache) : runtime_open(runtime, settings->cache);
}

static const char* measure_kind(RuntimeKind kind)
{
    return kind == RUNTIME_KIND_STATIC ? "static" : kind == RUNTIME_KIND_STATIC_PIE ? "static-pie" : "dynamic";
}

static bool measure_read(Input* input, const char* path)
{
    *input = (Input){ 0 };
    const int file = open(path, O_RDONLY | O_CLOEXEC);
    struct stat status;
    bool valid = file >= 0 && fstat(file, &status) == 0 && S_ISREG(status.st_mode) && status.st_size > 0 && status.st_size <= (INT64_C(64) << 20);
    input->bytes.length = valid ? (uint64_t)status.st_size : 0;
    input->bytes.pointer = valid ? malloc(input->bytes.length) : NULL;
    valid = valid && input->bytes.pointer != NULL;
    uint64_t read_bytes = 0;
    while (valid && read_bytes < input->bytes.length)
    {
        const ssize_t amount = read(file, input->bytes.pointer + read_bytes, input->bytes.length - read_bytes);
        if (amount < 0 && errno == EINTR)
        {
            continue;
        }
        valid = amount > 0;
        read_bytes += valid ? (uint64_t)amount : 0;
    }
    if (file >= 0)
    {
        close(file);
    }
    ImportElf elf;
    ImportSymbols symbols;
    valid = valid && import_object_capacity(input->bytes, &input->capacity).error == IMPORT_ERROR_NONE &&
            import_elf(&elf, input->bytes, ET_REL).error == IMPORT_ERROR_NONE && import_symbols(&elf, &symbols).error == IMPORT_ERROR_NONE;
    input->undefined = valid ? calloc((uint64_t)symbols.count + 1, sizeof(String8)) : NULL;
    valid = valid && input->undefined != NULL;
    for (uint32_t i = 1; valid && i < symbols.count; i += 1)
    {
        const Elf64_Sym symbol = import_symbol(&symbols, i);
        uint32_t section;
        valid = import_symbol_section(&symbols, i, &symbol, &section);
        if (valid && section == SHN_UNDEF && ELF64_ST_BIND(symbol.st_info) != STB_LOCAL && symbol.st_name != 0)
        {
            valid = import_string(symbols.names, symbol.st_name, &input->undefined[input->undefined_count]);
            input->undefined_count += valid ? 1 : 0;
        }
    }
    return valid;
}

static bool measure_prepare(Work* work, const Input* input, const Runtime* runtime)
{
    if (work->scratch.base == NULL)
    {
        work->scratch = arena_reserve(UINT64_C(1) << 28);
        work->binding = arena_reserve(UINT64_C(1) << 28);
        work->object = malloc(input->bytes.length);
    }
    bool valid = work->scratch.base != NULL && work->binding.base != NULL && work->object != NULL;
    uint64_t name_bytes = 0;
    uint64_t atom_bytes = 0;
    LinkCapacity capacity = input->capacity;
    if (valid)
    {
        arena_pop_to(&work->scratch, 0);
        arena_pop_to(&work->binding, 0);
        const LinkCapacity extra = bind_capacity_needed(runtime, input->undefined, input->undefined_count, &work->scratch, &name_bytes, &atom_bytes);
        capacity.names += extra.names;
        capacity.atoms += extra.atoms;
        capacity.symbols += extra.symbols;
        capacity.fixups += extra.fixups;
        capacity.wide_addends += extra.wide_addends;
        capacity.priorities += extra.priorities;
        if (work->tables.base == NULL)
        {
            work->tables = arena_reserve(link_capacity_bytes(capacity));
            work->names = arena_reserve(name_bytes + input->bytes.length + 4096);
            work->bytes = arena_reserve(atom_bytes + 65536);
        }
        valid = work->tables.base != NULL && work->names.base != NULL && work->bytes.base != NULL;
    }
    if (valid)
    {
        arena_pop_to(&work->tables, 0);
        arena_pop_to(&work->names, 0);
        arena_pop_to(&work->bytes, 0);
        memcpy(work->object, input->bytes.pointer, input->bytes.length);
        valid = link_initialize(&work->link, &work->tables, &work->names, capacity);
        ImportObject imported;
        const String8 bytes = { .pointer = work->object, .length = input->bytes.length };
        const ImportResult result = valid ? import_object(&work->link, bytes, 0, BUSTER_LINK_SOURCE_PROGRAM, &work->scratch, &imported) :
                                            (ImportResult){ .error = IMPORT_ERROR_MEMORY };
        valid = valid && result.error == IMPORT_ERROR_NONE && imported.executable_stack_section == 0;
        if (!valid)
        {
            fprintf(stderr, "object import failed: error=%u section=%u symbol=%u relocation=%u type=%u\n",
                    result.error, result.section, result.symbol, result.relocation, result.type);
        }
    }
    return valid;
}

static bool measure_bind(Work* work, const Runtime* runtime)
{
    bool valid = bind_begin_borrowed(&work->bind, &work->link, runtime, &work->bytes, 1, &work->binding) &&
                 bind_end(&work->bind, &work->link) && link_check(&work->link) == LINK_ERROR_NONE;
    work->dynamic = (ExecutableDynamic){ 0 };
    work->static_inputs = (ExecutableRuntime){ 0 };
    if (valid && runtime->kind == RUNTIME_KIND_STATIC)
    {
        dynamic_static_inputs(&work->static_inputs, runtime, &work->bind);
    }
    else if (valid && runtime->kind == RUNTIME_KIND_STATIC_PIE)
    {
        dynamic_static_pie_inputs(&work->dynamic, &work->static_inputs, runtime, &work->bind);
    }
    else if (valid)
    {
        valid = dynamic_inputs(&work->dynamic, runtime, &work->bind, &work->binding);
    }
    if (!valid)
    {
        fprintf(stderr, "binding failed: bind_error=%u link_error=%u\n", work->bind.error, work->link.error);
    }
    return valid;
}

static bool measure_write(Work* work, const Runtime* runtime, const Settings* settings, ExecutableResult* written)
{
    const ExecutableOptions options = {
        .path = { .pointer = (char*)settings->output, .length = strlen(settings->output) },
        .entry = dynamic_global(runtime, &work->bind, "_start"),
        .dynamic = settings->kind != RUNTIME_KIND_STATIC ? &work->dynamic : NULL,
        .runtime = settings->kind != RUNTIME_KIND_DYNAMIC ? &work->static_inputs : NULL,
        .borrowed = runtime->snapshot,
        .borrowed_bytes = runtime->snapshot_bytes,
    };
    const bool valid = options.entry != 0 && executable_write(&work->link, &options, written);
    if (!valid)
    {
        fprintf(stderr, "write failed: error=%u cause=%u atom=%u symbol=%u fixup=%u call=%s errno=%d\n",
                written->error, written->cause, written->atom, written->symbol, written->fixup,
                written->call != NULL ? written->call : "-", written->system_error);
    }
    return valid;
}

static void measure_cost(const Cost* cost)
{
    printf("\t%llu\t%llu\t%llu\t%llu", (unsigned long long)cost->nanoseconds, (unsigned long long)cost->minor_faults,
           (unsigned long long)cost->major_faults, (unsigned long long)cost->rss_growth_kib);
}

static bool measure_runs(const Settings* settings, const Input* input)
{
    Work work = { 0 };
    ExecutableResult reference = { 0 };
    bool valid = true;
    puts("kind\trun\tcpu\topen_ns\topen_minflt\topen_majflt\topen_hwm_growth_kib\tprepare_ns\tprepare_minflt\tprepare_majflt\tprepare_hwm_growth_kib\tbind_check_ns\tbind_check_minflt\tbind_check_majflt\tbind_check_hwm_growth_kib\twrite_ns\twrite_minflt\twrite_majflt\twrite_hwm_growth_kib\topen_bind_write_ns\tall_stages_ns\tfile_bytes\tatoms\tsymbols\tfixups\tmembers\tsnapshot_bytes\twrite_mode\tbuild_id");
    for (uint32_t run = 0; valid && run < settings->runs; run += 1)
    {
        Runtime runtime = { 0 };
        Stamp begin = measure_begin();
        const SnapshotResult opened = measure_open(&runtime, settings);
        const Cost open_cost = measure_end(begin);
        valid = opened.status == SNAPSHOT_STATUS_LOADED && opened.error == RUNTIME_ERROR_NONE && runtime.snapshot != NULL;
        if (!valid)
        {
            fprintf(stderr, "measurement requires a loaded snapshot: status=%u error=%u written=%u; run --prime separately for this exact binary first\n",
                    opened.status, opened.error, opened.written);
        }
        begin = measure_begin();
        valid = valid && measure_prepare(&work, input, &runtime);
        const Cost prepare_cost = measure_end(begin);
        begin = measure_begin();
        valid = valid && measure_bind(&work, &runtime);
        const Cost bind_cost = measure_end(begin);
        ExecutableResult written = { 0 };
        begin = measure_begin();
        valid = valid && measure_write(&work, &runtime, settings, &written);
        const Cost write_cost = measure_end(begin);
        if (valid && run != 0)
        {
            valid = written.file_size == reference.file_size && memcmp(written.build_id, reference.build_id, sizeof(written.build_id)) == 0;
            if (!valid)
            {
                fputs("repeated link changed its size or build ID\n", stderr);
            }
        }
        if (valid)
        {
            reference = written;
            uint32_t members = 0;
            for (uint32_t word = 0; word < (runtime.member_count + 63) / 64; word += 1)
            {
                members += (uint32_t)__builtin_popcountll(work.bind.members_joined[word]);
            }
            printf("%s\t%u\t%u", measure_kind(settings->kind), run, settings->cpu);
            measure_cost(&open_cost);
            measure_cost(&prepare_cost);
            measure_cost(&bind_cost);
            measure_cost(&write_cost);
            const uint64_t link_time = open_cost.nanoseconds + bind_cost.nanoseconds + write_cost.nanoseconds;
            printf("\t%llu\t%llu\t%llu\t%u\t%u\t%u\t%u\t%llu\t%u\t", (unsigned long long)link_time,
                   (unsigned long long)(link_time + prepare_cost.nanoseconds), (unsigned long long)written.file_size,
                   work.link.atoms.count - 1, work.link.symbols.count - 1, work.link.fixups.count - 1, members,
                   (unsigned long long)runtime.snapshot_bytes, written.write);
            for (uint32_t byte = 0; byte < sizeof(written.build_id); byte += 1)
            {
                printf("%02x", written.build_id[byte]);
            }
            putchar('\n');
        }
        runtime_release(&runtime);
    }
    free(work.object);
    arena_release(&work.tables);
    arena_release(&work.names);
    arena_release(&work.bytes);
    arena_release(&work.scratch);
    arena_release(&work.binding);
    return valid;
}

int main(int argc, char** argv)
{
    Settings settings;
    bool valid = measure_arguments(&settings, argc, argv);
    int result = 2;
    if (!valid)
    {
        fputs("usage: fresh-link --cache DIRECTORY [--kind static|static-pie|dynamic] [--cpu N] --prime\n"
              "       fresh-link --cache DIRECTORY [--kind static|static-pie|dynamic] [--cpu N] --object INPUT.o --output FILE [--runs N]\n", stderr);
    }
    else
    {
        valid = measure_pin(&settings);
        if (!valid)
        {
            fputs("cannot pin to the selected permitted CPU\n", stderr);
        }
        arena_page_policy(getenv("BUSTER_HUGE_PAGES"));
        if (valid && settings.prime)
        {
            Runtime runtime = { 0 };
            const SnapshotResult opened = measure_open(&runtime, &settings);
            valid = opened.error == RUNTIME_ERROR_NONE && (opened.written || opened.status == SNAPSHOT_STATUS_LOADED);
            printf("prime\t%s\tstatus=%u\twritten=%u\terror=%u\n", measure_kind(settings.kind),
                   opened.status, opened.written, opened.error);
            runtime_release(&runtime);
        }
        else if (valid)
        {
            Input input = { 0 };
            valid = measure_read(&input, settings.object);
            if (!valid)
            {
                fputs("cannot read a supported relocatable object\n", stderr);
            }
            valid = valid && measure_runs(&settings, &input);
            free(input.undefined);
            free(input.bytes.pointer);
        }
        result = valid ? 0 : 1;
    }
    return result;
}
