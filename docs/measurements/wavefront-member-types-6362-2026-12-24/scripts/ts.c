// ts RUNS PERIOD_US OUT_A PROG_A OUT_B PROG_B -- ARGS...: runs both programs in turn under a real-time timer and writes how often each address was hit.
#define _GNU_SOURCE
#include <signal.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/personality.h>
#include <sys/ptrace.h>
#include <sys/time.h>
#include <sys/user.h>
#include <sys/wait.h>
#include <unistd.h>
#include <fcntl.h>
int main(int argc, char** argv)
{
    int runs = atoi(argv[1]), period = atoi(argv[2]);
    uint32_t* n[2] = { calloc(1u << 26, 4), calloc(1u << 26, 4) };
    uint64_t total[2] = { 0, 0 }, outside[2] = { 0, 0 };
    char** args = argv + 7;
    for (int r = 0; r < runs * 2; r++)
    {
        int w = (r ^ (r >> 1)) & 1;
        pid_t p = fork();
        if (p == 0)
        {
            int f = open("/dev/null", O_WRONLY); dup2(f, 1); dup2(f, 2);
            personality(ADDR_NO_RANDOMIZE); ptrace(PTRACE_TRACEME, 0, 0, 0);
            struct itimerval t = { { 0, period }, { 0, period + (r * 37) % period } };
            args[0] = argv[4 + 2 * w]; setitimer(ITIMER_REAL, &t, NULL); execv(argv[4 + 2 * w], args); _exit(127);
        }
        int s;
        while (waitpid(p, &s, 0) == p && !WIFEXITED(s) && !WIFSIGNALED(s))
        {
            int g = WSTOPSIG(s);
            if (g == SIGALRM) { unsigned long ip = ptrace(PTRACE_PEEKUSER, p, offsetof(struct user_regs_struct, rip), 0); if (ip < (1u << 26)) n[w][ip]++; else outside[w]++; total[w]++; }
            ptrace(PTRACE_CONT, p, 0, g == SIGALRM || g == SIGTRAP ? 0 : g);
        }
        if (!WIFEXITED(s) || WEXITSTATUS(s) != 0) { fprintf(stderr, "run %d: status %x\n", r, s); return 1; }
    }
    for (int w = 0; w < 2; w++) { FILE* f = fopen(argv[3 + 2 * w], "w"); for (uint32_t i = 0; i < 1u << 26; i++) if (n[w][i]) fprintf(f, "%x %u\n", i, n[w][i]); fclose(f); fprintf(stderr, "%s: %lu samples, %lu outside\n", argv[4 + 2 * w], total[w], outside[w]); }
    return 0;
}
