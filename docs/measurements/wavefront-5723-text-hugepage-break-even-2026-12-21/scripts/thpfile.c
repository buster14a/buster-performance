// Map a file range at a 2 MiB-aligned address, optionally touch every page and/or ask the kernel to collapse it
// into one page-cache huge page (MADV_COLLAPSE, buster#5723).
// usage: thpfile [-o OFFSET] [-n LEN] [-t] [-a ASK_COUNT] [-q] PROGRAM
#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>
#ifndef MADV_COLLAPSE
#define MADV_COLLAPSE 25
#endif
enum { HUGE = 2 << 20 };
static int pmd_mapped(const void* address)
{
    char line[1024];
    char want[64];
    int inside = 0;
    int kb = 0;
    snprintf(want, sizeof(want), "%lx-", (unsigned long)(uintptr_t)address);
    FILE* f = fopen("/proc/self/smaps", "r");
    while (f != NULL && fgets(line, sizeof(line), f) != NULL)
    {
        if (strncmp(line, want, strlen(want)) == 0)
        {
            inside = 1;
        }
        else if (inside)
        {
            if (strncmp(line, "FilePmdMapped:", 14) == 0)
            {
                kb = atoi(line + 14);
                break;
            }
        }
    }
    if (f != NULL)
    {
        fclose(f);
    }
    return kb;
}
int main(int argc, char** argv)
{
    int result = 1;
    size_t offset = 0;
    size_t length = HUGE;
    int touch = 0;
    long asks = 1;
    int quiet = 0;
    int at = 1;
    for (; at < argc && argv[at][0] == '-'; at += 1)
    {
        if (strcmp(argv[at], "-t") == 0) touch = 1;
        else if (strcmp(argv[at], "-q") == 0) quiet = 1;
        else if (strcmp(argv[at], "-o") == 0 && at + 1 < argc) offset = strtoull(argv[++at], NULL, 0);
        else if (strcmp(argv[at], "-n") == 0 && at + 1 < argc) length = strtoull(argv[++at], NULL, 0);
        else if (strcmp(argv[at], "-a") == 0 && at + 1 < argc) asks = strtol(argv[++at], NULL, 10);
        else break;
    }
    const char* path = at < argc ? argv[at] : NULL;
    const int fd = path != NULL ? open(path, O_RDONLY) : -1;
    if (fd < 0)
    {
        fprintf(stderr, "usage: thpfile [-o OFF] [-n LEN] [-t] [-a N] [-q] PROGRAM\n");
    }
    else
    {
        const size_t reserve = length + HUGE;
        uint8_t* const raw = mmap(NULL, reserve, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
        if (raw == MAP_FAILED)
        {
            perror("reserve");
        }
        else
        {
            uint8_t* const atp = (uint8_t*)(((uintptr_t)raw + HUGE - 1) & ~(uintptr_t)(HUGE - 1));
            uint8_t* const map = mmap(atp, length, PROT_READ | PROT_EXEC, MAP_PRIVATE | MAP_FIXED, fd, (off_t)offset);
            if (map == MAP_FAILED)
            {
                perror("mmap");
            }
            else
            {
                if (touch)
                {
                    volatile uint8_t sum = 0;
                    for (size_t i = 0; i < length; i += 4096) sum ^= map[i];
                    (void)sum;
                }
                int last_rc = 0;
                int last_err = 0;
                for (long i = 0; i < asks; i += 1)
                {
                    errno = 0;
                    last_rc = madvise(map, length, MADV_COLLAPSE);
                    last_err = errno;
                }
                const int kb = pmd_mapped(map);
                if (!quiet)
                {
                    printf("%s off=0x%zx len=0x%zx rc=%d errno=%d FilePmdMapped=%d kB\n",
                           path, offset, length, last_rc, last_err, kb);
                }
                result = (last_rc == 0 && kb > 0) ? 0 : 1;
            }
        }
    }
    return result;
}
