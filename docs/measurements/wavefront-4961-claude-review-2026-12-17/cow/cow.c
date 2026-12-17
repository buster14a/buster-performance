// Does a write to a THP shared after fork copy 4 KiB or 2 MiB? Linux 5.8+ splits the writer's PMD and copies 4 KiB.
#define _GNU_SOURCE
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>
#include <x86intrin.h>
static void region(const char* who, uintptr_t start)
{
    char path[64]; snprintf(path, sizeof path, "/proc/%d/smaps", getpid());
    FILE* f = fopen(path, "r"); char line[256]; int in = 0;
    while (fgets(line, sizeof line, f))
    {
        unsigned long a, b;
        if (sscanf(line, "%lx-%lx ", &a, &b) == 2) in = (a <= start && start < b);
        else if (in && (!strncmp(line, "Rss:", 4) || !strncmp(line, "Private_Dirty:", 14) || !strncmp(line, "Shared_Dirty:", 13) || !strncmp(line, "AnonHugePages:", 14)))
        { printf("%s %s", who, line); }
    }
    fclose(f);
}
int main(void)
{
    setvbuf(stdout, NULL, _IONBF, 0);
    const size_t huge = 2u << 20;
    uint8_t* raw = mmap(NULL, 2 * huge, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    uint8_t* p = (uint8_t*)(((uintptr_t)raw + huge - 1) & ~(uintptr_t)(huge - 1));
    madvise(p, huge, MADV_HUGEPAGE);
    memset(p, 1, huge);
    region("parent before fork:", (uintptr_t)p);
    pid_t pid = fork();
    if (pid == 0)
    {
        uint64_t t0 = __rdtsc(); p[4096 * 7] = 2; uint64_t t1 = __rdtsc();
        uint64_t t2 = __rdtsc(); p[4096 * 300] = 2; uint64_t t3 = __rdtsc();
        printf("child: first write to the shared huge page %lu TSC ticks, a write to another 4 KiB of it %lu\n", (unsigned long)(t1 - t0), (unsigned long)(t3 - t2));
        region("child after 2 writes:", (uintptr_t)p);
        _exit(0);
    }
    waitpid(pid, NULL, 0);
    region("parent after child:", (uintptr_t)p);
    // Reference: copying 2 MiB in user space.
    uint8_t* q = mmap(NULL, huge, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_POPULATE, -1, 0);
    uint64_t t4 = __rdtsc(); memcpy(q, p, huge); uint64_t t5 = __rdtsc();
    printf("reference: memcpy of 2 MiB into populated memory %lu TSC ticks\n", (unsigned long)(t5 - t4));
    return 0;
}
