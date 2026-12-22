// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// The compressed debug streams of ELF objects and what decoding each costs with buster's own decoders (buster#5847).
//   streams NAME FILE.o...   the group's totals, then its five longest streams by output, each with the median of 15
//                            decodes on this CPU into warm buffers (zstd or zlib by the header's type)
#define _GNU_SOURCE
#include <elf.h>
#include <fcntl.h>
#include <immintrin.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#include <buster/compiler/inflate.c>
#include <buster/compiler/zstd_decompress.c>

#define DECODES 15

typedef struct Stream Stream;
struct Stream
{
    const char* file;
    const char* name;
    const uint8_t* in;
    uint64_t in_length;
    uint64_t size;
    uint32_t type;
    uint64_t taken;
};

static uint64_t now(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (uint64_t)t.tv_sec * 1000000000ull + (uint64_t)t.tv_nsec;
}

static int compare_times(const void* a, const void* b)
{
    const uint64_t x = *(const uint64_t*)a;
    const uint64_t y = *(const uint64_t*)b;
    return x < y ? -1 : x > y;
}

static int compare_streams(const void* a, const void* b)
{
    const uint64_t x = ((const Stream*)a)->size;
    const uint64_t y = ((const Stream*)b)->size;
    return x > y ? -1 : x < y;
}

int main(int argc, char** argv)
{
    static Stream streams[65536];
    uint32_t count = 0;
    uint64_t file_bytes = 0;
    uint64_t in = 0;
    uint64_t out = 0;
    uint64_t taken = 0;
    for (int f = 2; f < argc; f += 1)
    {
        const int fd = open(argv[f], O_RDONLY);
        struct stat s;
        if (fd < 0 || fstat(fd, &s) != 0)
        {
            return 1;
        }
        const uint8_t* bytes = mmap(0, (size_t)s.st_size, PROT_READ, MAP_PRIVATE | MAP_POPULATE, fd, 0);
        file_bytes += (uint64_t)s.st_size;
        const Elf64_Ehdr* header = (const Elf64_Ehdr*)bytes;
        const Elf64_Shdr* sections = (const Elf64_Shdr*)(bytes + header->e_shoff);
        const char* names = (const char*)bytes + sections[header->e_shstrndx].sh_offset;
        for (uint32_t i = 1; i < header->e_shnum; i += 1)
        {
            if ((sections[i].sh_flags & SHF_COMPRESSED) != 0)
            {
                Elf64_Chdr compression;
                memcpy(&compression, bytes + sections[i].sh_offset, sizeof(compression));
                streams[count++] = (Stream){
                    .file = strrchr(argv[f], '/') + 1,
                    .name = names + sections[i].sh_name,
                    .in = bytes + sections[i].sh_offset + sizeof(compression),
                    .in_length = sections[i].sh_size - sizeof(compression),
                    .size = compression.ch_size,
                    .type = compression.ch_type,
                };
            }
        }
    }
    for (uint32_t i = 0; i < count; i += 1)
    {
        Stream* s = &streams[i];
        uint8_t* buffer = malloc(s->size + 64);
        memset(buffer, 1, s->size + 64);
        uint64_t times[DECODES];
        for (uint32_t d = 0; d < DECODES; d += 1)
        {
            const uint64_t begin = now();
            const bool good = s->type == ELFCOMPRESS_ZSTD ? zstd_decompress(s->in, s->in_length, buffer, s->size) == ZSTD_ERROR_NONE :
                                                            inflate_zlib(s->in, s->in_length, buffer, s->size) == INFLATE_ERROR_NONE;
            times[d] = now() - begin;
            if (!good)
            {
                fprintf(stderr, "a stream was refused: %s %s\n", s->file, s->name);
                return 1;
            }
        }
        qsort(times, DECODES, sizeof(times[0]), compare_times);
        s->taken = times[DECODES / 2];
        in += s->in_length;
        out += s->size;
        taken += s->taken;
        free(buffer);
    }
    qsort(streams, count, sizeof(Stream), compare_streams);
    printf("%s: %d objects of %lu bytes, %u streams, %lu bytes in, %lu out, decoded in %.3f ms (%.0f MB/s out); counted at ch_size %lu bytes\n", argv[1], argc - 2, file_bytes, count, in, out,
           (double)taken / 1e6, (double)out / (double)taken * 1e3, file_bytes - in + out);
    for (uint32_t i = 0; i < count && i < 5; i += 1)
    {
        const Stream* s = &streams[i];
        printf("  %s %s: %lu bytes in, %lu out, %.3f ms (%.0f MB/s out)\n", s->file, s->name, s->in_length, s->size, (double)s->taken / 1e6, (double)s->size / (double)s->taken * 1e3);
    }
    return 0;
}
