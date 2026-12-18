#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <immintrin.h>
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
#include <sys/epoll.h>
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

/* 4-lane AVX-512 VAESENC non-XOR-folding hasher (matches #5227 census design) */
static uint64_t vaes_hash_bytes(const uint8_t* data, size_t len, uint64_t seed)
{
    __m512i s = _mm512_set_epi64(
        (long long)(seed ^ 0x9e3779b97f4a7c15ull), (long long)(seed ^ 0xbf58476d1ce4e5b9ull),
        (long long)(seed ^ 0x94d049bb133111ebull), (long long)(seed ^ 0x2545f4914f6cdd1dull),
        (long long)(seed ^ 0xd6e8feb86659fd93ull), (long long)(seed ^ 0xa0761d6478bd642full),
        (long long)(seed ^ 0xe7037ed1a0b428dbull), (long long)(seed ^ 0x8ebc6af09c88c6e3ull));
    const __m512i k = _mm512_set_epi64(
        0x243f6a8885a308d3ll, 0x13198a2e03707344ll, 0xa4093822299f31d0ll, 0x082efa98ec4e6c89ll,
        0x452821e638d01377ll, 0xbe5466cf34e90c6cll, 0xc0ac29b7c97c50ddll, 0x3f84d5b5b5470917ll);

    size_t off = 0u;
    while (off + 64u <= len)
    {
        __m512i blk = _mm512_loadu_si512((const void*)(data + off));
        s = _mm512_aesenc_epi128(s, blk);
        off += 64u;
    }
    if (off < len)
    {
        uint8_t tail[64];
        memset(tail, 0, sizeof(tail));
        memcpy(tail, data + off, len - off);
        __m512i blk = _mm512_loadu_si512((const void*)tail);
        s = _mm512_aesenc_epi128(s, blk);
    }
    s = _mm512_aesenc_epi128(s, _mm512_set1_epi64((long long)len));
    s = _mm512_aesenc_epi128(s, k);

    uint64_t lanes[8];
    _mm512_storeu_si512((void*)lanes, s);
    uint64_t h = 0xcbf29ce484222325ull;
    for (int i = 0; i < 8; i += 1)
    {
        h ^= lanes[i] + 0x9e3779b97f4a7c15ull + (h << 6) + (h >> 2);
        h *= 1099511628211ull;
    }
    return h;
}

static int cmd_check_cost(const char* label, const char* dep_list_file, const char* watch_dir, int reps)
{
    int rc = 0;
    pin_cpu(2);
    size_t nfiles = 0u;
    char** files = load_lines(dep_list_file, &nfiles);
    if (nfiles == 0u)
    {
        fprintf(stderr, "check-cost: empty dep list %s\n", dep_list_file);
        rc = 1;
    }
    else
    {
        int in_fd = inotify_init1(IN_NONBLOCK | IN_CLOEXEC);
        int wd = inotify_add_watch(in_fd, watch_dir, IN_CLOSE_WRITE | IN_MOVED_TO);
        (void)wd;

        _Atomic uint64_t dirty_epoch = 42u;
        uint64_t staged_epoch = 42u;
        uint64_t cfg_hash = 0x123456789abcdef0ull;
        uint64_t req_cfg_hash = 0x123456789abcdef0ull;
        volatile uint64_t sink = 0u;

        double* t_atomic = calloc((size_t)reps, sizeof(double));
        double* t_drain = calloc((size_t)reps, sizeof(double));
        double* t_drain_stat1 = calloc((size_t)reps, sizeof(double));
        double* t_statx = calloc((size_t)reps, sizeof(double));
        double* t_vaes = calloc((size_t)reps, sizeof(double));

        uint8_t evbuf[4096] __attribute__((aligned(8)));
        size_t rbuf_cap = 16u << 20;
        uint8_t* rbuf = malloc(rbuf_cap);
        uint64_t total_input_bytes = 0u;

        /* Warmup pass (also puts all headers into page cache and computes total bytes) */
        for (size_t i = 0u; i < nfiles; i += 1u)
        {
            struct statx stx;
            if (syscall(SYS_statx, AT_FDCWD, files[i], 0, STATX_INO | STATX_SIZE | STATX_MTIME | STATX_CTIME, &stx) == 0)
            {
                total_input_bytes += stx.stx_size;
            }
            int fd = open(files[i], O_RDONLY);
            if (fd >= 0)
            {
                ssize_t nr = read(fd, rbuf, rbuf_cap);
                if (nr > 0) sink ^= vaes_hash_bytes(rbuf, (size_t)nr, i);
                close(fd);
            }
        }

        /* 1. Pure dirty_epoch atomic check (batched 1000x per sample to avoid clock overhead) */
        for (int r = -5; r < reps; r += 1)
        {
            uint64_t t0 = now_ns();
            uint64_t acc = 0u;
            for (int k = 0; k < 1000; k += 1)
            {
                uint64_t ep = atomic_load_explicit(&dirty_epoch, memory_order_acquire);
                acc += (ep == staged_epoch && cfg_hash == req_cfg_hash) ? 1u : 0u;
            }
            uint64_t t1 = now_ns();
            sink ^= acc;
            if (r >= 0) t_atomic[r] = (double)(t1 - t0) / 1000000.0; /* us per check */
        }

        /* 2. Race-free dirty_epoch + non-blocking inotify read drain (EAGAIN fast path) */
        for (int r = -5; r < reps; r += 1)
        {
            uint64_t t0 = now_ns();
            ssize_t nr = read(in_fd, evbuf, sizeof(evbuf));
            uint64_t ep = atomic_load_explicit(&dirty_epoch, memory_order_acquire);
            bool ok = (nr < 0 && errno == EAGAIN && ep == staged_epoch && cfg_hash == req_cfg_hash);
            uint64_t t1 = now_ns();
            sink ^= (uint64_t)ok;
            if (r >= 0) t_drain[r] = (double)(t1 - t0) / 1000.0;
        }

        /* 3. Race-free inotify drain + statx on main .c file (1 statx) */
        for (int r = -5; r < reps; r += 1)
        {
            struct statx stx;
            uint64_t t0 = now_ns();
            ssize_t nr = read(in_fd, evbuf, sizeof(evbuf));
            (void)nr;
            (void)syscall(SYS_statx, AT_FDCWD, files[0], 0, STATX_INO | STATX_SIZE | STATX_MTIME | STATX_CTIME, &stx);
            uint64_t ep = atomic_load_explicit(&dirty_epoch, memory_order_acquire);
            uint64_t t1 = now_ns();
            sink ^= ep ^ stx.stx_ino ^ stx.stx_size ^ (uint64_t)stx.stx_ctime.tv_nsec;
            if (r >= 0) t_drain_stat1[r] = (double)(t1 - t0) / 1000.0;
        }

        /* 4. Full statx sweep over TU's dep list */
        for (int r = -5; r < reps; r += 1)
        {
            struct statx stx;
            uint64_t acc = 0u;
            uint64_t t0 = now_ns();
            for (size_t i = 0u; i < nfiles; i += 1u)
            {
                if (syscall(SYS_statx, AT_FDCWD, files[i], 0, STATX_INO | STATX_SIZE | STATX_MTIME | STATX_CTIME, &stx) == 0)
                {
                    acc ^= stx.stx_ino ^ stx.stx_size ^ (uint64_t)stx.stx_ctime.tv_nsec ^ (uint64_t)stx.stx_mtime.tv_nsec;
                }
            }
            uint64_t t1 = now_ns();
            sink ^= acc;
            if (r >= 0) t_statx[r] = (double)(t1 - t0) / 1000.0;
        }

        /* 5. Full open+read+VAESENC content hash over TU's dep list */
        int v_reps = (reps > 31) ? 31 : reps;
        for (int r = -3; r < v_reps; r += 1)
        {
            uint64_t h = 0x1122334455667788ull;
            uint64_t t0 = now_ns();
            for (size_t i = 0u; i < nfiles; i += 1u)
            {
                int fd = open(files[i], O_RDONLY);
                if (fd >= 0)
                {
                    size_t got = 0u;
                    for (;;)
                    {
                        ssize_t nr = read(fd, rbuf + got, rbuf_cap - got);
                        if (nr <= 0) break;
                        got += (size_t)nr;
                        if (got == rbuf_cap)
                        {
                            h = vaes_hash_bytes(rbuf, got, h);
                            got = 0u;
                        }
                    }
                    if (got > 0u) h = vaes_hash_bytes(rbuf, got, h);
                    close(fd);
                }
            }
            uint64_t t1 = now_ns();
            sink ^= h;
            if (r >= 0) t_vaes[r] = (double)(t1 - t0) / 1000.0;
        }

        qsort(t_atomic, (size_t)reps, sizeof(double), cmp_dbl);
        qsort(t_drain, (size_t)reps, sizeof(double), cmp_dbl);
        qsort(t_drain_stat1, (size_t)reps, sizeof(double), cmp_dbl);
        qsort(t_statx, (size_t)reps, sizeof(double), cmp_dbl);
        qsort(t_vaes, (size_t)v_reps, sizeof(double), cmp_dbl);

        printf("CHECK_COST\t%s\tfiles=%zu\tinput_bytes=%llu\t"
               "atomic_p50_us=%.4f\tdrain_p50_us=%.3f\tdrain_p95_us=%.3f\t"
               "drain_stat1_p50_us=%.3f\tstatx_p50_us=%.2f\tstatx_p95_us=%.2f\tstatx_ns_per_file=%.1f\t"
               "vaes_p50_us=%.2f\tvaes_p95_us=%.2f\tvaes_gbps=%.2f\tsink=%llu\n",
               label, nfiles, (unsigned long long)total_input_bytes,
               pct_dbl(t_atomic, (size_t)reps, 50.0),
               pct_dbl(t_drain, (size_t)reps, 50.0), pct_dbl(t_drain, (size_t)reps, 95.0),
               pct_dbl(t_drain_stat1, (size_t)reps, 50.0),
               pct_dbl(t_statx, (size_t)reps, 50.0), pct_dbl(t_statx, (size_t)reps, 95.0),
               (pct_dbl(t_statx, (size_t)reps, 50.0) * 1000.0) / (double)nfiles,
               pct_dbl(t_vaes, (size_t)v_reps, 50.0), pct_dbl(t_vaes, (size_t)v_reps, 95.0),
               ((double)total_input_bytes / (pct_dbl(t_vaes, (size_t)v_reps, 50.0) * 1e3)),
               (unsigned long long)sink);

        free(rbuf);
        free(t_vaes);
        free(t_statx);
        free(t_drain_stat1);
        free(t_drain);
        free(t_atomic);
        close(in_fd);
        for (size_t i = 0u; i < nfiles; i += 1u) free(files[i]);
        free(files);
    }
    return rc;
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

static bool copy_via_cfr(int src_fd, int dst_fd, size_t len)
{
    loff_t off_in = 0;
    loff_t off_out = 0;
    size_t rem = len;
    while (rem > 0u)
    {
        ssize_t n = copy_file_range(src_fd, &off_in, dst_fd, &off_out, rem, 0);
        if (n <= 0) return false;
        rem -= (size_t)n;
    }
    return true;
}

static int cmd_deliver_obj(const char* label, const char* ref_obj, const char* work_dir,
                           const char* fs_tag, const char* method, int reps)
{
    int rc = 0;
    pin_cpu(2);
    mkdir(work_dir, 0755);

    struct stat st;
    if (stat(ref_obj, &st) != 0 || st.st_size <= 0)
    {
        fprintf(stderr, "deliver-obj: cannot stat %s: %s\n", ref_obj, strerror(errno));
        return 1;
    }
    size_t obj_bytes = (size_t)st.st_size;
    uint8_t* mem_obj = malloc(obj_bytes);
    {
        int rfd = open(ref_obj, O_RDONLY);
        size_t got = 0u;
        while (got < obj_bytes)
        {
            ssize_t nr = read(rfd, mem_obj + got, obj_bytes - got);
            if (nr <= 0) break;
            got += (size_t)nr;
        }
        close(rfd);
        if (got != obj_bytes)
        {
            fprintf(stderr, "deliver-obj: short read on %s\n", ref_obj);
            free(mem_obj);
            return 1;
        }
    }

    char staged_path[PATH_MAX];
    char tmp_path[PATH_MAX];
    char dst_path[PATH_MAX];
    snprintf(staged_path, sizeof(staged_path), "%s/staged_%s.o", work_dir, label);
    snprintf(tmp_path, sizeof(tmp_path), "%s/tmp_%s.o", work_dir, label);
    snprintf(dst_path, sizeof(dst_path), "%s/out_%s.o", work_dir, label);

    /* Create staged copy once (for non-consuming methods) */
    {
        int fd = open(staged_path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
        (void)write_all(fd, mem_obj, obj_bytes);
        close(fd);
    }

    /* Check FICLONE availability first if method starts with ficlone */
    if (strncmp(method, "ficlone", 7u) == 0)
    {
        int sfd = open(staged_path, O_RDONLY);
        int dfd = open(tmp_path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
        errno = 0;
        int ir = ioctl(dfd, FICLONE, sfd);
        int ierr = (ir < 0) ? errno : 0;
        close(dfd);
        close(sfd);
        unlink(tmp_path);
        if (ir < 0)
        {
            printf("DELIVER_OBJ\t%s\tfs=%s\tmethod=%s\tbytes=%zu\treps=0\tmed_us=-1\tiqr_us=-1\tp95_us=-1\tparity=SKIP\tstatus=UNSUPPORTED(%d:%s)\n",
                   label, fs_tag, method, obj_bytes, ierr, strerror(ierr));
            free(mem_obj);
            return 0;
        }
    }

    double* samples_us = calloc((size_t)reps, sizeof(double));
    int warmup = 5;
    bool ok_all = true;

    for (int r = -warmup; r < reps; r += 1)
    {
        /* Prepare outside the timer:
         * 1. Remove any leftover tmp_path.
         * 2. Ensure dst_path is a GENUINE DISTINCT INODE holding obj_bytes (simulating
         *    the previous build's .o file being replaced during an incremental rebuild;
         *    avoids POSIX same-inode rename() no-op!).
         * 3. For rename / *_dirty / rename_synced, rewrite staged_path freshly so we
         *    explicitly distinguish dirty (unflushed <30s delalloc) vs fdatasync-flushed staged .o!
         */
        unlink(tmp_path);
        unlink(dst_path);
        {
            int fd = open(dst_path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
            if (fd >= 0) { (void)write_all(fd, mem_obj, obj_bytes); close(fd); }
        }
        if (strcmp(method, "rename") == 0 || strcmp(method, "rename_synced") == 0 ||
            strcmp(method, "ficlone_dirty") == 0 || strcmp(method, "hardlink_dirty") == 0)
        {
            unlink(staged_path);
            int fd = open(staged_path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
            if (fd >= 0)
            {
                (void)write_all(fd, mem_obj, obj_bytes);
                if (strcmp(method, "rename_synced") == 0) (void)fdatasync(fd);
                close(fd);
            }
        }

        uint64_t t0 = now_ns();
        if (strcmp(method, "rename") == 0 || strcmp(method, "rename_synced") == 0)
        {
            if (rename(staged_path, dst_path) != 0) ok_all = false;
        }
        else if (strcmp(method, "hardlink_atomic") == 0 || strcmp(method, "hardlink_dirty") == 0)
        {
            /* Preserves staged cache entry AND replaces distinct-inode dst atomically */
            if (link(staged_path, tmp_path) != 0 || rename(tmp_path, dst_path) != 0) ok_all = false;
        }
        else if (strcmp(method, "hardlink_unlink") == 0)
        {
            if (unlink(dst_path) != 0 || link(staged_path, dst_path) != 0) ok_all = false;
        }
        else if (strcmp(method, "ficlone") == 0 || strcmp(method, "ficlone_dirty") == 0)
        {
            int sfd = open(staged_path, O_RDONLY);
            int dfd = open(tmp_path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
            bool ok = (sfd >= 0 && dfd >= 0 && ioctl(dfd, FICLONE, sfd) == 0);
            if (dfd >= 0) close(dfd);
            if (sfd >= 0) close(sfd);
            if (!ok || rename(tmp_path, dst_path) != 0) ok_all = false;
        }
        else if (strcmp(method, "copy_file_range") == 0)
        {
            int sfd = open(staged_path, O_RDONLY);
            int dfd = open(tmp_path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
            bool ok = (sfd >= 0 && dfd >= 0 && copy_via_cfr(sfd, dfd, obj_bytes));
            if (dfd >= 0) close(dfd);
            if (sfd >= 0) close(sfd);
            if (!ok || rename(tmp_path, dst_path) != 0) ok_all = false;
        }
        else if (strcmp(method, "mem_write_trunc") == 0)
        {
            int dfd = open(dst_path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
            bool ok = (dfd >= 0 && write_all(dfd, mem_obj, obj_bytes));
            if (dfd >= 0) close(dfd);
            if (!ok) ok_all = false;
        }
        else if (strcmp(method, "mem_write_atomic") == 0)
        {
            int dfd = open(tmp_path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
            bool ok = (dfd >= 0 && write_all(dfd, mem_obj, obj_bytes));
            if (dfd >= 0) close(dfd);
            if (!ok || rename(tmp_path, dst_path) != 0) ok_all = false;
        }
        else
        {
            ok_all = false;
        }
        uint64_t t1 = now_ns();
        if (r >= 0) samples_us[r] = (double)(t1 - t0) / 1000.0;
    }

    /* Verify exact byte-for-byte parity of final delivered dst_path against mem_obj! */
    bool parity_ok = false;
    {
        uint8_t* verify = malloc(obj_bytes);
        int vfd = open(dst_path, O_RDONLY);
        if (vfd >= 0)
        {
            struct stat vst;
            if (fstat(vfd, &vst) == 0 && (size_t)vst.st_size == obj_bytes)
            {
                size_t got = 0u;
                while (got < obj_bytes)
                {
                    ssize_t nr = read(vfd, verify + got, obj_bytes - got);
                    if (nr <= 0) break;
                    got += (size_t)nr;
                }
                parity_ok = (got == obj_bytes && memcmp(verify, mem_obj, obj_bytes) == 0);
            }
            close(vfd);
        }
        free(verify);
    }

    qsort(samples_us, (size_t)reps, sizeof(double), cmp_dbl);
    double med = pct_dbl(samples_us, (size_t)reps, 50.0);
    double q1 = pct_dbl(samples_us, (size_t)reps, 25.0);
    double q3 = pct_dbl(samples_us, (size_t)reps, 75.0);
    double p95 = pct_dbl(samples_us, (size_t)reps, 95.0);

    printf("DELIVER_OBJ\t%s\tfs=%s\tmethod=%s\tbytes=%zu\treps=%d\tmed_us=%.2f\tiqr_us=%.2f\tp95_us=%.2f\tparity=%s\tstatus=%s\n",
           label, fs_tag, method, obj_bytes, reps, med, q3 - q1, p95,
           parity_ok ? "MATCH" : "MISMATCH", ok_all ? "OK" : "ERR");

    /* Verify cross-fs rename fails with EXDEV if work_dir != ref_obj fs? Done separately */
    free(samples_us);
    free(mem_obj);
    return (ok_all && parity_ok) ? rc : 1;
}

/* Rapid double-save race stress test:
 * Tests Protocol 1 (naive dirty_epoch without inotify drain),
 *       Protocol 2 (race-free inotify drain + bookend epoch check),
 *       Protocol 3 (inotify drain + statx ctime/mtime/ino/size check without content hash).
 * Also tests same-size sub-millisecond double-save timestamp granularity on tmpfs & btrfs!
 */
typedef struct RaceCtx
{
    int in_fd;
    int ep_fd;
    int watcher_cpu;
    bool use_mutex;
    pthread_mutex_t drain_mu;
    _Atomic int stop;
    _Atomic uint64_t dirty_epoch;
    _Atomic uint64_t events_seen;
    _Atomic uint64_t overflows;
    int delay_watch_us;
} RaceCtx;

static void drain_inotify_events(RaceCtx* ctx)
{
    if (ctx->use_mutex) pthread_mutex_lock(&ctx->drain_mu);
    uint8_t buf[16384] __attribute__((aligned(8)));
    for (;;)
    {
        ssize_t n = read(ctx->in_fd, buf, sizeof(buf));
        if (n <= 0) break;
        size_t off = 0u;
        bool saw_change = false;
        while (off < (size_t)n)
        {
            const struct inotify_event* ie = (const struct inotify_event*)(buf + off);
            off += sizeof(*ie) + ie->len;
            if (ie->mask & IN_Q_OVERFLOW)
            {
                atomic_fetch_add_explicit(&ctx->overflows, 1u, memory_order_relaxed);
                saw_change = true;
            }
            else if (ie->len > 0u && strcmp(ie->name, "race_target.c") == 0 &&
                     (ie->mask & (IN_CLOSE_WRITE | IN_MOVED_TO)) != 0u)
            {
                atomic_fetch_add_explicit(&ctx->events_seen, 1u, memory_order_relaxed);
                saw_change = true;
            }
        }
        if (saw_change)
        {
            atomic_fetch_add_explicit(&ctx->dirty_epoch, 1u, memory_order_acq_rel);
        }
    }
    if (ctx->use_mutex) pthread_mutex_unlock(&ctx->drain_mu);
}

static void* race_watcher_thread(void* argp)
{
    RaceCtx* rc = (RaceCtx*)argp;
    pin_cpu(rc->watcher_cpu);
    struct epoll_event ev;
    while (!atomic_load_explicit(&rc->stop, memory_order_acquire))
    {
        int nf = epoll_wait(rc->ep_fd, &ev, 1, 2);
        if (nf > 0)
        {
            if (rc->delay_watch_us > 0)
            {
                struct timespec ts = { 0, (long)rc->delay_watch_us * 1000L };
                nanosleep(&ts, NULL);
            }
            drain_inotify_events(rc);
        }
    }
    return NULL;
}

static int read_file_token(const char* path)
{
    char buf[64];
    int fd = open(path, O_RDONLY);
    int v = -1;
    if (fd >= 0)
    {
        ssize_t n = read(fd, buf, sizeof(buf) - 1u);
        if (n > 0)
        {
            buf[n] = '\0';
            v = atoi(buf);
        }
        close(fd);
    }
    return v;
}

static void write_file_token(const char* work_dir, const char* path, int val, bool atomic_rename, int seq)
{
    char buf[64];
    /* Fixed width 16 bytes so same-size edits test size-unchanged staleness! */
    int len = snprintf(buf, sizeof(buf), "%015d\n", val);
    if (!atomic_rename)
    {
        int fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
        if (fd >= 0)
        {
            (void)write_all(fd, (const uint8_t*)buf, (size_t)len);
            close(fd);
        }
    }
    else
    {
        char tpath[PATH_MAX];
        snprintf(tpath, sizeof(tpath), "%s/race_target.c.tmp.%d", work_dir, seq);
        int fd = open(tpath, O_WRONLY | O_CREAT | O_TRUNC, 0644);
        if (fd >= 0)
        {
            (void)write_all(fd, (const uint8_t*)buf, (size_t)len);
            close(fd);
            (void)rename(tpath, path);
        }
    }
}

static int cmd_race_test(const char* label, const char* work_dir, const char* save_mode,
                         int iters, int delay_watch_us, bool use_mutex)
{
    mkdir(work_dir, 0755);
    char target[PATH_MAX];
    snprintf(target, sizeof(target), "%s/race_target.c", work_dir);
    bool is_atomic = (strcmp(save_mode, "atomic") == 0);

    RaceCtx ctx;
    memset(&ctx, 0, sizeof(ctx));
    ctx.in_fd = inotify_init1(IN_NONBLOCK | IN_CLOEXEC);
    ctx.ep_fd = epoll_create1(EPOLL_CLOEXEC);
    ctx.watcher_cpu = 2;
    ctx.use_mutex = use_mutex;
    pthread_mutex_init(&ctx.drain_mu, NULL);
    ctx.delay_watch_us = delay_watch_us;
    (void)inotify_add_watch(ctx.in_fd, work_dir, IN_CLOSE_WRITE | IN_MOVED_TO);
    struct epoll_event ev;
    memset(&ev, 0, sizeof(ev));
    ev.events = EPOLLIN;
    ev.data.fd = ctx.in_fd;
    epoll_ctl(ctx.ep_fd, EPOLL_CTL_ADD, ctx.in_fd, &ev);

    pthread_t th;
    pthread_create(&th, NULL, race_watcher_thread, &ctx);
    pin_cpu(3);

    int naive_stale = 0;
    int drain_stale = 0;
    int statx_only_stale = 0;
    int same_ts_same_ino = 0;
    int same_ts_total = 0;

    for (int i = 1; i <= iters; i += 1)
    {
        int v1 = i;
        int v2 = 1000000 + i;

        /* Save #1 */
        write_file_token(work_dir, target, v1, is_atomic, i * 2);
        /* Wait until watcher has observed Save #1 and "speculatively compiled" v1 */
        drain_inotify_events(&ctx);
        uint64_t ep_before = atomic_load_explicit(&ctx.dirty_epoch, memory_order_acquire);
        struct statx st1;
        (void)syscall(SYS_statx, AT_FDCWD, target, 0, STATX_INO | STATX_SIZE | STATX_MTIME | STATX_CTIME, &st1);
        int staged_val = read_file_token(target);
        drain_inotify_events(&ctx);
        uint64_t ep_after = atomic_load_explicit(&ctx.dirty_epoch, memory_order_acquire);
        bool staged_valid = (ep_before == ep_after && staged_val == v1);
        uint64_t staged_epoch = ep_after;

        /* Rapid Save #2 (same 16-byte size!) immediately before build commit */
        write_file_token(work_dir, target, v2, is_atomic, i * 2 + 1);

        /* Check statx metadata immediately after Save #2 */
        struct statx st2;
        (void)syscall(SYS_statx, AT_FDCWD, target, 0, STATX_INO | STATX_SIZE | STATX_MTIME | STATX_CTIME, &st2);
        bool ts_equal = (st1.stx_mtime.tv_sec == st2.stx_mtime.tv_sec &&
                         st1.stx_mtime.tv_nsec == st2.stx_mtime.tv_nsec &&
                         st1.stx_ctime.tv_sec == st2.stx_ctime.tv_sec &&
                         st1.stx_ctime.tv_nsec == st2.stx_ctime.tv_nsec &&
                         st1.stx_size == st2.stx_size);
        if (ts_equal)
        {
            same_ts_total += 1;
            if (st1.stx_ino == st2.stx_ino) same_ts_same_ino += 1;
        }

        /* Protocol 1: Naive in-memory dirty_epoch ONLY (no inotify drain before commit!) */
        if (staged_valid && atomic_load_explicit(&ctx.dirty_epoch, memory_order_acquire) == staged_epoch)
        {
            if (staged_val != v2) naive_stale += 1;
        }

        /* Protocol 3: statx (dev, ino, size, mtime, ctime) ONLY without inotify */
        if (staged_valid &&
            st1.stx_dev_major == st2.stx_dev_major && st1.stx_dev_minor == st2.stx_dev_minor &&
            st1.stx_ino == st2.stx_ino && st1.stx_size == st2.stx_size &&
            st1.stx_mtime.tv_sec == st2.stx_mtime.tv_sec && st1.stx_mtime.tv_nsec == st2.stx_mtime.tv_nsec &&
            st1.stx_ctime.tv_sec == st2.stx_ctime.tv_sec && st1.stx_ctime.tv_nsec == st2.stx_ctime.tv_nsec)
        {
            if (staged_val != v2) statx_only_stale += 1;
        }

        /* Protocol 2 / 2b: Synchronous inotify drain (unlocked vs mutex-serialized) BEFORE checking dirty_epoch */
        drain_inotify_events(&ctx);
        if (staged_valid && atomic_load_explicit(&ctx.dirty_epoch, memory_order_acquire) == staged_epoch)
        {
            if (staged_val != v2) drain_stale += 1;
        }
    }

    atomic_store_explicit(&ctx.stop, 1, memory_order_release);
    pthread_join(th, NULL);
    pthread_mutex_destroy(&ctx.drain_mu);
    close(ctx.ep_fd);
    close(ctx.in_fd);

    printf("RACE_TEST\t%s\tsave=%s\titers=%d\tdelay_us=%d\tmutex=%d\tnaive_stale=%d\tdrain_stale=%d\tstatx_only_stale=%d\tsame_ts=%d\tsame_ts_same_ino=%d\tovf=%llu\n",
           label, save_mode, iters, delay_watch_us, use_mutex ? 1 : 0, naive_stale, drain_stale, statx_only_stale,
           same_ts_total, same_ts_same_ino, (unsigned long long)atomic_load(&ctx.overflows));
    return 0;
}

int main(int argc, char** argv)
{
    int rc = 2;
    if (argc < 2)
    {
        fprintf(stderr, "usage: part_b_checkout <check-cost|deliver-obj|race-test> ...\n");
    }
    else if (strcmp(argv[1], "check-cost") == 0 && argc >= 6)
    {
        rc = cmd_check_cost(argv[2], argv[3], argv[4], atoi(argv[5]));
    }
    else if (strcmp(argv[1], "deliver-obj") == 0 && argc >= 8)
    {
        rc = cmd_deliver_obj(argv[2], argv[3], argv[4], argv[5], argv[6], atoi(argv[7]));
    }
    else if (strcmp(argv[1], "race-test") == 0 && argc >= 7)
    {
        bool use_mu = (argc >= 8 && atoi(argv[7]) != 0);
        rc = cmd_race_test(argv[2], argv[3], argv[4], atoi(argv[5]), atoi(argv[6]), use_mu);
    }
    return rc;
}
