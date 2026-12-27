// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Balanced multi-arm 9700X screening harness for #5349 (strict 0C + real native batches).
// Features: CPU-2 + lock enforcement, 2 private /dev/shm executable copies per arm,
// preflight + postflight FNV/SHA-style full-byte object parity verification, balanced
// cyclic + mirror ordering with warmup and after-itself (rep==1) pairs, wait4 ru_minflt/ru_maxrss.
#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <sched.h>
#include <spawn.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>
#include <dirent.h>

extern char** environ;

static void die(const char* msg)
{
    fprintf(stderr, "screen5349: FATAL: %s (errno=%d: %s)\n", msg, errno, strerror(errno));
    exit(1);
}

static uint64_t now_ns(void)
{
    struct timespec ts;
    if (clock_gettime(CLOCK_MONOTONIC_RAW, &ts) != 0) die("clock_gettime");
    return (uint64_t)ts.tv_sec * 1000000000ull + (uint64_t)ts.tv_nsec;
}

static void copy_exe(const char* src, const char* dst)
{
    int in = open(src, O_RDONLY);
    if (in < 0) die("open src exe");
    int out = open(dst, O_WRONLY | O_CREAT | O_TRUNC, 0755);
    if (out < 0) die("open dst exe");
    char buf[65536];
    for (;;)
    {
        ssize_t n = read(in, buf, sizeof(buf));
        if (n < 0) { if (errno == EINTR) continue; die("read exe"); }
        if (n == 0) break;
        ssize_t off = 0;
        while (off < n)
        {
            ssize_t w = write(out, buf + off, (size_t)(n - off));
            if (w < 0) { if (errno == EINTR) continue; die("write exe"); }
            off += w;
        }
    }
    close(in);
    close(out);
}

static void rm_rf_dir(const char* dir)
{
    DIR* d = opendir(dir);
    if (!d) return;
    struct dirent* ent;
    char path[4096];
    while ((ent = readdir(d)) != NULL)
    {
        if (strcmp(ent->d_name, ".") == 0 || strcmp(ent->d_name, "..") == 0) continue;
        snprintf(path, sizeof(path), "%s/%s", dir, ent->d_name);
        unlink(path);
    }
    closedir(d);
    rmdir(dir);
}

static int cmp_strptr(const void* a, const void* b)
{
    return strcmp(*(const char* const*)a, *(const char* const*)b);
}

// 128-bit FNV-1a + length + filename hash over all sorted files in a directory for exact byte parity.
static void hash_dir(const char* dir, uint64_t out_h[2], uint64_t* out_bytes, uint32_t* out_files)
{
    DIR* d = opendir(dir);
    if (!d) die("opendir hash_dir");
    char* names[2048];
    uint32_t n = 0;
    struct dirent* ent;
    while ((ent = readdir(d)) != NULL)
    {
        if (strcmp(ent->d_name, ".") == 0 || strcmp(ent->d_name, "..") == 0) continue;
        if (n >= 2048) die("too many files in hash_dir");
        names[n++] = strdup(ent->d_name);
    }
    closedir(d);
    qsort(names, n, sizeof(char*), cmp_strptr);
    uint64_t h1 = 0xcbf29ce484222325ull;
    uint64_t h2 = 0x84222325cbf29ce4ull;
    uint64_t tot = 0;
    uint8_t buf[65536];
    char path[4096];
    for (uint32_t i = 0; i < n; i++)
    {
        for (const char* p = names[i]; *p; p++)
        {
            h1 ^= (uint8_t)*p; h1 *= 0x100000001b3ull;
            h2 ^= (uint8_t)*p; h2 *= 0x9e3779b97f4a7c15ull;
        }
        h1 ^= 0xffu; h1 *= 0x100000001b3ull;
        snprintf(path, sizeof(path), "%s/%s", dir, names[i]);
        int fd = open(path, O_RDONLY);
        if (fd < 0) die("open obj for hash");
        for (;;)
        {
            ssize_t r = read(fd, buf, sizeof(buf));
            if (r < 0) { if (errno == EINTR) continue; die("read obj"); }
            if (r == 0) break;
            tot += (uint64_t)r;
            for (ssize_t k = 0; k < r; k++)
            {
                h1 ^= buf[k]; h1 *= 0x100000001b3ull;
                h2 = (h2 ^ buf[k]) * 0x9e3779b97f4a7c15ull ^ (h2 >> 31);
            }
        }
        close(fd);
        free(names[i]);
    }
    out_h[0] = h1;
    out_h[1] = h2;
    *out_bytes = tot;
    *out_files = n;
}

typedef struct
{
    uint64_t wall_ns;
    uint64_t minflt;
    int64_t maxrss;
    uint32_t procs;
} Sample;

static void spawn_one(const char* exe, char* const argv[], const char* cwd, Sample* acc)
{
    if (cwd && chdir(cwd) != 0) die("chdir");
    pid_t pid = 0;
    int rc = posix_spawn(&pid, exe, NULL, NULL, argv, environ);
    if (rc != 0) { errno = rc; die("posix_spawn"); }
    int st = 0;
    struct rusage ru;
    while (wait4(pid, &st, 0, &ru) < 0)
    {
        if (errno != EINTR) die("wait4");
    }
    if (!WIFEXITED(st) || WEXITSTATUS(st) != 0)
    {
        fprintf(stderr, "screen5349: child failed status=%d exe=%s\n", st, exe);
        exit(1);
    }
    acc->minflt += (uint64_t)ru.ru_minflt;
    if (ru.ru_maxrss > acc->maxrss) acc->maxrss = ru.ru_maxrss;
    acc->procs += 1u;
}

typedef struct
{
    const char* name;
    bool batch_mode;
    bool fresh_dir;
    uint32_t inner_reps;
    char** flags;
    uint32_t nflags;
    char** files;
    uint32_t nfiles;
} Workload;

static char** list_c_files(const char* dir, const char* skip_name, uint32_t* out_n)
{
    DIR* d = opendir(dir);
    if (!d) die("opendir corpus");
    char** list = malloc(2048 * sizeof(char*));
    uint32_t n = 0;
    struct dirent* ent;
    char path[4096];
    while ((ent = readdir(d)) != NULL)
    {
        size_t l = strlen(ent->d_name);
        if (l < 3 || strcmp(ent->d_name + l - 2, ".c") != 0) continue;
        if (skip_name && strcmp(ent->d_name, skip_name) == 0) continue;
        snprintf(path, sizeof(path), "%s/%s", dir, ent->d_name);
        list[n++] = strdup(path);
    }
    closedir(d);
    qsort(list, n, sizeof(char*), cmp_strptr);
    *out_n = n;
    return list;
}

static char** load_file_list(const char* list_path, uint32_t* out_n)
{
    FILE* f = fopen(list_path, "r");
    if (!f) die("open musl_files.txt");
    char** list = malloc(4096 * sizeof(char*));
    uint32_t n = 0;
    char line[4096];
    while (fgets(line, sizeof(line), f))
    {
        size_t l = strlen(line);
        while (l > 0 && (line[l - 1] == '\n' || line[l - 1] == '\r')) line[--l] = 0;
        if (l == 0) continue;
        list[n++] = strdup(line);
    }
    fclose(f);
    *out_n = n;
    return list;
}

static Sample run_workload(const Workload* w, const char* exe, const char* out_dir, const char* orig_cwd)
{
    Sample s = { 0 };
    if (w->fresh_dir)
    {
        rm_rf_dir(out_dir);
        if (mkdir(out_dir, 0755) != 0) die("mkdir out_dir");
    }
    if (w->batch_mode)
    {
        char** av = malloc((w->nflags + w->nfiles + 3u) * sizeof(char*));
        uint32_t k = 0;
        av[k++] = (char*)exe;
        for (uint32_t i = 0; i < w->nflags; i++) av[k++] = w->flags[i];
        av[k++] = "-c";
        for (uint32_t i = 0; i < w->nfiles; i++) av[k++] = w->files[i];
        av[k] = NULL;
        for (uint32_t r = 0; r < w->inner_reps; r++)
        {
            if (r > 0 && w->fresh_dir)
            {
                rm_rf_dir(out_dir);
                if (mkdir(out_dir, 0755) != 0) die("mkdir out_dir inner");
            }
            uint64_t t0 = now_ns();
            spawn_one(exe, av, out_dir, &s);
            s.wall_ns += now_ns() - t0;
        }
        free(av);
    }
    else
    {
        uint64_t t0 = now_ns();
        char** av = malloc((w->nflags + 6u) * sizeof(char*));
        char opath[4096];
        for (uint32_t r = 0; r < w->inner_reps; r++)
        {
            for (uint32_t fi = 0; fi < w->nfiles; fi++)
            {
                uint32_t k = 0;
                av[k++] = (char*)exe;
                for (uint32_t i = 0; i < w->nflags; i++) av[k++] = w->flags[i];
                av[k++] = "-c";
                av[k++] = w->files[fi];
                av[k++] = "-o";
                snprintf(opath, sizeof(opath), "%s/u_%04u.o", out_dir, fi);
                av[k++] = opath;
                av[k] = NULL;
                spawn_one(exe, av, orig_cwd, &s);
            }
        }
        free(av);
        s.wall_ns = now_ns() - t0;
    }
    if (chdir(orig_cwd) != 0) die("restore cwd");
    return s;
}

static int cmp_u64(const void* a, const void* b)
{
    uint64_t x = *(const uint64_t*)a, y = *(const uint64_t*)b;
    return (x > y) - (x < y);
}

static uint64_t median_u64(uint64_t* a, uint32_t n)
{
    qsort(a, n, sizeof(uint64_t), cmp_u64);
    return (n & 1u) ? a[n / 2u] : (a[n / 2u - 1u] + a[n / 2u]) / 2u;
}

static Workload make_workload(const char* name, const char* base_dir)
{
    Workload w = { 0 };
    w.name = name;
    char p1[4096], p2[4096];
    static char* f_lua[4] = { "-w", "-std=gnu99", "-DLUA_COMPAT_5_3", "-DLUA_USE_LINUX" };
    static char* f_warn[1] = { "-w" };
    static char* f_musl[12];
    static bool musl_init = false;
    if (!musl_init)
    {
        f_musl[0] = "-w"; f_musl[1] = "-std=c99"; f_musl[2] = "-nostdinc"; f_musl[3] = "-ffreestanding"; f_musl[4] = "-D_XOPEN_SOURCE=700";
        const char* inc[7] = {
            "corpus/libc/musl/arch/x86_64", "corpus/libc/musl/arch/generic",
            "corpus/musl-generated/obj/src/internal", "corpus/libc/musl/src/include",
            "corpus/libc/musl/src/internal", "corpus/musl-generated/obj/include",
            "corpus/libc/musl/include"
        };
        for (int i = 0; i < 7; i++)
        {
            snprintf(p1, sizeof(p1), "-I%s/wf-inputs/%s", base_dir, inc[i]);
            f_musl[5 + i] = strdup(p1);
        }
        musl_init = true;
    }

    if (strcmp(name, "intx") == 0)
    {
        w.inner_reps = 32;
        w.files = malloc(sizeof(char*)); w.nfiles = 1;
        snprintf(p1, sizeof(p1), "%s/inputs/intx.c", base_dir);
        w.files[0] = strdup(p1);
    }
    else if (strcmp(name, "hello") == 0)
    {
        w.inner_reps = 16;
        w.files = malloc(sizeof(char*)); w.nfiles = 1;
        snprintf(p1, sizeof(p1), "%s/inputs/hello.c", base_dir);
        w.files[0] = strdup(p1);
    }
    else if (strcmp(name, "lvm") == 0)
    {
        w.inner_reps = 4;
        w.flags = f_lua; w.nflags = 4;
        w.files = malloc(sizeof(char*)); w.nfiles = 1;
        snprintf(p1, sizeof(p1), "%s/wf-inputs/lua/src/lvm.c", base_dir);
        w.files[0] = strdup(p1);
    }
    else if (strcmp(name, "dense_msat") == 0)
    {
        w.inner_reps = 2;
        w.flags = malloc(sizeof(char*)); w.nflags = 1;
        snprintf(p2, sizeof(p2), "-I%s/inputs", base_dir);
        w.flags[0] = strdup(p2);
        w.files = malloc(sizeof(char*)); w.nfiles = 1;
        snprintf(p1, sizeof(p1), "%s/inputs/dense_msat.c", base_dir);
        w.files[0] = strdup(p1);
    }
    else if (strcmp(name, "dense_hdr") == 0)
    {
        w.inner_reps = 8;
        w.flags = malloc(sizeof(char*)); w.nflags = 1;
        snprintf(p2, sizeof(p2), "-I%s/inputs", base_dir);
        w.flags[0] = strdup(p2);
        w.files = malloc(sizeof(char*)); w.nfiles = 1;
        snprintf(p1, sizeof(p1), "%s/inputs/dense_hdr.c", base_dir);
        w.files[0] = strdup(p1);
    }
    else if (strcmp(name, "lua_fresh") == 0)
    {
        w.inner_reps = 1;
        w.flags = f_lua; w.nflags = 4;
        snprintf(p1, sizeof(p1), "%s/wf-inputs/lua/src", base_dir);
        w.files = list_c_files(p1, "luac.c", &w.nfiles);
    }
    else if (strcmp(name, "ctest_fresh") == 0)
    {
        w.inner_reps = 1;
        w.flags = f_warn; w.nflags = 1;
        snprintf(p1, sizeof(p1), "%s/wf-inputs/c-testsuite/tests/single-exec", base_dir);
        w.files = list_c_files(p1, NULL, &w.nfiles);
    }
    else if (strcmp(name, "musl_fresh") == 0)
    {
        w.inner_reps = 1;
        w.flags = f_musl; w.nflags = 12;
        snprintf(p1, sizeof(p1), "%s/inputs/musl_files.txt", base_dir);
        w.files = load_file_list(p1, &w.nfiles);
    }
    else if (strcmp(name, "lua_batch") == 0 || strcmp(name, "lua_batch_fresh") == 0)
    {
        w.batch_mode = true;
        w.fresh_dir = (strcmp(name, "lua_batch_fresh") == 0);
        w.inner_reps = 2;
        w.flags = f_lua; w.nflags = 4;
        snprintf(p1, sizeof(p1), "%s/wf-inputs/lua/src", base_dir);
        w.files = list_c_files(p1, "luac.c", &w.nfiles);
    }
    else if (strcmp(name, "ctest_batch") == 0 || strcmp(name, "ctest_batch_fresh") == 0)
    {
        w.batch_mode = true;
        w.fresh_dir = (strcmp(name, "ctest_batch_fresh") == 0);
        w.inner_reps = 3;
        w.flags = f_warn; w.nflags = 1;
        snprintf(p1, sizeof(p1), "%s/wf-inputs/c-testsuite/tests/single-exec", base_dir);
        w.files = list_c_files(p1, NULL, &w.nfiles);
    }
    else if (strcmp(name, "musl_batch") == 0 || strcmp(name, "musl_batch_fresh") == 0)
    {
        w.batch_mode = true;
        w.fresh_dir = (strcmp(name, "musl_batch_fresh") == 0);
        w.inner_reps = 1;
        w.flags = f_musl; w.nflags = 12;
        snprintf(p1, sizeof(p1), "%s/inputs/musl_files.txt", base_dir);
        w.files = load_file_list(p1, &w.nfiles);
    }
    else
    {
        fprintf(stderr, "unknown case: %s\n", name);
        exit(1);
    }
    return w;
}

int main(int argc, char** argv)
{
    if (argc < 7)
    {
        fprintf(stderr, "usage: screen5349 BASE_DIR SHM_DIR CASES_CSV ROUNDS ARM0 ARM1 [ARM2..ARM7]\n");
        return 1;
    }
    cpu_set_t mask;
    if (sched_getaffinity(0, sizeof(mask), &mask) != 0 || CPU_COUNT(&mask) != 1 || !CPU_ISSET(2, &mask))
    {
        die("must be pinned solely to CPU 2 (taskset -c 2)");
    }
    const char* held = getenv("BUSTER_9700X_HELD");
    if (!held || strcmp(held, "1") != 0) die("must run under exclusive.sh (BUSTER_9700X_HELD=1)");

    const char* base_dir = argv[1];
    const char* shm_dir = argv[2];
    char* cases_csv = strdup(argv[3]);
    int rounds = atoi(argv[4]);
    int narms = argc - 5;
    if (narms < 2 || narms > 8) die("2..8 arms required");
    if (rounds < narms || (rounds % narms) != 0) die("rounds must be a positive multiple of narms");

    char orig_cwd[4096];
    if (!getcwd(orig_cwd, sizeof(orig_cwd))) die("getcwd");

    char* arms[8];
    const char* arm_names[8];
    char copies[16][4096];
    mkdir(shm_dir, 0755);
    for (int a = 0; a < narms; a++)
    {
        arms[a] = realpath(argv[5 + a], NULL);
        if (!arms[a] || access(arms[a], X_OK) != 0) die("arm executable missing");
        const char* sl = strrchr(arms[a], '/');
        arm_names[a] = sl ? sl + 1 : arms[a];
        for (int c = 0; c < 2; c++)
        {
            snprintf(copies[a * 2 + c], sizeof(copies[0]), "%s/bin_%d_%d_%s", shm_dir, a, c, arm_names[a]);
            copy_exe(arms[a], copies[a * 2 + c]);
        }
    }

    char out_dir[4096];
    snprintf(out_dir, sizeof(out_dir), "%s/out", shm_dir);

    for (char* tok = strtok(cases_csv, ","); tok != NULL; tok = strtok(NULL, ","))
    {
        Workload w = make_workload(tok, base_dir);
        // Preflight exact byte parity check on fresh directory for every arm!
        uint64_t exp_h[2] = { 0, 0 }, exp_b = 0;
        uint32_t exp_f = 0;
        for (int a = 0; a < narms; a++)
        {
            rm_rf_dir(out_dir);
            if (mkdir(out_dir, 0755) != 0) die("mkdir preflight");
            Workload pre = w;
            pre.inner_reps = 1;
            pre.fresh_dir = false;
            (void)run_workload(&pre, copies[a * 2], out_dir, orig_cwd);
            uint64_t h[2], b = 0;
            uint32_t nf = 0;
            hash_dir(out_dir, h, &b, &nf);
            if (a == 0) { exp_h[0] = h[0]; exp_h[1] = h[1]; exp_b = b; exp_f = nf; }
            else if (h[0] != exp_h[0] || h[1] != exp_h[1] || b != exp_b || nf != exp_f)
            {
                fprintf(stderr, "PARITY FAIL case=%s arm=%s (files %u vs %u, bytes %lu vs %lu)\n",
                        w.name, arm_names[a], nf, exp_f, (unsigned long)b, (unsigned long)exp_b);
                exit(1);
            }
        }
        printf("parity\t%s\tok\t%u\t%lu\t%016lx%016lx\n", w.name, exp_f, (unsigned long)exp_b,
               (unsigned long)exp_h[0], (unsigned long)exp_h[1]);

        uint64_t walls_r1[8][64], walls_c[8][2][64], flts_r1[8][64];
        int64_t rss_max[8] = { 0 };
        uint32_t cnt_r1[8] = { 0 }, cnt_c[8][2] = { { 0 } };

        // r = -1 excluded warmup; then balanced cyclic + mirror across both copies!
        for (int r = -1; r < rounds; r++)
        {
            for (int k = 0; k < narms * 2; k++)
            {
                int pos = (k < narms) ? k : (2 * narms - 1 - k);
                int arm = ((r >= 0 ? r : 0) + pos) % narms;
                int copy = (k < narms) ? 0 : 1;
                for (int rep = 0; rep < 2; rep++)
                {
                    Sample s = run_workload(&w, copies[arm * 2 + copy], out_dir, orig_cwd);
                    if (r >= 0)
                    {
                        printf("run\t%s\t%s\t%d\t%d\t%d\t%d\t%u\t%lu\t%lu\t%ld\n",
                               w.name, arm_names[arm], r, k, copy, rep, s.procs,
                               (unsigned long)s.wall_ns, (unsigned long)s.minflt, (long)s.maxrss);
                        if (rep == 1)
                        {
                            walls_r1[arm][cnt_r1[arm]] = s.wall_ns;
                            flts_r1[arm][cnt_r1[arm]] = s.minflt;
                            cnt_r1[arm]++;
                            walls_c[arm][copy][cnt_c[arm][copy]++] = s.wall_ns;
                        }
                        if (s.maxrss > rss_max[arm]) rss_max[arm] = s.maxrss;
                    }
                }
            }
            fflush(stdout);
        }

        // Postflight parity check on last arm
        {
            rm_rf_dir(out_dir);
            if (mkdir(out_dir, 0755) != 0) die("mkdir postflight");
            Workload post = w; post.inner_reps = 1; post.fresh_dir = false;
            (void)run_workload(&post, copies[(narms - 1) * 2 + 1], out_dir, orig_cwd);
            uint64_t h[2], b = 0; uint32_t nf = 0;
            hash_dir(out_dir, h, &b, &nf);
            if (h[0] != exp_h[0] || h[1] != exp_h[1] || b != exp_b || nf != exp_f)
                die("postflight parity mismatch");
        }

        uint64_t base_med = median_u64(walls_r1[0], cnt_r1[0]);
        uint64_t base_flt = median_u64(flts_r1[0], cnt_r1[0]);
        for (int a = 0; a < narms; a++)
        {
            uint64_t med = median_u64(walls_r1[a], cnt_r1[a]);
            uint64_t flt = median_u64(flts_r1[a], cnt_r1[a]);
            uint64_t c0 = median_u64(walls_c[a][0], cnt_c[a][0]);
            uint64_t c1 = median_u64(walls_c[a][1], cnt_c[a][1]);
            double pct = 100.0 * ((double)med - (double)base_med) / (double)base_med;
            double sp = 100.0 * ((double)c1 - (double)c0) / (double)c0;
            printf("summary\t%s\t%s\t%.3fms\t%+.2f%%\tsp=%+.2f%%\tflt=%lu(%+ld)\trss=%ldK\n",
                   w.name, arm_names[a], (double)med / 1e6, pct, sp,
                   (unsigned long)flt, (long)flt - (long)base_flt, (long)rss_max[a]);
        }
        fflush(stdout);
    }

    rm_rf_dir(out_dir);
    for (int a = 0; a < narms * 2; a++) unlink(copies[a]);
    rmdir(shm_dir);
    return 0;
}
