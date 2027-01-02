// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Launches N independent buster-cc processes pinned to CPUs 0..N-1 simultaneously (#5710 / #5268 reference).

#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif

#include <errno.h>
#include <sched.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/prctl.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

static uint64_t now_ns(void)
{
    struct timespec ts;
    (void)clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * UINT64_C(1000000000) + (uint64_t)ts.tv_nsec;
}

int main(int argc, char** argv)
{
    const char* cc_path = NULL;
    const char* src_path = NULL;
    const char* out_prefix = "/dev/shm/wf7272_p";
    uint32_t nprocs = 8u;
    bool nohuge = false;

    for (int i = 1; i < argc; i += 1)
    {
        if (strcmp(argv[i], "--cc") == 0 && i + 1 < argc) cc_path = argv[++i];
        else if (strcmp(argv[i], "--src") == 0 && i + 1 < argc) src_path = argv[++i];
        else if (strcmp(argv[i], "--out-prefix") == 0 && i + 1 < argc) out_prefix = argv[++i];
        else if (strcmp(argv[i], "--procs") == 0 && i + 1 < argc) nprocs = (uint32_t)strtoul(argv[++i], NULL, 10);
        else if (strcmp(argv[i], "--nohuge") == 0) nohuge = true;
    }
    if (cc_path == NULL || src_path == NULL || nprocs == 0u || nprocs > 16u)
    {
        fprintf(stderr, "usage: wf_8proc_runner --cc PATH --src PATH [--procs N] [--out-prefix PATH] [--nohuge]\n");
        return 2;
    }

    pid_t pids[16];
    char out_paths[16][256];
    for (uint32_t i = 0u; i < nprocs; i += 1u)
    {
        snprintf(out_paths[i], sizeof(out_paths[i]), "%s%u.o", out_prefix, i);
    }

    const uint64_t t0 = now_ns();
    for (uint32_t i = 0u; i < nprocs; i += 1u)
    {
        const pid_t pid = fork();
        if (pid < 0)
        {
            fprintf(stderr, "fork failed: %s\n", strerror(errno));
            return 1;
        }
        if (pid == 0)
        {
            cpu_set_t set;
            CPU_ZERO(&set);
            CPU_SET(i, &set);
            (void)sched_setaffinity(0, sizeof(set), &set);
            if (nohuge)
            {
                (void)prctl(PR_SET_THP_DISABLE, 1, 0, 0, 0);
            }
            char* const args[] = {
                (char*)cc_path,
                "-O0",
                "-c",
                "-DSQLITE_THREADSAFE=0",
                "-DSQLITE_OMIT_LOAD_EXTENSION",
                (char*)src_path,
                "-o",
                out_paths[i],
                NULL,
            };
            execv(cc_path, args);
            fprintf(stderr, "execv(%s) failed: %s\n", cc_path, strerror(errno));
            _exit(127);
        }
        pids[i] = pid;
    }

    bool ok = true;
    for (uint32_t i = 0u; i < nprocs; i += 1u)
    {
        int status = 0;
        if (waitpid(pids[i], &status, 0) != pids[i] || !WIFEXITED(status) || WEXITSTATUS(status) != 0)
        {
            ok = false;
        }
    }
    const uint64_t t1 = now_ns();
    if (!ok)
    {
        fprintf(stderr, "one or more child buster-cc processes failed\n");
        return 1;
    }
    printf("RESULT mode=%s procs=%u wall_ms=%.3f\n",
           nohuge ? "8proc-nohuge" : "8proc-thp", nprocs, (double)(t1 - t0) / 1e6);
    return 0;
}
