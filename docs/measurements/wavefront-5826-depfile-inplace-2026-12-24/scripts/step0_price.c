// Step 0 pricing harness for buster#5826:
// Prices depfile write strategies for musl's exact 1,336 depfile sizes on tmpfs and btrfs.
// Build: clang -O2 -Wall -Wextra -Werror step0_price.c -o step0_price
#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <linux/perf_event.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <unistd.h>

static int g_cnt_u = -1;
static int g_cnt_k = -1;
static uint64_t g_bias[2] = { 0, 0 };

static void die(const char* what)
{
    perror(what);
    exit(1);
}

static int counter_open(bool kernel, int group)
{
    struct perf_event_attr attr;
    memset(&attr, 0, sizeof(attr));
    attr.type = PERF_TYPE_HARDWARE;
    attr.size = sizeof(attr);
    attr.config = PERF_COUNT_HW_CPU_CYCLES;
    attr.exclude_kernel = kernel ? 0 : 1;
    attr.exclude_user = kernel ? 1 : 0;
    attr.exclude_hv = 1;
    attr.read_format = PERF_FORMAT_GROUP;
    const int fd = (int)syscall(SYS_perf_event_open, &attr, 0, -1, group, 0);
    if (fd < 0)
    {
        die("perf_event_open");
    }
    return fd;
}

static void counters_read(uint64_t* out)
{
    uint64_t buf[3] = { 0, 0, 0 };
    if (read(g_cnt_u, buf, sizeof(buf)) != (ssize_t)sizeof(buf))
    {
        die("read counters");
    }
    out[0] = buf[1];
    out[1] = buf[2];
}

static int cmp_double(const void* a, const void* b)
{
    const double da = *(const double*)a;
    const double db = *(const double*)b;
    return (da > db) - (da < db);
}

static void write_all(int fd, const char* buf, size_t len)
{
    size_t at = 0;
    while (at < len)
    {
        const ssize_t n = write(fd, buf + at, len - at);
        if (n <= 0)
        {
            die("write");
        }
        at += (size_t)n;
    }
}

typedef enum Mode
{
    MODE_NEW_CUR_WF = 0,
    MODE_NEW_TMP_RENAME,
    MODE_NEW_INPLACE_EXCL,
    MODE_NEW_INPLACE_DIRFD,
    MODE_NEW_INPLACE_TRUNC,
    MODE_OVW_CUR_WF,
    MODE_OVW_TMP_RENAME,
    MODE_OVW_INPLACE_FSTAT,
    MODE_OVW_INPLACE_DIRFD,
    MODE_OVW_INPLACE_TRUNC,
    MODE_OVW_SHORT_INPLACE_FSTAT,
    MODE_OVW_SHORT_INPLACE_DIRFD,
    MODE_OVW_SHORT_INPLACE_TRUNC,
    MODE_COUNT,
} Mode;

static const char* const MODE_NAMES[MODE_COUNT] = {
    "new_cur_wf(pid+stat+tmp+ren)",
    "new_tmp_rename(open+w+c+ren)",
    "new_inplace_excl(open+w+c)",
    "new_inplace_dirfd(openat+w+c)",
    "new_inplace_trunc(open+w+c)",
    "ovw_same_cur_wf(pid+stat+acc+tmp+ren)",
    "ovw_same_tmp_rename(open+w+c+ren)",
    "ovw_same_inplace_fstat(open+fstat+w+c)",
    "ovw_same_inplace_dirfd(openat+fstat+w+c)",
    "ovw_same_inplace_trunc(O_TRUNC+w+c)",
    "ovw_short_inplace_fstat(+ftrunc)",
    "ovw_short_inplace_dirfd(+ftrunc)",
    "ovw_short_inplace_trunc(O_TRUNC)",
};

static void unlink_all(const char* dir, uint32_t count)
{
    char p[512];
    for (uint32_t i = 0; i < count; i += 1u)
    {
        snprintf(p, sizeof(p), "%s/u%04u.d", dir, i);
        (void)unlink(p);
    }
}

static void seed_all(const char* dir, const uint32_t* sizes, uint32_t count, const char* data, uint32_t extra)
{
    char p[512];
    for (uint32_t i = 0; i < count; i += 1u)
    {
        snprintf(p, sizeof(p), "%s/u%04u.d", dir, i);
        const int fd = open(p, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0666);
        if (fd < 0)
        {
            die("seed open");
        }
        write_all(fd, data, (size_t)sizes[i] + (size_t)extra);
        close(fd);
    }
}

static void run_once(Mode mode, const char* dir, int dirfd, const char* const* paths, const char* const* names,
                     const uint32_t* sizes, uint32_t count, const char* data)
{
    char tmp[512];
    for (uint32_t i = 0; i < count; i += 1u)
    {
        const char* const path = paths[i];
        const char* const name = names[i];
        const size_t len = sizes[i];
        switch (mode)
        {
            case MODE_NEW_CUR_WF:
            case MODE_OVW_CUR_WF:
            {
                const uint32_t pid = (uint32_t)syscall(SYS_getpid);
                snprintf(tmp, sizeof(tmp), "%s.wftmp%u", path, pid);
                struct stat st;
                const bool exists = stat(path, &st) == 0;
                if (exists && access(path, W_OK) != 0)
                {
                    die("access");
                }
                const int fd = open(tmp, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0666);
                if (fd < 0)
                {
                    die("open tmp");
                }
                write_all(fd, data, len);
                close(fd);
                if (rename(tmp, path) != 0)
                {
                    die("rename");
                }
                break;
            }
            case MODE_NEW_TMP_RENAME:
            case MODE_OVW_TMP_RENAME:
            {
                snprintf(tmp, sizeof(tmp), "%s.wftmp", path);
                const int fd = open(tmp, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0666);
                if (fd < 0)
                {
                    die("open tmp");
                }
                write_all(fd, data, len);
                close(fd);
                if (rename(tmp, path) != 0)
                {
                    die("rename");
                }
                break;
            }
            case MODE_NEW_INPLACE_EXCL:
            {
                const int fd = open(path, O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC, 0666);
                if (fd < 0)
                {
                    die("open excl");
                }
                write_all(fd, data, len);
                close(fd);
                break;
            }
            case MODE_NEW_INPLACE_DIRFD:
            {
                const int fd = openat(dirfd, name, O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC, 0666);
                if (fd < 0)
                {
                    die("openat excl");
                }
                write_all(fd, data, len);
                close(fd);
                break;
            }
            case MODE_NEW_INPLACE_TRUNC:
            case MODE_OVW_INPLACE_TRUNC:
            case MODE_OVW_SHORT_INPLACE_TRUNC:
            {
                const int fd = open(path, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0666);
                if (fd < 0)
                {
                    die("open trunc");
                }
                write_all(fd, data, len);
                close(fd);
                break;
            }
            case MODE_OVW_INPLACE_FSTAT:
            case MODE_OVW_SHORT_INPLACE_FSTAT:
            {
                const int fd = open(path, O_WRONLY | O_CREAT | O_CLOEXEC, 0666);
                if (fd < 0)
                {
                    die("open ovw");
                }
                struct stat st;
                const bool sized = fstat(fd, &st) == 0;
                const bool cut = !sized || (S_ISREG(st.st_mode) && (uint64_t)st.st_size > len);
                write_all(fd, data, len);
                if (cut && ftruncate(fd, (off_t)len) != 0)
                {
                    die("ftruncate");
                }
                close(fd);
                break;
            }
            case MODE_OVW_INPLACE_DIRFD:
            case MODE_OVW_SHORT_INPLACE_DIRFD:
            {
                const int fd = openat(dirfd, name, O_WRONLY | O_CREAT | O_CLOEXEC, 0666);
                if (fd < 0)
                {
                    die("openat ovw");
                }
                struct stat st;
                const bool sized = fstat(fd, &st) == 0;
                const bool cut = !sized || (S_ISREG(st.st_mode) && (uint64_t)st.st_size > len);
                write_all(fd, data, len);
                if (cut && ftruncate(fd, (off_t)len) != 0)
                {
                    die("ftruncate");
                }
                close(fd);
                break;
            }
            case MODE_COUNT:
                break;
        }
    }
    (void)dir;
}

int main(int argc, char** argv)
{
    if (argc != 4)
    {
        fprintf(stderr, "usage: %s FS_LABEL SCRATCH_DIR SIZES_FILE\n", argv[0]);
        return 2;
    }
    const char* const label = argv[1];
    const char* const dir = argv[2];
    const char* const sizes_path = argv[3];

    FILE* const sf = fopen(sizes_path, "r");
    if (sf == NULL)
    {
        die(sizes_path);
    }
    uint32_t sizes[2048];
    uint32_t count = 0;
    uint32_t max_sz = 0;
    uint64_t total_sz = 0;
    unsigned v = 0;
    while (fscanf(sf, "%u", &v) == 1 && count < 2048u)
    {
        sizes[count++] = v;
        if (v > max_sz)
        {
            max_sz = v;
        }
        total_sz += v;
    }
    fclose(sf);
    if (count == 0u)
    {
        fprintf(stderr, "no sizes read\n");
        return 2;
    }

    char* const data = malloc((size_t)max_sz + 4096u);
    if (data == NULL)
    {
        die("malloc");
    }
    memset(data, 'a', (size_t)max_sz + 4096u);

    char** const paths = calloc(count, sizeof(char*));
    char** const names = calloc(count, sizeof(char*));
    for (uint32_t i = 0; i < count; i += 1u)
    {
        paths[i] = malloc(512);
        names[i] = malloc(32);
        snprintf(names[i], 32, "u%04u.d", i);
        snprintf(paths[i], 512, "%s/%s", dir, names[i]);
    }

    const int dirfd = open(dir, O_RDONLY | O_DIRECTORY | O_CLOEXEC);
    if (dirfd < 0)
    {
        die(dir);
    }

    g_cnt_u = counter_open(false, -1);
    g_cnt_k = counter_open(true, g_cnt_u);
    (void)g_cnt_k;
    {
        uint64_t su = 0, sk = 0;
        for (int i = 0; i < 1000; i += 1)
        {
            uint64_t a[2], b[2];
            counters_read(a);
            counters_read(b);
            su += b[0] - a[0];
            sk += b[1] - a[1];
        }
        g_bias[0] = su / 1000u;
        g_bias[1] = sk / 1000u;
    }

    printf("# fs=%s files=%u total_bytes=%llu max_bytes=%u rounds=7\n",
           label, count, (unsigned long long)total_sz, max_sz);
    printf("fs\tmode\tmed_total_M\tmed_user_M\tmed_kern_M\tper_file_K\tmin_total_M\tmax_total_M\n");

    const int rounds = 7;
    for (int m = 0; m < MODE_COUNT; m += 1)
    {
        const Mode mode = (Mode)m;
        const bool is_new = (mode <= MODE_NEW_INPLACE_TRUNC);
        const bool is_short = (mode >= MODE_OVW_SHORT_INPLACE_FSTAT);
        double tot[16], usr[16], krn[16];

        // 1 warmup + rounds measured
        for (int r = -1; r < rounds; r += 1)
        {
            if (is_new)
            {
                unlink_all(dir, count);
            }
            else if (is_short)
            {
                seed_all(dir, sizes, count, data, 512u);
            }
            else if (r == -1)
            {
                seed_all(dir, sizes, count, data, 0u);
            }
            uint64_t a[2], b[2];
            counters_read(a);
            run_once(mode, dir, dirfd, (const char* const*)paths, (const char* const*)names, sizes, count, data);
            counters_read(b);
            if (r >= 0)
            {
                const double du = (double)(b[0] - a[0]) - (double)g_bias[0];
                const double dk = (double)(b[1] - a[1]) - (double)g_bias[1];
                usr[r] = du / 1e6;
                krn[r] = dk / 1e6;
                tot[r] = (du + dk) / 1e6;
            }
        }
        unlink_all(dir, count);

        double tot_s[16], usr_s[16], krn_s[16];
        memcpy(tot_s, tot, sizeof(double) * (size_t)rounds);
        memcpy(usr_s, usr, sizeof(double) * (size_t)rounds);
        memcpy(krn_s, krn, sizeof(double) * (size_t)rounds);
        qsort(tot_s, (size_t)rounds, sizeof(double), cmp_double);
        qsort(usr_s, (size_t)rounds, sizeof(double), cmp_double);
        qsort(krn_s, (size_t)rounds, sizeof(double), cmp_double);
        const double med_t = tot_s[rounds / 2];
        const double med_u = usr_s[rounds / 2];
        const double med_k = krn_s[rounds / 2];
        printf("%s\t%s\t%.3f\t%.3f\t%.3f\t%.2f\t%.3f\t%.3f\n",
               label, MODE_NAMES[m], med_t, med_u, med_k, (med_t * 1000.0) / (double)count,
               tot_s[0], tot_s[rounds - 1]);
        fflush(stdout);
    }

    close(dirfd);
    for (uint32_t i = 0; i < count; i += 1u)
    {
        free(paths[i]);
        free(names[i]);
    }
    free(paths);
    free(names);
    free(data);
    return 0;
}
