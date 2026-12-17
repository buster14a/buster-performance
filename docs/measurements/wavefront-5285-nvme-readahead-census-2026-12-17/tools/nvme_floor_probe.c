#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <sched.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

static uint64_t now_ns(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * UINT64_C(1000000000) + (uint64_t)ts.tv_nsec;
}

typedef struct Shared Shared;
struct Shared
{
    char** paths;
    size_t count;
    size_t next_idx;
    int mode; // 0=read, 1=readahead, 2=fadvise
    uint64_t total_bytes;
    uint64_t ok_files;
};

typedef struct WorkerArg WorkerArg;
struct WorkerArg
{
    Shared* sh;
    int cpu;
    uint64_t bytes;
    uint64_t ok;
};

static void* worker_fn(void* a)
{
    WorkerArg* wa = (WorkerArg*)a;
    Shared* sh = wa->sh;
    if (wa->cpu >= 0)
    {
        cpu_set_t set;
        CPU_ZERO(&set);
        CPU_SET(wa->cpu, &set);
        (void)sched_setaffinity(0, sizeof(set), &set);
    }
    uint8_t buf[65536];
    volatile uint8_t sink = 0;
    for (;;)
    {
        const size_t idx = __atomic_fetch_add(&sh->next_idx, 1u, __ATOMIC_RELAXED);
        if (idx >= sh->count)
        {
            break;
        }
        int fd = open(sh->paths[idx], O_RDONLY);
        if (fd < 0)
        {
            continue;
        }
        if (sh->mode == 0)
        {
            for (;;)
            {
                ssize_t r = read(fd, buf, sizeof(buf));
                if (r <= 0)
                {
                    break;
                }
                wa->bytes += (uint64_t)r;
                sink ^= buf[0] ^ buf[r - 1];
            }
            wa->ok += 1;
        }
        else
        {
            struct stat st;
            if (fstat(fd, &st) == 0 && st.st_size >= 0)
            {
                int ok_one = 1;
                const off_t chunk = (off_t)(4u * 1024u * 1024u);
                for (off_t off = 0; off < st.st_size; off += chunk)
                {
                    const off_t rem = st.st_size - off;
                    const size_t len = (size_t)(rem < chunk ? rem : chunk);
                    int r = (sh->mode == 1)
                        ? (readahead(fd, off, len) == 0 ? 0 : -1)
                        : posix_fadvise(fd, off, (off_t)len, POSIX_FADV_WILLNEED);
                    if (r != 0)
                    {
                        ok_one = 0;
                        break;
                    }
                }
                if (ok_one)
                {
                    wa->ok += 1;
                }
            }
        }
        close(fd);
    }
    (void)sink;
    return NULL;
}

int main(int argc, char** argv)
{
    if (argc < 4)
    {
        fprintf(stderr, "usage: nvme_floor_probe FILELIST (read|ra|fadv) NTHREADS [CPU1,CPU2,...]\n");
        return 2;
    }
    const char* lpath = argv[1];
    const char* mstr = argv[2];
    const int nthr = atoi(argv[3]);
    int cpus[16];
    int ncpus = 0;
    if (argc >= 5)
    {
        char* dup = strdup(argv[4]);
        char* tok = strtok(dup, ",");
        while (tok && ncpus < 16)
        {
            cpus[ncpus++] = atoi(tok);
            tok = strtok(NULL, ",");
        }
        free(dup);
    }

    FILE* fp = fopen(lpath, "rb");
    if (!fp)
    {
        return 2;
    }
    Shared sh;
    memset(&sh, 0, sizeof(sh));
    sh.mode = (strcmp(mstr, "read") == 0) ? 0 : (strcmp(mstr, "ra") == 0 ? 1 : 2);
    size_t cap = 2048;
    sh.paths = (char**)malloc(cap * sizeof(char*));
    char line[4096];
    while (fgets(line, (int)sizeof(line), fp))
    {
        size_t l = strlen(line);
        while (l > 0 && (line[l - 1] == '\n' || line[l - 1] == '\r'))
        {
            line[--l] = '\0';
        }
        if (l == 0)
        {
            continue;
        }
        if (sh.count == cap)
        {
            cap *= 2;
            sh.paths = (char**)realloc(sh.paths, cap * sizeof(char*));
        }
        sh.paths[sh.count++] = strdup(line);
    }
    fclose(fp);

    pthread_t tids[16];
    WorkerArg args[16];
    const uint64_t t0 = now_ns();
    for (int i = 0; i < nthr; i += 1)
    {
        memset(&args[i], 0, sizeof(args[i]));
        args[i].sh = &sh;
        args[i].cpu = ncpus > 0 ? cpus[i % ncpus] : 2;
        pthread_create(&tids[i], NULL, worker_fn, &args[i]);
    }
    uint64_t tot_b = 0, tot_ok = 0;
    for (int i = 0; i < nthr; i += 1)
    {
        pthread_join(tids[i], NULL);
        tot_b += args[i].bytes;
        tot_ok += args[i].ok;
    }
    const double ms = (double)(now_ns() - t0) * 1e-6;
    printf("NVME_PROBE mode=%s threads=%d files=%zu ok=%llu bytes=%llu wall_ms=%.3f\n",
           mstr, nthr, sh.count, (unsigned long long)tot_ok, (unsigned long long)tot_b, ms);
    for (size_t i = 0; i < sh.count; i += 1)
    {
        free(sh.paths[i]);
    }
    free(sh.paths);
    return 0;
}
