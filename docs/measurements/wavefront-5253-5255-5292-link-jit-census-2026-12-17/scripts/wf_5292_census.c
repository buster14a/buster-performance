// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Standalone ELF64 .rela.text / #5292 static-call & #5255 external-symbol census tool.
#define _GNU_SOURCE
#include <elf.h>
#include <errno.h>
#include <fcntl.h>
#include <inttypes.h>
#include <limits.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

typedef struct CensusStats CensusStats;
struct CensusStats
{
    uint64_t obj_count;
    uint64_t obj_bytes;
    uint64_t text_bytes;
    uint64_t rodata_bytes;
    uint64_t data_bytes;
    uint64_t bss_bytes;
    uint64_t rela_text_total;
    uint64_t rela_data_total;
    uint64_t fold_local_func_plt32;
    uint64_t fold_local_func_pc32;
    uint64_t fold_local_nonfunc;
    uint64_t fold_local_sec_text;
    uint64_t fold_total;
    uint64_t fold_backward;
    uint64_t fold_forward;
    uint64_t fold_addend_m4;
    uint64_t fold_out_of_range;
    uint64_t surv_global_text_rel;
    uint64_t surv_weak_text_rel;
    uint64_t surv_local_nontext_rel;
    uint64_t surv_global_nontext_rel;
    uint64_t surv_undef_rel;
    uint64_t surv_other_rel;
    uint64_t emptied_rela_objs;
    uint64_t bytes_saved_exact;
    uint64_t tls_relocs_total;
    uint64_t init_array_bytes;
    uint64_t fini_array_bytes;
};

typedef struct SymEntry SymEntry;
struct SymEntry
{
    char* name;
    bool defined;
    bool ref_text_call;   // PLT32/PC32 in .rela.text
    bool ref_text_data;   // non-call / GOTPCREL / ABS64 / PC32 in .rela.text
    bool ref_data;        // referenced in .rela.data
    bool ref_tls;         // TLS relocation
    uint8_t st_type;
    uint8_t st_bind;
};

typedef struct SymTable SymTable;
struct SymTable
{
    SymEntry* entries;
    uint32_t count;
    uint32_t cap;
};

static uint32_t symtab_find_or_add(SymTable* t, const char* name)
{
    uint32_t idx = UINT32_MAX;
    for (uint32_t i = 0u; i < t->count; i += 1u)
    {
        if (strcmp(t->entries[i].name, name) == 0)
        {
            idx = i;
            break;
        }
    }
    if (idx == UINT32_MAX)
    {
        if (t->count == t->cap)
        {
            const uint32_t ncap = t->cap == 0u ? 1024u : t->cap * 2u;
            SymEntry* const ne = realloc(t->entries, (size_t)ncap * sizeof(SymEntry));
            if (ne == NULL)
            {
                fprintf(stderr, "oom\n");
                exit(1);
            }
            t->entries = ne;
            t->cap = ncap;
        }
        idx = t->count++;
        memset(&t->entries[idx], 0, sizeof(SymEntry));
        t->entries[idx].name = strdup(name);
    }
    return idx;
}

static bool analyze_object(const char* path, CensusStats* tot, SymTable* syms_out, bool per_file)
{
    bool ok = false;
    const int fd = open(path, O_RDONLY);
    struct stat st;
    if (fd >= 0 && fstat(fd, &st) == 0 && st.st_size >= (off_t)sizeof(Elf64_Ehdr))
    {
        const size_t fsz = (size_t)st.st_size;
        uint8_t* const buf = mmap(NULL, fsz, PROT_READ, MAP_PRIVATE, fd, 0);
        if (buf != MAP_FAILED)
        {
            const Elf64_Ehdr* const eh = (const Elf64_Ehdr*)buf;
            if (memcmp(eh->e_ident, ELFMAG, SELFMAG) == 0 && eh->e_ident[EI_CLASS] == ELFCLASS64 &&
                eh->e_shoff != 0u && eh->e_shoff + (uint64_t)eh->e_shnum * eh->e_shentsize <= fsz)
            {
                const Elf64_Shdr* const sh = (const Elf64_Shdr*)(buf + eh->e_shoff);
                const char* shstr = NULL;
                size_t shstr_sz = 0u;
                if (eh->e_shstrndx < eh->e_shnum)
                {
                    shstr = (const char*)(buf + sh[eh->e_shstrndx].sh_offset);
                    shstr_sz = sh[eh->e_shstrndx].sh_size;
                }

                uint32_t sh_text = UINT32_MAX;
                uint32_t sh_rela_text = UINT32_MAX;
                uint32_t sh_rela_data = UINT32_MAX;
                uint32_t sh_symtab = UINT32_MAX;

                CensusStats cur = { 0 };
                cur.obj_count = 1u;
                cur.obj_bytes = fsz;

                for (uint32_t i = 0u; i < eh->e_shnum; i += 1u)
                {
                    const char* sname = (shstr != NULL && sh[i].sh_name < shstr_sz) ? (shstr + sh[i].sh_name) : "";
                    if (strcmp(sname, ".text") == 0)
                    {
                        sh_text = i;
                        cur.text_bytes += sh[i].sh_size;
                    }
                    else if (strcmp(sname, ".rodata") == 0)
                    {
                        cur.rodata_bytes += sh[i].sh_size;
                    }
                    else if (strcmp(sname, ".data") == 0)
                    {
                        cur.data_bytes += sh[i].sh_size;
                    }
                    else if (strcmp(sname, ".bss") == 0)
                    {
                        cur.bss_bytes += sh[i].sh_size;
                    }
                    else if (strcmp(sname, ".rela.text") == 0)
                    {
                        sh_rela_text = i;
                    }
                    else if (strcmp(sname, ".rela.data") == 0)
                    {
                        sh_rela_data = i;
                    }
                    else if (sh[i].sh_type == SHT_SYMTAB)
                    {
                        sh_symtab = i;
                    }
                    else if (strcmp(sname, ".init_array") == 0 || strncmp(sname, ".init_array.", 12) == 0)
                    {
                        cur.init_array_bytes += sh[i].sh_size;
                    }
                    else if (strcmp(sname, ".fini_array") == 0 || strncmp(sname, ".fini_array.", 12) == 0)
                    {
                        cur.fini_array_bytes += sh[i].sh_size;
                    }
                }

                const Elf64_Sym* symtab = NULL;
                uint32_t nsyms = 0u;
                const char* strtab = NULL;
                size_t strtab_sz = 0u;
                if (sh_symtab != UINT32_MAX && sh[sh_symtab].sh_entsize == sizeof(Elf64_Sym))
                {
                    symtab = (const Elf64_Sym*)(buf + sh[sh_symtab].sh_offset);
                    nsyms = (uint32_t)(sh[sh_symtab].sh_size / sizeof(Elf64_Sym));
                    const uint32_t str_idx = sh[sh_symtab].sh_link;
                    if (str_idx < eh->e_shnum)
                    {
                        strtab = (const char*)(buf + sh[str_idx].sh_offset);
                        strtab_sz = sh[str_idx].sh_size;
                    }
                }

                if (syms_out != NULL && symtab != NULL && strtab != NULL)
                {
                    for (uint32_t si = 1u; si < nsyms; si += 1u)
                    {
                        const Elf64_Sym* const s = symtab + si;
                        const uint8_t bind = ELF64_ST_BIND(s->st_info);
                        if ((bind == STB_GLOBAL || bind == STB_WEAK) && s->st_shndx != SHN_UNDEF && s->st_name < strtab_sz)
                        {
                            const char* nm = strtab + s->st_name;
                            if (nm[0] != '\0')
                            {
                                const uint32_t ti = symtab_find_or_add(syms_out, nm);
                                syms_out->entries[ti].defined = true;
                            }
                        }
                    }
                }

                if (sh_rela_text != UINT32_MAX && symtab != NULL)
                {
                    const Elf64_Rela* const relas = (const Elf64_Rela*)(buf + sh[sh_rela_text].sh_offset);
                    const uint32_t nrel = (uint32_t)(sh[sh_rela_text].sh_size / sizeof(Elf64_Rela));
                    cur.rela_text_total = nrel;
                    for (uint32_t ri = 0u; ri < nrel; ri += 1u)
                    {
                        const Elf64_Rela* const r = relas + ri;
                        const uint32_t sym_i = (uint32_t)ELF64_R_SYM(r->r_info);
                        const uint32_t rtype = (uint32_t)ELF64_R_TYPE(r->r_info);
                        if (rtype == R_X86_64_TPOFF32 || rtype == R_X86_64_GOTTPOFF ||
                            rtype == R_X86_64_TLSGD || rtype == R_X86_64_TLSLD ||
                            rtype == R_X86_64_DTPOFF32 || rtype == R_X86_64_TPOFF64)
                        {
                            cur.tls_relocs_total += 1u;
                        }
                        if (sym_i >= nsyms)
                        {
                            cur.surv_other_rel += 1u;
                            continue;
                        }
                        const Elf64_Sym* const s = symtab + sym_i;
                        const uint8_t bind = ELF64_ST_BIND(s->st_info);
                        const uint8_t stype = ELF64_ST_TYPE(s->st_info);
                        const bool is_pc_rel = (rtype == R_X86_64_PLT32 || rtype == R_X86_64_PC32);

                        if (syms_out != NULL && s->st_shndx == SHN_UNDEF && strtab != NULL && s->st_name < strtab_sz)
                        {
                            const char* nm = strtab + s->st_name;
                            if (nm[0] != '\0')
                            {
                                const uint32_t ti = symtab_find_or_add(syms_out, nm);
                                if (rtype == R_X86_64_PLT32)
                                {
                                    syms_out->entries[ti].ref_text_call = true;
                                }
                                else if (rtype == R_X86_64_TPOFF32 || rtype == R_X86_64_GOTTPOFF ||
                                         rtype == R_X86_64_TLSGD || rtype == R_X86_64_TLSLD)
                                {
                                    syms_out->entries[ti].ref_tls = true;
                                }
                                else
                                {
                                    syms_out->entries[ti].ref_text_data = true;
                                }
                                syms_out->entries[ti].st_type = stype;
                                syms_out->entries[ti].st_bind = bind;
                            }
                        }

                        if (is_pc_rel && bind == STB_LOCAL && sh_text != UINT32_MAX && s->st_shndx == sh_text)
                        {
                            const int64_t disp = (int64_t)s->st_value + r->r_addend - (int64_t)r->r_offset;
                            if (disp >= INT32_MIN && disp <= INT32_MAX)
                            {
                                cur.fold_total += 1u;
                                if (stype == STT_SECTION)
                                {
                                    cur.fold_local_sec_text += 1u;
                                }
                                else if (stype == STT_FUNC)
                                {
                                    if (rtype == R_X86_64_PLT32)
                                    {
                                        cur.fold_local_func_plt32 += 1u;
                                    }
                                    else
                                    {
                                        cur.fold_local_func_pc32 += 1u;
                                    }
                                }
                                else
                                {
                                    cur.fold_local_nonfunc += 1u;
                                }
                                if (s->st_value <= r->r_offset)
                                {
                                    cur.fold_backward += 1u;
                                }
                                else
                                {
                                    cur.fold_forward += 1u;
                                }
                                if (r->r_addend == -4)
                                {
                                    cur.fold_addend_m4 += 1u;
                                }
                            }
                            else
                            {
                                cur.fold_out_of_range += 1u;
                                cur.surv_other_rel += 1u;
                            }
                        }
                        else if (s->st_shndx == SHN_UNDEF)
                        {
                            cur.surv_undef_rel += 1u;
                        }
                        else if (is_pc_rel && sh_text != UINT32_MAX && s->st_shndx == sh_text)
                        {
                            if (bind == STB_WEAK)
                            {
                                cur.surv_weak_text_rel += 1u;
                            }
                            else
                            {
                                cur.surv_global_text_rel += 1u;
                            }
                        }
                        else if (is_pc_rel && s->st_shndx != SHN_UNDEF && s->st_shndx != sh_text)
                        {
                            if (bind == STB_LOCAL)
                            {
                                cur.surv_local_nontext_rel += 1u;
                            }
                            else
                            {
                                cur.surv_global_nontext_rel += 1u;
                            }
                        }
                        else
                        {
                            cur.surv_other_rel += 1u;
                        }
                    }
                    if (nrel > 0u && cur.fold_total == nrel)
                    {
                        cur.emptied_rela_objs = 1u;
                    }
                }

                if (sh_rela_data != UINT32_MAX && symtab != NULL)
                {
                    const Elf64_Rela* const relas = (const Elf64_Rela*)(buf + sh[sh_rela_data].sh_offset);
                    const uint32_t nrel = (uint32_t)(sh[sh_rela_data].sh_size / sizeof(Elf64_Rela));
                    cur.rela_data_total = nrel;
                    if (syms_out != NULL && strtab != NULL)
                    {
                        for (uint32_t ri = 0u; ri < nrel; ri += 1u)
                        {
                            const uint32_t sym_i = (uint32_t)ELF64_R_SYM(relas[ri].r_info);
                            if (sym_i < nsyms && symtab[sym_i].st_shndx == SHN_UNDEF && symtab[sym_i].st_name < strtab_sz)
                            {
                                const char* nm = strtab + symtab[sym_i].st_name;
                                if (nm[0] != '\0')
                                {
                                    const uint32_t ti = symtab_find_or_add(syms_out, nm);
                                    syms_out->entries[ti].ref_data = true;
                                }
                            }
                        }
                    }
                }

                cur.bytes_saved_exact = cur.fold_total * sizeof(Elf64_Rela);

                if (per_file)
                {
                    printf("%s\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\n",
                           path, cur.obj_bytes, cur.text_bytes, cur.rela_text_total, cur.fold_total,
                           cur.fold_backward, cur.fold_forward, cur.bytes_saved_exact);
                }

                tot->obj_count += cur.obj_count;
                tot->obj_bytes += cur.obj_bytes;
                tot->text_bytes += cur.text_bytes;
                tot->rodata_bytes += cur.rodata_bytes;
                tot->data_bytes += cur.data_bytes;
                tot->bss_bytes += cur.bss_bytes;
                tot->rela_text_total += cur.rela_text_total;
                tot->rela_data_total += cur.rela_data_total;
                tot->fold_local_func_plt32 += cur.fold_local_func_plt32;
                tot->fold_local_func_pc32 += cur.fold_local_func_pc32;
                tot->fold_local_nonfunc += cur.fold_local_nonfunc;
                tot->fold_local_sec_text += cur.fold_local_sec_text;
                tot->fold_total += cur.fold_total;
                tot->fold_backward += cur.fold_backward;
                tot->fold_forward += cur.fold_forward;
                tot->fold_addend_m4 += cur.fold_addend_m4;
                tot->fold_out_of_range += cur.fold_out_of_range;
                tot->surv_global_text_rel += cur.surv_global_text_rel;
                tot->surv_weak_text_rel += cur.surv_weak_text_rel;
                tot->surv_local_nontext_rel += cur.surv_local_nontext_rel;
                tot->surv_global_nontext_rel += cur.surv_global_nontext_rel;
                tot->surv_undef_rel += cur.surv_undef_rel;
                tot->surv_other_rel += cur.surv_other_rel;
                tot->emptied_rela_objs += cur.emptied_rela_objs;
                tot->bytes_saved_exact += cur.bytes_saved_exact;
                tot->tls_relocs_total += cur.tls_relocs_total;
                tot->init_array_bytes += cur.init_array_bytes;
                tot->fini_array_bytes += cur.fini_array_bytes;
                ok = true;
            }
            munmap(buf, fsz);
        }
    }
    if (fd >= 0)
    {
        close(fd);
    }
    return ok;
}

int main(int argc, char** argv)
{
    int rc = 0;
    const char* label = "corpus";
    const char* list_path = NULL;
    const char* ext_out = NULL;
    bool per_file = false;
    bool print_header = false;
    bool jit_boundary = false;

    int first_obj = argc;
    for (int i = 1; i < argc; i += 1)
    {
        if (strcmp(argv[i], "--label") == 0 && i + 1 < argc)
        {
            label = argv[++i];
        }
        else if (strcmp(argv[i], "--list") == 0 && i + 1 < argc)
        {
            list_path = argv[++i];
        }
        else if (strcmp(argv[i], "--ext-out") == 0 && i + 1 < argc)
        {
            ext_out = argv[++i];
            jit_boundary = true;
        }
        else if (strcmp(argv[i], "--per-file") == 0)
        {
            per_file = true;
        }
        else if (strcmp(argv[i], "--header") == 0)
        {
            print_header = true;
        }
        else if (strcmp(argv[i], "--jit-boundary") == 0)
        {
            jit_boundary = true;
        }
        else if (strcmp(argv[i], "--") == 0)
        {
            first_obj = i + 1;
            break;
        }
        else
        {
            first_obj = i;
            break;
        }
    }

    if (print_header)
    {
        printf("corpus\tobjs\tobj_bytes\ttext_bytes\trela_text\tfold_total\tfold_pct\tfold_plt32\tfold_pc32\tfold_nonfunc\tfold_sectext\tfold_bwd\tfold_fwd\tfold_bwd_pct\tfold_add_m4\tfold_oor\tsurv_glob_text\tsurv_weak_text\tsurv_loc_nontext\tsurv_glob_nontext\tsurv_undef\tsurv_other\trela_data\tbytes_saved\tbytes_saved_pct\temptied_objs\ttls_relocs\tinit_fini_bytes\n");
    }

    CensusStats tot = { 0 };
    SymTable symtab = { 0 };
    SymTable* const st_ptr = jit_boundary ? &symtab : NULL;

    if (list_path != NULL)
    {
        FILE* const fp = fopen(list_path, "r");
        if (fp == NULL)
        {
            fprintf(stderr, "cannot open list %s: %s\n", list_path, strerror(errno));
            rc = 1;
        }
        else
        {
            char line[PATH_MAX];
            while (fgets(line, sizeof(line), fp) != NULL)
            {
                size_t n = strlen(line);
                while (n > 0u && (line[n - 1u] == '\n' || line[n - 1u] == '\r'))
                {
                    line[--n] = '\0';
                }
                if (n > 0u && !analyze_object(line, &tot, st_ptr, per_file))
                {
                    fprintf(stderr, "failed to analyze %s\n", line);
                    rc = 1;
                }
            }
            fclose(fp);
        }
    }

    for (int i = first_obj; i < argc; i += 1)
    {
        if (!analyze_object(argv[i], &tot, st_ptr, per_file))
        {
            fprintf(stderr, "failed to analyze %s\n", argv[i]);
            rc = 1;
        }
    }

    if (rc == 0 && !per_file)
    {
        const double fold_pct = tot.rela_text_total > 0u ? (100.0 * (double)tot.fold_total / (double)tot.rela_text_total) : 0.0;
        const double bwd_pct = tot.fold_total > 0u ? (100.0 * (double)tot.fold_backward / (double)tot.fold_total) : 0.0;
        const double save_pct = tot.obj_bytes > 0u ? (100.0 * (double)tot.bytes_saved_exact / (double)tot.obj_bytes) : 0.0;
        printf("%s\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%.2f\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%.2f\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%.2f\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\n",
               label, tot.obj_count, tot.obj_bytes, tot.text_bytes, tot.rela_text_total, tot.fold_total, fold_pct,
               tot.fold_local_func_plt32, tot.fold_local_func_pc32, tot.fold_local_nonfunc, tot.fold_local_sec_text,
               tot.fold_backward, tot.fold_forward, bwd_pct, tot.fold_addend_m4, tot.fold_out_of_range,
               tot.surv_global_text_rel, tot.surv_weak_text_rel, tot.surv_local_nontext_rel, tot.surv_global_nontext_rel,
               tot.surv_undef_rel, tot.surv_other_rel, tot.rela_data_total, tot.bytes_saved_exact, save_pct,
               tot.emptied_rela_objs, tot.tls_relocs_total, tot.init_array_bytes + tot.fini_array_bytes);
    }

    if (rc == 0 && jit_boundary)
    {
        uint32_t ext_total = 0u;
        uint32_t ext_call_only = 0u;
        uint32_t ext_data_or_addr = 0u;
        uint32_t ext_in_data_sec = 0u;
        uint32_t ext_tls = 0u;
        FILE* ef = ext_out != NULL ? fopen(ext_out, "w") : NULL;
        for (uint32_t i = 0u; i < symtab.count; i += 1u)
        {
            const SymEntry* const e = symtab.entries + i;
            if (!e->defined)
            {
                ext_total += 1u;
                if (e->ref_tls)
                {
                    ext_tls += 1u;
                }
                if (e->ref_data)
                {
                    ext_in_data_sec += 1u;
                }
                if (e->ref_text_data || e->ref_data)
                {
                    ext_data_or_addr += 1u;
                }
                else if (e->ref_text_call)
                {
                    ext_call_only += 1u;
                }
                if (ef != NULL)
                {
                    fprintf(ef, "%s\tcall=%u\ttext_data=%u\tdata_sec=%u\ttls=%u\n",
                            e->name, (unsigned)e->ref_text_call, (unsigned)e->ref_text_data,
                            (unsigned)e->ref_data, (unsigned)e->ref_tls);
                }
            }
        }
        if (ef != NULL)
        {
            fclose(ef);
        }
        fprintf(stderr, "JIT_BOUNDARY\t%s\text_total=%u\tcall_only=%u\tdata_or_addr=%u\tin_data_sec=%u\ttls_syms=%u\ttls_relocs=%" PRIu64 "\tinit_fini_bytes=%" PRIu64 "\n",
                label, ext_total, ext_call_only, ext_data_or_addr, ext_in_data_sec, ext_tls,
                tot.tls_relocs_total, tot.init_array_bytes + tot.fini_array_bytes);
    }

    for (uint32_t i = 0u; i < symtab.count; i += 1u)
    {
        free(symtab.entries[i].name);
    }
    free(symtab.entries);
    return rc;
}
