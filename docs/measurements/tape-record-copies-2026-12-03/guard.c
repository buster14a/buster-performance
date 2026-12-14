#define _GNU_SOURCE
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>
#include "copy-table.h"

static unsigned char* guarded(size_t page)
{
    unsigned char* region = mmap(NULL, 3 * page, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (region == MAP_FAILED || mprotect(region + page, page, PROT_READ | PROT_WRITE) != 0) return NULL;
    return region + page;
}

int main(void)
{
    const size_t page = (size_t)sysconf(_SC_PAGESIZE);
    unsigned char* a = guarded(page);
    unsigned char* b = guarded(page);
    if (a == NULL || b == NULL) return 2;
    for (size_t i = 0; i < page; i++) a[i] = (unsigned char)(i * 37u + (i >> 3));
    unsigned tests = 0;
    for (size_t n = 1; n <= 80; n++)
    {
        for (size_t s = 0; s < 17; s++)
        {
            const size_t start = s == 16 ? page - n : s;
            for (size_t d = 0; d < 17; d++)
            {
                const size_t dest = d == 16 ? page - n : d;
                memset(b, 0x99, page);
                copies[n-1](b+dest, a+start);
                if (memcmp(b+dest, a+start, n) != 0) return 3;
                for (size_t i = 0; i < page; i++) if ((i < dest || i >= dest+n) && b[i] != 0x99) return 4;
                copies[n-1](b+dest,b+dest);
                if (memcmp(b+dest, a+start, n) != 0) return 5;
                tests++;
            }
        }
    }
    printf("%u disjoint copies and %u exact self-copies across 80 sizes passed guard pages and sentinels\n",tests,tests);
    return 0;
}
