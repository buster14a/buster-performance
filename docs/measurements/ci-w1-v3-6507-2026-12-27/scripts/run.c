// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Sanity check a single-attempt successful code PR or full candidate export.
// Not a general Actions client, attempt resolver or qualification decision.
#define _GNU_SOURCE
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

typedef struct Job Job;
struct Job
{
    char id[32];
    char name[256];
    time_t start;
    time_t end;
    time_t first_step;
    unsigned host;
    unsigned steps;
    unsigned seen;
    unsigned number;
    bool allocated;
    bool compare;
    bool checkout;
    const char* role;
};

enum
{
    CORPORA = 1u << 0,
    BUILT = 1u << 1,
    GATES = 1u << 2,
    LAYER = 1u << 3,
    PROBE = 1u << 4,
    AUDIT = 1u << 5,
    FUZZ_BUILD = 1u << 6,
    FUZZ = 1u << 7,
    REPLAY = 1u << 8,
    KEEP = 1u << 9,
    COMPARE = 1u << 10,
    WRITE = 1u << 11,
    RECORD = 1u << 12,
    REPORT = 1u << 13,
    MEMORY = 1u << 14,
    THREAD = 1u << 15,
};

static Job jobs[512];
static unsigned count;

static void check(bool valid, const char* message)
{
    if (!valid)
    {
        fprintf(stderr, "refused export at %s\n", message);
        exit(1);
    }
}

static FILE* open_file(const char* path)
{
    FILE* file = fopen(path, "r");
    check(file != NULL, path);
    return file;
}

static bool read_row(FILE* file, char* text, char** cells, unsigned columns)
{
    const bool present = fgets(text, 1024, file) != NULL;
    if (present)
    {
        unsigned n = 0;
        check(strchr(text, '\n') && *text != '\t' && !strstr(text, "\t\t") && !strstr(text, "\t\n"), "bad row");
        for (char* part = strtok(text, "\t\n"); part; part = strtok(NULL, "\t\n"))
        {
            check(n < columns, "extra cell");
            cells[n++] = part;
        }
        check(n == columns, "short row");
    }
    check(!ferror(file), "read");
    return present;
}

static time_t stamp(const char* iso)
{
    struct tm value = { 0 };
    const char* end = strptime(iso, "%Y-%m-%dT%H:%M:%SZ", &value);
    check(end && !*end, iso);
    const time_t stamp = timegm(&value);
    char normalized[32];
    check(stamp > 0 && strftime(normalized, sizeof(normalized), "%Y-%m-%dT%H:%M:%SZ", &value) &&
          !strcmp(normalized, iso), "timestamp");
    return stamp;
}

static bool equal(const char* a, const char* b)
{
    return !strcmp(a, b);
}

static unsigned find_job(const char* id)
{
    unsigned i = 0;
    while (i < count && !equal(id, jobs[i].id))
    {
        i += 1;
    }
    return i;
}

static bool positive_id(const char* text)
{
    return *text && *text != '0' && strspn(text, "0123456789") == strlen(text);
}

static bool draw(const Job* job)
{
    return !strncmp(job->name, "Wavefront gates / Vector draw ", 30) &&
           strstr(job->name, ", candidate ") && strstr(job->name, " (wavefront)");
}

static unsigned step_for(const Job* job, const char* name)
{
    const char* const names[] = {
        "Read the wavefront corpora from the offline bundle",
        "Build the wavefront gates' runner",
        job->host ? "Run the AVX2 wavefront gates" : "Run the wavefront gates",
        job->host ? "Check the vector layer audit, guard pages and AES agreement" :
                    "Check the AVX2 vector layer against AVX-512 instructions",
        job->host ? "Set fatal sanitizer policy and verify the AVX2 item's detector" :
                    "Set fatal sanitizer policy and verify the wavefront item's detector",
        job->host ? "Reject every unexpected sanitizer diagnostic of the AVX2 gates" :
                    "Reject every unexpected sanitizer diagnostic of the wavefront gates",
        "Build the AVX2 Wavefront C17 fuzzer and check its options",
        "Seed and fuzz the AVX2 Wavefront C17 compiler with deterministic mutation seed",
        "Prove the AVX2 fuzzer's crash preservation and exact-input replay",
        "Preserve the AVX2 fuzz campaign's corpus, crash inputs, logs and reports",
        "Compare Zen 5 and AVX2 objects, messages and C++ output",
        "Write the vector item's evidence",
        "Record the vector item's qualified execution",
        "Report sanitizer host kernel, CPU, seccomp and ptrace state of the wavefront item",
        "Run the wavefront gates under MemorySanitizer",
        "Run the wavefront gates under ThreadSanitizer on the two-thread pipeline",
    };
    unsigned bit = 0;
    for (unsigned i = 0; i < sizeof(names) / sizeof(names[0]); i += 1)
    {
        if (equal(name, names[i]))
        {
            bit = 1u << i;
        }
    }
    return bit;
}

static void copy(char* dst, size_t capacity, const char* value)
{
    check(strlen(value) < capacity, value);
    strcpy(dst, value);
}

static time_t maximum(time_t a, time_t b)
{
    return a > b ? a : b;
}

int main(int argc, char** argv)
{
    char context[1024];
    char text[1024];
    char* run[10];
    char* row[10];
    FILE* file = open_file("run.tsv");
    const bool pr = argc == 3;
    check((pr || argc == 2) && read_row(file, context, run, 10) && !read_row(file, text, row, 10), "run");
    check(!fclose(file), "run IO");
    check(positive_id(run[0]) && equal(run[1], ".github/workflows/9700x.yml") &&
          equal(run[2], pr ? "pull_request" : "merge_group") &&
          strlen(run[3]) == 40 && strspn(run[3], "0123456789abcdef") == 40 &&
          equal(run[3], pr ? argv[2] : argv[1]) && equal(run[4], "1") &&
          strlen(argv[1]) == 40 && strspn(argv[1], "0123456789abcdef") == 40 &&
          equal(run[6], "completed") && equal(run[7], "success") && equal(run[8], "1421805693"), "scope");
    check(positive_id(run[9]) && strlen(run[9]) <= 3, "total_count");
    const unsigned expected_count = (unsigned)strtoul(run[9], NULL, 10);
    const time_t created = stamp(run[5]);
    const unsigned common = CORPORA | BUILT | GATES;
    const unsigned sanitized = CORPORA | BUILT | WRITE | RECORD | REPORT | PROBE | AUDIT;
    const unsigned drawn[] = {
        common | WRITE | RECORD | LAYER | COMPARE,
        common | WRITE | RECORD,
        sanitized | MEMORY,
        sanitized | THREAD,
    };
    unsigned items[4] = { 0 };
    const unsigned needed[6] = {
        0, common | LAYER, common, common | PROBE | AUDIT, common | PROBE | AUDIT,
        PROBE | AUDIT | FUZZ_BUILD | FUZZ | REPLAY | KEEP,
    };
    const char* const host_roles[] = { NULL, "v3-1", "v3-2", "v3-3", "v3-4", "v3-5" };
    const char* const draw_roles[] = { "w1", "w2", "m1", "t1" };
    const unsigned host_count = pr ? 2 : 5;
    const unsigned draw_count = pr ? 2 : 4;
    unsigned hosts[6] = { 0 };
    unsigned allocated = 0;
    long runner_seconds = 0;
    time_t policy = 0;
    time_t integration = 0;
    time_t wave = 0;
    time_t others = 0;
    file = open_file("jobs.tsv");
    while (read_row(file, text, row, 10))
    {
        check(count < sizeof(jobs) / sizeof(jobs[0]), "capacity");
        Job* job = &jobs[count];
        check(equal(row[1], run[0]) && equal(row[2], run[4]) && equal(row[3], run[3]), "run, attempt or SHA");
        check(equal(row[4], "completed") && positive_id(row[0]), row[0]);
        for (unsigned i = 0; i < count; i += 1)
        {
            check(!equal(row[0], jobs[i].id) && !equal(row[9], jobs[i].name), "duplicate ID or name");
        }
        count += 1;
        copy(job->id, sizeof(job->id), row[0]);
        copy(job->name, sizeof(job->name), row[9]);
        job->allocated = equal(row[6], "true");
        check((job->allocated && equal(row[5], "success")) ||
              (equal(row[6], "false") && equal(row[5], "skipped")), "result or allocation");
        if (job->allocated)
        {
            job->start = stamp(row[7]);
            job->end = stamp(row[8]);
            check(job->end >= job->start && job->start >= created, job->name);
            runner_seconds += job->end - job->start;
            allocated += 1;
            for (unsigned h = 1; h <= host_count; h += 1)
            {
                char expected[80];
                snprintf(expected, sizeof(expected), "Other hosts / Linux x86-64 AVX2 (v3-%u)", h);
                if (equal(expected, job->name))
                {
                    job->host = h;
                    job->role = host_roles[h];
                    hosts[h] += 1;
                }
            }
            check(job->host || strncmp(job->name, "Other hosts / ", 14) != 0, "unexpected host");
            if (equal(job->name, "Measurement storage policy"))
            {
                policy = job->end;
                others = maximum(others, job->end);
            }
            else if (equal(job->name, "Integration qualification"))
            {
                integration = job->end;
            }
            else if (equal(job->name, "Wavefront gates / Vector row verdict (wavefront)"))
            {
                wave = job->end;
            }
            else if (job->host || strstr(job->name, " / Vector row verdict (") ||
                     equal(job->name, "Clang Static Analyzer") || equal(job->name, "CI glue fixtures") ||
                     equal(job->name, "First-party performance readers") || !strncmp(job->name, "Auxiliary (", 11))
            {
                others = maximum(others, job->end);
            }
        }
    }
    check(!fclose(file) && policy && integration && wave, "checks and verdict");
    for (unsigned h = 1; h <= host_count; h += 1)
    {
        check(hosts[h] == 1, "missing or repeated host");
    }
    check(count == expected_count, "incomplete job pages");
    file = open_file("steps.tsv");
    time_t compare_time = 0;
    time_t winner = 0;
    while (read_row(file, text, row, 7))
    {
        const unsigned i = find_job(row[0]);
        check(i < count && jobs[i].allocated, "unbound step");
        Job* job = &jobs[i];
        check(job->host || draw(job), "step outside the selected jobs");
        check(positive_id(row[1]) && strlen(row[1]) <= 4 && equal(row[2], "completed"), "step identity or state");
        const unsigned number = (unsigned)strtoul(row[1], NULL, 10);
        check(number > job->number, "out-of-order or duplicate step");
        job->number = number;
        const unsigned bit = step_for(job, row[6]);
        check(!(job->seen & bit), "duplicate step name");
        job->seen |= bit;
        if (equal(row[3], "success"))
        {
            const time_t start = stamp(row[4]);
            const time_t stop = stamp(row[5]);
            check(bit && job->start <= start && start <= stop && stop <= job->end, row[6]);
            if (!job->first_step || start < job->first_step)
            {
                job->first_step = start;
            }
            job->steps |= bit;
            if (bit == COMPARE)
            {
                check(!winner && draw(job), "w1");
                job->compare = true;
                winner = job->end;
                compare_time = stop - start;
                check(compare_time > 0, "compare duration");
            }
        }
        else
        {
            check(equal(row[3], "skipped"), row[6]);
        }
    }
    check(!fclose(file) && winner, "comparison");
    time_t peer = 0;
    for (unsigned i = 0; i < count; i += 1)
    {
        Job* job = &jobs[i];
        if (job->host)
        {
            check(job->steps == needed[job->host], job->name);
        }
        if (job->allocated && draw(job))
        {
            bool known = job->steps == 0;
            for (unsigned item = 0; item < draw_count; item += 1)
            {
                if (job->steps == drawn[item])
                {
                    items[item] += 1;
                    job->role = draw_roles[item];
                    known = true;
                }
            }
            check(known, "incomplete or unexpected vector steps");
            if (!job->compare)
            {
                peer = maximum(peer, job->end);
            }
        }
    }
    for (unsigned item = 0; item < draw_count; item += 1)
    {
        check(items[item] == 1, "missing or repeated vector item");
    }
    check(peer > created && others > created, "competing rows");
    file = open_file("checkout.tsv");
    while (read_row(file, text, row, 4))
    {
        const unsigned i = find_job(row[0]);
        check(i < count && jobs[i].role && !jobs[i].checkout, "unbound or repeated checkout");
        Job* job = &jobs[i];
        const time_t checkout = stamp(row[2]);
        check(equal(row[1], job->role) && job->start <= checkout && checkout <= job->first_step &&
              equal(row[3], argv[1]), "checked-out revision or item");
        job->checkout = true;
    }
    check(!fclose(file), "checkout IO");
    for (unsigned i = 0; i < count; i += 1)
    {
        check(!jobs[i].role || jobs[i].checkout, "missing checkout");
    }
    printf("run %s attempt %s SHA %s\n", run[0], run[4], argv[1]);
    if (pr)
    {
        printf("PR branch head %s\n", run[3]);
    }
    printf("%u jobs, %u allocated, %u skipped, %ld runner seconds (%.3f min)\n",
           count, allocated, count - allocated, runner_seconds, runner_seconds / 60.0);
    printf("policy %ld s, integration %ld s, later check %ld s from creation\n",
           policy - created, integration - created, maximum(integration, policy) - created);
    printf("comparison step %ld s, w1 minus last other draw candidate %ld s, Wavefront verdict minus competing rows %ld s\n",
           compare_time, winner - peer, wave - others);
    return 0;
}
