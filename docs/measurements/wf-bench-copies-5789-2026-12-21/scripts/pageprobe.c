// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Physical placement of an executable's page-cache text (run with sudo for PFNs).
// usage: pageprobe FILE [FILE...]
// For each FILE: maps its executable PT_LOAD at its file offsets, touches every page, then reads
// /proc/self/pagemap and /proc/kpageflags: pages, compound (large-folio) and THP pages, 16 KiB
// coalescible groups (4 virtually consecutive pages, physically consecutive and 16 KiB aligned),
// the L2 colour spread (Zen 5 L2: 1 MiB, 16 ways, 64 KiB a way: PFN bits 0-3) and a digest of
// the PFN colours of every page, so that two files' placements can be told apart.
#define _GNU_SOURCE
#include <elf.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

#define KPF_COMPOUND_HEAD 15
#define KPF_COMPOUND_TAIL 16
#define KPF_THP 22

static int probe(const char* path)
{
    int result = 1;
    const int fd = open(path, O_RDONLY);
    struct stat st;
    if (fd >= 0 && fstat(fd, &st) == 0)
    {
        uint8_t* image = mmap(NULL, (size_t)st.st_size, PROT_READ, MAP_PRIVATE, fd, 0);
        Elf64_Ehdr eh;
        memcpy(&eh, image, sizeof(eh));
        uint64_t off = 0, size = 0;
        for (int i = 0; i < eh.e_phnum; i += 1)
        {
            Elf64_Phdr ph;
            memcpy(&ph, image + eh.e_phoff + (uint64_t)i * sizeof(ph), sizeof(ph));
            if (ph.p_type == PT_LOAD && (ph.p_flags & PF_X) != 0)
            {
                off = ph.p_offset & ~UINT64_C(4095);
                size = ((ph.p_offset + ph.p_filesz + 4095u) & ~UINT64_C(4095)) - off;
            }
        }
        const int pm = open("/proc/self/pagemap", O_RDONLY);
        const int kf = open("/proc/kpageflags", O_RDONLY);
        const uint64_t pages = size / 4096u;
        uint64_t* pfn = calloc(pages, sizeof(uint64_t));
        uint64_t compound = 0, thp = 0, coalesce = 0, zero_pfn = 0;
        uint64_t colour[16] = { 0 };
        uint64_t same_colour = 0;
        uint64_t digest = 1469598103934665603ull;
        volatile uint8_t sink = 0;
        for (uint64_t p = 0; p < pages; p += 1)
        {
            sink += image[off + p * 4096u];
            uint64_t entry = 0;
            const uint64_t va = (uint64_t)(uintptr_t)(image + off + p * 4096u);
            pread(pm, &entry, 8, (off_t)((va / 4096u) * 8u));
            pfn[p] = entry & ((UINT64_C(1) << 55) - 1u);
            if (pfn[p] == 0)
            {
                zero_pfn += 1;
            }
            uint64_t flags = 0;
            pread(kf, &flags, 8, (off_t)(pfn[p] * 8u));
            compound += ((flags >> KPF_COMPOUND_HEAD) | (flags >> KPF_COMPOUND_TAIL)) & 1u;
            thp += (flags >> KPF_THP) & 1u;
            colour[pfn[p] & 15u] += 1;
            // The binary maps file offset X at 0x400000 + X: its virtual colour is (X / 4096) & 15.
            same_colour += ((pfn[p] & 15u) == (((off / 4096u) + p) & 15u));
            digest = (digest ^ (pfn[p] & 511u)) * 1099511628211ull;
            if (getenv("PAGEPROBE_DUMP") != NULL)
            {
                printf("page %s %llu %llx %llx\n", path, (unsigned long long)(off / 4096u + p), (unsigned long long)pfn[p], (unsigned long long)flags);
            }
        }
        for (uint64_t p = 0; p + 3 < pages; p += 1)
        {
            const uint64_t file_page = off / 4096u + p;
            if ((file_page & 3u) == 0 && (pfn[p] & 3u) == 0 && pfn[p + 1] == pfn[p] + 1 && pfn[p + 2] == pfn[p] + 2 && pfn[p + 3] == pfn[p] + 3)
            {
                coalesce += 1;
            }
        }
        uint64_t cmin = UINT64_MAX, cmax = 0;
        for (int c = 0; c < 16; c += 1)
        {
            cmin = colour[c] < cmin ? colour[c] : cmin;
            cmax = colour[c] > cmax ? colour[c] : cmax;
        }
        printf("%s text_pages=%llu zero_pfn=%llu compound=%llu thp=%llu coalescible16k=%llu l2colour_min=%llu max=%llu same_colour=%llu digest=%016llx\n", path,
               (unsigned long long)pages, (unsigned long long)zero_pfn, (unsigned long long)compound, (unsigned long long)thp, (unsigned long long)coalesce,
               (unsigned long long)cmin, (unsigned long long)cmax, (unsigned long long)same_colour, (unsigned long long)digest);
        (void)sink;
        free(pfn);
        close(pm);
        close(kf);
        munmap(image, (size_t)st.st_size);
        close(fd);
        result = 0;
    }
    else
    {
        perror(path);
    }
    return result;
}

int main(int argc, char** argv)
{
    int result = 0;
    for (int i = 1; i < argc; i += 1)
    {
        result |= probe(argv[i]);
    }
    return result;
}
