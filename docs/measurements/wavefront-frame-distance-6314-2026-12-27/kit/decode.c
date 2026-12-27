// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin.
// Offline object census. Use Buster's decoder to delimit code and mask inline
// tables. Read ModR/M and displacement bytes from the original object, then
// require Capstone to agree on instruction boundaries and effective offsets.
#define _GNU_SOURCE
#include "wf_opt_objsem.c"
#include <capstone/capstone.h>
#include <inttypes.h>

typedef struct Reference Reference;
struct Reference
{
    int32_t disp;
    uint8_t bytes;
    uint8_t width;
    bool base_bp;
    bool indexed;
    bool evex;
    bool lea;
    bool write;
    bool read;
};

typedef struct Image Image;
struct Image
{
    WfObj obj;
    Reference* refs; // by instruction
    uint8_t* saves; // by function
    uint64_t* hits; // optional Callgrind Ir, by instruction
    uint64_t executed;
    uint64_t process;
};

static void require(bool ok, const char* message, uint64_t at)
{
    if (!ok)
    {
        fprintf(stderr, "%s at 0x%" PRIx64 "\n", message, at);
        exit(1);
    }
}

static void* allocate(size_t count, size_t width)
{
    void* const result = calloc(count == 0 ? 1 : count, width);
    require(result != NULL, "allocation failed", count);
    return result;
}

static uint32_t bias(uint32_t pushes)
{
    return (8u * pushes + 15u) & ~15u;
}

static uint8_t saved_prefix(const WfObjFunc* f, const uint8_t* raw)
{
    static const uint8_t prefix[] = { 0x40, 0x55, 0x48, 0x89, 0xe5 };
    static const uint8_t push[] = { 0x40, 0x53, 0x41, 0x55, 0x41, 0x56, 0x41, 0x57, 0x41, 0x54 };
    uint8_t count = 0;
    uint64_t start = f->start;
    require(start + sizeof(prefix) <= f->end && memcmp(raw + start, prefix, sizeof(prefix)) == 0, "prologue", start);
    start += sizeof(prefix);
    while (count < 5 && start + 2 <= f->end && memcmp(raw + start, push + count * 2, 2) == 0)
    {
        count += 1;
        start += 2;
    }
    require(start + 3 <= f->end && raw[start] == 0x48 && (raw[start + 1] == 0x81 || raw[start + 1] == 0x83) &&
            raw[start + 2] == 0xec, "stack adjustment", start);
    return count;
}

static Reference operand(const cs_insn* insn, const uint8_t* bytes)
{
    Reference r = { 0 };
    const cs_x86* const x = &insn->detail->x86;
    for (uint8_t k = 0; k < x->op_count; k += 1)
    {
        const cs_x86_op* const op = &x->operands[k];
        if (op->type == X86_OP_MEM && (op->mem.base == X86_REG_RBP || op->mem.base == X86_REG_RSP))
        {
            const uint8_t mod = x->modrm >> 6;
            const uint8_t n = mod == 2 ? 4 : mod;
            const uint8_t at = x->encoding.disp_offset;
            const bool bp = op->mem.base == X86_REG_RBP;
            require(r.width == 0 && op->size != 0 && x->addr_size == 8 && mod < 3 && (!bp || mod != 0) &&
                    x->encoding.modrm_offset < insn->size && x->modrm == bytes[x->encoding.modrm_offset] &&
                    at + n <= insn->size && (n == 0 || at > x->encoding.modrm_offset), "address form", insn->address);
            int32_t disp = 0;
            if (n == 4)
            {
                memcpy(&disp, bytes + at, 4);
            }
            else if (n == 1)
            {
                disp = (int8_t)bytes[at];
            }
            r.evex = bytes[0] == 0x62;
            if (r.evex && n == 1)
            {
                // A compressed offset must be an integral multiple of disp8.
                require(disp != 0 ? op->mem.disp % disp == 0 && op->mem.disp / disp >= 1 && op->mem.disp / disp <= 64
                                  : op->mem.disp == 0, "compressed offset", insn->address);
            }
            else
            {
                require(disp == op->mem.disp && (n != 1 || (disp >= -128 && disp < 128)), "effective offset", insn->address);
            }
            r.disp = (int32_t)op->mem.disp;
            r.bytes = n;
            r.width = op->size;
            r.base_bp = bp;
            r.indexed = op->mem.index != X86_REG_INVALID;
            r.lea = insn->id == X86_INS_LEA;
            r.read = !r.lea && (op->access & CS_AC_READ) != 0;
            r.write = !r.lea && (op->access & CS_AC_WRITE) != 0;
        }
    }
    return r;
}

static void decode(Image* image, const char* path)
{
    WfObj* const obj = &image->obj;
    if (!wf_obj_load(obj, path, "llvm-objdump", "llvm-readobj"))
    {
        fprintf(stderr, "%s: %s\n", path, obj->error);
        exit(1);
    }
    const WfObjInsn* const ins = obj->insns.data;
    const WfObjFunc* const funcs = obj->funcs.data;
    const uint8_t* const raw = obj->file + obj->sections[obj->text_section].sh_offset;
    image->saves = allocate(obj->funcs.count, sizeof(*image->saves));
    image->refs = allocate(obj->insns.count, sizeof(*image->refs));
    csh handle;
    require(cs_open(CS_ARCH_X86, CS_MODE_64, &handle) == CS_ERR_OK &&
            cs_option(handle, CS_OPT_DETAIL, CS_OPT_ON) == CS_ERR_OK, "Capstone init", 0);
    cs_insn* const line = cs_malloc(handle);
    require(line != NULL, "Capstone memory", 0);
    for (uint32_t k = 0; k < obj->funcs.count; k += 1)
    {
        const WfObjFunc* const f = &funcs[k];
        image->saves[k] = saved_prefix(f, raw);
        for (uint32_t i = f->insn_first; i < f->insn_end; i += 1)
        {
            if (!ins[i].padding)
            {
                uint64_t pc = ins[i].addr;
                size_t n = ins[i].size;
                const uint8_t* p = raw + pc;
                if (!cs_disasm_iter(handle, &p, &n, &pc, line) || n != 0 || line->size != ins[i].size)
                {
                    fprintf(stderr, "%s %s+0x%" PRIx64 " %s %s\n", path, f->name, ins[i].addr - f->start,
                            ins[i].mnemonic, ins[i].operands);
                    require(false, "disagreement on length", ins[i].addr);
                }
                image->refs[i] = operand(line, raw + ins[i].addr);
                const bool bp = strstr(ins[i].operands, "(%rbp") != NULL;
                const bool sp = strstr(ins[i].operands, "(%rsp") != NULL;
                require(bp == image->refs[i].base_bp && (bp || sp) == (image->refs[i].width != 0),
                        "disagreement on base", ins[i].addr);
            }
        }
    }
    cs_free(line, 1);
    cs_close(&handle);
}

static void release(Image* image)
{
    free(image->saves);
    free(image->refs);
    free(image->hits);
    wf_obj_free(&image->obj);
}
