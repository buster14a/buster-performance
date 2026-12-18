#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <linux/fs.h>
#include <pthread.h>
#include <sched.h>
#include <stdatomic.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#ifndef PATH_MAX
#define PATH_MAX 4096
#endif

static uint64_t now_ns(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC_RAW, &ts);
    return (uint64_t)ts.tv_sec * 1000000000ull + (uint64_t)ts.tv_nsec;
}

static void pin_cpu(int cpu)
{
    if (cpu >= 0)
    {
        cpu_set_t set;
        CPU_ZERO(&set);
        CPU_SET(cpu, &set);
        (void)sched_setaffinity(0, sizeof(set), &set);
    }
}

static int cmp_dbl(const void* a, const void* b)
{
    double da = *(const double*)a;
    double db = *(const double*)b;
    return (da < db) ? -1 : (da > db ? 1 : 0);
}

static double pct_dbl(const double* sorted, size_t n, double p)
{
    double r = 0.0;
    if (n > 0u)
    {
        double pos = (p / 100.0) * (double)(n - 1u);
        size_t lo = (size_t)pos;
        size_t hi = (lo + 1u < n) ? (lo + 1u) : lo;
        double frac = pos - (double)lo;
        r = sorted[lo] * (1.0 - frac) + sorted[hi] * frac;
    }
    return r;
}

static bool write_all(int fd, const uint8_t* buf, size_t len)
{
    size_t off = 0u;
    while (off < len)
    {
        ssize_t w = write(fd, buf + off, len - off);
        if (w <= 0)
        {
            if (w < 0 && errno == EINTR) continue;
            return false;
        }
        off += (size_t)w;
    }
    return true;
}

static int cmd_exdev_probe(const char* tmpfs_dir, const char* btrfs_dir)
{
    char src[PATH_MAX], dst[PATH_MAX];
    snprintf(src, sizeof(src), "%s/exdev_src.o", tmpfs_dir);
    snprintf(dst, sizeof(dst), "%s/exdev_dst.o", btrfs_dir);
    int fd = open(src, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    const char msg[] = "ELF_TEST_DATA";
    if (fd >= 0) { (void)write_all(fd, (const uint8_t*)msg, sizeof(msg)); close(fd); }
    unlink(dst);

    errno = 0;
    int rr = rename(src, dst);
    int re = (rr < 0) ? errno : 0;

    errno = 0;
    int lr = link(src, dst);
    int le = (lr < 0) ? errno : 0;

    int sfd = open(src, O_RDONLY);
    int dfd = open(dst, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    errno = 0;
    int fr = ioctl(dfd, FICLONE, sfd);
    int fe = (fr < 0) ? errno : 0;
    if (dfd >= 0) close(dfd);
    if (sfd >= 0) close(sfd);
    unlink(dst);
    unlink(src);

    printf("EXDEV_PROBE\trename_rc=%d(%d:%s)\tlink_rc=%d(%d:%s)\tficlone_rc=%d(%d:%s)\n",
           rr, re, strerror(re), lr, le, strerror(le), fr, fe, strerror(fe));
    return 0;
}

static int cmd_fdatasync_cost(const char* label, const char* ref_obj, const char* btrfs_dir, int reps)
{
    pin_cpu(2);
    struct stat st;
    if (stat(ref_obj, &st) != 0 || st.st_size <= 0) return 1;
    size_t sz = (size_t)st.st_size;
    uint8_t* buf = malloc(sz);
    {
        int fd = open(ref_obj, O_RDONLY);
        size_t g = 0u;
        while (g < sz) { ssize_t r = read(fd, buf + g, sz - g); if (r <= 0) break; g += (size_t)r; }
        close(fd);
    }
    char path[PATH_MAX];
    snprintf(path, sizeof(path), "%s/fsync_%s.o", btrfs_dir, label);
    double* wr_us = calloc((size_t)reps, sizeof(double));
    double* fs_us = calloc((size_t)reps, sizeof(double));
    for (int r = -3; r < reps; r += 1)
    {
        unlink(path);
        uint64_t t0 = now_ns();
        int fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
        (void)write_all(fd, buf, sz);
        uint64_t t1 = now_ns();
        (void)fdatasync(fd);
        uint64_t t2 = now_ns();
        close(fd);
        if (r >= 0)
        {
            wr_us[r] = (double)(t1 - t0) / 1000.0;
            fs_us[r] = (double)(t2 - t1) / 1000.0;
        }
    }
    unlink(path);
    qsort(wr_us, (size_t)reps, sizeof(double), cmp_dbl);
    qsort(fs_us, (size_t)reps, sizeof(double), cmp_dbl);
    printf("BTRFS_FDATASYNC\t%s\tbytes=%zu\treps=%d\twrite_med_us=%.2f\tfdatasync_med_us=%.2f\tfdatasync_p95_us=%.2f\n",
           label, sz, reps, pct_dbl(wr_us, (size_t)reps, 50.0),
           pct_dbl(fs_us, (size_t)reps, 50.0), pct_dbl(fs_us, (size_t)reps, 95.0));
    free(fs_us);
    free(wr_us);
    free(buf);
    return 0;
}

typedef struct ObjItem
{
    uint8_t* data;
    size_t size;
} ObjItem;

typedef struct MultiCtx
{
    ObjItem* items;
    size_t n;
    const char* work_dir;
    const char* method;
    _Atomic size_t next_idx;
    _Atomic int err;
} MultiCtx;

typedef struct MultiWArg
{
    MultiCtx* ctx;
    int cpu;
} MultiWArg;

static void* multi_worker(void* argp)
{
    MultiWArg* wa = (MultiWArg*)argp;
    MultiCtx* ctx = wa->ctx;
    pin_cpu(wa->cpu);
    char sp[PATH_MAX], tp[PATH_MAX], dp[PATH_MAX];
    for (;;)
    {
        size_t i = atomic_fetch_add_explicit(&ctx->next_idx, 1u, memory_order_relaxed);
        if (i >= ctx->n) break;
        snprintf(sp, sizeof(sp), "%s/s_%04zu.o", ctx->work_dir, i);
        snprintf(tp, sizeof(tp), "%s/t_%04zu.o", ctx->work_dir, i);
        snprintf(dp, sizeof(dp), "%s/d_%04zu.o", ctx->work_dir, i);
        if (strcmp(ctx->method, "rename") == 0)
        {
            if (rename(sp, dp) != 0) atomic_store(&ctx->err, 1);
        }
        else if (strcmp(ctx->method, "hardlink_atomic") == 0)
        {
            if (link(sp, tp) != 0 || rename(tp, dp) != 0) atomic_store(&ctx->err, 1);
        }
        else if (strcmp(ctx->method, "ficlone") == 0)
        {
            int sfd = open(sp, O_RDONLY);
            int dfd = open(tp, O_WRONLY | O_CREAT | O_TRUNC, 0644);
            bool ok = (sfd >= 0 && dfd >= 0 && ioctl(dfd, FICLONE, sfd) == 0);
            if (dfd >= 0) close(dfd);
            if (sfd >= 0) close(sfd);
            if (!ok || rename(tp, dp) != 0) atomic_store(&ctx->err, 1);
        }
        else if (strcmp(ctx->method, "mem_write_trunc") == 0)
        {
            int dfd = open(dp, O_WRONLY | O_CREAT | O_TRUNC, 0644);
            bool ok = (dfd >= 0 && write_all(dfd, ctx->items[i].data, ctx->items[i].size));
            if (dfd >= 0) close(dfd);
            if (!ok) atomic_store(&ctx->err, 1);
        }
        else if (strcmp(ctx->method, "mem_write_notrunc") == 0)
        {
            int dfd = open(dp, O_WRONLY | O_CREAT, 0644);
            bool ok = (dfd >= 0 && write_all(dfd, ctx->items[i].data, ctx->items[i].size));
            if (dfd >= 0) close(dfd);
            if (!ok) atomic_store(&ctx->err, 1);
        }
    }
    return NULL;
}

static int cmd_multi_checkout(const char* label, const char* obj_list_file, const char* work_dir,
                              const char* fs_tag, const char* method, int threads, int reps)
{
    mkdir(work_dir, 0755);
    FILE* f = fopen(obj_list_file, "r");
    if (f == NULL) return 1;
    ObjItem* items = NULL;
    size_t n = 0u, cap = 0u;
    uint64_t tot_bytes = 0u;
    char line[PATH_MAX];
    while (fgets(line, sizeof(line), f) != NULL)
    {
        size_t l = strlen(line);
        while (l > 0u && (line[l - 1u] == '\n' || line[l - 1u] == '\r')) line[--l] = '\0';
        if (l == 0u) continue;
        struct stat st;
        if (stat(line, &st) != 0 || st.st_size <= 0) continue;
        if (n == cap) { cap = cap ? cap * 2u : 64u; items = realloc(items, cap * sizeof(ObjItem)); }
        size_t sz = (size_t)st.st_size;
        uint8_t* data = malloc(sz);
        int fd = open(line, O_RDONLY);
        size_t g = 0u;
        while (g < sz) { ssize_t r = read(fd, data + g, sz - g); if (r <= 0) break; g += (size_t)r; }
        close(fd);
        items[n].data = data;
        items[n].size = g;
        tot_bytes += g;
        n += 1u;
    }
    fclose(f);
    if (n == 0u) return 1;

    /* Seed staged files once */
    char sp[PATH_MAX], dp[PATH_MAX], tp[PATH_MAX];
    for (size_t i = 0u; i < n; i += 1u)
    {
        snprintf(sp, sizeof(sp), "%s/s_%04zu.o", work_dir, i);
        int fd = open(sp, O_WRONLY | O_CREAT | O_TRUNC, 0644);
        if (fd >= 0) { (void)write_all(fd, items[i].data, items[i].size); close(fd); }
    }

    double* ms = calloc((size_t)reps, sizeof(double));
    int warmup = 2;
    bool all_ok = true;

    for (int r = -warmup; r < reps; r += 1)
    {
        /* Prepare distinct-inode existing dst files (and fresh dirty staged files for rename) */
        for (size_t i = 0u; i < n; i += 1u)
        {
            snprintf(tp, sizeof(tp), "%s/t_%04zu.o", work_dir, i);
            snprintf(dp, sizeof(dp), "%s/d_%04zu.o", work_dir, i);
            unlink(tp);
            unlink(dp);
            int fd = open(dp, O_WRONLY | O_CREAT | O_TRUNC, 0644);
            if (fd >= 0) { (void)write_all(fd, items[i].data, items[i].size); close(fd); }
            if (strcmp(method, "rename") == 0)
            {
                snprintf(sp, sizeof(sp), "%s/s_%04zu.o", work_dir, i);
                unlink(sp);
                int sfd = open(sp, O_WRONLY | O_CREAT | O_TRUNC, 0644);
                if (sfd >= 0) { (void)write_all(sfd, items[i].data, items[i].size); close(sfd); }
            }
        }

        MultiCtx ctx;
        ctx.items = items;
        ctx.n = n;
        ctx.work_dir = work_dir;
        ctx.method = method;
        atomic_store(&ctx.next_idx, 0u);
        atomic_store(&ctx.err, 0);

        uint64_t t0 = now_ns();
        if (threads == 1)
        {
            MultiWArg wa = { &ctx, 2 };
            multi_worker(&wa);
        }
        else
        {
            pthread_t ths[8];
            MultiWArg was[8];
            for (int c = 0; c < threads; c += 1)
            {
                was[c].ctx = &ctx;
                was[c].cpu = c;
                pthread_create(&ths[c], NULL, multi_worker, &was[c]);
            }
            for (int c = 0; c < threads; c += 1) pthread_join(ths[c], NULL);
        }
        uint64_t t1 = now_ns();
        if (atomic_load(&ctx.err) != 0) all_ok = false;
        if (r >= 0) ms[r] = (double)(t1 - t0) / 1e6;
    }

    qsort(ms, (size_t)reps, sizeof(double), cmp_dbl);
    printf("MULTI_CHECKOUT\t%s\tfs=%s\tmethod=%s\tthreads=%d\tobjs=%zu\ttot_bytes=%llu\treps=%d\tmed_ms=%.3f\tiqr_ms=%.3f\tp95_ms=%.3f\tstatus=%s\n",
           label, fs_tag, method, threads, n, (unsigned long long)tot_bytes, reps,
           pct_dbl(ms, (size_t)reps, 50.0),
           pct_dbl(ms, (size_t)reps, 75.0) - pct_dbl(ms, (size_t)reps, 25.0),
           pct_dbl(ms, (size_t)reps, 95.0),
           all_ok ? "OK" : "ERR");

    /* Clean directory files */
    for (size_t i = 0u; i < n; i += 1u)
    {
        snprintf(sp, sizeof(sp), "%s/s_%04zu.o", work_dir, i); unlink(sp);
        snprintf(tp, sizeof(tp), "%s/t_%04zu.o", work_dir, i); unlink(tp);
        snprintf(dp, sizeof(dp), "%s/d_%04zu.o", work_dir, i); unlink(dp);
        free(items[i].data);
    }
    free(items);
    free(ms);
    return all_ok ? 0 : 1;
}

int main(int argc, char** argv)
{
    int rc = 2;
    if (argc >= 4 && strcmp(argv[1], "exdev-probe") == 0)
    {
        rc = cmd_exdev_probe(argv[2], argv[3]);
    }
    else if (argc >= 6 && strcmp(argv[1], "fdatasync-cost") == 0)
    {
        rc = cmd_fdatasync_cost(argv[2], argv[3], argv[4], atoi(argv[5]));
    }
    else if (argc >= 9 && strcmp(argv[1], "multi-checkout") == 0)
    {
        rc = cmd_multi_checkout(argv[2], argv[3], argv[4], argv[5], argv[6], atoi(argv[7]), atoi(argv[8]));
    }
    return rc;
}
