// Check the relocatable-object contract, outside the timed interval.
// The wavefront writer uses one .text section and DWARF32 pcrel sdata4.
#include <elf.h>
#include <inttypes.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum
{
    CAP = 64 << 20,
    MAX = 32768
};
static unsigned char file[CAP] __attribute__((aligned(64)));
static size_t size;
static const char* path;
static Elf64_Ehdr header;
static char expected[MAX][64], actual[MAX][64];
typedef struct Range Range;
struct Range
{
    uint64_t start, length;
};
static Range functions[MAX], frames[MAX];

static void check(bool ok, const char* why)
{
    if (!ok)
    {
        fprintf(stderr, "object: %s %s\n", path, why);
        exit(2);
    }
}
static const unsigned char* bytes(uint64_t start, uint64_t count)
{
    check(start <= size && count <= size - start, "truncated");
    return file + start;
}
static Elf64_Shdr section(unsigned i)
{
    Elf64_Shdr h;
    check(i < header.e_shnum, "section index");
    memcpy(&h, bytes(header.e_shoff + sizeof(h) * i, sizeof(h)), sizeof(h));
    return h;
}
static const char* string(Elf64_Shdr table, unsigned i)
{
    const char* s = (const char*)bytes(table.sh_offset, table.sh_size);
    check(i < table.sh_size && memchr(s + i, 0, table.sh_size - i), "string");
    return s + i;
}
static uint32_t word(uint64_t pos)
{
    uint32_t v;
    memcpy(&v, bytes(pos, 4), 4);
    return v;
}
static int compare_name(const void* a, const void* b)
{
    return strcmp(a, b);
}
static int compare_range(const void* x, const void* y)
{
    const Range* a = x;
    const Range* b = y;
    return a->start < b->start ? -1 : a->start > b->start;
}
static unsigned read_ids(const char* ids)
{
    FILE* f = fopen(ids, "r");
    check(f != NULL, ids);
    char name[64];
    unsigned n = 0;
    while (fscanf(f, "%*u%63s%*u%*u%*u%*u", name) == 1)
    {
        check(n < MAX && snprintf(expected[n], 64, "b_%s", name) < 64, "selection");
        ++n;
    }
    check(n && feof(f), "missing names");
    fclose(f);
    return n;
}
int main(int argc, char** argv)
{
    path = argc > 1 ? argv[1] : "";
    check(argc == 3, "usage: object module.o module.ids");
    unsigned n = read_ids(argv[2]);
    FILE* f = fopen(path, "rb");
    check(f != NULL, "open");
    size = fread(file, 1, CAP, f);
    check(feof(f), "size");
    fclose(f);
    memcpy(&header, bytes(0, sizeof(header)), sizeof(header));
    check(!memcmp(header.e_ident, ELFMAG, SELFMAG) && header.e_ident[EI_CLASS] == ELFCLASS64 && header.e_ident[EI_DATA] == ELFDATA2LSB &&
              header.e_machine == EM_X86_64 && header.e_type == ET_REL && header.e_shentsize == sizeof(Elf64_Shdr),
          "ELF64 ET_REL");
    Elf64_Shdr names = section(header.e_shstrndx);
    unsigned text = 0, unwind = 0, rela = 0, sym = 0;
    uint64_t relocs = 0;
    for (unsigned j = 1; j < header.e_shnum; ++j)
    {
        Elf64_Shdr h = section(j);
        const char* s = string(names, h.sh_name);
        if (!strcmp(s, ".text"))
        {
            text = j;
        }
        if (!strcmp(s, ".eh_frame"))
        {
            unwind = j;
        }
        if (!strcmp(s, ".rela.eh_frame"))
        {
            rela = j;
        }
        if (!strcmp(s, ".symtab"))
        {
            sym = j;
        }
        if (!strcmp(s, ".rela.text"))
        {
            relocs = h.sh_size / sizeof(Elf64_Rela);
        }
    }
    check(text && unwind && rela && sym, "sections");
    Elf64_Shdr code = section(text), eh = section(unwind), r = section(rela), t = section(sym);
    check(code.sh_flags & SHF_EXECINSTR, "text flags");
    bytes(code.sh_offset, code.sh_size);
    Elf64_Shdr str = section(t.sh_link);
    check(t.sh_entsize == sizeof(Elf64_Sym) && t.sh_size % sizeof(Elf64_Sym) == 0, "symbol table");
    const Elf64_Sym* syms = (const Elf64_Sym*)bytes(t.sh_offset, t.sh_size);
    unsigned total = t.sh_size / sizeof(Elf64_Sym), seen = 0;
    uint64_t body = 0;
    for (unsigned j = 1; j < total; ++j)
    {
        const Elf64_Sym* s = syms + j;
        if (s->st_shndx && ELF64_ST_TYPE(s->st_info) == STT_FUNC)
        {
            check(seen < n && s->st_shndx == text && ELF64_ST_BIND(s->st_info) == STB_GLOBAL && s->st_size && s->st_value < code.sh_size &&
                      s->st_size <= code.sh_size - s->st_value,
                  "function");
            const char* name = string(str, s->st_name);
            check(strlen(name) < 64, "symbol length");
            strcpy(actual[seen], name);
            functions[seen++] = (Range){s->st_value, s->st_size};
            body += s->st_size;
        }
    }
    check(seen == n, "function count");
    qsort(expected, n, 64, compare_name);
    qsort(actual, n, 64, compare_name);
    check(r.sh_info == unwind && r.sh_link == sym && r.sh_size == n * sizeof(Elf64_Rela), "FDE relocation count");
    const Elf64_Rela* refs = (const Elf64_Rela*)bytes(r.sh_offset, r.sh_size);
    uint64_t pos = 0, offset = eh.sh_offset;
    unsigned count = 0;
    while (pos < eh.sh_size)
    {
        uint32_t len = word(offset + pos);
        check(len >= 4 && pos + 4 + len <= eh.sh_size, "frame length");
        if (word(offset + pos + 4))
        {
            check(count < n && len >= 12, "FDE");
            const Elf64_Rela* rel = refs + count;
            uint64_t target = ELF64_R_SYM(rel->r_info);
            check(rel->r_offset == pos + 8 && ELF64_R_TYPE(rel->r_info) == R_X86_64_PC32 && target < total && syms[target].st_shndx == text, "FDE target");
            frames[count++] = (Range){syms[target].st_value + rel->r_addend, word(offset + pos + 12)};
        }
        pos += 4 + len;
    }
    check(count == n, "FDE count");
    qsort(functions, n, sizeof(Range), compare_range);
    qsort(frames, n, sizeof(Range), compare_range);
    for (unsigned j = 0; j < n; ++j)
    {
        check(!strcmp(expected[j], actual[j]), expected[j]);
        check(!j || functions[j - 1].start + functions[j - 1].length <= functions[j].start, "overlap");
        check(frames[j].start == functions[j].start && frames[j].length == functions[j].length, "FDE range");
    }
    printf("%s\t%u\t%u\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%zu\n", path, n, count, body, code.sh_size, relocs, size);
    return 0;
}
