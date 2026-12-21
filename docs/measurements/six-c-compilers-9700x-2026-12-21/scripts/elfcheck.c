// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// elfcheck: count listed files that are non-empty ELF64 x86-64 relocatable objects and sum their sizes.
//   elfcheck LIST
// Prints: total listed, non-empty files, valid ELF64 x86-64 ET_REL files, total bytes.
#include <elf.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc, char** argv)
{
    if (argc != 2)
    {
        fprintf(stderr, "usage: elfcheck LIST\n");
        return 2;
    }
    FILE* list = fopen(argv[1], "r");
    if (list == NULL)
    {
        perror(argv[1]);
        return 2;
    }
    char line[4096];
    unsigned long long listed = 0;
    unsigned long long nonempty = 0;
    unsigned long long valid = 0;
    unsigned long long bytes = 0;
    while (fgets(line, sizeof(line), list) != NULL)
    {
        size_t length = strlen(line);
        while (length > 0u && (line[length - 1u] == '\n' || line[length - 1u] == '\r'))
        {
            line[--length] = '\0';
        }
        if (length == 0u)
        {
            continue;
        }
        listed += 1u;
        FILE* file = fopen(line, "rb");
        if (file == NULL)
        {
            continue;
        }
        if (fseek(file, 0, SEEK_END) == 0)
        {
            long size = ftell(file);
            if (size > 0)
            {
                nonempty += 1u;
                bytes += (unsigned long long)size;
                if (size >= (long)sizeof(Elf64_Ehdr) && fseek(file, 0, SEEK_SET) == 0)
                {
                    Elf64_Ehdr header;
                    if (fread(&header, 1, sizeof(header), file) == sizeof(header) &&
                        memcmp(header.e_ident, ELFMAG, SELFMAG) == 0 &&
                        header.e_ident[EI_CLASS] == ELFCLASS64 &&
                        header.e_ident[EI_DATA] == ELFDATA2LSB &&
                        header.e_type == ET_REL && header.e_machine == EM_X86_64)
                    {
                        valid += 1u;
                    }
                }
            }
        }
        fclose(file);
    }
    fclose(list);
    printf("%llu %llu %llu %llu\n", listed, nonempty, valid, bytes);
    return 0;
}
