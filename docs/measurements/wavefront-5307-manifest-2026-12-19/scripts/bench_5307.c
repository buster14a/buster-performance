// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// One-off #5307 production manifest benchmark harness (not part of the tree).
// usage: bench_5307 <manifest|edge|manual> <list.tsv> <workdir> <reps> <compiler> <report> -- [compiler flags...]
// list.tsv: source<TAB>object<TAB>dep<TAB>target<TAB>id per line.
#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

typedef struct Job
{
    char* source;
    char* object;
    char* dep;
    char* target;
    char* id;
} Job;

static Job* jobs;
static size_t job_count;

static uint64_t now_ns(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC_RAW, &ts);
    return (uint64_t)ts.tv_sec * 1000000000ULL + (uint64_t)ts.tv_nsec;
}

static void die(const char* what)
{
    perror(what);
    exit(2);
}

static void put_u32(FILE* f, uint32_t v)
{
    unsigned char b[4] = { (unsigned char)v, (unsigned char)(v >> 8), (unsigned char)(v >> 16), (unsigned char)(v >> 24) };
    if (fwrite(b, 1, 4, f) != 4) die("fwrite");
}

static void load_list(const char* path)
{
    FILE* f = fopen(path, "r");
    if (!f) die("fopen list");
    jobs = NULL;
    job_count = 0;
    size_t cap = 0;
    char* line = NULL;
    size_t lcap = 0;
    ssize_t n;
    while ((n = getline(&line, &lcap, f)) > 0)
    {
        while (n > 0 && (line[n - 1] == '\n' || line[n - 1] == '\r')) line[--n] = '\0';
        if (n == 0) continue;
        char* fields[5];
        uint32_t field = 0;
        fields[0] = line;
        for (size_t i = 0; i <= (size_t)n; i++)
        {
            if (i == (size_t)n || line[i] == '\t')
            {
                if (field < 5u)
                {
                    line[i] = '\0';
                    field++;
                    if (field < 5u) fields[field] = line + i + 1;
                }
            }
        }
        if (field != 5) { fprintf(stderr, "bad list line: %s\n", line); exit(2); }
        if (job_count == cap)
        {
            cap = cap ? cap * 2 : 2048;
            jobs = realloc(jobs, cap * sizeof(*jobs));
            if (!jobs) die("realloc");
        }
        Job* j = &jobs[job_count++];
        j->source = strdup(fields[0]);
        j->object = strdup(fields[1]);
        j->dep = strdup(fields[2]);
        j->target = strdup(fields[3]);
        j->id = strdup(fields[4]);
    }
    free(line);
    fclose(f);
}

static void write_manifest(const char* path)
{
    FILE* f = fopen(path, "wb");
    if (!f) die("fopen manifest");
    const char magic[8] = { 'W', 'F', 'M', 'A', 'N', '0', '0', '1' };
    if (fwrite(magic, 1, 8, f) != 8) die("fwrite magic");
    put_u32(f, (uint32_t)job_count);
    put_u32(f, 0);
    for (size_t i = 0; i < job_count; i++)
    {
        const char* vals[5] = { jobs[i].source, jobs[i].object, jobs[i].dep, jobs[i].target, jobs[i].id };
        size_t lens[5];
        uint32_t body = 0;
        for (int k = 0; k < 5; k++)
        {
            lens[k] = strlen(vals[k]);
            body += 4u + (uint32_t)lens[k];
        }
        put_u32(f, body);
        for (int k = 0; k < 5; k++)
        {
            put_u32(f, (uint32_t)lens[k]);
            if (lens[k] && fwrite(vals[k], 1, lens[k], f) != lens[k]) die("fwrite field");
        }
    }
    if (fclose(f) != 0) die("fclose manifest");
}

static void clean_outputs(int manual)
{
    for (size_t i = 0; i < job_count; i++)
    {
        if (manual)
        {
            const char* base = strrchr(jobs[i].source, '/');
            base = base ? base + 1 : jobs[i].source;
            char name[4096];
            snprintf(name, sizeof(name), "%s", base);
            char* dot = strrchr(name, '.');
            if (dot) dot[1] = '\0';
            strcat(name, "o");
            unlink(name);
            name[strlen(name) - 1] = 'd';
            unlink(name);
        }
        else
        {
            unlink(jobs[i].object);
            unlink(jobs[i].dep);
        }
    }
    if (!manual)
    {
        unlink("batch.manifest");
    }
}

static int spawn_wait(char* const argv[], struct rusage* ru)
{
    pid_t pid = fork();
    if (pid < 0) die("fork");
    if (pid == 0)
    {
        execv(argv[0], argv);
        _exit(127);
    }
    int status = 0;
    pid_t w;
    do
    {
        w = wait4(pid, &status, 0, ru);
    } while (w < 0 && errno == EINTR);
    if (w != pid || !WIFEXITED(status) || WEXITSTATUS(status) != 0)
    {
        return 1;
    }
    return 0;
}

int main(int argc, char** argv)
{
    if (argc < 8 || strcmp(argv[7], "--") != 0)
    {
        fprintf(stderr, "usage: bench_5307 mode list workdir reps compiler report -- flags...\n");
        return 2;
    }
    const char* mode = argv[1];
    const char* list_path = argv[2];
    const char* workdir = argv[3];
    const int reps = atoi(argv[4]);
    const char* compiler = argv[5];
    const char* report = argv[6];
    char** cflags = argv + 8;
    const int cflag_count = argc - 8;
    if (chdir(workdir) != 0) die("chdir");
    load_list(list_path);
    if (job_count == 0) { fprintf(stderr, "empty list\n"); return 2; }
    char** child = calloc((size_t)job_count + (size_t)cflag_count + 10u, sizeof(char*));
    if (!child) die("calloc");
    for (int r = 0; r < reps; r++)
    {
        const int manual = strcmp(mode, "manual") == 0;
        const int edge = strcmp(mode, "edge") == 0;
        clean_outputs(manual);
        struct rusage ru;
        memset(&ru, 0, sizeof(ru));
        uint64_t t0 = now_ns();
        int failed = 0;
        if (edge)
        {
            for (size_t i = 0; i < job_count && !failed; i++)
            {
                int k = 0;
                child[k++] = (char*)compiler;
                for (int c = 0; c < cflag_count; c++) child[k++] = cflags[c];
                child[k++] = "-MD";
                child[k++] = "-MF";
                child[k++] = jobs[i].dep;
                child[k++] = "-MQ";
                child[k++] = jobs[i].target;
                child[k++] = "-c";
                child[k++] = jobs[i].source;
                child[k++] = "-o";
                child[k++] = jobs[i].object;
                child[k] = NULL;
                struct rusage cru;
                if (spawn_wait(child, &cru)) failed = 1;
                ru.ru_minflt += cru.ru_minflt;
            }
        }
        else
        {
            int k = 0;
            child[k++] = (char*)compiler;
            for (int c = 0; c < cflag_count; c++) child[k++] = cflags[c];
            if (manual)
            {
                for (size_t i = 0; i < job_count; i++) child[k++] = jobs[i].source;
            }
            else
            {
                write_manifest("batch.manifest");
                child[k++] = "@batch.manifest";
                child[k++] = "--manifest-report";
                child[k++] = (char*)report;
            }
            child[k] = NULL;
            failed = spawn_wait(child, &ru);
        }
        uint64_t t1 = now_ns();
        if (failed)
        {
            fprintf(stderr, "fail mode=%s rep=%d\n", mode, r);
            return 1;
        }
        printf("mode=%s rep=%d wall_ms=%.6f minflt=%ld\n", mode, r, (double)(t1 - t0) / 1e6, ru.ru_minflt);
        fflush(stdout);
    }
    return 0;
}
