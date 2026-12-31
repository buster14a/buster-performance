// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Count instructions while running the supplied compiler as our own single-threaded child.
// Each trap at the same PC in succession counts towards raw_steps, but only once in
// instructions. This is how the assembly counter treats a repeated string instruction.
#define _GNU_SOURCE
#include <errno.h>
#include <inttypes.h>
#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/ptrace.h>
#include <sys/user.h>
#include <sys/wait.h>
#include <unistd.h>

static void check(bool ok, const char* what)
{
    if (!ok)
    {
        perror(what);
        exit(2);
    }
}

static int wait_for_compiler(pid_t child)
{
    int status;
    pid_t pid;
    do
    {
        pid = waitpid(child, &status, 0);
    }
    while (pid < 0 && errno == EINTR);
    check(pid == child, "waitpid");
    if (!WIFEXITED(status) && (!WIFSTOPPED(status) || WSTOPSIG(status) != SIGTRAP))
    {
        fprintf(stderr, "unexpected child status %d\n", status);
        exit(2);
    }
    return status;
}

int main(int argc, char** argv)
{
    if (argc < 2)
    {
        fprintf(stderr, "usage: steps /path/to/compiler arguments... > counts\n");
        exit(2);
    }
    const pid_t child = fork();
    check(child >= 0, "fork");
    if (child == 0)
    {
        check(ptrace(PTRACE_TRACEME, 0, NULL, NULL) == 0, "single-step child");
        execv(argv[1], argv + 1);
        perror("execv");
        _exit(2);
    }
    int status = wait_for_compiler(child);
    if (WIFSTOPPED(status))
    {
        check(ptrace(PTRACE_SETOPTIONS, child, NULL, PTRACE_O_EXITKILL) == 0, "child lifetime");
    }
    uint64_t last = UINT64_MAX;
    uint64_t raw_steps = 0u;
    uint64_t instructions = 0u;
    while (WIFSTOPPED(status))
    {
        errno = 0;
        const long pc = ptrace(PTRACE_PEEKUSER, child, offsetof(struct user_regs_struct, rip), NULL);
        check(pc != -1 || errno == 0, "instruction pointer");
        raw_steps += 1u;
        instructions += (uint64_t)pc != last;
        last = (uint64_t)pc;
        check(ptrace(PTRACE_SINGLESTEP, child, NULL, NULL) == 0, "instruction step");
        status = wait_for_compiler(child);
    }
    const bool ok = WEXITSTATUS(status) == 0 && raw_steps != 0u;
    if (ok)
    {
        printf("%" PRIu64 "\t%" PRIu64 "\n", instructions, raw_steps);
    }
    return ok ? 0 : 1;
}
