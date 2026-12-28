// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Run a generated test under a chosen stack limit, with an empty environment and no core file.
#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/resource.h>
#include <sys/wait.h>
#include <unistd.h>

int main(int argc, char** argv)
{
    char* end = NULL;
    const unsigned long kib = argc == 3 ? strtoul(argv[1], &end, 10) : 0u;
    bool ok = kib >= 64u && kib <= 32768u && end != NULL && *end == 0;
    if (ok)
    {
        const pid_t pid = fork();
        if (pid == 0)
        {
            const struct rlimit stack = { kib * 1024u, kib * 1024u };
            const struct rlimit core = { 0u, 0u };
            if (setrlimit(RLIMIT_CORE, &core) == 0 && setrlimit(RLIMIT_STACK, &stack) == 0)
            {
                char* const args[] = { "check", NULL };
                char* const env[] = { NULL };
                alarm(8);
                execve(argv[2], args, env);
            }
            perror("stack test");
            _exit(127);
        }
        int status = 0;
        pid_t child = -1;
        if (pid > 0)
        {
            do
            {
                child = waitpid(pid, &status, 0);
            } while (child < 0 && errno == EINTR);
        }
        ok = pid > 0 && child == pid;
        if (ok && WIFSIGNALED(status))
        {
            printf("signal-%d\n", WTERMSIG(status));
        }
        else if (ok)
        {
            ok = WIFEXITED(status) && WEXITSTATUS(status) == 0;
            if (ok)
            {
                puts("exit-0");
            }
        }
    }
    return ok ? 0 : 1;
}
