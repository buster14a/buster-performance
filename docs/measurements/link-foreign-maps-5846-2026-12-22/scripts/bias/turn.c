#include <elf.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(int argc, char** argv)
{
    static unsigned char d[1 << 20];
    FILE* f = fopen(argv[1], "rb");
    size_t n = fread(d, 1, sizeof d, f);
    fclose(f);
    Elf64_Ehdr* e = (Elf64_Ehdr*)d;
    Elf64_Shdr* s = (Elf64_Shdr*)(d + e->e_shoff);
    for (int i = 0; i < e->e_shnum; i += 1)
        if (s[i].sh_type == SHT_RELA)
        {
            Elf64_Sym* t = (Elf64_Sym*)(d + s[s[i].sh_link].sh_offset);
            Elf64_Rela* r = (Elf64_Rela*)(d + s[i].sh_offset);
            for (size_t k = 0; k < s[i].sh_size / sizeof *r; k += 1)
            {
                Elf64_Sym* y = &t[ELF64_R_SYM(r[k].r_info)];
                if (y->st_shndx < e->e_shnum && y->st_shndx && s[y->st_shndx].sh_flags & SHF_MERGE)
                {
                    r[k].r_addend += (long)y->st_value;
                    y->st_value = 0;
                    y->st_info = ELF64_ST_INFO(STB_LOCAL, STT_SECTION);
                    y->st_name = 0;
                }
            }
        }
    f = fopen(argv[2], "wb");
    fwrite(d, 1, n, f);
    fclose(f);
    return argc != 3;
}
