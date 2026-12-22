// relscan: how relocatable objects refer to their loaded SHF_MERGE sections (buster#5846).
//
// usage: relscan < PATHS    (one .o or .a a line)
//
// For each relocation of an x86-64 ET_REL object, or an archive's member, whose symbol is defined in a loaded mergeable
// section: its type, whether the section holds strings or constants, whether the symbol is the section's own
// (STT_SECTION) or one of its own, and where the addend points: for a symbol of its own, at the symbol (0 for an
// absolute field, -4 to -8 for one that an instruction's end is 4 to 8 bytes past), inside the symbol's string, or
// outside it; for the section's, whether S + A starts an entry, S + A + 4 does, or neither. And how many of the fields are
// in code. Counts on standard output.
#include <ar.h>
#include <elf.h>
#include <fcntl.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

static uint64_t counts[64][2][2][5];
static uint64_t code[64][2][2][5];
static uint64_t objects;

static void object(const uint8_t* bytes, uint64_t size)
{
    Elf64_Ehdr header;
    if (size < sizeof(header))
    {
        return;
    }
    memcpy(&header, bytes, sizeof(header));
    if (memcmp(header.e_ident, ELFMAG, SELFMAG) != 0 || header.e_ident[EI_CLASS] != ELFCLASS64 || header.e_type != ET_REL || header.e_machine != EM_X86_64 ||
        header.e_shoff > size || header.e_shnum == 0 || (uint64_t)header.e_shnum * sizeof(Elf64_Shdr) > size - header.e_shoff)
    {
        return;
    }
    objects += 1;
    const uint32_t count = header.e_shnum;
    Elf64_Shdr* sections = malloc(count * sizeof(*sections));
    memcpy(sections, bytes + header.e_shoff, count * sizeof(*sections));
    for (uint32_t s = 0; s < count; s += 1)
    {
        const Elf64_Shdr* rela = &sections[s];
        if (rela->sh_type != SHT_RELA || rela->sh_link >= count || rela->sh_info >= count || (sections[rela->sh_info].sh_flags & SHF_ALLOC) == 0)
        {
            continue;
        }
        const Elf64_Shdr* symtab = &sections[rela->sh_link];
        for (uint64_t at = 0; at + sizeof(Elf64_Rela) <= rela->sh_size; at += sizeof(Elf64_Rela))
        {
            Elf64_Rela r;
            memcpy(&r, bytes + rela->sh_offset + at, sizeof(r));
            const uint64_t index = ELF64_R_SYM(r.r_info);
            const uint32_t type = (uint32_t)ELF64_R_TYPE(r.r_info);
            if (index * sizeof(Elf64_Sym) >= symtab->sh_size || type >= 64)
            {
                continue;
            }
            Elf64_Sym symbol;
            memcpy(&symbol, bytes + symtab->sh_offset + index * sizeof(symbol), sizeof(symbol));
            if (symbol.st_shndx == 0 || symbol.st_shndx >= count)
            {
                continue;
            }
            const Elf64_Shdr* target = &sections[symbol.st_shndx];
            if ((target->sh_flags & (SHF_MERGE | SHF_ALLOC)) != (SHF_MERGE | SHF_ALLOC) || target->sh_entsize == 0 || target->sh_type != SHT_PROGBITS)
            {
                continue;
            }
            const bool strings = (target->sh_flags & SHF_STRINGS) != 0;
            const bool section = ELF64_ST_TYPE(symbol.st_info) == STT_SECTION;
            const bool relative = type == R_X86_64_PC32 || type == R_X86_64_PLT32 || type == R_X86_64_PC64 || type == R_X86_64_GOTPCREL || type == R_X86_64_GOTPCRELX || type == R_X86_64_REX_GOTPCRELX;
            const int64_t bias = relative ? 4 : 0;
            const int64_t from = r.r_addend + bias;
            uint64_t end = symbol.st_value;
            if (strings && target->sh_entsize == 1)
            {
                while (end < target->sh_size && bytes[target->sh_offset + end] != 0)
                {
                    end += 1;
                }
            }
            else
            {
                end = symbol.st_value + target->sh_entsize - 1;
            }
            const int64_t last = (int64_t)end - (int64_t)symbol.st_value;
            uint32_t where = r.r_addend == -bias ? 0 : relative && r.r_addend < -4 && r.r_addend >= -8 ? 1 : from > 0 && from <= last ? 2 : 3;
            if (section)
            {
                // A section's own symbol: whether S + A itself starts an entry, or only S + A + 4 does.
                const int64_t raw = (int64_t)symbol.st_value + r.r_addend;
                const uint8_t* data = bytes + target->sh_offset;
                const int64_t unit = (int64_t)target->sh_entsize;
                const bool in = raw >= 0 && raw < (int64_t)target->sh_size;
                const bool starts = in && (strings && unit == 1 ? raw == 0 || data[raw - 1] == 0 : raw % unit == 0);
                const bool later = raw + 4 >= 0 && raw + 4 < (int64_t)target->sh_size && (strings && unit == 1 ? raw + 4 == 0 || data[raw + 3] == 0 : (raw + 4) % unit == 0);
                where = starts ? 0 : relative && later ? 1 : in ? 2 : 3;
            }
            counts[type][strings ? 1 : 0][section ? 1 : 0][where] += 1;
            code[type][strings ? 1 : 0][section ? 1 : 0][where] += (sections[rela->sh_info].sh_flags & SHF_EXECINSTR) != 0 ? 1 : 0;
        }
    }
    free(sections);
}

static void file(const char* path)
{
    const int descriptor = open(path, O_RDONLY | O_CLOEXEC);
    struct stat status;
    if (descriptor >= 0 && fstat(descriptor, &status) == 0 && status.st_size > 8)
    {
        const uint64_t size = (uint64_t)status.st_size;
        const uint8_t* bytes = mmap(0, size, PROT_READ, MAP_PRIVATE, descriptor, 0);
        if (bytes != MAP_FAILED)
        {
            if (memcmp(bytes, ARMAG, SARMAG) == 0)
            {
                for (uint64_t at = SARMAG; at + sizeof(struct ar_hdr) <= size;)
                {
                    char length[11] = { 0 };
                    memcpy(length, bytes + at + offsetof(struct ar_hdr, ar_size), 10);
                    const uint64_t member = strtoull(length, 0, 10);
                    at += sizeof(struct ar_hdr);
                    if (member <= size - at)
                    {
                        // A member is on an even offset, not on 8.
                        uint8_t* copy = malloc(member + 1);
                        memcpy(copy, bytes + at, member);
                        object(copy, member);
                        free(copy);
                    }
                    at += member + (member & 1);
                }
            }
            else
            {
                object(bytes, size);
            }
            munmap((void*)bytes, size);
        }
    }
    if (descriptor >= 0)
    {
        close(descriptor);
    }
}

int main(void)
{
    static const char* const where[2][4] = {
        { "at-symbol", "at-symbol,immediate", "inside", "outside" },
        { "S+A-starts-an-entry", "S+A+4-starts-an-entry", "S+A-inside-an-entry", "S+A-outside" },
    };
    char path[4096];
    while (fgets(path, sizeof(path), stdin) != 0)
    {
        path[strcspn(path, "\n")] = 0;
        file(path);
    }
    printf("objects %llu\n", (unsigned long long)objects);
    for (uint32_t type = 0; type < 64; type += 1)
    {
        for (uint32_t strings = 0; strings < 2; strings += 1)
        {
            for (uint32_t section = 0; section < 2; section += 1)
            {
                for (uint32_t w = 0; w < 4; w += 1)
                {
                    const uint64_t n = counts[type][strings][section][w];
                    if (n != 0)
                    {
                        printf("type %u\t%s\t%s\t%s\t%llu\tin-code %llu\n", type, strings != 0 ? "strings" : "constants", section != 0 ? "section-symbol" : "own-symbol", where[section][w], (unsigned long long)n, (unsigned long long)code[type][strings][section][w]);
                    }
                }
            }
        }
    }
    return 0;
}
