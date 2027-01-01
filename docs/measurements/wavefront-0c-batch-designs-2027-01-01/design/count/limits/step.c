// step PROGRAM ARGS...: runs PROGRAM and steps through it from a start marker (int3) to the end marker behind it, counting each address.
// STOPS names a file with the markers' addresses and kinds (3 a chunk starts, 1 start, 2 end). Only each EVERY-th chunk is stepped through. Writes "address count" to OUT.
#define _GNU_SOURCE
#include <sched.h>
#include <time.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stddef.h>
#include <unistd.h>
#include <signal.h>
#include <sys/ptrace.h>
#include <sys/wait.h>
#include <sys/user.h>
#define LO 0x400000ul
#define SIZE (1ul << 24)
int main(int argc, char** argv)
{
    (void)argc;
    uint32_t* hist = calloc(SIZE, 4); uint8_t* stop = calloc(SIZE, 1); uint64_t outside = 0, steps = 0;
    FILE* f = fopen(getenv("STOPS"), "r"); unsigned long a; uint32_t kd; while (fscanf(f, "%lx %u", &a, &kd) == 2) stop[a - LO] = (uint8_t)kd; fclose(f); const time_t t0 = time(0);
    const uint64_t every = strtoul(getenv("EVERY"), 0, 10); uint64_t chunk = 0;
    cpu_set_t all, one; sched_getaffinity(0, sizeof all, &all); CPU_ZERO(&one); for (int c = 0; c < CPU_SETSIZE; c += 1) if (CPU_ISSET(c, &all)) { CPU_SET(c, &one); break; } sched_setaffinity(0, sizeof one, &one);
    const pid_t p = fork();
    if (p == 0) { ptrace(PTRACE_TRACEME, 0, 0, 0); execv(argv[1], argv + 1); _exit(127); }
    int st; waitpid(p, &st, 0); ptrace(PTRACE_CONT, p, 0, 0);
    bool on = false;
    while (waitpid(p, &st, 0) == p && !WIFEXITED(st) && !WIFSIGNALED(st))
    {
        const int sig = WSTOPSIG(st);
        if (sig != SIGTRAP) { ptrace(on ? PTRACE_SINGLESTEP : PTRACE_CONT, p, 0, sig); continue; }
        const uint64_t rip = (uint64_t)ptrace(PTRACE_PEEKUSER, p, offsetof(struct user_regs_struct, rip), 0);
        if (!on)
        {
            const uint8_t kind = rip - 1 - LO < SIZE ? stop[rip - 1 - LO] : 0;
            chunk += kind == 3;
            if ((kind & 1) == 0 || (chunk - 1) % every != 0) { ptrace(PTRACE_CONT, p, 0, 0); continue; }
            on = true;
        }
        if (rip - LO < SIZE)
        {
            if (stop[rip - LO] == 2) { on = false; ptrace(PTRACE_POKEUSER, p, offsetof(struct user_regs_struct, rip), rip + 1); ptrace(PTRACE_CONT, p, 0, 0); continue; }
            hist[rip - LO] += 1;
        }
        else outside += 1;
        steps += 1;
        if ((steps & 0xffff) == 0 && time(0) - t0 > 40) { kill(p, SIGKILL); fprintf(stderr, "stopped by time in chunk %lu\n", chunk); }
        ptrace(PTRACE_SINGLESTEP, p, 0, 0);
    }
    FILE* o = fopen(getenv("OUT"), "w"); for (uint64_t i = 0; i < SIZE; i += 1) if (hist[i]) fprintf(o, "%lx %u\n", i + LO, hist[i]); fclose(o);
    fprintf(stderr, "%lu steps, %lu outside the program\n", steps, outside);
    return 0;
}
