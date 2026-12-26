// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Equalize *measured low addresses*, even when the code under test moved
// functions past one another. Only insert trap padding outside functions.
// Relink after each fix and always finish with wf_bench --check-placements.
#include <elf.h>
#include "read.h"

static const char* const watch[] = {
    "wf_eval_expr", "wf_lower_function_body_fast", "wf_lex_tile_core",
    "wf_pp_expand_raw_to_tile", "wf_encode_flush", "wf_handle_directive",
    "wf_warp_inactive_if"
};
enum { Count = sizeof(watch) / sizeof(*watch) };

// For the locally linked test binaries only.
static void find(const char* path, uint64_t* addr)
{
    FILE* f = file_at("rb", "%s", path);
    insist(fseek(f, 0, SEEK_END) == 0, path);
    const long n = ftell(f);
    insist(n > (long)sizeof(Elf64_Ehdr) && n < 128 * 1024 * 1024, path);
    rewind(f);
    char* buf = malloc(n);
    insist(buf != NULL && fread(buf, 1, n, f) == (size_t)n, path);
    fclose(f);
    const Elf64_Ehdr* header = (Elf64_Ehdr*)buf;
    insist(!memcmp(header->e_ident, ELFMAG, 4) && header->e_machine == EM_X86_64 && header->e_type == ET_EXEC, "ELF");
    insist(header->e_shoff + header->e_shnum * sizeof(Elf64_Shdr) <= (uint64_t)n, "sections");
    const Elf64_Shdr* table = (Elf64_Shdr*)(buf + header->e_shoff);
    for (unsigned i = 0u; i < header->e_shnum; ++i)
    {
        if (table[i].sh_type == SHT_SYMTAB)
        {
            const Elf64_Shdr* sec = table + i;
            insist(sec->sh_link < header->e_shnum && sec->sh_offset + sec->sh_size <= (uint64_t)n, "symtab");
            const Elf64_Shdr* names = table + sec->sh_link;
            insist(names->sh_offset + names->sh_size <= (uint64_t)n, "strtab");
            const Elf64_Sym* syms = (const Elf64_Sym*)(buf + sec->sh_offset);
            for (unsigned j = 0u; j < sec->sh_size / sizeof(*syms); ++j)
            {
                const Elf64_Sym sym = syms[j];
                if (ELF64_ST_TYPE(sym.st_info) == STT_FUNC && sym.st_name < names->sh_size)
                {
                    for (int k = 0; k < Count; ++k)
                    {
                        if (!strcmp(buf + names->sh_offset + sym.st_name, watch[k]))
                        {
                            insist(addr[k] == 0 && sym.st_value != 0, "function definition");
                            addr[k] = sym.st_value;
                        }
                    }
                }
            }
        }
    }
    free(buf);
    for (int i = 0; i < Count; ++i)
    {
        insist(addr[i] != 0, watch[i]);
    }
}

int main(int argc, char** argv)
{
    insist(argc == 5, "align BASE HEAD input.s output.s");
    uint64_t base[Count] = { 0 };
    uint64_t head[Count] = { 0 };
    find(argv[1], base);
    find(argv[2], head);
    int target = -1;
    for (int k = 0; k < Count; ++k)
    {
        if (((base[k] ^ head[k]) & 4095u) && (target < 0 || head[k] < head[target]))
        {
            target = k;
        }
    }
    if (target >= 0)
    {
        const unsigned delta = (unsigned)((base[target] - head[target]) & 4095u);
        fprintf(stdout, "%s\t%s\t%lx\t%lx\t%u\n", argv[2], watch[target], head[target], base[target], delta);
        FILE* input = file_at("r", "%s", argv[3]);
        FILE* output = file_at("w", "%s", argv[4]);
        char* line = NULL;
        size_t capacity = 0u;
        int matches = 0;
        while (getline(&line, &capacity, input) > 0)
        {
            // Insert between p2align and the function's .type. A sub-line
            // patchable entry retains its original run of nops at the label.
            char name[256];
            if (sscanf(line, " .type %255[^,]", name) == 1 && !strcmp(name, watch[target]))
            {
                fprintf(output, "\t.space\t%u, 0xcc\n", delta);
                ++matches;
            }
            fputs(line, output);
        }
        insist(matches == 1 && feof(input) && !fclose(input) && !fclose(output), "align assembly");
        free(line);
    }
    return target < 0 ? 0 : 3;
}
