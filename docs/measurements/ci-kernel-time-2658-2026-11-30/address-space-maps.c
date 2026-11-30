#include <stdio.h>
#include <sys/mman.h>
int main(void)
{
    unsigned long n = 0;
    for (; n < 4096; n += 1)
    {
        void* p = mmap(0, 64ul << 30, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
        if (p == MAP_FAILED) break;
    }
    printf("%lu mappings of 64 GiB (%lu TiB)\n", n, n * 64 / 1024);
    return 0;
}
