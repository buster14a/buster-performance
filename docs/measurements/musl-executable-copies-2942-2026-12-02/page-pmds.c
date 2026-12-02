// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Read PMD-sized mappings from a stopped compiler without requesting PFNs.
#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <inttypes.h>
#include <linux/fs.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/ioctl.h>
#include <unistd.h>

static int read_address(const char* text, uint64_t* value)
{
    char* end = NULL;
    errno = 0;
    *value = strtoull(text, &end, 16);
    return errno == 0 && end != text && *end == '\0';
}

static int report(int pagemap, uint64_t start, uint64_t end, uint64_t offset)
{
    struct page_region regions[128];
    struct pm_scan_arg scan = {
        .size = sizeof(scan),
        .start = start,
        .end = end,
        .vec = (uintptr_t)regions,
        .vec_len = sizeof(regions) / sizeof(regions[0]),
        .category_mask = PAGE_IS_PRESENT,
        .return_mask = PAGE_IS_HUGE,
    };
    int status = 0;
    while (status == 0 && scan.start < end)
    {
        const int count = ioctl(pagemap, PAGEMAP_SCAN, &scan);
        if (count < 0)
        {
            perror("PAGEMAP_SCAN");
            status = 1;
        }
        else if (scan.walk_end <= scan.start || scan.walk_end > end)
        {
            fprintf(stderr, "Invalid scan end 0x%llx\n", scan.walk_end);
            status = 1;
        }
        else
        {
            for (int i = 0; i < count; ++i)
            {
                const struct page_region region = regions[i];
                printf("0x%llx\t0x%llx\t0x%llx\t%s\n", region.start, region.end, region.start - start + offset,
                       (region.categories & PAGE_IS_HUGE) != 0 ? "huge" : "base");
            }
            scan.start = scan.walk_end;
        }
    }
    return status;
}

int main(int argc, char** argv)
{
    uint64_t start, end, offset;
    char path[64];
    int status = 1;
    if (argc == 5 && read_address(argv[2], &start) && read_address(argv[3], &end) && start < end && read_address(argv[4], &offset))
    {
        char* rest = NULL;
        const long pid = strtol(argv[1], &rest, 10);
        if (pid > 0 && *rest == '\0')
        {
            snprintf(path, sizeof(path), "/proc/%ld/pagemap", pid);
            const int pagemap = open(path, O_RDONLY | O_CLOEXEC);
            if (pagemap >= 0)
            {
                status = report(pagemap, start, end, offset);
                close(pagemap);
            }
            else
            {
                perror(path);
            }
        }
    }
    if (status != 0)
    {
        fputs("Usage: page-pmds PID HEX_START HEX_END HEX_FILE_OFFSET\n", stderr);
    }
    return status;
}
