// count.c: runs a command under ptrace and counts the instructions of each call of the functions at the given addresses
// whose first argument's 32-bit field at OFFSET is at least MIN (a Tier1CfgInput's block_count), callees included, by
// single-stepping from the entry until the call returns. Usage: count OFFSET MIN ADDR[,ADDR...] -- COMMAND...
#include <errno.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ptrace.h>
#include <sys/user.h>
#include <sys/wait.h>
#include <unistd.h>

static long poke_int3(pid_t pid, uint64_t addr, long* saved)
{
    long word = ptrace(PTRACE_PEEKTEXT, pid, (void*)addr, 0);
    *saved = word;
    long patched = (word & ~0xffL) | 0xcc;
    return ptrace(PTRACE_POKETEXT, pid, (void*)addr, (void*)patched);
}

int main(int argc, char** argv)
{
    uint64_t offset = strtoull(argv[1], 0, 0);
    uint32_t minimum = (uint32_t)strtoul(argv[2], 0, 0);
    uint64_t addrs[16];
    long saved[16];
    int n = 0;
    for (char* p = strtok(argv[3], ","); p && n < 16; p = strtok(0, ",")) addrs[n++] = strtoull(p, 0, 0);
    char** command = argv + 5;
    pid_t pid = fork();
    if (pid == 0)
    {
        ptrace(PTRACE_TRACEME, 0, 0, 0);
        execv(command[0], command);
        _exit(127);
    }
    int status;
    waitpid(pid, &status, 0);
    for (int i = 0; i < n; i++) poke_int3(pid, addrs[i], &saved[i]);
    ptrace(PTRACE_CONT, pid, 0, 0);
    int calls = 0;
    while (1)
    {
        if (waitpid(pid, &status, 0) < 0 || WIFEXITED(status) || WIFSIGNALED(status)) break;
        int sig = WSTOPSIG(status);
        if (sig != SIGTRAP) { ptrace(PTRACE_CONT, pid, 0, (void*)(long)sig); continue; }
        struct user_regs_struct r;
        ptrace(PTRACE_GETREGS, pid, 0, &r);
        int hit = -1;
        for (int i = 0; i < n; i++) if (r.rip - 1 == addrs[i]) hit = i;
        if (hit < 0) { ptrace(PTRACE_CONT, pid, 0, 0); continue; }
        r.rip -= 1;
        ptrace(PTRACE_SETREGS, pid, 0, &r);
        ptrace(PTRACE_POKETEXT, pid, (void*)addrs[hit], (void*)saved[hit]);
        long field = ptrace(PTRACE_PEEKDATA, pid, (void*)(r.rdi + offset), 0);
        uint32_t key = (uint32_t)field;
        calls += 1;
        if (key >= minimum)
        {
            uint64_t ret = (uint64_t)ptrace(PTRACE_PEEKDATA, pid, (void*)r.rsp, 0);
            uint64_t sp = r.rsp;
            uint64_t steps = 0;
            static uint64_t keys[1 << 22];
            static uint64_t counts[1 << 22];
            while (1)
            {
                ptrace(PTRACE_SINGLESTEP, pid, 0, 0);
                waitpid(pid, &status, 0);
                if (WIFEXITED(status)) break;
                steps += 1;
                struct user_regs_struct s;
                ptrace(PTRACE_GETREGS, pid, 0, &s);
                uint64_t h = (s.rip * 0x9E3779B97F4A7C15ull) >> 42;
                while (keys[h] != 0 && keys[h] != s.rip) h = (h + 1) & ((1 << 22) - 1);
                keys[h] = s.rip;
                counts[h] += 1;
                if (s.rip == ret && s.rsp > sp) break;
            }
            printf("call %d addr %#lx key %u instructions %lu\n", calls, (unsigned long)addrs[hit], key, (unsigned long)steps);
            for (uint64_t k = 0; k < (1 << 22); k++) if (keys[k] != 0) printf("rip %#lx %lu\n", (unsigned long)keys[k], (unsigned long)counts[k]);
            fflush(stdout);
        }
        else
        {
            ptrace(PTRACE_SINGLESTEP, pid, 0, 0);
            waitpid(pid, &status, 0);
        }
        poke_int3(pid, addrs[hit], &saved[hit]);
        ptrace(PTRACE_CONT, pid, 0, 0);
    }
    fprintf(stderr, "calls %d\n", calls);
    return 0;
}
