// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Fresh-process spawner + perf stat -j validator (100.00% running share) for #5258 Part B.
#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

static uint64_t now_ns(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000000000ULL + (uint64_t)ts.tv_nsec;
}

static int cmp_dbl(const void* a, const void* b)
{
    const double da = *(const double*)a;
    const double db = *(const double*)b;
    return (da < db) ? -1 : (da > db ? 1 : 0);
}

static double median_dbl(double* arr, int n)
{
    double res = 0.0;
    if (n > 0)
    {
        qsort(arr, (size_t)n, sizeof(double), cmp_dbl);
        res = (n & 1) ? arr[n / 2] : 0.5 * (arr[n / 2 - 1] + arr[n / 2]);
    }
    return res;
}

static bool extract_double(const char* s, const char* key, double* out)
{
    bool ok = false;
    const char* p = strstr(s, key);
    if (p != NULL)
    {
        *out = strtod(p + strlen(key), NULL);
        ok = true;
    }
    return ok;
}

typedef struct RunSample
{
    double outer_ms;
    double io_ms;
    double proc_ms;
    double tsc_io;
    double tsc_spawn;
    double tsc_work;
    double tsc_join;
    uint64_t files_ok;
    uint64_t bytes;
    uint64_t reads;
    uint64_t mmaps;
} RunSample;

static bool run_child_capture(char* const* argv, char* out_buf, size_t out_cap, double* outer_ms)
{
    bool ok = false;
    int pipefd[2];
    if (pipe(pipefd) == 0)
    {
        const uint64_t t0 = now_ns();
        pid_t pid = fork();
        if (pid == 0)
        {
            close(pipefd[0]);
            dup2(pipefd[1], STDOUT_FILENO);
            close(pipefd[1]);
            execvp(argv[0], argv);
            _exit(127);
        }
        else if (pid > 0)
        {
            close(pipefd[1]);
            size_t got = 0u;
            while (got + 1u < out_cap)
            {
                ssize_t r = read(pipefd[0], out_buf + got, out_cap - 1u - got);
                if (r <= 0) break;
                got += (size_t)r;
            }
            out_buf[got] = '\0';
            close(pipefd[0]);
            int st = 0;
            waitpid(pid, &st, 0);
            const uint64_t t1 = now_ns();
            *outer_ms = (double)(t1 - t0) / 1e6;
            ok = (WIFEXITED(st) && WEXITSTATUS(st) == 0);
        }
    }
    return ok;
}

typedef struct PerfSample
{
    double cyc_u;
    double cyc_k;
    double ins_u;
    double min_flt;
    double maj_flt;
    double min_running_pct;
    int    events_parsed;
} PerfSample;

static bool run_perf_once(char* const* child_argv, int child_argc, PerfSample* ps)
{
    bool ok = false;
    char* pav[64];
    int pi = 0;
    pav[pi++] = "perf";
    pav[pi++] = "stat";
    pav[pi++] = "-j";
    pav[pi++] = "-e";
    pav[pi++] = "cycles:u,cycles:k,instructions:u,minor-faults,major-faults";
    pav[pi++] = "--";
    for (int i = 0; i < child_argc && pi < 63; i++) pav[pi++] = child_argv[i];
    pav[pi] = NULL;

    int pipefd[2];
    if (pipe(pipefd) == 0)
    {
        pid_t pid = fork();
        if (pid == 0)
        {
            close(pipefd[0]);
            int devnull = open("/dev/null", O_WRONLY);
            if (devnull >= 0) { dup2(devnull, STDOUT_FILENO); close(devnull); }
            dup2(pipefd[1], STDERR_FILENO);
            close(pipefd[1]);
            execvp(pav[0], pav);
            _exit(127);
        }
        else if (pid > 0)
        {
            close(pipefd[1]);
            char buf[32768];
            size_t got = 0u;
            while (got + 1u < sizeof(buf))
            {
                ssize_t r = read(pipefd[0], buf + got, sizeof(buf) - 1u - got);
                if (r <= 0) break;
                got += (size_t)r;
            }
            buf[got] = '\0';
            close(pipefd[0]);
            int st = 0;
            waitpid(pid, &st, 0);
            if (WIFEXITED(st) && WEXITSTATUS(st) == 0)
            {
                memset(ps, 0, sizeof(*ps));
                ps->min_running_pct = 100.0;
                char* line = buf;
                while (line && *line)
                {
                    char* nl = strchr(line, '\n');
                    if (nl) *nl = '\0';
                    const char* evp = strstr(line, "\"event\" : \"");
                    const char* valp = strstr(line, "\"counter-value\" : \"");
                    const char* runp = strstr(line, "\"pcnt-running\" : ");
                    if (evp && valp)
                    {
                        evp += 11;
                        valp += 19;
                        const double v = strtod(valp, NULL);
                        if (runp)
                        {
                            const double rp = strtod(runp + 17, NULL);
                            if (rp < ps->min_running_pct) ps->min_running_pct = rp;
                        }
                        if (strncmp(evp, "cycles:u", 8) == 0) { ps->cyc_u = v; ps->events_parsed++; }
                        else if (strncmp(evp, "cycles:k", 8) == 0) { ps->cyc_k = v; ps->events_parsed++; }
                        else if (strncmp(evp, "instructions:u", 14) == 0) { ps->ins_u = v; ps->events_parsed++; }
                        else if (strncmp(evp, "minor-faults", 12) == 0) { ps->min_flt = v; ps->events_parsed++; }
                        else if (strncmp(evp, "major-faults", 12) == 0) { ps->maj_flt = v; ps->events_parsed++; }
                    }
                    line = nl ? (nl + 1) : NULL;
                }
                ok = (ps->events_parsed >= 4);
            }
        }
    }
    return ok;
}

int main(int argc, char** argv)
{
    int ret = 0;
    if (argc < 5)
    {
        fprintf(stderr, "usage: %s LABEL REPS PERF_REPS -- CMD [ARGS...]\n", argv[0]);
        ret = 2;
    }
    else
    {
        const char* label = argv[1];
        const int reps = atoi(argv[2]);
        const int preps = atoi(argv[3]);
        int cmd_start = 4;
        if (strcmp(argv[4], "--") == 0) cmd_start = 5;
        char** cmd = argv + cmd_start;
        int cmd_argc = argc - cmd_start;

        // 1 warmup
        char line[2048];
        double dummy_ms = 0.0;
        if (!run_child_capture(cmd, line, sizeof(line), &dummy_ms))
        {
            fprintf(stderr, "warmup failed for %s\n", label);
            ret = 1;
        }
        else
        {
            double out_arr[128], io_arr[128], proc_arr[128], tio_arr[128], tsp_arr[128], twk_arr[128], tjn_arr[128];
            int n = (reps > 128) ? 128 : reps;
            uint64_t files_ok = 0u, bytes = 0u, reads = 0u, mmaps = 0u;
            for (int i = 0; i < n; i++)
            {
                if (!run_child_capture(cmd, line, sizeof(line), &out_arr[i]))
                {
                    fprintf(stderr, "rep %d failed for %s\n", i, label);
                    ret = 1;
                    break;
                }
                extract_double(line, "io_ms=", &io_arr[i]);
                extract_double(line, "proc_ms=", &proc_arr[i]);
                extract_double(line, "tsc_io=", &tio_arr[i]);
                extract_double(line, "tsc_spawn=", &tsp_arr[i]);
                extract_double(line, "tsc_work=", &twk_arr[i]);
                extract_double(line, "tsc_join=", &tjn_arr[i]);
                if (i == 0)
                {
                    const char* p;
                    if ((p = strstr(line, "files=")) != NULL) files_ok = strtoull(p + 6, NULL, 10);
                    if ((p = strstr(line, "bytes=")) != NULL) bytes = strtoull(p + 6, NULL, 10);
                    if ((p = strstr(line, " reads=")) != NULL) reads = strtoull(p + 7, NULL, 10);
                    if ((p = strstr(line, "mmaps=")) != NULL) mmaps = strtoull(p + 6, NULL, 10);
                }
            }
            if (ret == 0)
            {
                double cu[32], ck[32], iu[32], mf[32], jf[32];
                double min_run = 100.0;
                int pn = (preps > 32) ? 32 : preps;
                for (int i = 0; i < pn; i++)
                {
                    PerfSample ps;
                    if (!run_perf_once(cmd, cmd_argc, &ps))
                    {
                        fprintf(stderr, "perf rep %d failed for %s\n", i, label);
                        ret = 1;
                        break;
                    }
                    cu[i] = ps.cyc_u / 1e6;
                    ck[i] = ps.cyc_k / 1e6;
                    iu[i] = ps.ins_u / 1e6;
                    mf[i] = ps.min_flt;
                    jf[i] = ps.maj_flt;
                    if (ps.min_running_pct < min_run) min_run = ps.min_running_pct;
                }
                if (ret == 0)
                {
                    double out_sorted[128];
                    memcpy(out_sorted, out_arr, (size_t)n * sizeof(double));
                    const double out_med = median_dbl(out_sorted, n);
                    const double out_min = out_sorted[0];
                    const double out_max = out_sorted[n - 1];
                    const double io_med = median_dbl(io_arr, n);
                    const double proc_med = median_dbl(proc_arr, n);
                    const double tio_med = median_dbl(tio_arr, n);
                    const double tsp_med = median_dbl(tsp_arr, n);
                    const double twk_med = median_dbl(twk_arr, n);
                    const double tjn_med = median_dbl(tjn_arr, n);
                    const double cu_med = median_dbl(cu, pn);
                    const double ck_med = median_dbl(ck, pn);
                    const double iu_med = median_dbl(iu, pn);
                    const double mf_med = median_dbl(mf, pn);
                    const double jf_med = median_dbl(jf, pn);
                    printf("%s\t%llu\t%llu\t%llu\t%llu\t%.4f\t%.4f\t%.4f\t%.4f\t%.4f\t%.4f\t%.4f\t%.4f\t%.4f\t%.3f\t%.3f\t%.3f\t%.0f\t%.0f\t%.2f\n",
                           label, (unsigned long long)files_ok, (unsigned long long)bytes,
                           (unsigned long long)reads, (unsigned long long)mmaps,
                           out_med, out_min, out_max, proc_med, io_med,
                           tio_med, tsp_med, twk_med, tjn_med,
                           cu_med, ck_med, iu_med, mf_med, jf_med, min_run);
                }
            }
        }
    }
    return ret;
}
