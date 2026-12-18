// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Microbenchmark probe for #5255 eager JIT boundaries:
//   --dlsym <sym_file> [--dlopen lib.so ...] --text-bytes N --reps R
//   --memfd <exe_path> --reps R [-- args...]
#define _GNU_SOURCE
#include <dlfcn.h>
#include <errno.h>
#include <fcntl.h>
#include <inttypes.h>
#include <sched.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

static double now_ms(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec * 1e3 + (double)ts.tv_nsec * 1e-6;
}

static int cmp_double(const void* a, const void* b)
{
    const double da = *(const double*)a;
    const double db = *(const double*)b;
    return (da > db) - (da < db);
}

static int run_dlsym_probe(const char* sym_file, char** dlopen_libs, uint32_t nlibs, size_t text_bytes, uint32_t reps)
{
    int rc = 1;
    FILE* const fp = fopen(sym_file, "r");
    if (fp == NULL)
    {
        fprintf(stderr, "cannot open %s\n", sym_file);
    }
    else
    {
        char** syms = NULL;
        uint32_t nsyms = 0u;
        uint32_t cap = 0u;
        char line[512];
        while (fgets(line, sizeof(line), fp) != NULL)
        {
            char* tab = strchr(line, '\t');
            if (tab != NULL)
            {
                *tab = '\0';
            }
            size_t len = strlen(line);
            while (len > 0u && (line[len - 1u] == '\n' || line[len - 1u] == '\r'))
            {
                line[--len] = '\0';
            }
            if (len > 0u)
            {
                if (nsyms == cap)
                {
                    cap = cap == 0u ? 256u : cap * 2u;
                    syms = realloc(syms, (size_t)cap * sizeof(char*));
                }
                syms[nsyms++] = strdup(line);
            }
        }
        fclose(fp);

        // Cold one-shot dlopen of requested DSOs
        const double t_dl0 = now_ms();
        uint32_t libs_ok = 0u;
        for (uint32_t i = 0u; i < nlibs; i += 1u)
        {
            if (dlopen(dlopen_libs[i], RTLD_NOW | RTLD_GLOBAL) != NULL)
            {
                libs_ok += 1u;
            }
            else
            {
                fprintf(stderr, "warn: dlopen(%s) failed: %s\n", dlopen_libs[i], dlerror());
            }
        }
        const double dlopen_ms = now_ms() - t_dl0;

        // Measure repeated dlsym(RTLD_DEFAULT, ...) + mmap/copy/mprotect
        double* const dlsym_samples = calloc(reps, sizeof(double));
        double* const map_samples = calloc(reps, sizeof(double));
        uint8_t* const src_buf = text_bytes > 0u ? malloc(text_bytes) : NULL;
        if (src_buf != NULL)
        {
            memset(src_buf, 0x90, text_bytes);
        }

        uint32_t resolved = 0u;
        uint32_t unresolved = 0u;
        volatile uintptr_t sink = 0u;

        // Warmup + reps
        for (uint32_t r = 0u; r <= reps; r += 1u)
        {
            const double t0 = now_ms();
            uint32_t ok_c = 0u;
            uint32_t fail_c = 0u;
            for (uint32_t i = 0u; i < nsyms; i += 1u)
            {
                void* const p = dlsym(RTLD_DEFAULT, syms[i]);
                if (p != NULL)
                {
                    ok_c += 1u;
                    sink ^= (uintptr_t)p;
                }
                else
                {
                    fail_c += 1u;
                }
            }
            const double dt_sym = now_ms() - t0;

            double dt_map = 0.0;
            if (text_bytes > 0u)
            {
                const size_t psz = (text_bytes + 4095u) & ~(size_t)4095u;
                const double tm0 = now_ms();
                void* const mem = mmap(NULL, psz, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
                if (mem != MAP_FAILED)
                {
                    memcpy(mem, src_buf, text_bytes);
                    mprotect(mem, psz, PROT_READ | PROT_EXEC);
                    sink ^= (uintptr_t)mem;
                    munmap(mem, psz);
                }
                dt_map = now_ms() - tm0;
            }
            if (r == 0u)
            {
                resolved = ok_c;
                unresolved = fail_c;
            }
            else
            {
                dlsym_samples[r - 1u] = dt_sym;
                map_samples[r - 1u] = dt_map;
            }
        }
        qsort(dlsym_samples, reps, sizeof(double), cmp_double);
        qsort(map_samples, reps, sizeof(double), cmp_double);
        printf("DLSYM_PROBE\tnsyms=%u\tresolved=%u\tunresolved=%u\tlibs_ok=%u/%u\tdlopen_cold_ms=%.4f\tdlsym_med_ms=%.4f\tmmap_rx_med_ms=%.4f\ttext_bytes=%zu\tsink=%" PRIxPTR "\n",
               nsyms, resolved, unresolved, libs_ok, nlibs, dlopen_ms,
               dlsym_samples[reps / 2u], map_samples[reps / 2u], text_bytes, (uintptr_t)sink);

        free(src_buf);
        free(dlsym_samples);
        free(map_samples);
        for (uint32_t i = 0u; i < nsyms; i += 1u)
        {
            free(syms[i]);
        }
        free(syms);
        rc = 0;
    }
    return rc;
}

static int run_memfd_probe(const char* exe_path, uint32_t reps, char** child_argv, char** envp)
{
    int rc = 1;
    const int fd = open(exe_path, O_RDONLY);
    struct stat st;
    if (fd < 0 || fstat(fd, &st) != 0)
    {
        fprintf(stderr, "cannot open %s\n", exe_path);
    }
    else
    {
        const size_t fsz = (size_t)st.st_size;
        uint8_t* const buf = malloc(fsz);
        size_t off = 0u;
        while (off < fsz)
        {
            const ssize_t n = read(fd, buf + off, fsz - off);
            if (n <= 0)
            {
                break;
            }
            off += (size_t)n;
        }
        close(fd);

        const int devnull = open("/dev/null", O_WRONLY);
        double* const memfd_samples = calloc(reps, sizeof(double));
        double* const disk_samples = calloc(reps, sizeof(double));
        double* const write_only_samples = calloc(reps, sizeof(double));

        for (uint32_t r = 0u; r <= reps; r += 1u)
        {
            // 1. memfd_create + write + fork + fexecve + waitpid
            const double t0 = now_ms();
            const int mfd = (int)syscall(SYS_memfd_create, "wf_jit_probe", 1u /* MFD_CLOEXEC */);
            size_t w = 0u;
            while (w < fsz)
            {
                const ssize_t n = write(mfd, buf + w, fsz - w);
                if (n <= 0)
                {
                    break;
                }
                w += (size_t)n;
            }
            const double tw = now_ms() - t0;
            const pid_t pid = fork();
            if (pid == 0)
            {
                if (devnull >= 0)
                {
                    dup2(devnull, STDOUT_FILENO);
                    dup2(devnull, STDERR_FILENO);
                }
                fexecve(mfd, child_argv, envp);
                _exit(127);
            }
            int status = 0;
            waitpid(pid, &status, 0);
            close(mfd);
            const double dt_memfd = now_ms() - t0;

            // 2. disk fork + execve + waitpid
            const double td0 = now_ms();
            const pid_t pid2 = fork();
            if (pid2 == 0)
            {
                if (devnull >= 0)
                {
                    dup2(devnull, STDOUT_FILENO);
                    dup2(devnull, STDERR_FILENO);
                }
                execve(exe_path, child_argv, envp);
                _exit(127);
            }
            int status2 = 0;
            waitpid(pid2, &status2, 0);
            const double dt_disk = now_ms() - td0;

            if (!WIFEXITED(status) || WEXITSTATUS(status) != 0 || !WIFEXITED(status2) || WEXITSTATUS(status2) != 0)
            {
                fprintf(stderr, "child failed: status=%d status2=%d\n", status, status2);
                rc = 1;
                break;
            }
            if (r > 0u)
            {
                write_only_samples[r - 1u] = tw;
                memfd_samples[r - 1u] = dt_memfd;
                disk_samples[r - 1u] = dt_disk;
            }
            rc = 0;
        }
        if (rc == 0)
        {
            qsort(write_only_samples, reps, sizeof(double), cmp_double);
            qsort(memfd_samples, reps, sizeof(double), cmp_double);
            qsort(disk_samples, reps, sizeof(double), cmp_double);
            printf("MEMFD_PROBE\texe=%s\tbytes=%zu\tmemfd_write_med_ms=%.4f\tmemfd_exec_med_ms=%.4f\tdisk_exec_med_ms=%.4f\tdelta_ms=%.4f\n",
                   exe_path, fsz, write_only_samples[reps / 2u], memfd_samples[reps / 2u],
                   disk_samples[reps / 2u], memfd_samples[reps / 2u] - disk_samples[reps / 2u]);
        }
        if (devnull >= 0)
        {
            close(devnull);
        }
        free(buf);
        free(memfd_samples);
        free(disk_samples);
        free(write_only_samples);
    }
    return rc;
}

int main(int argc, char** argv, char** envp)
{
    int rc = 1;
    if (argc >= 3 && strcmp(argv[1], "--dlsym") == 0)
    {
        const char* sym_file = argv[2];
        char* libs[32];
        uint32_t nlibs = 0u;
        size_t text_bytes = 0u;
        uint32_t reps = 21u;
        for (int i = 3; i < argc; i += 1)
        {
            if (strcmp(argv[i], "--dlopen") == 0 && i + 1 < argc && nlibs < 32u)
            {
                libs[nlibs++] = argv[++i];
            }
            else if (strcmp(argv[i], "--text-bytes") == 0 && i + 1 < argc)
            {
                text_bytes = (size_t)strtoull(argv[++i], NULL, 10);
            }
            else if (strcmp(argv[i], "--reps") == 0 && i + 1 < argc)
            {
                reps = (uint32_t)strtoul(argv[++i], NULL, 10);
            }
        }
        rc = run_dlsym_probe(sym_file, libs, nlibs, text_bytes, reps);
    }
    else if (argc >= 3 && strcmp(argv[1], "--memfd") == 0)
    {
        const char* exe_path = argv[2];
        uint32_t reps = 21u;
        int arg_start = argc;
        for (int i = 3; i < argc; i += 1)
        {
            if (strcmp(argv[i], "--reps") == 0 && i + 1 < argc)
            {
                reps = (uint32_t)strtoul(argv[++i], NULL, 10);
            }
            else if (strcmp(argv[i], "--") == 0)
            {
                arg_start = i + 1;
                break;
            }
        }
        char* child_argv[64];
        uint32_t k = 0u;
        child_argv[k++] = (char*)exe_path;
        for (int i = arg_start; i < argc && k < 63u; i += 1)
        {
            child_argv[k++] = argv[i];
        }
        child_argv[k] = NULL;
        rc = run_memfd_probe(exe_path, reps, child_argv, envp);
    }
    else
    {
        fprintf(stderr, "usage:\n  %s --dlsym SYMS [--dlopen LIB]... [--text-bytes N] [--reps R]\n  %s --memfd EXE [--reps R] [-- args...]\n", argv[0], argv[0]);
    }
    return rc;
}
