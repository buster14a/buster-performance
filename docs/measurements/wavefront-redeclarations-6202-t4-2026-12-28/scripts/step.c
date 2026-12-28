// step OUT PROG ARGS...: counts how often each instruction address runs, by single-stepping
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <sys/ptrace.h>
#include <sys/wait.h>
#include <sys/user.h>
#include <unistd.h>
#include <fcntl.h>
int main(int c, char** v)
{
    pid_t p = fork();
    if (p == 0) { ptrace(PTRACE_TRACEME, 0, 0, 0); execv(v[2], v + 2); _exit(127); }
    int st; waitpid(p, &st, 0);
    const uint64_t lo = 0x200000, n = 64u << 20;
    uint32_t* h = calloc(n, 4); uint64_t total = 0, out = 0;
    while (1)
    {
        struct user_regs_struct r;
        ptrace(PTRACE_GETREGS, p, 0, &r);
        total++; if (r.rip - lo < n) h[r.rip - lo]++; else out++;
        if (ptrace(PTRACE_SINGLESTEP, p, 0, 0) != 0) break;
        if (waitpid(p, &st, 0) < 0 || WIFEXITED(st) || WIFSIGNALED(st)) break;
    }
    FILE* f = fopen(v[1], "w"); fprintf(f, "total %lu outside %lu\n", total, out);
    for (uint64_t i = 0; i < n; i++) if (h[i]) fprintf(f, "%lx %u\n", i + lo, h[i]);
    fclose(f); return 0;
}
