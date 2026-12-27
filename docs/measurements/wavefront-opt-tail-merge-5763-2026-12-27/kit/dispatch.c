// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Canonicalize a function in a trusted, little-endian ELF64 .o. Feed GNU objdump -d -Mintel --disassemble=NAME.
// Check every resolved E8 target against .symtab. Keep all other bytes. Include relocations and label addresses.
#include <elf.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void check(int ok, const char* message)
{
    if (!ok)
    {
        fprintf(stderr, "dispatch check failed: %s\n", message);
        exit(1);
    }
}

static size_t size;
static unsigned char* data;
static const Elf64_Shdr* sections;
static const Elf64_Ehdr* header;
static const char* names;

static void* part(size_t off, size_t n)
{
    check(n <= size && off <= size - n, "bounds");
    return data + off;
}

static const Elf64_Shdr* find(const char* name)
{
    const Elf64_Shdr* found = NULL;
    for (unsigned i = 0u; i < header->e_shnum; i += 1u)
    {
        if (strcmp(names + sections[i].sh_name, name) == 0)
        {
            found = sections + i;
        }
    }
    check(found != NULL, name);
    return found;
}

int main(int argc, char** argv)
{
    check(argc == 3, "usage: dispatch OBJ NAME");
    FILE* const file = fopen(argv[1], "rb");
    check(file != NULL && fseek(file, 0, SEEK_END) == 0, "input");
    size = (size_t)ftell(file);
    rewind(file);
    data = malloc(size);
    check(data != NULL && fread(data, 1u, size, file) == size && fclose(file) == 0, "read");
    header = part(0u, sizeof(*header));
    check(memcmp(header->e_ident, ELFMAG, SELFMAG) == 0 && header->e_machine == EM_X86_64 && header->e_type == ET_REL, "ELF");
    sections = part(header->e_shoff, header->e_shnum * sizeof(*sections));
    const Elf64_Shdr* ns = sections + header->e_shstrndx;
    names = part(ns->sh_offset, ns->sh_size);
    const Elf64_Shdr* const text = find(".text");
    const Elf64_Shdr* const sym = find(".symtab");
    const Elf64_Shdr* const str = sections + sym->sh_link;
    const char* const strings = part(str->sh_offset, str->sh_size);
    const Elf64_Sym* const symbols = part(sym->sh_offset, sym->sh_size);
    const unsigned count = (unsigned)(sym->sh_size / sizeof(Elf64_Sym));
    const Elf64_Sym* fn = NULL;
    for (unsigned i = 0u; i < count; i += 1u)
    {
        if (ELF64_ST_TYPE(symbols[i].st_info) == STT_FUNC && strcmp(strings + symbols[i].st_name, argv[2]) == 0)
        {
            check(fn == NULL, "duplicate name");
            fn = symbols + i;
        }
    }
    check(fn != NULL && fn->st_shndx == text - sections && fn->st_size > 0u, "function");
    const unsigned long lo = fn->st_value;
    const unsigned long hi = lo + fn->st_size;
    unsigned char* const bytes = part(text->sh_offset + lo, fn->st_size);
    char line[1024];
    unsigned calls = 0u;
    unsigned indirect = 0u;
    unsigned tables = 0u;
    unsigned rels = 0u;
    while (fgets(line, sizeof(line), stdin) != NULL)
    {
        unsigned long at = 0u;
        unsigned long dest = 0u;
        char callee[256];
        unsigned op;
        if (sscanf(line, " %lx: %x", &at, &op) == 2 && at >= lo && at < hi)
        {
            if (op == 0xffu && strstr(line, "\tjmp ") != NULL)
            {
                printf("jmp %lx\n", at - lo);
                indirect += 1u;
            }
            const char* const call = strstr(line, "\tcall ");
            if (op == 0xe8u && call != NULL && sscanf(call, " call %lx <%255[^>]>", &dest, callee) == 2 &&
                strchr(callee, '+') == NULL)
            {
                int32_t disp;
                check(at + 5u <= hi && bytes[at - lo] == 0xe8u, "direct call");
                memcpy(&disp, bytes + (at - lo) + 1u, sizeof(disp));
                check((int64_t)at + 5 + disp == (int64_t)dest, "call displacement");
                unsigned matched = 0u;
                for (unsigned i = 0u; i < count; i += 1u)
                {
                    if (symbols[i].st_shndx == fn->st_shndx && ELF64_ST_TYPE(symbols[i].st_info) == STT_FUNC &&
                        symbols[i].st_value == dest && strcmp(strings + symbols[i].st_name, callee) == 0)
                    {
                        matched += 1u;
                    }
                }
                check(matched == 1u, callee);
                printf("call %lx %s\n", at - lo, callee);
                memset(bytes + (at - lo) + 1u, 0, sizeof(disp));
                calls += 1u;
            }
        }
    }
    for (unsigned i = 0u; i < header->e_shnum; i += 1u)
    {
        const Elf64_Shdr* const s = sections + i;
        if (s->sh_type == SHT_RELA)
        {
            const Elf64_Rela* const rows = part(s->sh_offset, s->sh_size);
            for (size_t k = 0u; k < s->sh_size / sizeof(*rows); k += 1u)
            {
                const Elf64_Rela r = rows[k];
                const unsigned type = ELF64_R_TYPE(r.r_info);
                const unsigned index = ELF64_R_SYM(r.r_info);
                check(index < count, "symbol index");
                const Elf64_Sym target = symbols[index];
                const char* const name = ELF64_ST_TYPE(target.st_info) == STT_SECTION ?
                                         names + sections[target.st_shndx].sh_name : strings + target.st_name;
                if (s->sh_info == fn->st_shndx && r.r_offset >= lo && r.r_offset < hi)
                {
                    printf("rel %lx %u %s %ld\n", r.r_offset - lo, type, name, r.r_addend);
                    rels += 1u;
                }
                else if (target.st_shndx == fn->st_shndx && type == R_X86_64_64)
                {
                    const unsigned long dest = target.st_value + r.r_addend;
                    if (dest >= lo && dest < hi)
                    {
                        printf("label %s %lx %lx\n", names + s->sh_name, r.r_offset, dest - lo);
                        tables += 1u;
                    }
                }
            }
        }
    }
    fprintf(stderr, "%s\t%s\t%lu bytes\t%u calls\t%u indirect\t%u relocs\t%u addresses\n",
            argv[1], argv[2], fn->st_size, calls, indirect, rels, tables);
    check(indirect != 0u && fwrite(bytes, 1u, fn->st_size, stdout) == fn->st_size && !ferror(stdout), "write or no dispatch");
    free(data);
    return 0;
}
