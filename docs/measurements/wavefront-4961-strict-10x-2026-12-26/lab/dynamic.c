// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Off-line annotations for the exact compiler assembly, never timed.
// Link the annotated file and verify that .text == the production build.
// Decode the annotated executable, make a parallel accounting assembly,
// and record one map row per instruction. Basic-block counts and mask
// populations come from running the latter through the real driver.
#include <ctype.h>
#include <elf.h>
#include <Zydis/Zydis.h>
#include "read.h"

enum { Lines = 1600000 };
static uint64_t address[Lines];
static const uint8_t* machine[Lines];
static unsigned sites;
static FILE* out;
static FILE* rows;

#if BUSTER_CODE_STREAM
#include "chron.h"
#endif

static void decode_elf(const char* path)
{
    FILE* f = file_at("rb", "%s", path);
    insist(!fseek(f, 0, SEEK_END), "seek");
    const long n = ftell(f);
    insist(n > 0 && n < 128 * 1024 * 1024, "ELF size");
    rewind(f);
    char* buf = malloc(n + 64);
    insist(buf && fread(buf, 1, n, f) == (size_t)n, "read executable");
    fclose(f);
    Elf64_Ehdr* h = (Elf64_Ehdr*)buf;
    insist(!memcmp(h->e_ident, ELFMAG, 4) && h->e_machine == EM_X86_64 && h->e_type == ET_EXEC &&
           h->e_shoff + h->e_shnum * sizeof(Elf64_Shdr) <= (unsigned long)n, "labelled ELF");
    const Elf64_Shdr* table = (const Elf64_Shdr*)(buf + h->e_shoff);
    for (unsigned i = 0u; i < h->e_shnum; ++i)
    {
        if (table[i].sh_type == SHT_SYMTAB)
        {
            const Elf64_Shdr* sec = table + i;
            insist(sec->sh_link < h->e_shnum && sec->sh_offset + sec->sh_size <= (unsigned long)n, "symtab");
            const Elf64_Shdr* names = table + sec->sh_link;
            insist(names->sh_offset + names->sh_size <= (unsigned long)n, "strtab");
            const Elf64_Sym* syms = (const Elf64_Sym*)(buf + sec->sh_offset);
            for (unsigned j = 0; j < sec->sh_size / sizeof(*syms); ++j)
            {
                const Elf64_Sym s = syms[j];
                const char* name = buf + names->sh_offset + s.st_name;
                if (s.st_name < names->sh_size && !strncmp(name, "meterline_", 10u))
                {
                    const unsigned long k = number(name + 10);
                    insist(k < Lines && !address[k] && s.st_shndx < h->e_shnum, "line id");
                    const Elf64_Shdr* sh = table + s.st_shndx;
                    insist((sh->sh_flags & SHF_EXECINSTR) && s.st_value >= sh->sh_addr &&
                           s.st_value < sh->sh_addr + sh->sh_size && sh->sh_offset + sh->sh_size <= (unsigned long)n,
                           "instruction label");
                    address[k] = s.st_value;
                    machine[k] = (const uint8_t*)buf + sh->sh_offset + s.st_value - sh->sh_addr;
                }
            }
        }
    }
}

static void count_fixed(unsigned site)
{
    // Do not touch arithmetic flags or use the red zone. No concurrent
    // writers exist in the strictly single-threaded compiler.
    fprintf(out, "\tmovq %%rax, .Lwf_meter_tmp(%%rip)\n"
                 "\tmovq .Lwf_meter+%u(%%rip), %%rax\n"
                 "\tleaq 1(%%rax), %%rax\n"
                 "\tmovq %%rax, .Lwf_meter+%u(%%rip)\n"
                 "\tmovq .Lwf_meter_tmp(%%rip), %%rax\n", site * 8, site * 8);
}

static void count_variable(unsigned site, unsigned k, unsigned lanes, bool one)
{
    fprintf(out, "\tleaq -128(%%rsp), %%rsp\n\tpushfq\n\tpushq %%rax\n");
    if (k)
    {
        insist(k <= 7 && lanes && lanes <= 64 && !(lanes & (lanes - 1)), "mask width");
        fprintf(out, "\tkmovq %%k%u, %%rax\n", k);
        if (lanes != 64)
        {
            fprintf(out, "\tshlq $%u, %%rax\n", 64 - lanes);
        }
        if (one)
        {
            fprintf(out, "\tnegq %%rax\n\tsbbq %%rax, %%rax\n\tnegq %%rax\n");
        }
        else
        {
            fprintf(out, "\tpopcntq %%rax, %%rax\n");
        }
    }
    else
    {
        fprintf(out, "\tmovq %%rcx, %%rax\n");
    }
    fprintf(out, "\taddq %%rax, .Lwf_meter+%u(%%rip)\n"
                 "\tpopq %%rax\n\tpopfq\n\tleaq 128(%%rsp), %%rsp\n", site * 8);
}

static bool control(const ZydisDecodedInstruction* x)
{
    const ZydisInstructionCategory c = x->meta.category;
    return c == ZYDIS_CATEGORY_CALL || c == ZYDIS_CATEGORY_RET ||
           c == ZYDIS_CATEGORY_UNCOND_BR || c == ZYDIS_CATEGORY_COND_BR;
}

static unsigned classify(const ZydisDecodedOperand* op)
{
    const ZydisRegister b = op->mem.base;
    return b == ZYDIS_REGISTER_RSP ? 1u : b == ZYDIS_REGISTER_RIP ? 2u : 0u;
}

static void record(const ZydisDecodedInstruction* x, const ZydisDecodedOperand* args,
                   unsigned line, unsigned block, const char* text, const char* function)
{
    const bool rep = !strncmp(text, "rep;", 4);
    const unsigned k = x->avx.mask.reg > ZYDIS_REGISTER_K0 && x->avx.mask.reg <= ZYDIS_REGISTER_K7
                             ? x->avx.mask.reg - ZYDIS_REGISTER_K0 : 0;
    const char* mnem = ZydisMnemonicGetString(x->mnemonic);
    unsigned bytes[6] = { 0 };
    unsigned lanes = 0;
    unsigned width = 0;
    bool fixed_one = false;
    bool variable = rep;
    for (unsigned j = 0; j < x->operand_count; ++j)
    {
        const ZydisDecodedOperand* op = args + j;
        if (op->type != ZYDIS_OPERAND_TYPE_MEMORY || op->mem.type == ZYDIS_MEMOP_TYPE_AGEN ||
            !op->actions || !strncmp(mnem, "prefetch", 8) || x->mnemonic == ZYDIS_MNEMONIC_NOP)
        {
            continue;
        }
        unsigned scale = op->size / 8;
        if (k)
        {
            variable = true;
            const unsigned v = x->avx.vector_length;
            lanes = op->element_count;
            width = op->element_size;
            fixed_one = x->avx.broadcast.mode != ZYDIS_BROADCAST_MODE_INVALID ||
                        strstr(mnem, "broadcast") || strstr(mnem, "perm");
            if (fixed_one)
            {
                if (x->avx.broadcast.mode != ZYDIS_BROADCAST_MODE_INVALID || strstr(mnem, "broadcast"))
                {
                    lanes = v / width;
                }
            }
            else if (op->mem.type == ZYDIS_MEMOP_TYPE_VSIB)
            {
                // Vector index elements and memory elements can differ.
                const bool qi = strstr(mnem, "gatherq") || strstr(mnem, "scatterq");
                const unsigned larger = qi || width == 64 ? 64 : 32;
                lanes = v / larger;
                scale = width / 8u;
            }
            else
            {
                scale = width / 8u;
            }
            fprintf(stderr, "%s\t%s\t%u\t%u\t%u\t%u\t%u\t%u\n", mnem, fixed_one ? "one" : "lanes",
                    op->size, width, op->element_count, v, lanes, scale);
        }
        insist(scale > 0 && scale <= 128, text);
        const unsigned a = classify(op);
        if (op->actions & ZYDIS_OPERAND_ACTION_MASK_READ)
        {
            bytes[a] += scale;
        }
        if (op->actions & ZYDIS_OPERAND_ACTION_MASK_WRITE)
        {
            bytes[a + 3] += scale;
        }
    }
    unsigned multiplier = block;
    if (variable)
    {
        multiplier = sites++;
#if !BUSTER_CODE_STREAM
        count_variable(multiplier, k, lanes, fixed_one);
#endif
    }
    fprintf(rows, "%u\t%lu\t%u\t%u\t%u\t%d\t%u\t%u\t%u\t%u\t%u\t%u\t%s\t%s\n",
            line, (unsigned long)address[line], x->length, block, multiplier, (int)control(x),
            bytes[0], bytes[1], bytes[2], bytes[3], bytes[4], bytes[5], mnem, function);
}

static void save_counters(void)
{
    // Called at the driver's successful exit_group sites. Linux x86-64.
    fprintf(out, "\n\t.text\n.Lwf_report:\n\tpushfq\n\tpushq %%r11\n\tpushq %%rcx\n"
                 "\tpushq %%rdi\n\tpushq %%rsi\n\tpushq %%rdx\n\tpushq %%rax\n\tleaq .Lwf_meter(%%rip), %%rsi\n"
                 "\tmovl $(.Lwf_end-.Lwf_meter), %%edx\n"
                 ".Lwf_more:\n\tmovl $2, %%edi\n\tmovl $1, %%eax\n\tsyscall\n"
                 "\ttestq %%rax, %%rax\n\tjle .Lwf_err\n\taddq %%rax, %%rsi\n"
                 "\tsubq %%rax, %%rdx\n\tjne .Lwf_more\n\tpopq %%rax\n\tjmp .Lwf_ok\n"
                 ".Lwf_err:\n\tud2\n.Lwf_ok:\n\tpopq %%rdx\n\tpopq %%rsi\n\tpopq %%rdi\n"
                 "\tpopq %%rcx\n\tpopq %%r11\n\tpopfq\n\tretq\n");
}

int main(int argc, char** argv)
{
    insist(argc == 3 || argc == 5, "dynamic source.s output.s [labelled_ELF map]");
    const bool label = argc == 3;
    ZydisDecoder decoder;
    insist(ZYAN_SUCCESS(ZydisDecoderInit(&decoder, ZYDIS_MACHINE_MODE_LONG_64, ZYDIS_STACK_WIDTH_64)), "decoder");
    if (!label)
    {
        decode_elf(argv[3]);
        rows = file_at("w", "%s", argv[4]);
    }
    FILE* in = file_at("r", "%s", argv[1]);
    out = file_at("w", "%s", argv[2]);
    char* line = NULL;
    size_t cap = 0;
    unsigned num = 0;
    unsigned saves = 0;
    bool next = true;
    unsigned block = 0;
    uint64_t end = 0;
    char function[256] = "";
    while (getline(&line, &cap, in) >= 0)
    {
        ++num;
        insist(num < Lines, "assembly length");
        const char* p = line + strspn(line, " \t");
        const char* word_end = p + strcspn(p, " \t\r\n");
        const bool insn = isalpha((unsigned char)p[0]) && p != line;
        if (*p != '#' && *p != '\n' && memchr(p, ':', word_end - p))
        {
            next = true;
            if (p == line && isalpha((unsigned char)*p))
            {
                size_t len = strcspn(p, ":");
                insist(len > 0u && len < sizeof(function), "function name");
                memcpy(function, p, len);
                function[len] = 0;
            }
        }
        if (insn)
        {
            if (label)
            {
                fprintf(out, "meterline_%u:\n", num);
            }
            else
            {
                ZydisDecodedInstruction x = { 0 };
                ZydisDecodedOperand args[ZYDIS_MAX_OPERAND_COUNT];
                insist(machine[num] && ZYAN_SUCCESS(ZydisDecoderDecodeFull(&decoder, machine[num], 15, &x, args)), p);
                if (end != address[num] || next)
                {
                    block = sites++;
#if BUSTER_CODE_STREAM
                    log_block(block);
#else
                    count_fixed(block);
#endif
                }
                next = control(&x);
                end = address[num] + x.length;
                record(&x, args, num, block, p, function);
            }
        }
        fputs(line, out);
        if (!label && !strcmp(function, "wf_cc_main") && !strncmp(p, "movl\t$231, %eax", 15))
        {
            ++saves;
            fprintf(out, "\tleaq -128(%%rsp), %%rsp\n\tcallq .Lwf_report\n\tleaq 128(%%rsp), %%rsp\n");
        }
    }
    if (!label)
    {
#if BUSTER_CODE_STREAM
        log_finish();
#else
        save_counters();
        fprintf(out, "\n\t.bss\n\t.balign 64\n.Lwf_meter_tmp:\n\t.zero 8\n.Lwf_meter:\n\t.zero %u\n.Lwf_end:\n", sites * 8u);
#endif
        fprintf(stderr, "sites\t%u\n", sites);
        insist(saves >= 1 && !fclose(rows), "counter dump");
    }
    insist(feof(in) && !fclose(out), "generate assembly");
    fclose(in);
    free(line);
    return 0;
}
