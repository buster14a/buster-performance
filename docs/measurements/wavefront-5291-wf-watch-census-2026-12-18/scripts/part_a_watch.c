#define _GNU_SOURCE
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <pthread.h>
#include <sched.h>
#include <stdatomic.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/epoll.h>
#include <sys/fanotify.h>
#include <sys/inotify.h>
#include <sys/ioctl.h>
#include <sys/stat.h>
#include <sys/types.h>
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

static long read_meminfo_kb(const char* key)
{
    long val = -1;
    FILE* f = fopen("/proc/meminfo", "r");
    if (f != NULL)
    {
        char line[256];
        size_t klen = strlen(key);
        while (fgets(line, sizeof(line), f) != NULL)
        {
            if (strncmp(line, key, klen) == 0 && line[klen] == ':')
            {
                char* p = line + klen + 1u;
                val = strtol(p, NULL, 10);
                break;
            }
        }
        fclose(f);
    }
    return val;
}

static long read_proc_status_kb(const char* key)
{
    long val = -1;
    FILE* f = fopen("/proc/self/status", "r");
    if (f != NULL)
    {
        char line[256];
        size_t klen = strlen(key);
        while (fgets(line, sizeof(line), f) != NULL)
        {
            if (strncmp(line, key, klen) == 0 && line[klen] == ':')
            {
                char* p = line + klen + 1u;
                val = strtol(p, NULL, 10);
                break;
            }
        }
        fclose(f);
    }
    return val;
}

static size_t count_fdinfo_watches(int fd)
{
    char path[128];
    snprintf(path, sizeof(path), "/proc/self/fdinfo/%d", fd);
    FILE* f = fopen(path, "r");
    size_t cnt = 0u;
    if (f != NULL)
    {
        char line[512];
        while (fgets(line, sizeof(line), f) != NULL)
        {
            if (strncmp(line, "inotify wd:", 11u) == 0 || strncmp(line, "fanotify ", 9u) == 0)
            {
                cnt += 1u;
            }
        }
        fclose(f);
    }
    return cnt;
}

static void print_cap_eff(void)
{
    FILE* f = fopen("/proc/self/status", "r");
    if (f != NULL)
    {
        char line[256];
        while (fgets(line, sizeof(line), f) != NULL)
        {
            if (strncmp(line, "CapEff:", 7u) == 0 || strncmp(line, "CapPrm:", 7u) == 0)
            {
                fputs(line, stdout);
            }
        }
        fclose(f);
    }
}

static int cmd_probe_fanotify(const char* dir_btrfs, const char* dir_tmpfs)
{
    printf("PROBE_META\tuid=%u\teuid=%u\n", (unsigned)getuid(), (unsigned)geteuid());
    print_cap_eff();

    struct InitCase
    {
        const char* name;
        unsigned int flags;
    } icases[] = {
        { "FAN_CLASS_NOTIF", FAN_CLASS_NOTIF | FAN_NONBLOCK | FAN_CLOEXEC },
        { "FAN_CLASS_NOTIF|FAN_REPORT_FID", FAN_CLASS_NOTIF | FAN_REPORT_FID | FAN_NONBLOCK | FAN_CLOEXEC },
        { "FAN_CLASS_NOTIF|FAN_REPORT_DIR_FID", FAN_CLASS_NOTIF | FAN_REPORT_DIR_FID | FAN_NONBLOCK | FAN_CLOEXEC },
        { "FAN_CLASS_NOTIF|FAN_REPORT_DFID_NAME", FAN_CLASS_NOTIF | FAN_REPORT_DFID_NAME | FAN_NONBLOCK | FAN_CLOEXEC },
#ifdef FAN_REPORT_DFID_NAME_TARGET
        { "FAN_CLASS_NOTIF|FAN_REPORT_DFID_NAME_TARGET", FAN_CLASS_NOTIF | FAN_REPORT_DFID_NAME_TARGET | FAN_NONBLOCK | FAN_CLOEXEC },
#endif
        { "FAN_CLASS_CONTENT", FAN_CLASS_CONTENT | FAN_NONBLOCK | FAN_CLOEXEC },
    };

    struct MarkCase
    {
        const char* name;
        unsigned int mflags;
        uint64_t mask;
    } mcases[] = {
        { "MARK_INODE_CLOSE_MOVED", FAN_MARK_ADD, FAN_CLOSE_WRITE | FAN_MOVED_TO | FAN_EVENT_ON_CHILD | FAN_ONDIR },
        { "MARK_INODE_CLOSE_ONLY", FAN_MARK_ADD, FAN_CLOSE_WRITE | FAN_EVENT_ON_CHILD },
        { "MARK_MOUNT", FAN_MARK_ADD | FAN_MARK_MOUNT, FAN_CLOSE_WRITE },
        { "MARK_FILESYSTEM", FAN_MARK_ADD | FAN_MARK_FILESYSTEM, FAN_CLOSE_WRITE | FAN_MOVED_TO },
    };

    const char* fs_names[2] = { "btrfs", "tmpfs" };
    const char* fs_dirs[2] = { dir_btrfs, dir_tmpfs };

    printf("FANOTIFY_HEADER\tinit_flags\tinit_ok\tinit_errno\tinit_errstr\tfs\tmark_mode\tmark_ok\tmark_errno\tmark_errstr\n");
    for (size_t i = 0u; i < sizeof(icases) / sizeof(icases[0]); i += 1u)
    {
        errno = 0;
        int fd = fanotify_init(icases[i].flags, O_RDONLY | O_CLOEXEC);
        int ierr = (fd < 0) ? errno : 0;
        if (fd < 0)
        {
            printf("FANOTIFY_PROBE\t%s\t0\t%d\t%s\t-\t-\t0\t-\t-\n",
                   icases[i].name, ierr, strerror(ierr));
        }
        else
        {
            for (int fsi = 0; fsi < 2; fsi += 1)
            {
                for (size_t m = 0u; m < sizeof(mcases) / sizeof(mcases[0]); m += 1u)
                {
                    /* Fresh fd per mark probe so previous marks don't interact */
                    int mfd = fanotify_init(icases[i].flags, O_RDONLY | O_CLOEXEC);
                    if (mfd < 0) continue;
                    errno = 0;
                    int mr = fanotify_mark(mfd, mcases[m].mflags, mcases[m].mask, AT_FDCWD, fs_dirs[fsi]);
                    int merr = (mr < 0) ? errno : 0;
                    printf("FANOTIFY_PROBE\t%s\t1\t0\tOK\t%s\t%s\t%d\t%d\t%s\n",
                           icases[i].name, fs_names[fsi], mcases[m].name,
                           (mr == 0) ? 1 : 0, merr, (mr == 0) ? "OK" : strerror(merr));
                    close(mfd);
                }
            }
            close(fd);
        }
    }
    return 0;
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

static int cmd_watch_setup(const char* label, const char* dir_list, int reps, bool use_fanotify)
{
    int rc = 0;
    pin_cpu(2);
    size_t n = 0u;
    char** dirs = load_lines(dir_list, &n);
    if (n == 0u)
    {
        fprintf(stderr, "watch-setup: no dirs loaded from %s\n", dir_list);
        rc = 1;
    }
    else
    {
        const uint32_t in_mask = IN_CLOSE_WRITE | IN_MOVED_TO | IN_CREATE | IN_DELETE | IN_MOVED_FROM | IN_ATTRIB;
        const uint64_t fan_mask = FAN_CLOSE_WRITE | FAN_MOVED_TO | FAN_CREATE | FAN_DELETE | FAN_MOVED_FROM | FAN_EVENT_ON_CHILD | FAN_ONDIR;
        double* samples_us = calloc((size_t)reps, sizeof(double));
        size_t ok_last = 0u;
        size_t fail_last = 0u;
        size_t fdinfo_n = 0u;
        long slab_before = read_meminfo_kb("SUnreclaim");
        long slab_during = slab_before;
        long slab_after = slab_before;
        long rss_before = read_proc_status_kb("VmRSS");
        long rss_during = rss_before;

        /* Warmup 2 iterations + timed reps */
        for (int r = -2; r < reps; r += 1)
        {
            uint64_t t0 = now_ns();
            int fd = use_fanotify
                ? fanotify_init(FAN_CLASS_NOTIF | FAN_REPORT_DFID_NAME | FAN_NONBLOCK | FAN_CLOEXEC, O_RDONLY | O_CLOEXEC)
                : inotify_init1(IN_NONBLOCK | IN_CLOEXEC);
            if (fd < 0)
            {
                fprintf(stderr, "watch-setup(%s): init failed: %s\n", label, strerror(errno));
                rc = 2;
                break;
            }
            size_t ok = 0u;
            size_t fail = 0u;
            for (size_t i = 0u; i < n; i += 1u)
            {
                int wr = use_fanotify
                    ? fanotify_mark(fd, FAN_MARK_ADD, fan_mask, AT_FDCWD, dirs[i])
                    : inotify_add_watch(fd, dirs[i], in_mask);
                if (wr >= 0) ok += 1u;
                else fail += 1u;
            }
            uint64_t t1 = now_ns();
            if (r == reps - 1)
            {
                fdinfo_n = count_fdinfo_watches(fd);
                slab_during = read_meminfo_kb("SUnreclaim");
                rss_during = read_proc_status_kb("VmRSS");
            }
            close(fd);
            if (r >= 0)
            {
                samples_us[r] = (double)(t1 - t0) / 1000.0;
                ok_last = ok;
                fail_last = fail;
            }
        }
        slab_after = read_meminfo_kb("SUnreclaim");

        if (rc == 0)
        {
            qsort(samples_us, (size_t)reps, sizeof(double), cmp_dbl);
            double med = pct_dbl(samples_us, (size_t)reps, 50.0);
            double q1 = pct_dbl(samples_us, (size_t)reps, 25.0);
            double q3 = pct_dbl(samples_us, (size_t)reps, 75.0);
            double p95 = pct_dbl(samples_us, (size_t)reps, 95.0);
            printf("WATCH_SETUP\t%s\tapi=%s\tdirs=%zu\tok=%zu\tfail=%zu\treps=%d\tmed_us=%.2f\tiqr_us=%.2f\tp95_us=%.2f\tus_per_dir=%.3f\tfdinfo=%zu\tsunreclaim_kb=%ld->%ld->%ld\tdelta_kb=%ld\trss_kb=%ld->%ld\n",
                   label, use_fanotify ? "fanotify" : "inotify",
                   n, ok_last, fail_last, reps, med, q3 - q1, p95,
                   ok_last ? (med / (double)ok_last) : 0.0,
                   fdinfo_n, slab_before, slab_during, slab_after,
                   slab_during - slab_before, rss_before, rss_during);
        }
        free(samples_us);
        for (size_t i = 0u; i < n; i += 1u) free(dirs[i]);
        free(dirs);
    }
    return rc;
}

static int cmd_watch_mem_scale(const char* base_dir, size_t n_dirs, int n_instances)
{
    pin_cpu(2);
    char path[PATH_MAX];
    mkdir(base_dir, 0755);
    for (size_t i = 0u; i < n_dirs; i += 1u)
    {
        snprintf(path, sizeof(path), "%s/d_%05zu", base_dir, i);
        (void)mkdir(path, 0755);
    }
    int* fds = calloc((size_t)n_instances, sizeof(int));
    long slab0 = read_meminfo_kb("SUnreclaim");
    long total_slab0 = read_meminfo_kb("Slab");
    size_t total_watches = 0u;
    uint64_t t0 = now_ns();
    for (int inst = 0; inst < n_instances; inst += 1)
    {
        fds[inst] = inotify_init1(IN_NONBLOCK | IN_CLOEXEC);
        if (fds[inst] < 0) break;
        for (size_t i = 0u; i < n_dirs; i += 1u)
        {
            snprintf(path, sizeof(path), "%s/d_%05zu", base_dir, i);
            if (inotify_add_watch(fds[inst], path, IN_CLOSE_WRITE | IN_MOVED_TO | IN_CREATE | IN_DELETE) >= 0)
            {
                total_watches += 1u;
            }
        }
    }
    uint64_t t1 = now_ns();
    long slab1 = read_meminfo_kb("SUnreclaim");
    long total_slab1 = read_meminfo_kb("Slab");
    for (int inst = 0; inst < n_instances; inst += 1)
    {
        if (fds[inst] >= 0) close(fds[inst]);
    }
    free(fds);
    long slab2 = read_meminfo_kb("SUnreclaim");
    double bytes_per_watch = total_watches ? ((double)(slab1 - slab0) * 1024.0 / (double)total_watches) : 0.0;
    printf("WATCH_MEM\tbase=%s\tdirs=%zu\tinstances=%d\ttotal_watches=%zu\tadd_ms=%.3f\tsunreclaim_kb=%ld->%ld->%ld\tdelta_sunreclaim_kb=%ld\tdelta_slab_kb=%ld\tbytes_per_watch=%.1f\n",
           base_dir, n_dirs, n_instances, total_watches, (double)(t1 - t0) / 1e6,
           slab0, slab1, slab2, slab1 - slab0, total_slab1 - total_slab0, bytes_per_watch);
    return 0;
}

typedef struct SaveShared
{
    int in_fd;
    int ep_fd;
    int watcher_cpu;
    uint32_t watch_mask;
    const char* target_name;
    _Atomic int stop;
    _Atomic int iter_id;
    _Atomic int watcher_ready;
    _Atomic int writer_done;
    _Atomic int saw_target;
    _Atomic uint64_t t_target_wake;
    _Atomic uint64_t ev_total;
    _Atomic uint64_t ev_target;
    _Atomic uint64_t ev_noise;
    _Atomic uint64_t ev_close_write;
    _Atomic uint64_t ev_moved_to;
    _Atomic uint64_t ev_overflow;
} SaveShared;

static void* save_watcher_thread(void* argp)
{
    SaveShared* sh = (SaveShared*)argp;
    pin_cpu(sh->watcher_cpu);
    uint8_t buf[65536] __attribute__((aligned(8)));
    struct epoll_event ev;
    int last_seen_iter = -1;

    while (!atomic_load_explicit(&sh->stop, memory_order_acquire))
    {
        int cur_iter = atomic_load_explicit(&sh->iter_id, memory_order_acquire);
        if (cur_iter != last_seen_iter)
        {
            /* Drain any stale bytes before arming */
            while (read(sh->in_fd, buf, sizeof(buf)) > 0) {}
            last_seen_iter = cur_iter;
            atomic_store_explicit(&sh->watcher_ready, cur_iter, memory_order_release);
        }
        int nf = epoll_wait(sh->ep_fd, &ev, 1, 5);
        if (nf > 0)
        {
            for (;;)
            {
                ssize_t n = read(sh->in_fd, buf, sizeof(buf));
                uint64_t tr = now_ns();
                if (n <= 0) break;
                size_t off = 0u;
                while (off < (size_t)n)
                {
                    const struct inotify_event* ie = (const struct inotify_event*)(buf + off);
                    off += sizeof(*ie) + ie->len;
                    atomic_fetch_add_explicit(&sh->ev_total, 1u, memory_order_relaxed);
                    if (ie->mask & IN_Q_OVERFLOW)
                    {
                        atomic_fetch_add_explicit(&sh->ev_overflow, 1u, memory_order_relaxed);
                        continue;
                    }
                    if (ie->mask & IN_CLOSE_WRITE)
                    {
                        atomic_fetch_add_explicit(&sh->ev_close_write, 1u, memory_order_relaxed);
                    }
                    if (ie->mask & IN_MOVED_TO)
                    {
                        atomic_fetch_add_explicit(&sh->ev_moved_to, 1u, memory_order_relaxed);
                    }
                    bool name_ok = (ie->len > 0u && strcmp(ie->name, sh->target_name) == 0);
                    bool trig = (ie->mask & (IN_CLOSE_WRITE | IN_MOVED_TO)) != 0u;
                    if (name_ok && trig)
                    {
                        atomic_fetch_add_explicit(&sh->ev_target, 1u, memory_order_relaxed);
                        if (!atomic_exchange_explicit(&sh->saw_target, 1, memory_order_acq_rel))
                        {
                            atomic_store_explicit(&sh->t_target_wake, tr, memory_order_release);
                        }
                    }
                    else
                    {
                        atomic_fetch_add_explicit(&sh->ev_noise, 1u, memory_order_relaxed);
                    }
                }
            }
        }
    }
    return NULL;
}

static bool write_full_fd(int fd, const uint8_t* data, size_t len)
{
    size_t off = 0u;
    while (off < len)
    {
        ssize_t w = write(fd, data + off, len - off);
        if (w <= 0)
        {
            if (w < 0 && errno == EINTR) continue;
            return false;
        }
        off += (size_t)w;
    }
    return true;
}

static int cmd_save_latency(const char* label, const char* work_dir, const char* mode,
                            size_t file_bytes, int iters, int writer_cpu, int watcher_cpu)
{
    int rc = 0;
    mkdir(work_dir, 0755);
    char target_path[PATH_MAX];
    char tmp_path[PATH_MAX];
    char swp_path[PATH_MAX];
    char probe_path[PATH_MAX];
    char bak_path[PATH_MAX];
    snprintf(target_path, sizeof(target_path), "%s/target.c", work_dir);
    snprintf(swp_path, sizeof(swp_path), "%s/.target.c.swp", work_dir);
    snprintf(probe_path, sizeof(probe_path), "%s/4913", work_dir);
    snprintf(bak_path, sizeof(bak_path), "%s/target.c~", work_dir);

    uint8_t* payload = malloc(file_bytes);
    memset(payload, 'A', file_bytes);
    uint8_t swp_buf[4096];
    memset(swp_buf, 'S', sizeof(swp_buf));

    /* Ensure initial target.c exists */
    {
        int fd = open(target_path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
        if (fd >= 0) { (void)write_full_fd(fd, payload, file_bytes); close(fd); }
    }

    uint32_t wmask = IN_CLOSE_WRITE | IN_MOVED_TO;
    if (strcmp(mode, "atomic_vscode_fullmask") == 0 || strcmp(mode, "atomic_vim_fullmask") == 0)
    {
        wmask = IN_CLOSE_WRITE | IN_MOVED_TO | IN_CREATE | IN_DELETE | IN_MOVED_FROM | IN_ATTRIB;
    }
    else if (strcmp(mode, "atomic_vscode_closeonly") == 0)
    {
        wmask = IN_CLOSE_WRITE;
    }

    SaveShared sh;
    memset(&sh, 0, sizeof(sh));
    sh.in_fd = inotify_init1(IN_NONBLOCK | IN_CLOEXEC);
    sh.ep_fd = epoll_create1(EPOLL_CLOEXEC);
    sh.watcher_cpu = watcher_cpu;
    sh.watch_mask = wmask;
    sh.target_name = "target.c";
    atomic_store(&sh.iter_id, -1);
    atomic_store(&sh.watcher_ready, -2);

    if (sh.in_fd < 0 || sh.ep_fd < 0 || inotify_add_watch(sh.in_fd, work_dir, wmask) < 0)
    {
        fprintf(stderr, "save-latency: inotify/epoll setup failed: %s\n", strerror(errno));
        rc = 1;
    }
    else
    {
        struct epoll_event ev;
        memset(&ev, 0, sizeof(ev));
        ev.events = EPOLLIN;
        ev.data.fd = sh.in_fd;
        epoll_ctl(sh.ep_fd, EPOLL_CTL_ADD, sh.in_fd, &ev);

        pthread_t th;
        pthread_create(&th, NULL, save_watcher_thread, &sh);
        pin_cpu(writer_cpu);

        double* lat_enter_us = calloc((size_t)iters, sizeof(double));
        double* lat_exit_us = calloc((size_t)iters, sizeof(double));
        double* save_op_us = calloc((size_t)iters, sizeof(double));
        size_t detected = 0u;
        int warmup = 20;

        for (int it = -warmup; it < iters; it += 1)
        {
            if (it == 0)
            {
                atomic_store(&sh.ev_total, 0u);
                atomic_store(&sh.ev_target, 0u);
                atomic_store(&sh.ev_noise, 0u);
                atomic_store(&sh.ev_close_write, 0u);
                atomic_store(&sh.ev_moved_to, 0u);
                atomic_store(&sh.ev_overflow, 0u);
            }
            atomic_store_explicit(&sh.saw_target, 0, memory_order_release);
            atomic_store_explicit(&sh.t_target_wake, 0u, memory_order_release);
            int tag = it + warmup + 1;
            atomic_store_explicit(&sh.iter_id, tag, memory_order_release);
            while (atomic_load_explicit(&sh.watcher_ready, memory_order_acquire) != tag)
            {
                struct timespec ts = { 0, 10000 };
                nanosleep(&ts, NULL);
            }
            /* Let watcher settle into blocking epoll_wait */
            {
                struct timespec ts = { 0, 150000 };
                nanosleep(&ts, NULL);
            }

            payload[0] = (uint8_t)('a' + (tag % 26));
            uint64_t t_op0 = now_ns();
            uint64_t t_ce = 0u;
            uint64_t t_cx = 0u;

            if (strcmp(mode, "direct_otrunc") == 0)
            {
                int fd = open(target_path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
                (void)write_full_fd(fd, payload, file_bytes);
                t_ce = now_ns();
                close(fd);
                t_cx = now_ns();
            }
            else if (strncmp(mode, "atomic_vscode", 13u) == 0)
            {
                snprintf(tmp_path, sizeof(tmp_path), "%s/target.c.tmp.%d", work_dir, tag);
                int fd = open(tmp_path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
                (void)write_full_fd(fd, payload, file_bytes);
                close(fd);
                t_ce = now_ns();
                (void)rename(tmp_path, target_path);
                t_cx = now_ns();
            }
            else if (strncmp(mode, "atomic_vim", 10u) == 0)
            {
                int sfd = open(swp_path, O_WRONLY | O_CREAT | O_TRUNC, 0600);
                if (sfd >= 0) { (void)write_full_fd(sfd, swp_buf, sizeof(swp_buf)); close(sfd); }
                int pfd = open(probe_path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
                if (pfd >= 0) { close(pfd); (void)unlink(probe_path); }
                (void)rename(target_path, bak_path);
                int fd = open(target_path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
                (void)write_full_fd(fd, payload, file_bytes);
                t_ce = now_ns();
                close(fd);
                t_cx = now_ns();
                (void)unlink(bak_path);
                (void)unlink(swp_path);
            }
            uint64_t t_op1 = now_ns();

            /* Wait up to 3 ms for target event */
            uint64_t wait_dl = now_ns() + 3000000ull;
            while (!atomic_load_explicit(&sh.saw_target, memory_order_acquire) && now_ns() < wait_dl)
            {
                struct timespec ts = { 0, 5000 };
                nanosleep(&ts, NULL);
            }
            /* Brief settle for trailing noise events (e.g. swp unlink) */
            {
                struct timespec ts = { 0, 100000 };
                nanosleep(&ts, NULL);
            }

            if (it >= 0)
            {
                save_op_us[it] = (double)(t_op1 - t_op0) / 1000.0;
                if (atomic_load_explicit(&sh.saw_target, memory_order_acquire))
                {
                    uint64_t tw = atomic_load_explicit(&sh.t_target_wake, memory_order_acquire);
                    lat_enter_us[detected] = (double)((int64_t)tw - (int64_t)t_ce) / 1000.0;
                    lat_exit_us[detected] = (double)((int64_t)tw - (int64_t)t_cx) / 1000.0;
                    detected += 1u;
                }
            }
        }

        atomic_store_explicit(&sh.stop, 1, memory_order_release);
        pthread_join(th, NULL);

        qsort(save_op_us, (size_t)iters, sizeof(double), cmp_dbl);
        if (detected > 0u)
        {
            qsort(lat_enter_us, detected, sizeof(double), cmp_dbl);
            qsort(lat_exit_us, detected, sizeof(double), cmp_dbl);
        }

        uint64_t ev_tot = atomic_load(&sh.ev_total);
        uint64_t ev_tgt = atomic_load(&sh.ev_target);
        uint64_t ev_noi = atomic_load(&sh.ev_noise);
        uint64_t ev_cw = atomic_load(&sh.ev_close_write);
        uint64_t ev_mt = atomic_load(&sh.ev_moved_to);
        uint64_t ev_ovf = atomic_load(&sh.ev_overflow);

        printf("SAVE_LAT\t%s\tmode=%s\tbytes=%zu\tw_cpu=%d\td_cpu=%d\titers=%d\tdetected=%zu\t"
               "save_p50_us=%.2f\tenter_p50_us=%.2f\tenter_p95_us=%.2f\tenter_p99_us=%.2f\tenter_max_us=%.2f\t"
               "exit_p50_us=%.2f\texit_p95_us=%.2f\texit_p99_us=%.2f\texit_max_us=%.2f\t"
               "ev_tot=%llu\tev_tgt=%llu\tev_noise=%llu\tev_per_save=%.2f\tnoise_ratio=%.2f\tev_cw=%llu\tev_mt=%llu\tovf=%llu\n",
               label, mode, file_bytes, writer_cpu, watcher_cpu, iters, detected,
               pct_dbl(save_op_us, (size_t)iters, 50.0),
               pct_dbl(lat_enter_us, detected, 50.0), pct_dbl(lat_enter_us, detected, 95.0),
               pct_dbl(lat_enter_us, detected, 99.0), detected ? lat_enter_us[detected - 1u] : 0.0,
               pct_dbl(lat_exit_us, detected, 50.0), pct_dbl(lat_exit_us, detected, 95.0),
               pct_dbl(lat_exit_us, detected, 99.0), detected ? lat_exit_us[detected - 1u] : 0.0,
               (unsigned long long)ev_tot, (unsigned long long)ev_tgt, (unsigned long long)ev_noi,
               (double)ev_tot / (double)iters,
               ev_tgt ? ((double)ev_noi / (double)ev_tgt) : (double)ev_noi,
               (unsigned long long)ev_cw, (unsigned long long)ev_mt, (unsigned long long)ev_ovf);

        free(save_op_us);
        free(lat_exit_us);
        free(lat_enter_us);
    }
    if (sh.ep_fd >= 0) close(sh.ep_fd);
    if (sh.in_fd >= 0) close(sh.in_fd);
    free(payload);
    return rc;
}

typedef struct BurstShared
{
    int in_fd;
    int ep_fd;
    int watcher_cpu;
    int n_files;
    _Atomic int stop;
    _Atomic int trial_id;
    _Atomic int watcher_ready;
    _Atomic int recv_targets;
    _Atomic uint64_t t_last_target;
    _Atomic uint64_t ev_total;
    _Atomic uint64_t ev_noise;
    _Atomic uint64_t read_calls;
    _Atomic uint64_t overflows;
    uint64_t* t_recv;
} BurstShared;

static void* burst_watcher_thread(void* argp)
{
    BurstShared* sh = (BurstShared*)argp;
    pin_cpu(sh->watcher_cpu);
    uint8_t buf[65536] __attribute__((aligned(8)));
    struct epoll_event ev;
    int last_trial = -1;

    while (!atomic_load_explicit(&sh->stop, memory_order_acquire))
    {
        int cur = atomic_load_explicit(&sh->trial_id, memory_order_acquire);
        if (cur != last_trial)
        {
            while (read(sh->in_fd, buf, sizeof(buf)) > 0) {}
            last_trial = cur;
            atomic_store_explicit(&sh->watcher_ready, cur, memory_order_release);
        }
        int nf = epoll_wait(sh->ep_fd, &ev, 1, 5);
        if (nf > 0)
        {
            for (;;)
            {
                ssize_t n = read(sh->in_fd, buf, sizeof(buf));
                uint64_t tr = now_ns();
                if (n <= 0) break;
                atomic_fetch_add_explicit(&sh->read_calls, 1u, memory_order_relaxed);
                size_t off = 0u;
                while (off < (size_t)n)
                {
                    const struct inotify_event* ie = (const struct inotify_event*)(buf + off);
                    off += sizeof(*ie) + ie->len;
                    atomic_fetch_add_explicit(&sh->ev_total, 1u, memory_order_relaxed);
                    if (ie->mask & IN_Q_OVERFLOW)
                    {
                        atomic_fetch_add_explicit(&sh->overflows, 1u, memory_order_relaxed);
                        continue;
                    }
                    if (ie->len > 0u && strncmp(ie->name, "file_", 5u) == 0 && strstr(ie->name, ".tmp") == NULL &&
                        (ie->mask & (IN_CLOSE_WRITE | IN_MOVED_TO)) != 0u)
                    {
                        int idx = atoi(ie->name + 5);
                        if (idx >= 0 && idx < sh->n_files)
                        {
                            sh->t_recv[idx] = tr;
                            int cnt = atomic_fetch_add_explicit(&sh->recv_targets, 1, memory_order_acq_rel) + 1;
                            if (cnt == sh->n_files)
                            {
                                atomic_store_explicit(&sh->t_last_target, tr, memory_order_release);
                            }
                        }
                    }
                    else
                    {
                        atomic_fetch_add_explicit(&sh->ev_noise, 1u, memory_order_relaxed);
                    }
                }
            }
        }
    }
    return NULL;
}

static int cmd_burst_save(const char* label, const char* work_dir, const char* mode,
                          int n_files, size_t file_bytes, int trials, int writer_cpu, int watcher_cpu)
{
    int rc = 0;
    mkdir(work_dir, 0755);
    uint8_t* payload = malloc(file_bytes);
    memset(payload, 'B', file_bytes);

    /* Pre-create files */
    char pbuf[PATH_MAX];
    char tbuf[PATH_MAX];
    for (int i = 0; i < n_files; i += 1)
    {
        snprintf(pbuf, sizeof(pbuf), "%s/file_%04d.c", work_dir, i);
        int fd = open(pbuf, O_WRONLY | O_CREAT | O_TRUNC, 0644);
        if (fd >= 0) { (void)write_full_fd(fd, payload, file_bytes); close(fd); }
    }

    BurstShared sh;
    memset(&sh, 0, sizeof(sh));
    sh.in_fd = inotify_init1(IN_NONBLOCK | IN_CLOEXEC);
    sh.ep_fd = epoll_create1(EPOLL_CLOEXEC);
    sh.watcher_cpu = watcher_cpu;
    sh.n_files = n_files;
    sh.t_recv = calloc((size_t)n_files, sizeof(uint64_t));
    atomic_store(&sh.trial_id, -1);
    atomic_store(&sh.watcher_ready, -2);

    uint32_t wmask = IN_CLOSE_WRITE | IN_MOVED_TO;
    if (sh.in_fd < 0 || sh.ep_fd < 0 || inotify_add_watch(sh.in_fd, work_dir, wmask) < 0)
    {
        fprintf(stderr, "burst-save: setup failed: %s\n", strerror(errno));
        rc = 1;
    }
    else
    {
        struct epoll_event ev;
        memset(&ev, 0, sizeof(ev));
        ev.events = EPOLLIN;
        ev.data.fd = sh.in_fd;
        epoll_ctl(sh.ep_fd, EPOLL_CTL_ADD, sh.in_fd, &ev);

        pthread_t th;
        pthread_create(&th, NULL, burst_watcher_thread, &sh);
        pin_cpu(writer_cpu);

        uint64_t* t_commit = calloc((size_t)n_files, sizeof(uint64_t));
        double* burst_ms = calloc((size_t)trials, sizeof(double));
        double* drain_us = calloc((size_t)trials, sizeof(double));
        double* e2e_ms = calloc((size_t)trials, sizeof(double));
        double* per_ev_us = calloc((size_t)(trials * n_files), sizeof(double));
        size_t per_ev_n = 0u;
        bool is_atomic = (strcmp(mode, "burst_atomic") == 0);
        int warmup = 3;

        for (int tr = -warmup; tr < trials; tr += 1)
        {
            if (tr == 0)
            {
                atomic_store(&sh.ev_total, 0u);
                atomic_store(&sh.ev_noise, 0u);
                atomic_store(&sh.read_calls, 0u);
                atomic_store(&sh.overflows, 0u);
            }
            memset(sh.t_recv, 0, (size_t)n_files * sizeof(uint64_t));
            atomic_store_explicit(&sh.recv_targets, 0, memory_order_release);
            atomic_store_explicit(&sh.t_last_target, 0u, memory_order_release);
            int tag = tr + warmup + 1;
            atomic_store_explicit(&sh.trial_id, tag, memory_order_release);
            while (atomic_load_explicit(&sh.watcher_ready, memory_order_acquire) != tag)
            {
                struct timespec ts = { 0, 10000 };
                nanosleep(&ts, NULL);
            }
            {
                struct timespec ts = { 0, 200000 };
                nanosleep(&ts, NULL);
            }

            payload[0] = (uint8_t)('0' + (tag % 10));
            uint64_t tb0 = now_ns();
            for (int i = 0; i < n_files; i += 1)
            {
                snprintf(pbuf, sizeof(pbuf), "%s/file_%04d.c", work_dir, i);
                if (!is_atomic)
                {
                    int fd = open(pbuf, O_WRONLY | O_CREAT | O_TRUNC, 0644);
                    (void)write_full_fd(fd, payload, file_bytes);
                    t_commit[i] = now_ns();
                    close(fd);
                }
                else
                {
                    snprintf(tbuf, sizeof(tbuf), "%s/file_%04d.c.tmp", work_dir, i);
                    int fd = open(tbuf, O_WRONLY | O_CREAT | O_TRUNC, 0644);
                    (void)write_full_fd(fd, payload, file_bytes);
                    close(fd);
                    t_commit[i] = now_ns();
                    (void)rename(tbuf, pbuf);
                }
            }
            uint64_t tb1 = now_ns();

            uint64_t dl = now_ns() + 200000000ull;
            while (atomic_load_explicit(&sh.recv_targets, memory_order_acquire) < n_files && now_ns() < dl)
            {
                struct timespec ts = { 0, 10000 };
                nanosleep(&ts, NULL);
            }
            uint64_t t_end = atomic_load_explicit(&sh.t_last_target, memory_order_acquire);
            if (tr >= 0)
            {
                burst_ms[tr] = (double)(tb1 - tb0) / 1e6;
                drain_us[tr] = (t_end > 0u) ? ((double)((int64_t)t_end - (int64_t)tb1) / 1000.0) : -1.0;
                e2e_ms[tr] = (t_end > 0u) ? ((double)(t_end - tb0) / 1e6) : -1.0;
                for (int i = 0; i < n_files; i += 1)
                {
                    if (sh.t_recv[i] > 0u)
                    {
                        per_ev_us[per_ev_n++] = (double)((int64_t)sh.t_recv[i] - (int64_t)t_commit[i]) / 1000.0;
                    }
                }
            }
        }

        atomic_store_explicit(&sh.stop, 1, memory_order_release);
        pthread_join(th, NULL);

        qsort(burst_ms, (size_t)trials, sizeof(double), cmp_dbl);
        qsort(drain_us, (size_t)trials, sizeof(double), cmp_dbl);
        qsort(e2e_ms, (size_t)trials, sizeof(double), cmp_dbl);
        qsort(per_ev_us, per_ev_n, sizeof(double), cmp_dbl);

        printf("BURST_SAVE\t%s\tmode=%s\tn_files=%d\tbytes=%zu\ttrials=%d\t"
               "writer_p50_ms=%.3f\te2e_p50_ms=%.3f\tdrain_p50_us=%.2f\tdrain_p95_us=%.2f\t"
               "ev_p50_us=%.2f\tev_p95_us=%.2f\tev_p99_us=%.2f\tev_max_us=%.2f\t"
               "ev_tot=%llu\tev_noise=%llu\treads=%llu\tovf=%llu\n",
               label, mode, n_files, file_bytes, trials,
               pct_dbl(burst_ms, (size_t)trials, 50.0),
               pct_dbl(e2e_ms, (size_t)trials, 50.0),
               pct_dbl(drain_us, (size_t)trials, 50.0),
               pct_dbl(drain_us, (size_t)trials, 95.0),
               pct_dbl(per_ev_us, per_ev_n, 50.0),
               pct_dbl(per_ev_us, per_ev_n, 95.0),
               pct_dbl(per_ev_us, per_ev_n, 99.0),
               per_ev_n ? per_ev_us[per_ev_n - 1u] : 0.0,
               (unsigned long long)atomic_load(&sh.ev_total),
               (unsigned long long)atomic_load(&sh.ev_noise),
               (unsigned long long)atomic_load(&sh.read_calls),
               (unsigned long long)atomic_load(&sh.overflows));

        free(per_ev_us);
        free(e2e_ms);
        free(drain_us);
        free(burst_ms);
        free(t_commit);
    }
    free(sh.t_recv);
    if (sh.ep_fd >= 0) close(sh.ep_fd);
    if (sh.in_fd >= 0) close(sh.in_fd);
    free(payload);
    return rc;
}

static int cmd_overflow_probe(const char* work_dir, int n_events)
{
    pin_cpu(2);
    mkdir(work_dir, 0755);
    int in_fd = inotify_init1(IN_NONBLOCK | IN_CLOEXEC);
    int wd = inotify_add_watch(in_fd, work_dir, IN_CLOSE_WRITE);
    char pbuf[PATH_MAX];
    /* Use distinct filenames so kernel inotify event coalescing doesn't merge identical consecutive events! */
    uint64_t t0 = now_ns();
    for (int i = 0; i < n_events; i += 1)
    {
        snprintf(pbuf, sizeof(pbuf), "%s/ovf_%d.tmp", work_dir, i & 1);
        int fd = open(pbuf, O_WRONLY | O_CREAT | O_TRUNC, 0644);
        if (fd >= 0) close(fd);
    }
    uint64_t t1 = now_ns();

    uint8_t buf[65536] __attribute__((aligned(8)));
    int got_normal = 0;
    int got_ovf = 0;
    for (;;)
    {
        ssize_t n = read(in_fd, buf, sizeof(buf));
        if (n <= 0) break;
        size_t off = 0u;
        while (off < (size_t)n)
        {
            const struct inotify_event* ie = (const struct inotify_event*)(buf + off);
            off += sizeof(*ie) + ie->len;
            if (ie->mask & IN_Q_OVERFLOW) got_ovf += 1;
            else got_normal += 1;
        }
    }
    (void)wd;
    close(in_fd);
    printf("OVERFLOW_PROBE\tdir=%s\tfired=%d\twrite_ms=%.2f\treceived=%d\tlost=%d\tsaw_IN_Q_OVERFLOW=%d\n",
           work_dir, n_events, (double)(t1 - t0) / 1e6, got_normal, n_events - got_normal, got_ovf);
    return 0;
}

int main(int argc, char** argv)
{
    int rc = 2;
    if (argc < 2)
    {
        fprintf(stderr, "usage: part_a_watch <probe-fanotify|watch-setup|watch-mem|save-latency|burst-save|overflow-probe> ...\n");
    }
    else if (strcmp(argv[1], "probe-fanotify") == 0 && argc >= 4)
    {
        rc = cmd_probe_fanotify(argv[2], argv[3]);
    }
    else if (strcmp(argv[1], "watch-setup") == 0 && argc >= 5)
    {
        bool use_fan = (argc >= 6 && strcmp(argv[5], "fanotify") == 0);
        rc = cmd_watch_setup(argv[2], argv[3], atoi(argv[4]), use_fan);
    }
    else if (strcmp(argv[1], "watch-mem") == 0 && argc >= 5)
    {
        rc = cmd_watch_mem_scale(argv[2], (size_t)strtoull(argv[3], NULL, 10), atoi(argv[4]));
    }
    else if (strcmp(argv[1], "save-latency") == 0 && argc >= 9)
    {
        rc = cmd_save_latency(argv[2], argv[3], argv[4], (size_t)strtoull(argv[5], NULL, 10),
                              atoi(argv[6]), atoi(argv[7]), atoi(argv[8]));
    }
    else if (strcmp(argv[1], "burst-save") == 0 && argc >= 10)
    {
        rc = cmd_burst_save(argv[2], argv[3], argv[4], atoi(argv[5]),
                            (size_t)strtoull(argv[6], NULL, 10), atoi(argv[7]),
                            atoi(argv[8]), atoi(argv[9]));
    }
    else if (strcmp(argv[1], "overflow-probe") == 0 && argc >= 4)
    {
        rc = cmd_overflow_probe(argv[2], atoi(argv[3]));
    }
    return rc;
}
