// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Instrument the memory operands in *these two* Clang 23.1.4 x86-64 -S files.
// This is a check of two specific release builds, not a general assembler.
#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned lineno;
static unsigned number;
static unsigned sites;
static unsigned cases[13];
static char line[1048576];

static void require(bool ok)
{
    if (!ok)
    {
        fprintf(stderr, "unhandled assembly at line %u: %.160s", lineno, line);
        exit(2);
    }
}

static bool prefix(const char* s, const char* word)
{
    return strncmp(s, word, strlen(word)) == 0;
}

static unsigned element(char c)
{
    require(c == 'q' || c == 'l' || c == 'd' || c == 'w' || c == 'b');
    return c == 'q' ? 8u : (c == 'l' || c == 'd') ? 4u : c == 'w' ? 2u : 1u;
}

static unsigned vector(const char* arg)
{
    const unsigned result = strstr(arg, "%zmm") ? 64u : strstr(arg, "%ymm") ? 32u : strstr(arg, "%xmm") ? 16u : 0u;
    require(result != 0u);
    return result;
}

static void event(const char* address, unsigned width, unsigned mode, unsigned scale)
{
    require(width != 0u && width <= 64u && mode <= 12u && scale <= 8u && number < 4096u);
    const unsigned code = (number << 16) | (scale << 11) | (mode << 7) | width;
    // Form the effective address before changing any original register or rsp.
    // Only this single-threaded compiler touches these slots. Calls leave the red zone alone.
    printf("\tmovq %%rdi, wf_trace_di(%%rip)\n\tleaq %s, %%rdi\n"
           "\tmovq %%rsi, wf_trace_si(%%rip)\n\tmovl $%u, %%esi\n"
           "\tleaq -128(%%rsp), %%rsp\n\tcallq .Lwf_trace\n\tleaq 128(%%rsp), %%rsp\n", address, code);
    sites += 1u;
    cases[mode] += 1u;
}

static void indexed(const char* op, char* memory)
{
    const size_t length = strlen(op);
    char* const lp = strchr(memory, '(');
    char* const comma = strchr(lp, ',');
    char* const close = strchr(lp, ')');
    require(comma && close && close > comma && comma[1] == '%');
    char* const mult = strchr(comma + 1, ',');
    const unsigned scale = mult ? (unsigned)atoi(mult + 1) : 1u;
    require(scale == 1u || scale == 2u || scale == 4u || scale == 8u);
    const unsigned idx = element(op[length - 2u]);
    const unsigned bytes = element(op[length - 1u]);
    require(idx >= 4u && bytes >= 4u);
    char index[32];
    const size_t n = (size_t)((mult ? mult : close) - comma - 1);
    require(n < sizeof(index));
    memcpy(index, comma + 1, n);
    index[n] = 0;
    const unsigned lanes = vector(index) / idx;
    if (comma == lp + 1)
    {
        if (lp == memory)
        {
            strcpy(memory, "0");
        }
        else
        {
            *lp = 0;
        }
    }
    else
    {
        strcpy(comma, ")");
    }
    printf("\tvmovdqu64 %s, wf_trace_indices(%%rip)\n", index);
    event(memory, lanes, 9u + 2u * (idx == 8u) + (bytes == 8u), scale);
}

static void ordinary(const char* op, const char* args, const char* memory, bool masked)
{
    const size_t length = strlen(op);
    const char suffix = op[length - 1u];
    unsigned size;
    unsigned mask_step = 0u;
    bool single = false;
    const char* const broadcast = strstr(args, "{1to");
    if (op[0] != 'v')
    {
        const bool extend = prefix(op, "movz") || prefix(op, "movs");
        size = prefix(op, "set") ? 1u : element(extend ? op[4] : suffix);
    }
    else if (broadcast)
    {
        const unsigned n = (unsigned)atoi(broadcast + 4);
        require(n == 2u || n == 4u || n == 8u || n == 16u);
        size = vector(args) / n;
        single = true;
    }
    else if (prefix(op, "vpbroadcast") || prefix(op, "vpextr") || prefix(op, "vpinsr"))
    {
        size = element(suffix);
        single = true;
    }
    else if (strcmp(op, "vmovsd") == 0 || strcmp(op, "vmovq") == 0 || strcmp(op, "vmovhps") == 0 ||
             strcmp(op, "vmovlps") == 0 || strcmp(op, "vbroadcastsd") == 0 || strcmp(op, "vdivsd") == 0 ||
             strcmp(op, "vmulsd") == 0)
    {
        size = 8u;
    }
    else if (strcmp(op, "vmovss") == 0 || strcmp(op, "vmovd") == 0 || strcmp(op, "vextractps") == 0)
    {
        size = 4u;
    }
    else if (prefix(op, "vinsert") || prefix(op, "vbroadcasti") || strcmp(op, "vextractf128") == 0)
    {
        size = strstr(op, "64x4") ? 32u : 16u;
    }
    else if (prefix(op, "vpmov"))
    {
        const unsigned a = element(op[length - 2u]);
        const unsigned b = element(suffix);
        mask_step = a < b ? a : b;
        size = vector(args) * mask_step / (a > b ? a : b);
    }
    else
    {
        size = vector(args);
    }
    unsigned mode = 0u;
    if (masked && single)
    {
        mode = 5u;
    }
    else if (masked && strcmp(op, "vpexpandd") == 0)
    {
        mode = 6u;
    }
    else if (masked)
    {
        if (mask_step == 0u)
        {
            mask_step = prefix(op, "vmovd") ? (unsigned)atoi(op + 7) / 8u : element(suffix);
        }
        require(mask_step == 1u || mask_step == 2u || mask_step == 4u || mask_step == 8u);
        mode = 1u + (unsigned)__builtin_ctz(mask_step);
    }
    const unsigned lanes = mode == 5u ? vector(args) / size : 1u;
    require(lanes != 0u && lanes <= 64u && (lanes & (lanes - 1u)) == 0u);
    event(memory, size, mode, (unsigned)__builtin_ctz(lanes));
}

static void instruction(const char* op, const char* arg)
{
    const char* const lparen = strchr(arg, '(');
    if (prefix(op, "rep;"))
    {
        const bool moves = strcmp(op, "rep;movsb") == 0;
        require(moves || strcmp(op, "rep;stosl") == 0 || strcmp(op, "rep;stosb") == 0);
        puts("\tmovq %rcx, wf_trace_reps(%rip)");
        event("(%rdi)", strcmp(op, "rep;stosl") == 0 ? 4u : 1u, moves ? 8u : 7u, 0u);
    }
    else if (lparen && !prefix(op, "lea") && !prefix(op, "prefetch"))
    {
        const char* const rparen = strchr(lparen, ')');
        require(rparen && !strchr(rparen + 1, '(') && !strchr(arg, ':'));
        const char* start = lparen;
        while (start > arg && !isspace((unsigned char)start[-1]) && start[-1] != ',' && start[-1] != '*')
        {
            start -= 1;
        }
        char memory[256];
        const size_t n = (size_t)(rparen + 1 - start);
        require(n < sizeof(memory));
        memcpy(memory, start, n);
        memory[n] = 0;
        const char* const mask = strstr(arg, "{%k");
        if (mask)
        {
            require(mask[3] >= '1' && mask[3] <= '7');
            printf("\tkmovq %%k%c, wf_trace_mask(%%rip)\n", mask[3]);
        }
        if (prefix(op, "vpgather") || prefix(op, "vpscatter"))
        {
            require(mask != NULL);
            indexed(op, memory);
        }
        else
        {
            ordinary(op, arg, memory, mask != NULL);
        }
    }
    if (strcmp(op, "pushq") == 0 || strcmp(op, "callq") == 0)
    {
        event("-8(%rsp)", 8u, 0u, 0u);
    }
    else if (strcmp(op, "popq") == 0 || strcmp(op, "retq") == 0)
    {
        event("(%rsp)", 8u, 0u, 0u);
    }
}

static void wrapper(void)
{
    // model.c uses the scalar SysV ABI and is built with -mgeneral-regs-only.
    puts("\t.text\n.Lwf_trace:\n"
         "\tpushfq\n\tpushq %rax\n\tpushq %rcx\n\tpushq %rdx\n"
         "\tpushq %r8\n\tpushq %r9\n\tpushq %r10\n\tpushq %r11\n"
         "\tpushq %rbp\n\tmovq %rsp, %rbp\n\tandq $-16, %rsp\n"
         "\tcallq wf_trace_note\n\tmovq %rbp, %rsp\n\tpopq %rbp\n"
         "\tpopq %r11\n\tpopq %r10\n\tpopq %r9\n\tpopq %r8\n"
         "\tpopq %rdx\n\tpopq %rcx\n\tpopq %rax\n"
         "\tmovq wf_trace_si(%rip), %rsi\n\tmovq wf_trace_di(%rip), %rdi\n\tpopfq\n\tretq");
}

static void report(void)
{
    // One binary table on stderr. The reader requires the exact size. Preserve exit_group's arguments.
    puts("\tpushq %rdx\n\tpushq %rsi\n\tpushq %rdi\n\tpushq %rax\n"
         "\tmovl $1, %eax\n\tmovl $2, %edi\n\tleaq wf_trace_stats(%rip), %rsi\n"
         "\tmovl $.Lwf_size, %edx\n\tsyscall\n"
         "\tpopq %rax\n\tpopq %rdi\n\tpopq %rsi\n\tpopq %rdx");
}

int main(void)
{
    static char input[sizeof(line)];
    bool active = false;
    bool entry = false;
    bool exiting = false;
    unsigned reports = 0u;
    unsigned functions = 0u;
    char name[1024] = { 0 };
    while (fgets(line, sizeof(line), stdin) != NULL)
    {
        lineno += 1u;
        require(strchr(line, '\n') != NULL);
        const char* const first = line + strspn(line, " \t");
        const size_t width = strcspn(first, " \t\r\n#");
        const bool label = width != 0u && first[width - 1u] == ':';
        if (!active && label)
        {
            require(width < sizeof(name));
            memcpy(name, first, width - 1u);
            name[width - 1u] = 0;
        }
        if (prefix(first, ".cfi_startproc"))
        {
            require(!active && name[0]);
            entry = strcmp(name, "wf_cc_main") == 0;
            fprintf(stderr, "%s\n", name);
            name[0] = 0;
            number = functions++;
            active = true;
        }
        if (prefix(first, ".cfi_endproc"))
        {
            active = false;
        }
        if (active && width != 0u && !label && *first != '.')
        {
            const size_t n = strcspn(first, "#\n");
            memcpy(input, first, n);
            input[n] = 0;
            char* op = input;
            if (prefix(op, "lock\t"))
            {
                op += 4;
                op += strspn(op, " \t");
            }
            char* args = op + strcspn(op, " \t");
            if (*args)
            {
                *args++ = 0;
                args += strspn(args, " \t");
            }
            instruction(op, args);
            if (entry && strcmp(op, "movl") == 0 && strstr(args, "$231, %eax") != NULL)
            {
                exiting = true;
            }
            if (entry && exiting && strcmp(op, "syscall") == 0)
            {
                report();
                reports += 1u;
                exiting = false;
            }
        }
        fputs(line, stdout);
    }
    require(!active && reports == 1u && functions < 4096u && !ferror(stdin));
    printf("\t.set .Lwf_size, %u\n", functions * 32u);
    wrapper();
    fprintf(stderr, "%u functions, %u events", functions, sites);
    for (unsigned i = 0u; i < 13u; i += 1u)
    {
        fprintf(stderr, " %u", cases[i]);
    }
    fputc('\n', stderr);
    return ferror(stdout) ? 1 : 0;
}
