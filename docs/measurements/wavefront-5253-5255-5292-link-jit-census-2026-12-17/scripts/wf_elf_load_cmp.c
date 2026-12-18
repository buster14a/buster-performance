// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Compare PT_LOAD segments and SHF_ALLOC section contents between two ELF64 executables.
#define _GNU_SOURCE
#include <elf.h>
#include <fcntl.h>
#include <inttypes.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

typedef struct MappedElf MappedElf;
struct MappedElf
{
    uint8_t* buf;
    size_t size;
    int fd;
};

static bool map_elf(const char* path, MappedElf* out)
{
    bool ok = false;
    out->buf = NULL;
    out->size = 0u;
    out->fd = open(path, O_RDONLY);
    struct stat st;
    if (out->fd >= 0 && fstat(out->fd, &st) == 0 && st.st_size >= (off_t)sizeof(Elf64_Ehdr))
    {
        out->size = (size_t)st.st_size;
        void* const p = mmap(NULL, out->size, PROT_READ, MAP_PRIVATE, out->fd, 0);
        if (p != MAP_FAILED)
        {
            out->buf = (uint8_t*)p;
            ok = true;
        }
    }
    return ok;
}

static void unmap_elf(MappedElf* e)
{
    if (e->buf != NULL)
    {
        munmap(e->buf, e->size);
    }
    if (e->fd >= 0)
    {
        close(e->fd);
    }
}

static bool find_section(const MappedElf* e, const char* name, Elf64_Shdr* out)
{
    bool found = false;
    const Elf64_Ehdr* const eh = (const Elf64_Ehdr*)e->buf;
    if (eh->e_shoff != 0u && eh->e_shstrndx < eh->e_shnum)
    {
        const Elf64_Shdr* const sh = (const Elf64_Shdr*)(e->buf + eh->e_shoff);
        const char* const shstr = (const char*)(e->buf + sh[eh->e_shstrndx].sh_offset);
        const size_t shstr_sz = sh[eh->e_shstrndx].sh_size;
        for (uint32_t i = 0u; i < eh->e_shnum; i += 1u)
        {
            if (sh[i].sh_name < shstr_sz && strcmp(shstr + sh[i].sh_name, name) == 0)
            {
                *out = sh[i];
                found = true;
                break;
            }
        }
    }
    return found;
}

int main(int argc, char** argv)
{
    int rc = 1;
    if (argc != 3)
    {
        fprintf(stderr, "usage: %s <exe_a> <exe_b>\n", argv[0]);
    }
    else
    {
        MappedElf a = { 0 };
        MappedElf b = { 0 };
        if (!map_elf(argv[1], &a) || !map_elf(argv[2], &b))
        {
            fprintf(stderr, "failed to map %s or %s\n", argv[1], argv[2]);
        }
        else
        {
            const Elf64_Ehdr* const eha = (const Elf64_Ehdr*)a.buf;
            const Elf64_Ehdr* const ehb = (const Elf64_Ehdr*)b.buf;
            const Elf64_Phdr* const pha = (const Elf64_Phdr*)(a.buf + eha->e_phoff);
            const Elf64_Phdr* const phb = (const Elf64_Phdr*)(b.buf + ehb->e_phoff);

            uint32_t load_a = 0u;
            uint32_t load_b = 0u;
            bool load_eq = (eha->e_entry == ehb->e_entry);
            uint64_t total_load_bytes = 0u;
            uint64_t diff_bytes = 0u;

            Elf64_Shdr build_id_a = { 0 };
            Elf64_Shdr build_id_b = { 0 };
            const bool has_bid_a = find_section(&a, ".note.gnu.build-id", &build_id_a);
            const bool has_bid_b = find_section(&b, ".note.gnu.build-id", &build_id_b);

            for (uint32_t i = 0u; i < eha->e_phnum; i += 1u)
            {
                if (pha[i].p_type == PT_LOAD)
                {
                    load_a += 1u;
                }
            }
            for (uint32_t i = 0u; i < ehb->e_phnum; i += 1u)
            {
                if (phb[i].p_type == PT_LOAD)
                {
                    load_b += 1u;
                }
            }
            if (load_a != load_b)
            {
                load_eq = false;
            }
            else
            {
                uint32_t ia = 0u;
                uint32_t ib = 0u;
                for (uint32_t k = 0u; k < load_a; k += 1u)
                {
                    while (pha[ia].p_type != PT_LOAD)
                    {
                        ia += 1u;
                    }
                    while (phb[ib].p_type != PT_LOAD)
                    {
                        ib += 1u;
                    }
                    const Elf64_Phdr* const pa = pha + ia++;
                    const Elf64_Phdr* const pb = phb + ib++;
                    if (pa->p_vaddr != pb->p_vaddr || pa->p_filesz != pb->p_filesz ||
                        pa->p_memsz != pb->p_memsz || pa->p_flags != pb->p_flags)
                    {
                        load_eq = false;
                        fprintf(stderr, "PT_LOAD[%u] header mismatch: vaddr=0x%" PRIx64 "/0x%" PRIx64 " filesz=%" PRIu64 "/%" PRIu64 "\n",
                                k, pa->p_vaddr, pb->p_vaddr, pa->p_filesz, pb->p_filesz);
                    }
                    else
                    {
                        total_load_bytes += pa->p_filesz;
                        for (uint64_t off = 0u; off < pa->p_filesz; off += 1u)
                        {
                            const uint8_t ba = a.buf[pa->p_offset + off];
                            const uint8_t bb = b.buf[pb->p_offset + off];
                            if (ba != bb)
                            {
                                const uint64_t va = pa->p_vaddr + off;
                                const bool in_bid = has_bid_a && has_bid_b &&
                                                    va >= build_id_a.sh_addr && va < build_id_a.sh_addr + build_id_a.sh_size;
                                if (!in_bid)
                                {
                                    if (diff_bytes == 0u)
                                    {
                                        fprintf(stderr, "PT_LOAD[%u] first diff at vaddr 0x%" PRIx64 ": 0x%02x vs 0x%02x\n",
                                                k, va, ba, bb);
                                    }
                                    diff_bytes += 1u;
                                    load_eq = false;
                                }
                            }
                        }
                    }
                }
            }

            Elf64_Shdr ta = { 0 };
            Elf64_Shdr tb = { 0 };
            bool text_eq = false;
            if (find_section(&a, ".text", &ta) && find_section(&b, ".text", &tb))
            {
                text_eq = (ta.sh_size == tb.sh_size && ta.sh_addr == tb.sh_addr &&
                           memcmp(a.buf + ta.sh_offset, b.buf + tb.sh_offset, ta.sh_size) == 0);
            }

            printf("PT_LOAD_EQ=%s\tTEXT_EQ=%s\tload_segs=%u\tload_bytes=%" PRIu64 "\ttext_bytes=%" PRIu64 "\tdiff_bytes=%" PRIu64 "\tfile_bytes=%" PRIu64 "/%" PRIu64 "\n",
                   load_eq ? "YES" : "NO", text_eq ? "YES" : "NO", load_a, total_load_bytes, ta.sh_size, diff_bytes,
                   (uint64_t)a.size, (uint64_t)b.size);
            rc = (load_eq && text_eq) ? 0 : 1;
        }
        unmap_elf(&a);
        unmap_elf(&b);
    }
    return rc;
}
