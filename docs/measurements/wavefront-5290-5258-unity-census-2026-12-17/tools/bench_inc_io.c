// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Standalone 1T vs 8T parallel #include reader benchmark for #5258 (THP=on vs THP=off without touching sysfs).
#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <sched.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/prctl.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>
#include <x86intrin.h>

#ifndef PR_SET_THP_DISABLE
#define PR_SET_THP_DISABLE 41
#endif

#define MAX_FILES 4096u
#define ARENA_BYTES (192ULL << 20)
#define SPLIT_BYTES (32ULL << 20)
#define HUGE_PAGE (2ULL << 20)
#define SRC_PAD 64u

typedef struct FileJob
{
    char     path[512];
    uint32_t expected_size;
} FileJob;

typedef struct SharedCtx
{
    FileJob* files;
    uint32_t nfiles;
    int      dirfd;
    uint8_t* arena;
    uint64_t arena_used;
    uint64_t map_limit;
    uint32_t next_idx;
    bool     hybrid_mmap;
    bool     touch_mmap;
    bool     split_arena;
    bool     keep_fds;
    bool     thp_off;
    pthread_barrier_t start_bar;
    pthread_barrier_t end_bar;
} SharedCtx;

typedef struct WorkerArg
{
    SharedCtx* ctx;
    int        cpu;
    int        tid;
    uint8_t*   priv_arena;
    uint64_t   priv_used;
    uint64_t   tsc_work;
    uint64_t   local_sum;
    uint64_t   local_bytes;
    uint64_t   local_open;
    uint64_t   local_mmap;
    uint64_t   local_read;
} WorkerArg;

static int cmp_job_desc(const void* a, const void* b)
{
    const FileJob* ja = (const FileJob*)a;
    const FileJob* jb = (const FileJob*)b;
    int res = 0;
    if (ja->expected_size < jb->expected_size) res = 1;
    else if (ja->expected_size > jb->expected_size) res = -1;
    return res;
}

static void pin_to_cpu(int cpu)
{
    cpu_set_t set;
    CPU_ZERO(&set);
    CPU_SET(cpu, &set);
    (void)sched_setaffinity(0, sizeof(set), &set);
}

static uint8_t* map_aligned_arena(uint64_t bytes, uint64_t thp_bytes, bool thp_off)
{
    void* raw = mmap(NULL, (size_t)(bytes + HUGE_PAGE), PROT_READ | PROT_WRITE,
                     MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
    uint8_t* arena = NULL;
    if (raw != MAP_FAILED)
    {
        uintptr_t aligned = ((uintptr_t)raw + (HUGE_PAGE - 1u)) & ~(uintptr_t)(HUGE_PAGE - 1u);
        arena = (uint8_t*)aligned;
        if (thp_off)
        {
            (void)madvise(arena, (size_t)bytes, MADV_NOHUGEPAGE);
        }
        else
        {
            (void)madvise(arena, (size_t)bytes, MADV_NOHUGEPAGE);
            if (thp_bytes > 0u)
            {
                (void)madvise(arena, (size_t)thp_bytes, MADV_HUGEPAGE);
            }
        }
    }
    return arena;
}

static void process_files(WorkerArg* wa)
{
    SharedCtx* const c = wa->ctx;
    uint64_t sum = 0u, bytes = 0u, ok = 0u, mc = 0u, rc = 0u;
    const uint64_t t0 = __rdtsc();
    uint8_t* priv = NULL;
    if (c->split_arena)
    {
        priv = map_aligned_arena(SPLIT_BYTES, SPLIT_BYTES, c->thp_off);
    }
    for (;;)
    {
        const uint32_t idx = __atomic_fetch_add(&c->next_idx, 1u, __ATOMIC_RELAXED);
        if (idx >= c->nfiles) break;
        const int fd = openat(c->dirfd, c->files[idx].path, O_RDONLY);
        if (fd < 0) continue;
        struct stat st;
        if (fstat(fd, &st) != 0 || st.st_size < 0)
        {
            close(fd);
            continue;
        }
        const uint32_t fsz = (uint32_t)st.st_size;
        ok += 1u;
        bytes += fsz;
        if (c->hybrid_mmap && fsz >= 65536u && fsz < (64u << 20))
        {
            const uint32_t map_len = (fsz + 4095u) & ~4095u;
            const uint32_t reserve = map_len + 4096u;
            const uint64_t new_lim = __atomic_sub_fetch(&c->map_limit, reserve, __ATOMIC_RELAXED);
            void* const m = mmap(c->arena + new_lim, (size_t)fsz, PROT_READ, MAP_PRIVATE | MAP_FIXED, fd, 0);
            if (!c->keep_fds) close(fd);
            if (m != MAP_FAILED)
            {
                mc += 1u;
                if (c->touch_mmap)
                {
                    const volatile uint8_t* p = (const volatile uint8_t*)m;
                    for (uint32_t off = 0u; off < fsz; off += 4096u) sum += p[off];
                    if (fsz > 0u) sum += p[fsz - 1u];
                }
            }
        }
        else
        {
            const uint64_t alloc_sz = ((uint64_t)fsz + SRC_PAD + 63u) & ~63ULL;
            uint8_t* dst = NULL;
            if (c->split_arena && priv != NULL && wa->priv_used + alloc_sz <= SPLIT_BYTES)
            {
                dst = priv + wa->priv_used;
                wa->priv_used += alloc_sz;
            }
            else
            {
                const uint64_t off = __atomic_fetch_add(&c->arena_used, alloc_sz, __ATOMIC_RELAXED);
                dst = c->arena + off;
            }
            uint32_t got = 0u;
            while (got < fsz)
            {
                const ssize_t r = read(fd, dst + got, (size_t)(fsz - got));
                if (r <= 0) break;
                got += (uint32_t)r;
            }
            if (!c->keep_fds) close(fd);
            memset(dst + got, 0, SRC_PAD);
            rc += 1u;
            if (got > 0u) sum += dst[0] + dst[got - 1u];
        }
    }
    wa->tsc_work = __rdtsc() - t0;
    wa->local_sum = sum;
    wa->local_bytes = bytes;
    wa->local_open = ok;
    wa->local_mmap = mc;
    wa->local_read = rc;
}

static void* worker_main(void* arg)
{
    WorkerArg* wa = (WorkerArg*)arg;
    pin_to_cpu(wa->cpu);
    pthread_barrier_wait(&wa->ctx->start_bar);
    process_files(wa);
    pthread_barrier_wait(&wa->ctx->end_bar);
    return NULL;
}

static uint64_t now_ns(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000000000ULL + (uint64_t)ts.tv_nsec;
}

int main(int argc, char** argv)
{
    int ret = 0;
    if (argc < 6)
    {
        fprintf(stderr, "usage: %s WDIR FILELIST NTHREADS(1|8) THP(on|off) MODE(read_all|read_split|hybrid_touch|hybrid_notouch|empty) [keep_fds(0|1)] [lpt(0|1)]\n", argv[0]);
        ret = 2;
    }
    else
    {
        const uint64_t t_proc0 = now_ns();
        const uint64_t tsc_proc0 = __rdtsc();
        const char* wdir = argv[1];
        const char* list_path = argv[2];
        const int nthreads = atoi(argv[3]);
        const bool thp_off = (strcmp(argv[4], "off") == 0);
        const char* mode = argv[5];
        const bool keep_fds = (argc >= 7 && atoi(argv[6]) != 0);
        const bool lpt_sort = (argc >= 8 && atoi(argv[7]) != 0);

        if (thp_off && prctl(PR_SET_THP_DISABLE, 1, 0, 0, 0) != 0)
        {
            perror("prctl(PR_SET_THP_DISABLE)");
            ret = 1;
        }
        static FileJob files[MAX_FILES];
        uint32_t nfiles = 0u;
        if (ret == 0 && strcmp(mode, "empty") != 0)
        {
            FILE* lf = fopen(list_path, "r");
            if (!lf) { perror("fopen filelist"); ret = 1; }
            else
            {
                char line[1024];
                while (fgets(line, sizeof(line), lf) && nfiles < MAX_FILES)
                {
                    char* nl = strchr(line, '\n');
                    if (nl) *nl = '\0';
                    if (!line[0] || line[0] == '#') continue;
                    char* tab = strchr(line, '\t');
                    if (tab) { *tab = '\0'; files[nfiles].expected_size = (uint32_t)strtoul(tab + 1, NULL, 10); }
                    snprintf(files[nfiles].path, sizeof(files[nfiles].path), "%s", line);
                    nfiles += 1u;
                }
                fclose(lf);
                if (lpt_sort && nfiles > 1u)
                {
                    qsort(files, nfiles, sizeof(FileJob), cmp_job_desc);
                }
            }
        }
        int dirfd = -1;
        if (ret == 0)
        {
            dirfd = open(wdir, O_RDONLY | O_DIRECTORY);
            if (dirfd < 0) { perror("open wdir"); ret = 1; }
        }
        if (ret == 0)
        {
            const uint64_t t_io0 = now_ns();
            const uint64_t tsc_io0 = __rdtsc();
            const bool split_arena = (strcmp(mode, "read_split") == 0);
            uint8_t* arena = split_arena ? NULL : map_aligned_arena(ARENA_BYTES, 48ULL << 20, thp_off);
            if (!split_arena && arena == NULL) { perror("mmap arena"); ret = 1; }
            else
            {
                SharedCtx ctx;
                memset(&ctx, 0, sizeof(ctx));
                ctx.files = files;
                ctx.nfiles = nfiles;
                ctx.dirfd = dirfd;
                ctx.arena = arena;
                ctx.arena_used = 0u;
                ctx.map_limit = ARENA_BYTES;
                ctx.hybrid_mmap = (strcmp(mode, "hybrid_touch") == 0 || strcmp(mode, "hybrid_notouch") == 0);
                ctx.touch_mmap = (strcmp(mode, "hybrid_touch") == 0);
                ctx.split_arena = split_arena;
                ctx.keep_fds = keep_fds;
                ctx.thp_off = thp_off;

                WorkerArg wargs[8];
                memset(wargs, 0, sizeof(wargs));
                uint64_t tsc_spawn = 0u, tsc_join = 0u, tsc_par_wall = 0u;

                if (nthreads <= 1)
                {
                    pin_to_cpu(2);
                    wargs[0].ctx = &ctx;
                    wargs[0].cpu = 2;
                    wargs[0].tid = 0;
                    const uint64_t tp0 = __rdtsc();
                    process_files(&wargs[0]);
                    tsc_par_wall = __rdtsc() - tp0;
                }
                else
                {
                    pin_to_cpu(0);
                    pthread_barrier_init(&ctx.start_bar, NULL, (unsigned)nthreads);
                    pthread_barrier_init(&ctx.end_bar, NULL, (unsigned)nthreads);
                    pthread_t th[8];
                    const uint64_t ts0 = __rdtsc();
                    for (int i = 1; i < nthreads; i++)
                    {
                        wargs[i].ctx = &ctx;
                        wargs[i].cpu = i;
                        wargs[i].tid = i;
                        if (pthread_create(&th[i], NULL, worker_main, &wargs[i]) != 0)
                        {
                            perror("pthread_create");
                            ret = 1;
                            break;
                        }
                    }
                    if (ret == 0)
                    {
                        wargs[0].ctx = &ctx;
                        wargs[0].cpu = 0;
                        wargs[0].tid = 0;
                        pthread_barrier_wait(&ctx.start_bar);
                        tsc_spawn = __rdtsc() - ts0;

                        const uint64_t tp0 = __rdtsc();
                        process_files(&wargs[0]);
                        pthread_barrier_wait(&ctx.end_bar);
                        tsc_par_wall = __rdtsc() - tp0;

                        const uint64_t tj0 = __rdtsc();
                        for (int i = 1; i < nthreads; i++) pthread_join(th[i], NULL);
                        tsc_join = __rdtsc() - tj0;
                    }
                    pthread_barrier_destroy(&ctx.start_bar);
                    pthread_barrier_destroy(&ctx.end_bar);
                }

                const uint64_t tsc_io1 = __rdtsc();
                const uint64_t t_io1 = now_ns();
                uint64_t sum = 0u, bytes = 0u, opens = 0u, mmaps = 0u, reads = 0u;
                const int nw = (nthreads <= 1) ? 1 : nthreads;
                for (int i = 0; i < nw; i++)
                {
                    sum += wargs[i].local_sum;
                    bytes += wargs[i].local_bytes;
                    opens += wargs[i].local_open;
                    mmaps += wargs[i].local_mmap;
                    reads += wargs[i].local_read;
                }
                const uint64_t t_proc1 = now_ns();
                const uint64_t tsc_proc1 = __rdtsc();
                printf("nthreads=%d thp=%s mode=%s keep_fds=%d lpt=%d files=%llu/%u bytes=%llu reads=%llu mmaps=%llu "
                       "io_ms=%.4f proc_ms=%.4f tsc_io=%.4fM tsc_spawn=%.4fM tsc_work=%.4fM tsc_join=%.4fM tsc_proc=%.4fM sum=%llu\n",
                       nthreads, thp_off ? "off" : "on", mode, keep_fds ? 1 : 0, lpt_sort ? 1 : 0,
                       (unsigned long long)opens, nfiles, (unsigned long long)bytes,
                       (unsigned long long)reads, (unsigned long long)mmaps,
                       (double)(t_io1 - t_io0) / 1e6, (double)(t_proc1 - t_proc0) / 1e6,
                       (double)(tsc_io1 - tsc_io0) / 1e6, (double)tsc_spawn / 1e6,
                       (double)tsc_par_wall / 1e6, (double)tsc_join / 1e6,
                       (double)(tsc_proc1 - tsc_proc0) / 1e6, (unsigned long long)sum);
            }
            close(dirfd);
        }
    }
    return ret;
}
