// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Folds the first 2 MiB of each FILE's page cache into one huge folio (MADV_COLLAPSE, CONFIG_READ_ONLY_THP_FOR_FS):
// maps the file read-only and executable at a 2 MiB-aligned address, touches it and asks for the collapse.
// usage: collapse FILE...
#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

#ifndef MADV_COLLAPSE
#define MADV_COLLAPSE 25
#endif

int main(int argc, char** argv)
{
    int result = 0;
    const size_t huge = (size_t)2 << 20;
    for (int i = 1; i < argc; i += 1)
    {
        const int fd = open(argv[i], O_RDONLY);
        uint8_t* reserve = mmap(NULL, 2 * huge, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
        uint8_t* aligned = (uint8_t*)(((uintptr_t)reserve + huge - 1u) & ~(uintptr_t)(huge - 1u));
        uint8_t* map = mmap(aligned, huge, PROT_READ | PROT_EXEC, MAP_PRIVATE | MAP_FIXED, fd, 0);
        volatile uint8_t sink = 0;
        for (size_t off = 0; off < huge; off += 4096u)
        {
            sink += map[off];
        }
        const int rc = madvise(map, huge, MADV_COLLAPSE);
        printf("collapse %s rc=%d %s\n", argv[i], rc, rc == 0 ? "ok" : strerror(errno));
        result |= rc != 0;
        (void)sink;
        munmap(reserve, 2 * huge);
        close(fd);
    }
    return result;
}
