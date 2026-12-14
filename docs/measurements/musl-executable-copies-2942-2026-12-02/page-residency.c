// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Report executable ELF segment residency without touching its mapped bytes.
#define _GNU_SOURCE
#include <elf.h>
#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

static int inspect_segment(int file, size_t page_size, size_t file_size, Elf64_Phdr segment)
{
    int result = -1;
    if (segment.p_offset <= file_size && segment.p_filesz <= file_size - segment.p_offset)
    {
        const size_t offset = segment.p_offset / page_size * page_size;
        const size_t bytes = segment.p_offset - offset + segment.p_filesz;
        const size_t count = (bytes - 1) / page_size + 1;
        void* mapping = mmap(NULL, bytes, PROT_READ, MAP_PRIVATE, file, offset);
        unsigned char* pages = malloc(count);
        if (mapping != MAP_FAILED && pages != NULL && mincore(mapping, bytes, pages) == 0)
        {
            size_t resident = 0;
            for (size_t i = 0; i < count; ++i)
            {
                resident += pages[i] & 1;
            }
            printf("0x%zx\t0x%zx\t%zu\t%zu\n", offset, bytes, count, resident);
            result = resident != 0;
        }
        free(pages);
        if (mapping != MAP_FAILED)
        {
            munmap(mapping, bytes);
        }
    }
    return result;
}

static int inspect_file(int file, int evict)
{
    const long page_size = sysconf(_SC_PAGESIZE);
    struct stat identity;
    Elf64_Ehdr header;
    Elf64_Phdr* segments = NULL;
    int good = page_size > 0 && fstat(file, &identity) == 0 && identity.st_size >= (off_t)sizeof(header) &&
               pread(file, &header, sizeof(header), 0) == sizeof(header) && memcmp(header.e_ident, ELFMAG, SELFMAG) == 0 &&
               header.e_ident[EI_CLASS] == ELFCLASS64 && header.e_ident[EI_DATA] == ELFDATA2LSB &&
               header.e_phnum != 0 && header.e_phnum != PN_XNUM && header.e_phentsize == sizeof(Elf64_Phdr);
    if (good)
    {
        const size_t table_bytes = header.e_phnum * sizeof(Elf64_Phdr);
        segments = malloc(table_bytes);
        good = segments != NULL && header.e_phoff <= (uint64_t)identity.st_size &&
               table_bytes <= (uint64_t)identity.st_size - header.e_phoff &&
               pread(file, segments, table_bytes, header.e_phoff) == (ssize_t)table_bytes;
    }
    if (good && evict)
    {
        const int error = posix_fadvise(file, 0, 0, POSIX_FADV_DONTNEED);
        if (error != 0)
        {
            fprintf(stderr, "posix_fadvise: %s\n", strerror(error));
            good = 0;
        }
    }
    if (good)
    {
        unsigned seen = 0;
        printf("# device %ju inode %ju page size %ld\n", (uintmax_t)identity.st_dev, (uintmax_t)identity.st_ino, page_size);
        puts("aligned_offset\tbytes\tpages\tresident");
        for (size_t i = 0; i < header.e_phnum; ++i)
        {
            const Elf64_Phdr segment = segments[i];
            if (segment.p_type == PT_LOAD && (segment.p_flags & PF_X) != 0 && segment.p_filesz != 0)
            {
                ++seen;
                const int residency = inspect_segment(file, (size_t)page_size, (size_t)identity.st_size, segment);
                good &= residency >= 0 && (!evict || residency == 0);
            }
        }
        good &= seen != 0;
    }
    free(segments);
    return good;
}

int main(int argc, char** argv)
{
    int status = 1;
    if (argc == 3 && (strcmp(argv[1], "check") == 0 || strcmp(argv[1], "evict") == 0))
    {
        const int file = open(argv[2], O_RDONLY | O_CLOEXEC);
        if (file >= 0)
        {
            status = inspect_file(file, strcmp(argv[1], "evict") == 0) ? 0 : 1;
            close(file);
        }
        else
        {
            perror(argv[2]);
        }
    }
    if (status != 0)
    {
        fputs("Expected an ELF64 executable and verified segment residency. Usage: page-residency check|evict FILE\n", stderr);
    }
    return status;
}
