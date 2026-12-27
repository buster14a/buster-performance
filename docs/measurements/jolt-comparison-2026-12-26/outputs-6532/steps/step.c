// Runs a static, non-PIE program one instruction at a time and prints how often each address ran.
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/personality.h>
#include <sys/ptrace.h>
#include <sys/user.h>
#include <sys/wait.h>
#include <unistd.h>
#define SPAN (16u << 20)
static uint32_t count[SPAN];
int main(int argc, char** argv)
{
    const pid_t child = fork();
    if (child == 0) { personality(ADDR_NO_RANDOMIZE); ptrace(PTRACE_TRACEME, 0, 0, 0); execv(argv[2], argv + 2); _exit(127); }
    int status; waitpid(child, &status, 0);
    uint64_t steps = 0, outside = 0; struct user_regs_struct r;
    while (WIFSTOPPED(status))
    {
        ptrace(PTRACE_GETREGS, child, 0, &r);
        if (r.rip >= 0x400000u && r.rip < 0x400000u + SPAN) { count[r.rip - 0x400000u] += 1; } else { outside += 1; }
        steps += 1;
        if (ptrace(PTRACE_SINGLESTEP, child, 0, 0) != 0) { break; }
        waitpid(child, &status, 0);
    }
    FILE* f = fopen(argv[1], "w");
    for (uint32_t i = 0; i < SPAN; i += 1) { if (count[i] != 0) { fprintf(f, "%x %u\n", 0x400000u + i, count[i]); } }
    fclose(f); fprintf(stderr, "%lu steps, %lu outside, status %x\n", steps, outside, status); return 0;
}
