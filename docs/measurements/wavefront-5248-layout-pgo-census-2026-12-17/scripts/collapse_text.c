#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

#ifndef MADV_COLLAPSE
#define MADV_COLLAPSE 25
#endif

int main(int argc, char** argv)
{
    if (argc < 4)
    {
        fprintf(stderr, "usage: collapse_text BINARY FILE_OFF LEN_BYTES\n");
        return 2;
    }
    const char* path = argv[1];
    const off_t off = (off_t)strtoull(argv[2], NULL, 0);
    const size_t len = (size_t)strtoull(argv[3], NULL, 0);

    int fd = open(path, O_RDONLY);
    if (fd < 0) { perror("open"); return 1; }
    (void)fsync(fd);

    // Map at a 2 MiB aligned address by over-reserving and MAP_FIXED
    void* raw = mmap(NULL, len + (2u << 20), PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (raw == MAP_FAILED) { perror("mmap reserve"); return 1; }
    uintptr_t aligned = ((uintptr_t)raw + (2u << 20) - 1u) & ~(uintptr_t)((2u << 20) - 1u);
    void* p = mmap((void*)aligned, len, PROT_READ | PROT_EXEC, MAP_PRIVATE | MAP_FIXED, fd, off);
    if (p == MAP_FAILED) { perror("mmap file"); return 1; }

    // Fault pages in before MADV_COLLAPSE
    volatile uint8_t sum = 0;
    for (size_t i = 0; i < len; i += 4096u) sum ^= ((const uint8_t*)p)[i];
    (void)sum;

    int rc = madvise(p, len, MADV_COLLAPSE);
    int saved_err = errno;
    printf("madvise(MADV_COLLAPSE, %p, 0x%zx, off=0x%lx) = %d (errno=%d %s)\n",
           p, len, (unsigned long)off, rc, saved_err, rc == 0 ? "OK" : strerror(saved_err));

    // Verify FilePmdMapped in /proc/self/smaps
    FILE* f = fopen("/proc/self/smaps", "r");
    if (f)
    {
        char hdr[64];
        snprintf(hdr, sizeof(hdr), "%lx-", (unsigned long)aligned);
        char line[512];
        int in_vma = 0;
        while (fgets(line, sizeof(line), f))
        {
            if (strncmp(line, hdr, strlen(hdr)) == 0) { in_vma = 1; printf("SMAPS: %s", line); }
            else if (in_vma)
            {
                if (strchr(line, '-') && !strstr(line, ":")) break;
                if (strncmp(line, "Rss:", 4) == 0 || strncmp(line, "FilePmdMapped:", 14) == 0 ||
                    strncmp(line, "AnonHugePages:", 14) == 0 || strncmp(line, "VmFlags:", 8) == 0)
                {
                    printf("SMAPS: %s", line);
                }
            }
        }
        fclose(f);
    }
    munmap(raw, len + (2u << 20));
    close(fd);
    return rc == 0 ? 0 : 1;
}
