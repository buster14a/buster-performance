// bpcount ADDRESSES PROGRAM ARGS...: runs PROGRAM under ptrace with an int3 at each address in the file ADDRESSES (hex,
// one a line) and prints each address's hit count. The program must not be position-independent.
#define _GNU_SOURCE
#include <errno.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/ptrace.h>
#include <sys/user.h>
#include <sys/wait.h>
#include <unistd.h>

typedef struct { uint64_t address; uint64_t word; uint64_t hits; } Point;

static int find(Point* p, int n, uint64_t a)
{
    int lo = 0, hi = n - 1, found = -1;
    while (lo <= hi && found < 0)
    {
        int mid = (lo + hi) / 2;
        if (p[mid].address == a) found = mid; else if (p[mid].address < a) lo = mid + 1; else hi = mid - 1;
    }
    return found;
}

static int compare(const void* a, const void* b)
{
    uint64_t x = ((const Point*)a)->address, y = ((const Point*)b)->address;
    return x < y ? -1 : x > y;
}

int main(int argc, char** argv)
{
    FILE* f = fopen(argv[1], "r");
    Point* points = calloc(100000, sizeof(Point));
    int n = 0;
    unsigned long long a;
    while (fscanf(f, "%llx", &a) == 1) points[n++].address = a;
    qsort(points, n, sizeof(Point), compare);
    pid_t child = fork();
    if (child == 0)
    {
        ptrace(PTRACE_TRACEME, 0, 0, 0);
        execv(argv[2], argv + 2);
        _exit(127);
    }
    int status;
    waitpid(child, &status, 0);
    for (int i = 0; i < n; i += 1)
    {
        errno = 0;
        points[i].word = (uint64_t)ptrace(PTRACE_PEEKTEXT, child, (void*)points[i].address, 0);
        ptrace(PTRACE_POKETEXT, child, (void*)points[i].address, (void*)((points[i].word & ~(uint64_t)0xff) | 0xcc));
    }
    ptrace(PTRACE_CONT, child, 0, 0);
    for (;;)
    {
        if (waitpid(child, &status, 0) < 0 || WIFEXITED(status) || WIFSIGNALED(status)) break;
        int sig = WSTOPSIG(status);
        if (sig == SIGTRAP)
        {
            struct user_regs_struct regs;
            ptrace(PTRACE_GETREGS, child, 0, &regs);
            int i = find(points, n, regs.rip - 1);
            if (i >= 0)
            {
                points[i].hits += 1;
                regs.rip -= 1;
                ptrace(PTRACE_SETREGS, child, 0, &regs);
                ptrace(PTRACE_POKETEXT, child, (void*)points[i].address, (void*)points[i].word);
                ptrace(PTRACE_SINGLESTEP, child, 0, 0);
                waitpid(child, &status, 0);
                ptrace(PTRACE_POKETEXT, child, (void*)points[i].address, (void*)((points[i].word & ~(uint64_t)0xff) | 0xcc));
                ptrace(PTRACE_CONT, child, 0, 0);
                continue;
            }
            sig = 0;
        }
        ptrace(PTRACE_CONT, child, 0, (void*)(long)sig);
    }
    uint64_t total = 0;
    for (int i = 0; i < n; i += 1) { total += points[i].hits; if (points[i].hits) printf("%llx %llu\n", (unsigned long long)points[i].address, (unsigned long long)points[i].hits); }
    fprintf(stderr, "points %d total hits %llu\n", n, (unsigned long long)total);
    return 0;
}
