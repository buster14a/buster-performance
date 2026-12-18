#define _GNU_SOURCE
#define BUSTER_WF_ENABLE_TRACE 0
#include "buster/compiler/c_wavefront.c"
#include "wf_cli.c"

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
#include <sys/inotify.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <sys/un.h>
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

static uint64_t thread_cpu_ns(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_THREAD_CPUTIME_ID, &ts);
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

static char** load_lines(const char* path, size_t* out_n)
{
    FILE* f = fopen(path, "r");
    char** lines = NULL;
    size_t n = 0u;
    size_t cap = 0u;
    if (f != NULL)
    {
        char buf[PATH_MAX];
        while (fgets(buf, sizeof(buf), f) != NULL)
        {
            size_t len = strlen(buf);
            while (len > 0u && (buf[len - 1u] == '\n' || buf[len - 1u] == '\r')) buf[--len] = '\0';
            if (len == 0u) continue;
            if (n == cap)
            {
                cap = cap ? cap * 2u : 128u;
                lines = realloc(lines, cap * sizeof(char*));
            }
            lines[n++] = strdup(buf);
        }
        fclose(f);
    }
    *out_n = n;
    return lines;
}

static int cmd_single(const char* label, int reps, const char* cwd, const char* out_o,
                      const char* src_c, int flag_argc, char** flag_argv)
{
    int rc = 0;
    pin_cpu(2);
    if (strcmp(cwd, "-") != 0 && chdir(cwd) != 0)
    {
        fprintf(stderr, "single: chdir(%s) failed: %s\n", cwd, strerror(errno));
        return 1;
    }

    int targc = flag_argc + 5;
    char** targv = calloc((size_t)(targc + 1), sizeof(char*));
    int k = 0;
    targv[k++] = (char*)"warm_compile_bench";
    for (int i = 0; i < flag_argc; i += 1) targv[k++] = flag_argv[i];
    targv[k++] = (char*)"-c";
    targv[k++] = (char*)src_c;
    targv[k++] = (char*)"-o";
    targv[k++] = (char*)out_o;
    targv[k] = NULL;

    WfCli cli;
    memset(&cli, 0, sizeof(cli));
    cli.tool = "warm_compile_bench";
    for (int i = 1; i < k; i += 1) wf_cli_take(&cli, k, targv, &i);
    if (!wf_cli_check(&cli) || cli.in_count != 1u)
    {
        fprintf(stderr, "single(%s): invalid cli (in=%u err=%u)\n", label, cli.in_count, cli.error_count);
        free(targv);
        return 1;
    }

    WfEngine* eng = NULL;
    if (posix_memalign((void**)&eng, 4096u, sizeof(WfEngine)) != 0 || eng == NULL)
    {
        fprintf(stderr, "single(%s): engine alloc failed\n", label);
        free(targv);
        return 1;
    }
    memset(eng, 0, sizeof(WfEngine));
    if (!wf_engine_init_ex(eng, BUSTER_WF_SLAB_BYTES, BUSTER_WF_INIT_BATCH | BUSTER_WF_INIT_ALREADY_ZERO))
    {
        fprintf(stderr, "single(%s): engine init failed\n", label);
        free(eng);
        free(targv);
        return 1;
    }
    eng->elf_direct_data = true;
    eng->batch_mode = true;
    eng->hdr_compose = true;
    wf_cli_apply(&cli, eng);

    double* comp_ms = calloc((size_t)reps, sizeof(double));
    double* write_ms = calloc((size_t)reps, sizeof(double));
    double* tot_ms = calloc((size_t)reps, sizeof(double));
    uint64_t elf_bytes = 0u;
    int warmup = 3;

    for (int r = -warmup; r < reps; r += 1)
    {
        uint64_t t0 = now_ns();
        if (r > -warmup) wf_engine_reset_warm(eng);
        bool ok = wf_compile_unit_pooled(eng, cli.in_files[0], false);
        uint64_t t1 = now_ns();
        if (!ok)
        {
            fprintf(stderr, "single(%s): compile failed: %s\n", label, eng->fail_reason ? eng->fail_reason : "unknown");
            rc = 1;
            break;
        }
        bool wok = wf_write_elf_file(eng, out_o);
        uint64_t t2 = now_ns();
        if (!wok)
        {
            fprintf(stderr, "single(%s): write failed to %s\n", label, out_o);
            rc = 1;
            break;
        }
        elf_bytes = eng->elf_out_size;
        if (r >= 0)
        {
            comp_ms[r] = (double)(t1 - t0) / 1e6;
            write_ms[r] = (double)(t2 - t1) / 1e6;
            tot_ms[r] = (double)(t2 - t0) / 1e6;
        }
    }

    if (rc == 0)
    {
        qsort(comp_ms, (size_t)reps, sizeof(double), cmp_dbl);
        qsort(write_ms, (size_t)reps, sizeof(double), cmp_dbl);
        qsort(tot_ms, (size_t)reps, sizeof(double), cmp_dbl);
        printf("WARM_SINGLE\t%s\tbytes=%llu\treps=%d\tcompile_med_ms=%.3f\tcompile_iqr_ms=%.3f\twrite_med_ms=%.3f\ttotal_med_ms=%.3f\ttotal_iqr_ms=%.3f\n",
               label, (unsigned long long)elf_bytes, reps,
               pct_dbl(comp_ms, (size_t)reps, 50.0),
               pct_dbl(comp_ms, (size_t)reps, 75.0) - pct_dbl(comp_ms, (size_t)reps, 25.0),
               pct_dbl(write_ms, (size_t)reps, 50.0),
               pct_dbl(tot_ms, (size_t)reps, 50.0),
               pct_dbl(tot_ms, (size_t)reps, 75.0) - pct_dbl(tot_ms, (size_t)reps, 25.0));
    }

    free(tot_ms);
    free(write_ms);
    free(comp_ms);
    wf_engine_destroy(eng);
    free(eng);
    free(targv);
    return rc;
}

typedef struct BatchShared
{
    int threads;
    int flag_argc;
    char** flag_argv;
    char** units;
    size_t unit_count;
    const char* out_dir;
    bool write_files;
    bool record_per_tu;
    double* tu_comp_us;
    double* tu_write_us;
    uint64_t* tu_bytes;
    _Atomic size_t next_idx;
    _Atomic int abort_flag;
    _Atomic int failed_flag;
    _Atomic size_t completed;
    _Atomic uint64_t total_cpu_ns;
    _Atomic uint64_t total_elf_bytes;
    pthread_barrier_t bar_start;
    pthread_barrier_t bar_end;
    int total_rounds; /* 1 warmup + reps */
    _Atomic int cur_round;
} BatchShared;

typedef struct BatchWorkerArg
{
    BatchShared* sh;
    int wid;
    int cpu;
} BatchWorkerArg;

static void* batch_worker_fn(void* argp)
{
    BatchWorkerArg* wa = (BatchWorkerArg*)argp;
    BatchShared* sh = wa->sh;
    pin_cpu(wa->cpu);

    WfEngine* eng = NULL;
    if (posix_memalign((void**)&eng, 4096u, sizeof(WfEngine)) != 0 || eng == NULL)
    {
        atomic_store(&sh->failed_flag, 1);
        return NULL;
    }
    memset(eng, 0, sizeof(WfEngine));
    if (!wf_engine_init_ex(eng, BUSTER_WF_SLAB_BYTES, BUSTER_WF_INIT_BATCH | BUSTER_WF_INIT_ALREADY_ZERO))
    {
        free(eng);
        atomic_store(&sh->failed_flag, 1);
        return NULL;
    }
    eng->elf_direct_data = true;
    eng->batch_mode = true;
    eng->hdr_compose = true;

    /* Apply flags once per worker */
    int targc = sh->flag_argc + 3;
    char** targv = calloc((size_t)(targc + 1), sizeof(char*));
    targv[0] = (char*)"warm_batch";
    for (int i = 0; i < sh->flag_argc; i += 1) targv[1 + i] = sh->flag_argv[i];
    targv[1 + sh->flag_argc] = (char*)"-c";
    targv[2 + sh->flag_argc] = sh->units[0];
    WfCli cli;
    memset(&cli, 0, sizeof(cli));
    cli.tool = "warm_batch";
    for (int i = 1; i < targc; i += 1) wf_cli_take(&cli, targc, targv, &i);
    wf_cli_apply(&cli, eng);
    free(targv);

    bool has_compiled = false;
    char obuf[PATH_MAX];

    for (int r = 0; r < sh->total_rounds; r += 1)
    {
        pthread_barrier_wait(&sh->bar_start);
        uint64_t cpu0 = thread_cpu_ns();
        uint64_t bytes_local = 0u;
        size_t done_local = 0u;
        bool log_tu = (sh->record_per_tu && r == sh->total_rounds - 1);

        for (;;)
        {
            if (atomic_load_explicit(&sh->abort_flag, memory_order_acquire) != 0) break;
            size_t idx = atomic_fetch_add_explicit(&sh->next_idx, 1u, memory_order_relaxed);
            if (idx >= sh->unit_count) break;

            uint64_t tc0 = log_tu ? now_ns() : 0u;
            if (has_compiled) wf_engine_reset_warm(eng);
            bool ok = wf_compile_unit_pooled(eng, sh->units[idx], false);
            has_compiled = true;
            uint64_t tc1 = log_tu ? now_ns() : 0u;
            if (!ok)
            {
                fprintf(stderr, "batch-warm: compile failed on %s: %s\n",
                        sh->units[idx], eng->fail_reason ? eng->fail_reason : "unknown");
                atomic_store(&sh->failed_flag, 1);
                break;
            }
            bytes_local += eng->elf_out_size;
            if (sh->write_files)
            {
                snprintf(obuf, sizeof(obuf), "%s/u_%04zu.o", sh->out_dir, idx);
                if (!wf_write_elf_file(eng, obuf))
                {
                    atomic_store(&sh->failed_flag, 1);
                    break;
                }
            }
            uint64_t tc2 = log_tu ? now_ns() : 0u;
            if (log_tu)
            {
                sh->tu_comp_us[idx] = (double)(tc1 - tc0) / 1000.0;
                sh->tu_write_us[idx] = (double)(tc2 - tc1) / 1000.0;
                sh->tu_bytes[idx] = eng->elf_out_size;
            }
            done_local += 1u;
        }

        uint64_t cpu1 = thread_cpu_ns();
        atomic_fetch_add_explicit(&sh->total_cpu_ns, cpu1 - cpu0, memory_order_relaxed);
        atomic_fetch_add_explicit(&sh->total_elf_bytes, bytes_local, memory_order_relaxed);
        atomic_fetch_add_explicit(&sh->completed, done_local, memory_order_relaxed);
        pthread_barrier_wait(&sh->bar_end);
    }

    wf_engine_destroy(eng);
    free(eng);
    return NULL;
}

static int cmd_batch_warm(const char* label, int threads, int reps, const char* cwd,
                          const char* out_dir, const char* unit_list, const char* per_tu_tsv,
                          double abort_after_ms, int flag_argc, char** flag_argv)
{
    int rc = 0;
    if (strcmp(cwd, "-") != 0 && chdir(cwd) != 0)
    {
        fprintf(stderr, "batch-warm: chdir(%s) failed: %s\n", cwd, strerror(errno));
        return 1;
    }
    size_t ucount = 0u;
    char** units = load_lines(unit_list, &ucount);
    if (ucount == 0u)
    {
        fprintf(stderr, "batch-warm: no units in %s\n", unit_list);
        return 1;
    }
    bool write_files = (strcmp(out_dir, "-") != 0);
    if (write_files) mkdir(out_dir, 0755);

    BatchShared sh;
    memset(&sh, 0, sizeof(sh));
    sh.threads = threads;
    sh.flag_argc = flag_argc;
    sh.flag_argv = flag_argv;
    sh.units = units;
    sh.unit_count = ucount;
    sh.out_dir = out_dir;
    sh.write_files = write_files;
    sh.record_per_tu = (strcmp(per_tu_tsv, "-") != 0);
    sh.tu_comp_us = calloc(ucount, sizeof(double));
    sh.tu_write_us = calloc(ucount, sizeof(double));
    sh.tu_bytes = calloc(ucount, sizeof(uint64_t));
    sh.total_rounds = 1 + reps;
    pthread_barrier_init(&sh.bar_start, NULL, (unsigned)(threads + 1));
    pthread_barrier_init(&sh.bar_end, NULL, (unsigned)(threads + 1));

    pthread_t* ths = calloc((size_t)threads, sizeof(pthread_t));
    BatchWorkerArg* wargs = calloc((size_t)threads, sizeof(BatchWorkerArg));
    for (int i = 0; i < threads; i += 1)
    {
        wargs[i].sh = &sh;
        wargs[i].wid = i;
        wargs[i].cpu = (threads == 1) ? 2 : i;
        pthread_create(&ths[i], NULL, batch_worker_fn, &wargs[i]);
    }

    double* wall_ms = calloc((size_t)reps, sizeof(double));
    double* cpu_ms = calloc((size_t)reps, sizeof(double));
    double* overshoot_ms = calloc((size_t)reps, sizeof(double));
    double* done_cnts = calloc((size_t)reps, sizeof(double));
    uint64_t last_bytes = 0u;

    for (int r = 0; r < sh.total_rounds; r += 1)
    {
        atomic_store(&sh.next_idx, 0u);
        atomic_store(&sh.abort_flag, 0);
        atomic_store(&sh.completed, 0u);
        atomic_store(&sh.total_cpu_ns, 0u);
        atomic_store(&sh.total_elf_bytes, 0u);
        atomic_store(&sh.cur_round, r);

        uint64_t t0 = now_ns();
        pthread_barrier_wait(&sh.bar_start);
        uint64_t t_abort_sent = 0u;
        if (r > 0 && abort_after_ms > 0.0)
        {
            uint64_t ns = (uint64_t)(abort_after_ms * 1e6);
            struct timespec ts = { (time_t)(ns / 1000000000ull), (long)(ns % 1000000000ull) };
            nanosleep(&ts, NULL);
            t_abort_sent = now_ns();
            atomic_store_explicit(&sh.abort_flag, 1, memory_order_release);
        }
        pthread_barrier_wait(&sh.bar_end);
        uint64_t t1 = now_ns();

        if (r > 0)
        {
            int idx = r - 1;
            wall_ms[idx] = (double)(t1 - t0) / 1e6;
            cpu_ms[idx] = (double)atomic_load(&sh.total_cpu_ns) / 1e6;
            done_cnts[idx] = (double)atomic_load(&sh.completed);
            overshoot_ms[idx] = (t_abort_sent > 0u && t1 > t_abort_sent) ? ((double)(t1 - t_abort_sent) / 1e6) : 0.0;
            last_bytes = atomic_load(&sh.total_elf_bytes);
        }
    }

    for (int i = 0; i < threads; i += 1) pthread_join(ths[i], NULL);
    pthread_barrier_destroy(&sh.bar_start);
    pthread_barrier_destroy(&sh.bar_end);

    if (atomic_load(&sh.failed_flag) != 0)
    {
        rc = 1;
    }
    else
    {
        if (sh.record_per_tu)
        {
            FILE* f = fopen(per_tu_tsv, "w");
            if (f != NULL)
            {
                fprintf(f, "tu_idx\tunit_path\tcompile_us\twrite_us\telf_bytes\n");
                for (size_t i = 0u; i < ucount; i += 1u)
                {
                    fprintf(f, "%zu\t%s\t%.2f\t%.2f\t%llu\n",
                            i, units[i], sh.tu_comp_us[i], sh.tu_write_us[i],
                            (unsigned long long)sh.tu_bytes[i]);
                }
                fclose(f);
            }
        }
        qsort(wall_ms, (size_t)reps, sizeof(double), cmp_dbl);
        qsort(cpu_ms, (size_t)reps, sizeof(double), cmp_dbl);
        qsort(overshoot_ms, (size_t)reps, sizeof(double), cmp_dbl);
        qsort(done_cnts, (size_t)reps, sizeof(double), cmp_dbl);

        printf("WARM_BATCH\t%s\tthreads=%d\ttus=%zu\twrite=%d\tabort_ms=%.2f\treps=%d\t"
               "wall_med_ms=%.3f\twall_iqr_ms=%.3f\tcpu_med_ms=%.3f\t"
               "done_med=%.1f\tovershoot_med_ms=%.3f\tovershoot_max_ms=%.3f\telf_bytes=%llu\n",
               label, threads, ucount, write_files ? 1 : 0, abort_after_ms, reps,
               pct_dbl(wall_ms, (size_t)reps, 50.0),
               pct_dbl(wall_ms, (size_t)reps, 75.0) - pct_dbl(wall_ms, (size_t)reps, 25.0),
               pct_dbl(cpu_ms, (size_t)reps, 50.0),
               pct_dbl(done_cnts, (size_t)reps, 50.0),
               pct_dbl(overshoot_ms, (size_t)reps, 50.0),
               overshoot_ms[reps - 1],
               (unsigned long long)last_bytes);
    }

    free(done_cnts);
    free(overshoot_ms);
    free(cpu_ms);
    free(wall_ms);
    free(wargs);
    free(ths);
    free(sh.tu_bytes);
    free(sh.tu_write_us);
    free(sh.tu_comp_us);
    for (size_t i = 0u; i < ucount; i += 1u) free(units[i]);
    free(units);
    return rc;
}

typedef struct IpcReq
{
    uint32_t magic;
    uint32_t seq;
    uint64_t cfg_hash;
} IpcReq;

typedef struct IpcResp
{
    uint32_t magic;
    int32_t status;
    uint64_t elf_bytes;
} IpcResp;

typedef struct IpcSrvCtx
{
    int lfd;
    int in_fd;
    int srv_cpu;
    const char* check_mode;
    const char* deliver_mode;
    char** dep_files;
    size_t dep_count;
    uint8_t* mem_obj;
    size_t obj_bytes;
    char staged_path[PATH_MAX];
    char bak_path[PATH_MAX];
    char tmp_path[PATH_MAX];
    char dst_path[PATH_MAX];
    _Atomic int ready;
    _Atomic int stop;
    int total_reqs;
} IpcSrvCtx;

static bool write_all_fd(int fd, const uint8_t* buf, size_t len)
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

static void* ipc_server_fn(void* argp)
{
    IpcSrvCtx* ctx = (IpcSrvCtx*)argp;
    pin_cpu(ctx->srv_cpu);
    atomic_store_explicit(&ctx->ready, 1, memory_order_release);

    int cfd = accept4(ctx->lfd, NULL, NULL, SOCK_CLOEXEC);
    if (cfd < 0) return NULL;

    uint8_t evbuf[4096] __attribute__((aligned(8)));
    volatile uint64_t sink = 0u;
    for (int i = 0; i < ctx->total_reqs; i += 1)
    {
        IpcReq req;
        ssize_t nr = read(cfd, &req, sizeof(req));
        if (nr != (ssize_t)sizeof(req)) break;

        /* Validity check */
        if (strcmp(ctx->check_mode, "inotify_drain") == 0)
        {
            ssize_t en = read(ctx->in_fd, evbuf, sizeof(evbuf));
            sink ^= (uint64_t)(en < 0 && errno == EAGAIN);
        }
        else if (strcmp(ctx->check_mode, "statx_md") == 0)
        {
            struct statx stx;
            for (size_t d = 0u; d < ctx->dep_count; d += 1u)
            {
                if (syscall(SYS_statx, AT_FDCWD, ctx->dep_files[d], 0,
                            STATX_INO | STATX_SIZE | STATX_MTIME | STATX_CTIME, &stx) == 0)
                {
                    sink ^= stx.stx_ino ^ (uint64_t)stx.stx_ctime.tv_nsec;
                }
            }
        }

        /* Delivery */
        int st = 0;
        if (strcmp(ctx->deliver_mode, "rename") == 0)
        {
            if (rename(ctx->staged_path, ctx->dst_path) != 0) st = 1;
        }
        else if (strcmp(ctx->deliver_mode, "hardlink_atomic") == 0)
        {
            if (link(ctx->staged_path, ctx->tmp_path) != 0 || rename(ctx->tmp_path, ctx->dst_path) != 0) st = 1;
        }
        else if (strcmp(ctx->deliver_mode, "ficlone") == 0)
        {
            int sfd = open(ctx->staged_path, O_RDONLY);
            int dfd = open(ctx->tmp_path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
            bool ok = (sfd >= 0 && dfd >= 0 && ioctl(dfd, FICLONE, sfd) == 0);
            if (dfd >= 0) close(dfd);
            if (sfd >= 0) close(sfd);
            if (!ok || rename(ctx->tmp_path, ctx->dst_path) != 0) st = 1;
        }
        else if (strcmp(ctx->deliver_mode, "mem_write_trunc") == 0)
        {
            int dfd = open(ctx->dst_path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
            bool ok = (dfd >= 0 && write_all_fd(dfd, ctx->mem_obj, ctx->obj_bytes));
            if (dfd >= 0) close(dfd);
            if (!ok) st = 1;
        }
        else if (strcmp(ctx->deliver_mode, "mem_write_atomic") == 0)
        {
            int dfd = open(ctx->tmp_path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
            bool ok = (dfd >= 0 && write_all_fd(dfd, ctx->mem_obj, ctx->obj_bytes));
            if (dfd >= 0) close(dfd);
            if (!ok || rename(ctx->tmp_path, ctx->dst_path) != 0) st = 1;
        }

        IpcResp resp = { 0x5746434bu, st, ctx->obj_bytes };
        (void)write(cfd, &resp, sizeof(resp));
    }
    (void)sink;
    close(cfd);
    return NULL;
}

static int cmd_ipc_checkout(const char* label, const char* ref_obj, const char* work_dir,
                            const char* fs_tag, const char* check_mode, const char* deliver_mode,
                            const char* dep_list_file, int reps)
{
    mkdir(work_dir, 0755);
    struct stat st;
    if (stat(ref_obj, &st) != 0 || st.st_size <= 0) return 1;
    size_t obj_bytes = (size_t)st.st_size;
    uint8_t* mem_obj = malloc(obj_bytes);
    {
        int fd = open(ref_obj, O_RDONLY);
        size_t got = 0u;
        while (got < obj_bytes)
        {
            ssize_t nr = read(fd, mem_obj + got, obj_bytes - got);
            if (nr <= 0) break;
            got += (size_t)nr;
        }
        close(fd);
    }

    size_t dep_n = 0u;
    char** deps = load_lines(dep_list_file, &dep_n);

    IpcSrvCtx ctx;
    memset(&ctx, 0, sizeof(ctx));
    ctx.srv_cpu = 2;
    ctx.check_mode = check_mode;
    ctx.deliver_mode = deliver_mode;
    ctx.dep_files = deps;
    ctx.dep_count = dep_n;
    ctx.mem_obj = mem_obj;
    ctx.obj_bytes = obj_bytes;
    int warmup = 5;
    ctx.total_reqs = warmup + reps;
    snprintf(ctx.staged_path, sizeof(ctx.staged_path), "%s/ipc_staged_%s.o", work_dir, label);
    snprintf(ctx.bak_path, sizeof(ctx.bak_path), "%s/ipc_bak_%s.o", work_dir, label);
    snprintf(ctx.tmp_path, sizeof(ctx.tmp_path), "%s/ipc_tmp_%s.o", work_dir, label);
    snprintf(ctx.dst_path, sizeof(ctx.dst_path), "%s/ipc_dst_%s.o", work_dir, label);

    {
        int fd = open(ctx.staged_path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
        (void)write_all_fd(fd, mem_obj, obj_bytes);
        close(fd);
        unlink(ctx.bak_path);
        (void)link(ctx.staged_path, ctx.bak_path);
        fd = open(ctx.dst_path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
        (void)write_all_fd(fd, mem_obj, obj_bytes);
        close(fd);
    }

    ctx.in_fd = inotify_init1(IN_NONBLOCK | IN_CLOEXEC);
    (void)inotify_add_watch(ctx.in_fd, work_dir, IN_CLOSE_WRITE | IN_MOVED_TO);

    struct sockaddr_un sa;
    memset(&sa, 0, sizeof(sa));
    sa.sun_family = AF_UNIX;
    char sock_name[96];
    snprintf(sock_name, sizeof(sock_name), "wf_watch_census_%d_%s", (int)getpid(), label);
    sa.sun_path[0] = '\0';
    memcpy(sa.sun_path + 1, sock_name, strlen(sock_name));
    socklen_t salen = (socklen_t)(offsetof(struct sockaddr_un, sun_path) + 1u + strlen(sock_name));

    ctx.lfd = socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0);
    if (bind(ctx.lfd, (struct sockaddr*)&sa, salen) != 0 || listen(ctx.lfd, 8) != 0)
    {
        fprintf(stderr, "ipc-checkout: bind/listen failed: %s\n", strerror(errno));
        return 1;
    }

    pthread_t sth;
    pthread_create(&sth, NULL, ipc_server_fn, &ctx);
    while (!atomic_load_explicit(&ctx.ready, memory_order_acquire)) {}
    pin_cpu(2);

    int cfd = socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0);
    if (connect(cfd, (struct sockaddr*)&sa, salen) != 0)
    {
        fprintf(stderr, "ipc-checkout: connect failed: %s\n", strerror(errno));
        return 1;
    }

    double* samples_us = calloc((size_t)reps, sizeof(double));
    bool all_ok = true;
    for (int r = -warmup; r < reps; r += 1)
    {
        /* Reset dst_path to a genuine distinct inode before each timed checkout */
        unlink(ctx.tmp_path);
        unlink(ctx.dst_path);
        {
            int fd = open(ctx.dst_path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
            if (fd >= 0) { (void)write_all_fd(fd, mem_obj, obj_bytes); close(fd); }
        }
        if (strcmp(deliver_mode, "rename") == 0)
        {
            unlink(ctx.staged_path);
            int fd = open(ctx.staged_path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
            if (fd >= 0) { (void)write_all_fd(fd, mem_obj, obj_bytes); close(fd); }
        }
        IpcReq req = { 0x5746434bu, (uint32_t)(r + warmup), 0xdeadbeefcafebabeull };
        IpcResp resp;
        memset(&resp, 0, sizeof(resp));
        uint64_t t0 = now_ns();
        (void)write(cfd, &req, sizeof(req));
        ssize_t nr = read(cfd, &resp, sizeof(resp));
        uint64_t t1 = now_ns();
        if (nr != (ssize_t)sizeof(resp) || resp.status != 0) all_ok = false;
        if (r >= 0) samples_us[r] = (double)(t1 - t0) / 1000.0;
    }

    close(cfd);
    pthread_join(sth, NULL);
    close(ctx.lfd);
    close(ctx.in_fd);

    qsort(samples_us, (size_t)reps, sizeof(double), cmp_dbl);
    double med = pct_dbl(samples_us, (size_t)reps, 50.0);
    double iqr = pct_dbl(samples_us, (size_t)reps, 75.0) - pct_dbl(samples_us, (size_t)reps, 25.0);
    double p95 = pct_dbl(samples_us, (size_t)reps, 95.0);

    printf("IPC_CHECKOUT\t%s\tfs=%s\tcheck=%s\tdeliver=%s\tdeps=%zu\tbytes=%zu\treps=%d\tmed_us=%.2f\tiqr_us=%.2f\tp95_us=%.2f\tstatus=%s\n",
           label, fs_tag, check_mode, deliver_mode, dep_n, obj_bytes, reps, med, iqr, p95,
           all_ok ? "OK" : "ERR");

    free(samples_us);
    for (size_t i = 0u; i < dep_n; i += 1u) free(deps[i]);
    free(deps);
    free(mem_obj);
    return all_ok ? 0 : 1;
}

int main(int argc, char** argv)
{
    int rc = 2;
    if (argc < 2)
    {
        fprintf(stderr, "usage: warm_compile_bench <single|batch-warm|ipc-checkout> ...\n");
    }
    else if (strcmp(argv[1], "single") == 0 && argc >= 7)
    {
        rc = cmd_single(argv[2], atoi(argv[3]), argv[4], argv[5], argv[6], argc - 7, argv + 7);
    }
    else if (strcmp(argv[1], "batch-warm") == 0 && argc >= 10)
    {
        rc = cmd_batch_warm(argv[2], atoi(argv[3]), atoi(argv[4]), argv[5], argv[6], argv[7],
                            argv[8], strtod(argv[9], NULL), argc - 10, argv + 10);
    }
    else if (strcmp(argv[1], "ipc-checkout") == 0 && argc >= 10)
    {
        rc = cmd_ipc_checkout(argv[2], argv[3], argv[4], argv[5], argv[6], argv[7], argv[8], atoi(argv[9]));
    }
    return rc;
}
