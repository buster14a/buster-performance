// Exercise the writer directly with guard pages. No second implementation of the writer.
#define _GNU_SOURCE
#include <buster/compiler/unit.c>
#include <assert.h>

typedef struct
{
    uint8_t* start;
    uint8_t* end;
} Guard;

static Guard pages(void)
{
    size_t size = (size_t)sysconf(_SC_PAGESIZE);
    uint8_t* p = mmap(NULL, 2 * size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    assert(p != MAP_FAILED && mprotect(p + size, size, PROT_NONE) == 0);
    return (Guard){ p, p + size };
}

static void release(Guard g)
{
    assert(munmap(g.start, (size_t)(g.end - g.start) * 2u) == 0);
}

static void check_packing(void)
{
    static const WfObjReloc rows[] = {
        { 0xffffffffu, 0u, INT32_MIN, 0xffffffffu },
        { 5, 1, -4, 2 },
        { 6, 2, 0, 4 },
        { 67, 3, 5, 9 },
        { 68, 4, INT32_MAX, 0x1234abcd },
        { 69, 0x7fffffffu, -1, 1 },
        { 70, 0x80000000u, -97, 0 },
        { 0x80000000u, 0x80000002u, 1, 0xff },
        { 72, 0xffffffffu, -240, 1 }
    };
    static const Elf64_Rela want[] = {
        { 0xffffffff, 0xffffffff, INT32_MIN },
        { 5, 0x2a00000002, -4 },
        { 6, 4, 0 },
        { 67, 0x700000009, 5 },
        { 68, 0x1234abcd, INT32_MAX },
        { 69, 1, -1 },
        { 70, 0, -97 },
        { 0x80000000, 0x2000000ff, 1 },
        { 72, 0x7fffffff00000001, -240 }
    };
    Guard src = pages();
    Guard dst = pages();
    Guard table = pages();
    const uint32_t map[] = { 0, 42, 0, 7 };
    uint32_t* remap = (uint32_t*)(table.end - sizeof(map));
    memcpy(remap, map, sizeof(map));
    for (uint32_t n = 0; n <= 97; n++)
    {
        WfObjReloc* in = (WfObjReloc*)(src.end - n * sizeof(*in));
        Elf64_Rela* out = (Elf64_Rela*)(dst.end - n * sizeof(*out));
        for (uint32_t j = 0; j < 9; j++)
        {
            memset(dst.start, 0x5a, (size_t)(dst.end - dst.start));
            for (uint32_t i = 0; i < n; i++)
            {
                in[i] = rows[(i + j) % 9];
            }
            wf_emit_relas((void*)out, in, n, remap, 4);
            for (uint32_t i = 0; i < n; i++)
            {
                assert(memcmp(out + i, want + (i + j) % 9, sizeof(*out)) == 0);
                assert(memcmp(in + i, rows + (i + j) % 9, sizeof(*in)) == 0);
            }
            for (const uint8_t* p = dst.start; p < (uint8_t*)out; p++)
            {
                assert(*p == 0x5a);
            }
            assert(memcmp(remap, map, sizeof(map)) == 0);
        }
    }
    release(src);
    release(dst);
    release(table);
    puts("packing: 0..97 records, 9 rotations at inaccessible boundaries, exact fields and bytes passed");
}

static void check_folding(void)
{
    static WfEngine e;
    static _Alignas(64) WfObjSym syms[3];
    static _Alignas(64) uint32_t remap[3];
    static _Alignas(64) WfObjReloc rels[762];
    Guard code = pages();
    e.text = code.end - 3072;
    e.text_used = 3072;
    e.syms = syms;
    e.sym_count = 3;
    e.sym_remap = remap;
    e.relocs = rels;
    syms[1] = (WfObjSym){ .value = 3000, .bind = STB_LOCAL, .shndx = BUSTER_WF_SH_TEXT };
    syms[2] = (WfObjSym){ .value = 3000, .bind = STB_GLOBAL, .shndx = BUSTER_WF_SH_TEXT };
    for (uint32_t n = 1; n <= 761; n++)
    {
        for (uint32_t skip = 0; skip <= 32; skip++)
        {
            const uint32_t folds = n > skip ? n - skip : 0;
            e.reloc_count = n;
            memset(e.text, 0xa5, e.text_used);
            for (uint32_t i = 0; i < n; i++)
            {
                uint32_t off = 1 + 4 * i;
                rels[i] = (WfObjReloc){ off, i < folds ? 1u : 2u, (int32_t)(off + i + 7000), R_X86_64_PC32 };
            }
            rels[n].offset = UINT32_MAX;
            wf_fold_local_text_relocs(&e);
            assert(e.reloc_count == n - folds && rels[n].offset == UINT32_MAX);
            for (uint32_t i = 0; i < folds; i++)
            {
                uint32_t patched;
                memcpy(&patched, e.text + 1 + 4 * i, sizeof(patched));
                assert(patched == 10000 + i);
            }
            for (uint32_t i = 0; i < e.reloc_count; i++)
            {
                assert(rels[i].offset == 1 + 4 * (folds + i));
            }
            assert(e.text[0] == 0xa5 && e.text[4 * folds + 1] == 0xa5);
        }
    }
    // Boundary, overflow, and repeated locations. Last folded relocation must win.
    e.reloc_count = 137;
    for (uint32_t i = 0; i < e.reloc_count; i++)
    {
        rels[i] = (WfObjReloc){ 3068, 1, 68 + (int32_t)i, R_X86_64_PLT32 };
    }
    rels[24].offset = 3069;
    rels[26].addend = INT32_MIN;
    rels[31].sym_idx = 0x80000001u;
    rels[99].type = R_X86_64_64;
    wf_fold_local_text_relocs(&e);
    uint32_t last;
    memcpy(&last, e.text + 3068, sizeof(last));
    assert(last == 136 && e.reloc_count == 4);
    assert(rels[0].offset == 3069 && rels[1].addend == INT32_MIN);
    assert(rels[2].sym_idx == 0x80000001u && rels[3].type == R_X86_64_64);
    release(code);
    puts("folding: 1..761 with 0..32 skips, overflows, end of text, stable order and repeated locations passed");
}

static void check_names(void)
{
    static WfEngine e;
    assert(wf_engine_init(&e, BUSTER_WF_SLAB_BYTES));
    uint8_t* src = e.src;
    uint8_t* pool = e.str_pool;
    Guard g = pages();
    e.src = g.start;
    e.str_pool = g.start;
    e.str_pool_used = (uint32_t)(g.end - g.start);
    e.sym_count = 130;
    e.local_sym_count = 63;
    for (uint32_t i = 1; i < e.sym_count; i++)
    {
        e.syms[i] = (WfObjSym){
            .name_off = i == 3 ? 0u : (BUSTER_WF_IDENT_SRC_BIT | 1u),
            .value = i,
            .size = i + 99,
            .shndx = i == 2 ? SHN_UNDEF : BUSTER_WF_SH_DATA,
            .bind = i <= 2 || (i & 1u) ? STB_GLOBAL : STB_LOCAL,
            .type = STT_OBJECT | (STV_HIDDEN << BUSTER_WF_SYM_VIS_SHIFT)
        };
    }
    for (uint32_t mode = 0; mode < 3; mode++)
    {
        for (uint32_t len = 0; len <= 258; len++)
        {
            const uint32_t off = e.str_pool_used - len - (mode == 2);
            uint8_t* bytes = g.start + off;
            for (uint32_t j = 0; j < len; j++)
            {
                bytes[j] = (uint8_t)('a' + (j % 26));
            }
            if (mode == 2)
            {
                bytes[len] = 0;
                for (uint32_t i = 1; i < e.sym_count; i++)
                {
                    e.syms[i].name_off = i == 3 ? 0u : off;
                }
            }
            e.ident_str_off[1] = (mode == 0 ? BUSTER_WF_IDENT_SRC_BIT : 0u) | off;
            e.ident_str_len[1] = (uint16_t)len;
            memset(e.elf_out, 0xab, 65536);
            assert(wf_build_elf(&e));
            const Elf64_Ehdr* hdr = (const Elf64_Ehdr*)e.elf_out;
            const Elf64_Shdr* sh = (const Elf64_Shdr*)(e.elf_out + hdr->e_shoff);
            const Elf64_Sym* syms = (const Elf64_Sym*)(e.elf_out + sh[BUSTER_WF_SH_SYMTAB].sh_offset);
            const uint8_t* strings = e.elf_out + sh[BUSTER_WF_SH_STRTAB].sh_offset;
            assert(strings[0] == 0 && e.sym_remap[2] == 0 && syms[e.sym_remap[3]].st_name == 0);
            assert(sh[BUSTER_WF_SH_STRTAB].sh_size == 1 + 127 * (len + 1));
            assert(sh[BUSTER_WF_SH_SYMTAB].sh_size == 133 * sizeof(*syms));
            assert(sh[BUSTER_WF_SH_SYMTAB].sh_info == 68);
            uint32_t pos = 1;
            for (uint32_t i = 1; i < e.sym_count; i++)
            {
                if (i != 2 && i != 3)
                {
                    const Elf64_Sym* s = syms + e.sym_remap[i];
                    assert(s->st_value == i && s->st_size == i + 99 && s->st_name == pos);
                    assert(s->st_other == STV_HIDDEN && ELF64_ST_TYPE(s->st_info) == STT_OBJECT);
                    assert(ELF64_ST_BIND(s->st_info) == (e.sym_remap[i] < 68 ? STB_LOCAL : STB_GLOBAL));
                    assert(memcmp(strings + pos, bytes, len) == 0 && strings[pos + len] == 0);
                    pos += len + 1;
                }
            }
        }
    }
    e.src = src;
    e.str_pool = pool;
    release(g);
    wf_engine_destroy(&e);
    puts("names: 0..258 at guard page for source and pool IDs and raw strings, local/global order and omission passed");
}

int main(void)
{
    check_packing();
    check_folding();
    check_names();
    return 0;
}
