// Asks the kernel to keep the first 2 MiB of a file (a program's text) as one huge page in the page cache
// (MADV_COLLAPSE of a read-only executable mapping; CONFIG_READ_ONLY_THP_FOR_FS), and says whether it did (buster#5673).
// usage: thpfile PROGRAM
// build: clang -O2 -Wall -Wextra -Werror thpfile.c -o thpfile
#define _GNU_SOURCE
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

#ifndef MADV_COLLAPSE
#define MADV_COLLAPSE 25
#endif

enum { HUGE = 2 << 20 };

int main(int argc, char** argv)
{
    int result = 1;
    const int fd = argc == 2 ? open(argv[1], O_RDONLY) : -1;
    if (fd < 0)
    {
        fprintf(stderr, "usage: thpfile PROGRAM\n");
    }
    else
    {
        uint8_t* const raw = mmap(NULL, 2 * HUGE, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
        uint8_t* const at = (uint8_t*)(((uintptr_t)raw + HUGE - 1) & ~(uintptr_t)(HUGE - 1));
        uint8_t* const map = mmap(at, HUGE, PROT_READ | PROT_EXEC, MAP_PRIVATE | MAP_FIXED, fd, 0);
        if (map == MAP_FAILED)
        {
            perror("mmap");
        }
        else
        {
            uint64_t sum = 0;
            for (size_t i = 0; i < HUGE; i += 4096)
            {
                sum += map[i];
            }
            const int collapsed = madvise(map, HUGE, MADV_COLLAPSE);
            if (collapsed != 0)
            {
                perror("MADV_COLLAPSE");
            }
            char line[512];
            char want[64];
            snprintf(want, sizeof(want), "%lx-", (unsigned long)map);
            FILE* const smaps = fopen("/proc/self/smaps", "r");
            int inside = 0;
            while (smaps != NULL && fgets(line, sizeof(line), smaps) != NULL)
            {
                if (strncmp(line, want, strlen(want)) == 0)
                {
                    inside = 1;
                }
                else if (inside && strncmp(line, "FilePmdMapped:", 14) == 0)
                {
                    printf("%s: %s", argv[1], line);
                    result = strstr(line, " 0 kB") != NULL ? 1 : 0;
                    inside = 0;
                }
            }
            (void)sum;
        }
    }
    return result;
}
