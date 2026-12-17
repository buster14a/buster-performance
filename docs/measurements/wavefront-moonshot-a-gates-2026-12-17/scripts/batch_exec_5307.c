// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// batch_exec_5307.c: Execute a sequence of replayed compiler batch invocations
// using posix_spawn + wait4 (matching wf_bench's spawner overhead) to measure real
// 9700X wall time for readiness windows W in {1, 4, 16, 64, all} and upstream flag cohorts.
//
// Input format (batch plan file):
//   Lines starting with "@dir=PATH" set the working directory for subsequent batches.
//   Each non-empty batch block is a sequence of argument lines (argv[0] first),
//   terminated by a single line containing "---".
//
// Usage: batch_exec_5307 REPS PLAN_FILE [MANIFEST_SIM_FILE] [DEPFILE_DIR]
//   If MANIFEST_SIM_FILE != "-", writes a length-delimited #5307 manifest before each batch
//   and reads it back to charge exact manifest I/O.
//   If DEPFILE_DIR != "-", writes one #5301-style .d depfile per source file (~512 B) to
//   measure exact per-unit depfile tmpfs overhead.
#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <spawn.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

extern char** environ;

typedef struct BatchCmd
{
    char** argv;
    size_t argc;
    size_t src_count;
} BatchCmd;

static int cmp_u64(const void* a, const void* b)
{
    const uint64_t x = *(const uint64_t*)a;
    const uint64_t y = *(const uint64_t*)b;
    return (x > y) - (x < y);
}

static uint64_t now_ns(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC_RAW, &ts);
    return (uint64_t)ts.tv_sec * 1000000000ULL + (uint64_t)ts.tv_nsec;
}

static int parse_plan(const char* path, BatchCmd** cmds_out, size_t* count_out, char** workdir_out)
{
    int rc = 1;
    FILE* f = fopen(path, "r");
    if (f != NULL)
    {
        BatchCmd* cmds = NULL;
        size_t ncmds = 0u;
        size_t cap_cmds = 0u;
        char** cur_argv = NULL;
        size_t cur_argc = 0u;
        size_t cur_cap = 0u;
        size_t cur_srcs = 0u;
        char* line = NULL;
        size_t lcap = 0u;
        ssize_t r;
        *workdir_out = NULL;
        while ((r = getline(&line, &lcap, f)) > 0)
        {
            while (r > 0 && (line[r - 1] == '\n' || line[r - 1] == '\r')) line[--r] = '\0';
            if (r == 0) continue;
            if (strncmp(line, "@dir=", 5u) == 0)
            {
                free(*workdir_out);
                *workdir_out = strdup(line + 5);
                continue;
            }
            if (strcmp(line, "---") == 0)
            {
                if (cur_argc > 0u)
                {
                    if (ncmds == cap_cmds)
                    {
                        cap_cmds = cap_cmds != 0u ? cap_cmds * 2u : 64u;
                        cmds = realloc(cmds, cap_cmds * sizeof(BatchCmd));
                    }
                    cur_argv[cur_argc] = NULL;
                    cmds[ncmds].argv = cur_argv;
                    cmds[ncmds].argc = cur_argc;
                    cmds[ncmds].src_count = cur_srcs;
                    ncmds += 1u;
                    cur_argv = NULL;
                    cur_argc = 0u;
                    cur_cap = 0u;
                    cur_srcs = 0u;
                }
                continue;
            }
            if (cur_argc + 2u > cur_cap)
            {
                cur_cap = cur_cap != 0u ? cur_cap * 2u : 64u;
                cur_argv = realloc(cur_argv, cur_cap * sizeof(char*));
            }
            cur_argv[cur_argc++] = strdup(line);
            if (r >= 2 && line[r - 2] == '.' && line[r - 1] == 'c' && line[0] != '-')
            {
                cur_srcs += 1u;
            }
        }
        if (cur_argc > 0u)
        {
            if (ncmds == cap_cmds)
            {
                cap_cmds = cap_cmds != 0u ? cap_cmds * 2u : 64u;
                cmds = realloc(cmds, cap_cmds * sizeof(BatchCmd));
            }
            cur_argv[cur_argc] = NULL;
            cmds[ncmds].argv = cur_argv;
            cmds[ncmds].argc = cur_argc;
            cmds[ncmds].src_count = cur_srcs;
            ncmds += 1u;
        }
        free(line);
        fclose(f);
        *cmds_out = cmds;
        *count_out = ncmds;
        rc = 0;
    }
    return rc;
}

static void write_all(int fd, const void* data, size_t len)
{
    const uint8_t* p = (const uint8_t*)data;
    size_t off = 0u;
    while (off < len)
    {
        ssize_t w = write(fd, p + off, len - off);
        if (w <= 0) break;
        off += (size_t)w;
    }
}

static void simulate_manifest_io(const char* mpath, const BatchCmd* cmd)
{
    int fd = open(mpath, O_CREAT | O_WRONLY | O_TRUNC, 0644);
    if (fd >= 0)
    {
        char buf[65536];
        size_t pos = 0u;
        uint32_t hdr[2] = { 0x37303335u, (uint32_t)cmd->src_count };
        memcpy(buf, hdr, sizeof(hdr));
        pos = sizeof(hdr);
        for (size_t i = 0u; i < cmd->argc; i += 1u)
        {
            const char* a = cmd->argv[i];
            size_t len = strlen(a);
            if (len >= 2u && a[len - 2u] == '.' && a[len - 1u] == 'c' && a[0] != '-')
            {
                size_t need = 16u + len * 3u + 16u;
                if (pos + need > sizeof(buf))
                {
                    write_all(fd, buf, pos);
                    pos = 0u;
                }
                uint32_t meta[4] = { (uint32_t)len, (uint32_t)len, (uint32_t)len, (uint32_t)i };
                memcpy(buf + pos, meta, sizeof(meta));
                pos += sizeof(meta);
                memcpy(buf + pos, a, len);
                pos += len;
                memcpy(buf + pos, a, len);
                pos += len;
                memcpy(buf + pos, a, len);
                pos += len;
            }
        }
        if (pos > 0u) write_all(fd, buf, pos);
        close(fd);
        int rfd = open(mpath, O_RDONLY);
        if (rfd >= 0)
        {
            struct stat st;
            if (fstat(rfd, &st) == 0 && st.st_size > 0)
            {
                ssize_t nr;
                while ((nr = read(rfd, buf, sizeof(buf))) > 0) { (void)nr; }
            }
            close(rfd);
        }
    }
}

static void simulate_depfiles(const char* depdir, const BatchCmd* cmd, size_t base_idx)
{
    static char payload[640];
    static int inited = 0;
    if (!inited)
    {
        memset(payload, 'a', sizeof(payload));
        payload[sizeof(payload) - 1u] = '\n';
        inited = 1;
    }
    char path[512];
    for (size_t i = 0u; i < cmd->src_count; i += 1u)
    {
        int n = snprintf(path, sizeof(path), "%s/u%04zu.d", depdir, base_idx + i);
        if (n > 0)
        {
            int fd = open(path, O_CREAT | O_WRONLY | O_TRUNC, 0644);
            if (fd >= 0)
            {
                write_all(fd, payload, sizeof(payload));
                close(fd);
            }
        }
    }
}

int main(int argc, char** argv)
{
    int rc = 1;
    if (argc >= 3)
    {
        const int reps = atoi(argv[1]);
        const char* plan_path = argv[2];
        const char* manifest_path = (argc >= 4 && strcmp(argv[3], "-") != 0) ? argv[3] : NULL;
        const char* dep_dir = (argc >= 5 && strcmp(argv[4], "-") != 0) ? argv[4] : NULL;
        BatchCmd* cmds = NULL;
        size_t ncmds = 0u;
        char* workdir = NULL;
        if (parse_plan(plan_path, &cmds, &ncmds, &workdir) == 0 && ncmds > 0u)
        {
            if (workdir != NULL && chdir(workdir) != 0)
            {
                perror("chdir");
                return 2;
            }
            uint64_t* samples = calloc((size_t)reps, sizeof(uint64_t));
            uint64_t total_srcs = 0u;
            for (size_t i = 0u; i < ncmds; i += 1u) total_srcs += cmds[i].src_count;
            double man_ms_sum = 0.0;
            double dep_ms_sum = 0.0;
            long minflt_sum = 0;
            int failed = 0;
            for (int r = -1; r < reps && !failed; r += 1)
            {
                uint64_t t0 = now_ns();
                uint64_t man_ns = 0u;
                uint64_t dep_ns = 0u;
                size_t unit_idx = 0u;
                for (size_t i = 0u; i < ncmds; i += 1u)
                {
                    if (manifest_path != NULL)
                    {
                        uint64_t m0 = now_ns();
                        simulate_manifest_io(manifest_path, &cmds[i]);
                        man_ns += now_ns() - m0;
                    }
                    pid_t pid = 0;
                    int sp = posix_spawn(&pid, cmds[i].argv[0], NULL, NULL, cmds[i].argv, environ);
                    if (sp != 0)
                    {
                        fprintf(stderr, "posix_spawn failed: %d\n", sp);
                        failed = 1;
                        break;
                    }
                    int st = 0;
                    struct rusage cru;
                    pid_t w;
                    do
                    {
                        w = wait4(pid, &st, 0, &cru);
                    } while (w < 0 && errno == EINTR);
                    if (w != pid || !WIFEXITED(st) || WEXITSTATUS(st) != 0)
                    {
                        fprintf(stderr, "batch %zu failed (status=%d)\n", i, st);
                        failed = 1;
                        break;
                    }
                    if (r >= 0) minflt_sum += cru.ru_minflt;
                    if (dep_dir != NULL)
                    {
                        uint64_t d0 = now_ns();
                        simulate_depfiles(dep_dir, &cmds[i], unit_idx);
                        dep_ns += now_ns() - d0;
                    }
                    unit_idx += cmds[i].src_count;
                }
                uint64_t t1 = now_ns();
                if (!failed && r >= 0)
                {
                    samples[r] = t1 - t0;
                    man_ms_sum += (double)man_ns / 1e6;
                    dep_ms_sum += (double)dep_ns / 1e6;
                }
            }
            if (!failed)
            {
                qsort(samples, (size_t)reps, sizeof(uint64_t), cmp_u64);
                printf("spawns %zu | units %llu | wall median %.3f ms (q1 %.3f q3 %.3f min %.3f max %.3f) | manifest_io %.3f ms | depfile_io %.3f ms | minflt %.1f\n",
                       ncmds,
                       (unsigned long long)total_srcs,
                       (double)samples[reps / 2] / 1e6,
                       (double)samples[reps / 4] / 1e6,
                       (double)samples[(3 * reps) / 4] / 1e6,
                       (double)samples[0] / 1e6,
                       (double)samples[reps - 1] / 1e6,
                       man_ms_sum / reps,
                       dep_ms_sum / reps,
                       (double)minflt_sum / reps);
                rc = 0;
            }
            free(samples);
        }
    }
    return rc;
}
