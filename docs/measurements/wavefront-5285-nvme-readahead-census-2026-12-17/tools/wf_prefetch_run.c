#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <linux/openat2.h>
#include <pthread.h>
#include <sched.h>
#include <spawn.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <sys/time.h>
#include <sys/uio.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

extern char** environ;

#ifndef RWF_NOWAIT
#define RWF_NOWAIT 0x00000008
#endif

static uint64_t now_ns(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * UINT64_C(1000000000) + (uint64_t)ts.tv_nsec;
}

static double tv_ms(struct timeval tv)
{
    return (double)tv.tv_sec * 1000.0 + (double)tv.tv_usec / 1000.0;
}

static int pin_current_thread(int cpu)
{
    int rc = 0;
    if (cpu >= 0)
    {
        cpu_set_t set;
        CPU_ZERO(&set);
        CPU_SET(cpu, &set);
        rc = sched_setaffinity(0, sizeof(set), &set);
    }
    return rc;
}

typedef struct DepList DepList;
struct DepList
{
    char* buf;
    char** paths;
    size_t count;
    size_t cap;
};

static uint64_t fnv1a_str(const char* s, size_t len)
{
    uint64_t h = UINT64_C(14695981039346656037);
    for (size_t i = 0; i < len; i += 1)
    {
        h ^= (uint8_t)s[i];
        h *= UINT64_C(1099511628211);
    }
    return h;
}

static int parse_depfile(const char* dep_path, DepList* out)
{
    int rc = 0;
    memset(out, 0, sizeof(*out));
    int fd = open(dep_path, O_RDONLY);
    if (fd < 0)
    {
        fprintf(stderr, "wf_prefetch_run: cannot open depfile %s: %s\n", dep_path, strerror(errno));
        rc = -1;
    }
    else
    {
        struct stat st;
        if (fstat(fd, &st) != 0 || st.st_size < 0)
        {
            close(fd);
            rc = -1;
        }
        else
        {
            const size_t sz = (size_t)st.st_size;
            char* raw = (char*)malloc(sz + 2u);
            char* decoded = (char*)malloc(sz + 2u);
            if (raw == NULL || decoded == NULL)
            {
                free(raw);
                free(decoded);
                close(fd);
                rc = -1;
            }
            else
            {
                size_t got = 0;
                while (got < sz)
                {
                    ssize_t r = read(fd, raw + got, sz - got);
                    if (r <= 0)
                    {
                        break;
                    }
                    got += (size_t)r;
                }
                close(fd);
                raw[got] = '\0';
                out->buf = decoded;

                // Open-addressed dedup table (size power of 2, 16384 slots handles up to 8192 unique deps)
                const size_t hcap = 16384u;
                const size_t hmask = hcap - 1u;
                const char** htab = (const char**)calloc(hcap, sizeof(char*));
                size_t* hlen = (size_t*)calloc(hcap, sizeof(size_t));

                if (htab == NULL || hlen == NULL)
                {
                    free(htab);
                    free(hlen);
                    free(raw);
                    rc = -1;
                }
                else
                {
                    // Parse Make .d rules: "target: dep1 dep2 \\\n dep3\n"
                    // Supports multiple rules (e.g., musl 1,336 concatenated .d files).
                    size_t i = 0;
                    size_t dpos = 0;
                    int in_deps = 0;

                    while (i < got)
                    {
                        // Skip leading spaces/tabs/newlines
                        while (i < got && (raw[i] == ' ' || raw[i] == '\t' || raw[i] == '\r'))
                        {
                            i += 1;
                        }
                        if (i >= got)
                        {
                            break;
                        }
                        if (raw[i] == '\n')
                        {
                            in_deps = 0;
                            i += 1;
                            continue;
                        }
                        if (raw[i] == '\\' && i + 1 < got && raw[i + 1] == '\n')
                        {
                            i += 2;
                            continue;
                        }
                        if (raw[i] == '\\' && i + 2 < got && raw[i + 1] == '\r' && raw[i + 2] == '\n')
                        {
                            i += 3;
                            continue;
                        }

                        if (!in_deps)
                        {
                            // Advance past target(s) to ':' (ignoring escaped chars)
                            while (i < got && raw[i] != ':' && raw[i] != '\n')
                            {
                                if (raw[i] == '\\' && i + 1 < got)
                                {
                                    i += 2;
                                }
                                else
                                {
                                    i += 1;
                                }
                            }
                            if (i < got && raw[i] == ':')
                            {
                                in_deps = 1;
                                i += 1;
                            }
                            else if (i < got && raw[i] == '\n')
                            {
                                i += 1;
                            }
                            continue;
                        }

                        // Parse one dependency token
                        const size_t tok_start = dpos;
                        while (i < got)
                        {
                            char c = raw[i];
                            if (c == ' ' || c == '\t' || c == '\r' || c == '\n')
                            {
                                break;
                            }
                            if (c == '\\' && i + 1 < got)
                            {
                                char nxt = raw[i + 1];
                                if (nxt == '\n')
                                {
                                    i += 2;
                                    break;
                                }
                                if (nxt == '\r' && i + 2 < got && raw[i + 2] == '\n')
                                {
                                    i += 3;
                                    break;
                                }
                                if (nxt == ' ' || nxt == '#' || nxt == '\\')
                                {
                                    decoded[dpos++] = nxt;
                                    i += 2;
                                    continue;
                                }
                            }
                            if (c == '$' && i + 1 < got && raw[i + 1] == '$')
                            {
                                decoded[dpos++] = '$';
                                i += 2;
                                continue;
                            }
                            decoded[dpos++] = c;
                            i += 1;
                        }
                        const size_t tok_len = dpos - tok_start;
                        decoded[dpos++] = '\0';
                        if (tok_len > 0)
                        {
                            const char* s = decoded + tok_start;
                            size_t slot = (size_t)(fnv1a_str(s, tok_len) & hmask);
                            int exists = 0;
                            while (htab[slot] != NULL)
                            {
                                if (hlen[slot] == tok_len && memcmp(htab[slot], s, tok_len) == 0)
                                {
                                    exists = 1;
                                    break;
                                }
                                slot = (slot + 1u) & hmask;
                            }
                            if (!exists)
                            {
                                htab[slot] = s;
                                hlen[slot] = tok_len;
                                if (out->count == out->cap)
                                {
                                    size_t ncap = out->cap == 0 ? 1024 : out->cap * 2;
                                    char** np = (char**)realloc(out->paths, ncap * sizeof(char*));
                                    if (np == NULL)
                                    {
                                        rc = -1;
                                        break;
                                    }
                                    out->paths = np;
                                    out->cap = ncap;
                                }
                                out->paths[out->count++] = (char*)s;
                            }
                        }
                    }
                    free(htab);
                    free(hlen);
                    free(raw);
                }
            }
        }
    }
    return rc;
}

static void free_deplist(DepList* d)
{
    free(d->paths);
    free(d->buf);
    memset(d, 0, sizeof(*d));
}

static void prefetch_one(const char* path, int use_fadvise, uint64_t* ok_files, uint64_t* err_files)
{
    int fd = openat(AT_FDCWD, path, O_RDONLY);
    if (fd < 0)
    {
        *err_files += 1;
    }
    else
    {
        struct stat st;
        if (fstat(fd, &st) != 0 || st.st_size < 0)
        {
            close(fd);
            *err_files += 1;
        }
        else
        {
            int r = 0;
            const off_t chunk = (off_t)(4u * 1024u * 1024u);
            for (off_t off = 0; off < st.st_size; off += chunk)
            {
                const off_t rem = st.st_size - off;
                const size_t len = (size_t)(rem < chunk ? rem : chunk);
                if (use_fadvise)
                {
                    if (posix_fadvise(fd, off, (off_t)len, POSIX_FADV_WILLNEED) != 0)
                    {
                        r = -1;
                        break;
                    }
                }
                else
                {
                    if (readahead(fd, off, len) != 0)
                    {
                        r = -1;
                        break;
                    }
                }
            }
            close(fd);
            if (r == 0)
            {
                *ok_files += 1;
            }
            else
            {
                *err_files += 1;
            }
        }
    }
}

typedef struct HelperShared HelperShared;
struct HelperShared
{
    const char* depfile;
    DepList deps;
    int use_fadvise;
    int parse_err;
    size_t next_idx;
    int stop;
    int ready;
    pthread_mutex_t mu;
    pthread_cond_t cv;
};

typedef struct HelperArg HelperArg;
struct HelperArg
{
    HelperShared* sh;
    int tid;
    int cpu;
    uint64_t ok_files;
    uint64_t err_files;
    uint64_t parse_ns;
    uint64_t work_ns;
};

static void* helper_thread_fn(void* arg)
{
    HelperArg* ha = (HelperArg*)arg;
    HelperShared* sh = ha->sh;
    if (ha->cpu >= 0)
    {
        (void)pin_current_thread(ha->cpu);
    }

    const uint64_t t_start = now_ns();
    if (ha->tid == 0)
    {
        // Thread 0 parses the .d depfile at t=0 concurrently with compiler launch!
        const uint64_t tp0 = now_ns();
        int perr = parse_depfile(sh->depfile, &sh->deps);
        const uint64_t tp1 = now_ns();
        ha->parse_ns = tp1 - tp0;
        pthread_mutex_lock(&sh->mu);
        sh->parse_err = perr;
        sh->ready = 1;
        pthread_cond_broadcast(&sh->cv);
        pthread_mutex_unlock(&sh->mu);
    }
    else
    {
        pthread_mutex_lock(&sh->mu);
        while (!sh->ready && !__atomic_load_n(&sh->stop, __ATOMIC_ACQUIRE))
        {
            pthread_cond_wait(&sh->cv, &sh->mu);
        }
        pthread_mutex_unlock(&sh->mu);
    }

    if (sh->parse_err == 0)
    {
        const size_t n = sh->deps.count;
        while (!__atomic_load_n(&sh->stop, __ATOMIC_ACQUIRE))
        {
            const size_t idx = __atomic_fetch_add(&sh->next_idx, 1u, __ATOMIC_RELAXED);
            if (idx >= n)
            {
                break;
            }
            prefetch_one(sh->deps.paths[idx], sh->use_fadvise, &ha->ok_files, &ha->err_files);
        }
    }

    ha->work_ns = now_ns() - t_start;
    return NULL;
}

static int run_warm_gate_probes(char* const* files, int nfiles, int* out_eagain_open, int* out_eagain_read, uint64_t* out_ns)
{
    int rc = 0;
    *out_eagain_open = 0;
    *out_eagain_read = 0;
    uint8_t buf[4096];
    const uint64_t t0 = now_ns();

    for (int i = 0; i < nfiles; i += 1)
    {
        struct open_how how;
        memset(&how, 0, sizeof(how));
        how.flags = O_RDONLY;
        how.resolve = RESOLVE_CACHED;
        long fd = syscall(SYS_openat2, AT_FDCWD, files[i], &how, sizeof(how));
        if (fd < 0)
        {
            if (errno == EAGAIN)
            {
                *out_eagain_open += 1;
            }
            else
            {
                rc = -1;
            }
        }
        else
        {
            struct iovec iov;
            iov.iov_base = buf;
            iov.iov_len = sizeof(buf);
            ssize_t r = preadv2((int)fd, &iov, 1, 0, RWF_NOWAIT);
            if (r < 0)
            {
                if (errno == EAGAIN)
                {
                    *out_eagain_read += 1;
                }
                else
                {
                    rc = -1;
                }
            }
            close((int)fd);
        }
    }
    *out_ns = now_ns() - t0;
    return rc;
}

int main(int argc, char** argv)
{
    int exit_code = 0;
    const char* mode = "stock";
    const char* depfile = NULL;
    const char* cwd = NULL;
    const char* helper_cpus_str = NULL;
    const char* gate_files_str = NULL;
    int threads = 1;
    int main_cpu = 2;
    int cmd_idx = -1;

    for (int i = 1; i < argc; i += 1)
    {
        if (strcmp(argv[i], "--") == 0)
        {
            cmd_idx = i + 1;
            break;
        }
        else if (strcmp(argv[i], "--mode") == 0 && i + 1 < argc)
        {
            mode = argv[++i];
        }
        else if (strcmp(argv[i], "--depfile") == 0 && i + 1 < argc)
        {
            depfile = argv[++i];
        }
        else if (strcmp(argv[i], "--cwd") == 0 && i + 1 < argc)
        {
            cwd = argv[++i];
        }
        else if (strcmp(argv[i], "--threads") == 0 && i + 1 < argc)
        {
            threads = atoi(argv[++i]);
        }
        else if (strcmp(argv[i], "--main-cpu") == 0 && i + 1 < argc)
        {
            main_cpu = atoi(argv[++i]);
        }
        else if (strcmp(argv[i], "--helper-cpus") == 0 && i + 1 < argc)
        {
            helper_cpus_str = argv[++i];
        }
        else if (strcmp(argv[i], "--gate-files") == 0 && i + 1 < argc)
        {
            gate_files_str = argv[++i];
        }
    }

    if (cmd_idx < 0 || cmd_idx >= argc)
    {
        fprintf(stderr, "usage: wf_prefetch_run [--mode ...] [--depfile F] [--cwd D] [--threads N] [--main-cpu C] [--helper-cpus C1,C2] [--gate-files F1,F2] -- cmd...\n");
        exit_code = 2;
    }
    else
    {
        if (cwd != NULL && chdir(cwd) != 0)
        {
            fprintf(stderr, "wf_prefetch_run: chdir(%s) failed: %s\n", cwd, strerror(errno));
            exit_code = 2;
        }
        else if (pin_current_thread(main_cpu) != 0)
        {
            fprintf(stderr, "wf_prefetch_run: pin main_cpu=%d failed: %s\n", main_cpu, strerror(errno));
            exit_code = 2;
        }
        else
        {
            int helper_cpus[16];
            int n_hcpus = 0;
            if (helper_cpus_str != NULL)
            {
                char* dup = strdup(helper_cpus_str);
                char* tok = strtok(dup, ",");
                while (tok != NULL && n_hcpus < 16)
                {
                    helper_cpus[n_hcpus++] = atoi(tok);
                    tok = strtok(NULL, ",");
                }
                free(dup);
            }

            char* gate_files[16];
            int n_gfiles = 0;
            char* gate_dup = NULL;
            if (gate_files_str != NULL)
            {
                gate_dup = strdup(gate_files_str);
                char* tok = strtok(gate_dup, ",");
                while (tok != NULL && n_gfiles < 16)
                {
                    gate_files[n_gfiles++] = tok;
                    tok = strtok(NULL, ",");
                }
            }

            char** child_argv = &argv[cmd_idx];
            const int is_serial_ra = strcmp(mode, "serial-ra") == 0;
            const int is_serial_fadv = strcmp(mode, "serial-fadv") == 0;
            const int is_thr_ra = strcmp(mode, "thr-ra") == 0;
            const int is_thr_fadv = strcmp(mode, "thr-fadv") == 0;
            const int is_gate = (strcmp(mode, "gate-1") == 0 || strcmp(mode, "gate-4") == 0);

            uint64_t parse_ns = 0;
            uint64_t prefetch_ns = 0;
            uint64_t gate_ns = 0;
            uint64_t ok_files = 0;
            uint64_t err_files = 0;
            int eagain_open = 0;
            int eagain_read = 0;

            const uint64_t t0_total = now_ns();

            // Serial prefetcher before spawn
            if (is_serial_ra || is_serial_fadv)
            {
                DepList deps;
                const uint64_t tp0 = now_ns();
                if (depfile == NULL || parse_depfile(depfile, &deps) != 0)
                {
                    exit_code = 2;
                }
                else
                {
                    const uint64_t tp1 = now_ns();
                    parse_ns = tp1 - tp0;
                    for (size_t i = 0; i < deps.count; i += 1)
                    {
                        prefetch_one(deps.paths[i], is_serial_fadv, &ok_files, &err_files);
                    }
                    prefetch_ns = now_ns() - tp0;
                    free_deplist(&deps);
                }
            }
            else if (is_gate)
            {
                if (n_gfiles == 0 || run_warm_gate_probes(gate_files, n_gfiles, &eagain_open, &eagain_read, &gate_ns) != 0)
                {
                    exit_code = 2;
                }
            }

            // Concurrent helper threads started at t=0
            HelperShared sh;
            memset(&sh, 0, sizeof(sh));
            pthread_t tids[16];
            HelperArg hargs[16];
            int spawned_helpers = 0;

            if (exit_code == 0 && (is_thr_ra || is_thr_fadv))
            {
                if (depfile == NULL || threads < 1 || threads > 16)
                {
                    exit_code = 2;
                }
                else
                {
                    sh.depfile = depfile;
                    sh.use_fadvise = is_thr_fadv;
                    pthread_mutex_init(&sh.mu, NULL);
                    pthread_cond_init(&sh.cv, NULL);
                    for (int t = 0; t < threads; t += 1)
                    {
                        memset(&hargs[t], 0, sizeof(hargs[t]));
                        hargs[t].sh = &sh;
                        hargs[t].tid = t;
                        hargs[t].cpu = n_hcpus > 0 ? helper_cpus[t % n_hcpus] : main_cpu;
                        if (pthread_create(&tids[t], NULL, helper_thread_fn, &hargs[t]) != 0)
                        {
                            exit_code = 2;
                            break;
                        }
                        spawned_helpers += 1;
                    }
                }
            }

            // Spawn buster-wf-cc immediately
            uint64_t compile_ns = 0;
            struct rusage child_ru;
            memset(&child_ru, 0, sizeof(child_ru));
            int child_rc = -1;

            if (exit_code == 0)
            {
                const uint64_t tc0 = now_ns();
                pid_t pid = -1;
                int sp_rc = posix_spawn(&pid, child_argv[0], NULL, NULL, child_argv, environ);
                if (sp_rc != 0)
                {
                    fprintf(stderr, "wf_prefetch_run: posix_spawn(%s) failed: %s\n", child_argv[0], strerror(sp_rc));
                    exit_code = 2;
                }
                else
                {
                    int status = 0;
                    while (wait4(pid, &status, 0, &child_ru) < 0)
                    {
                        if (errno != EINTR)
                        {
                            exit_code = 2;
                            break;
                        }
                    }
                    compile_ns = now_ns() - tc0;
                    if (WIFEXITED(status))
                    {
                        child_rc = WEXITSTATUS(status);
                    }
                    else
                    {
                        child_rc = 128 + WTERMSIG(status);
                    }
                    if (child_rc != 0)
                    {
                        exit_code = child_rc;
                    }
                }
            }

            // Signal and join helper threads
            if (spawned_helpers > 0)
            {
                __atomic_store_n(&sh.stop, 1, __ATOMIC_RELEASE);
                pthread_mutex_lock(&sh.mu);
                pthread_cond_broadcast(&sh.cv);
                pthread_mutex_unlock(&sh.mu);
                for (int t = 0; t < spawned_helpers; t += 1)
                {
                    pthread_join(tids[t], NULL);
                    ok_files += hargs[t].ok_files;
                    err_files += hargs[t].err_files;
                    if (hargs[t].parse_ns > parse_ns)
                    {
                        parse_ns = hargs[t].parse_ns;
                    }
                    if (hargs[t].work_ns > prefetch_ns)
                    {
                        prefetch_ns = hargs[t].work_ns;
                    }
                }
                free_deplist(&sh.deps);
                pthread_mutex_destroy(&sh.mu);
                pthread_cond_destroy(&sh.cv);
            }

            const uint64_t total_ns = now_ns() - t0_total;
            struct rusage self_ru;
            memset(&self_ru, 0, sizeof(self_ru));
            getrusage(RUSAGE_SELF, &self_ru);

            const double total_wall_ms = (double)total_ns * 1e-6;
            const double compile_wall_ms = (double)compile_ns * 1e-6;
            const double child_user_ms = tv_ms(child_ru.ru_utime);
            const double child_sys_ms = tv_ms(child_ru.ru_stime);
            const double self_user_ms = tv_ms(self_ru.ru_utime);
            const double self_sys_ms = tv_ms(self_ru.ru_stime);
            const double total_user_ms = child_user_ms + self_user_ms;
            const double total_sys_ms = child_sys_ms + self_sys_ms;
            const double child_iowait_ms = compile_wall_ms - (child_user_ms + child_sys_ms);
            const double total_iowait_ms = total_wall_ms - (total_user_ms + total_sys_ms);

            printf("RUN_RESULT mode=%s rc=%d wall_ms=%.4f compile_ms=%.4f prefetch_ms=%.4f parse_ms=%.4f gate_us=%.2f "
                   "user_ms=%.4f sys_ms=%.4f iowait_ms=%.4f child_user_ms=%.4f child_sys_ms=%.4f child_iowait_ms=%.4f "
                   "majflt=%ld minflt=%ld inblock=%ld nvcsw=%ld nivcsw=%ld ok_files=%llu err_files=%llu eagain_open=%d eagain_read=%d\n",
                   mode, child_rc, total_wall_ms, compile_wall_ms, (double)prefetch_ns * 1e-6, (double)parse_ns * 1e-6,
                   (double)gate_ns * 1e-3, total_user_ms, total_sys_ms, total_iowait_ms,
                   child_user_ms, child_sys_ms, child_iowait_ms,
                   child_ru.ru_majflt, child_ru.ru_minflt, child_ru.ru_inblock,
                   child_ru.ru_nvcsw, child_ru.ru_nivcsw,
                   (unsigned long long)ok_files, (unsigned long long)err_files,
                   eagain_open, eagain_read);

            free(gate_dup);
        }
    }
    return exit_code;
}
