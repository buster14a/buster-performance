// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See buster LICENSE and LICENSING.md.

#include <fcntl.h>
#include <stdint.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <unistd.h>

extern uint64_t observed_blocks;
extern uint64_t block_counts[];

static void __attribute__((constructor)) map_output(void)
{
    const char* const name = getenv("BLOCKS_OUT");
    if (name != NULL)
    {
        const size_t size = observed_blocks * sizeof(uint64_t);
        const int fd = open(name, O_CREAT | O_TRUNC | O_RDWR, 0600);
        if (fd < 0 || ftruncate(fd, (off_t)size) != 0 ||
            mmap(block_counts, size, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_FIXED, fd, 0) != block_counts)
        {
            abort();
        }
        close(fd);
    }
}
