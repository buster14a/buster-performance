// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Count the original instructions on each executed path through clang's AT&T assembly.
// Feed the stock -S output on stdin. One total per single-threaded driver invocation.
// Excludes linked libraries, alignment padding and the counting instructions. REP counts once.
#include <ctype.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#if defined(BUSTER_WF_COUNT_FUNCTIONS)
// A separate diagnostic build. The counter for each assembler function uses
// its startproc number. Write names at instrumentation time and counts at exit.
static unsigned function_number;
#endif

static void record(unsigned* pending)
{
    if (*pending != 0u)
    {
        // Leave the SysV red zone alone and preserve condition codes across the increment.
        puts("\tleaq -128(%rsp), %rsp\n\tpushfq");
#if defined(BUSTER_WF_COUNT_FUNCTIONS)
        printf("\taddq $%u, .Lwf_total+%u(%%rip)\n", *pending, function_number * 8u);
#else
        printf("\taddq $%u, .Lwf_total(%%rip)\n", *pending);
#endif
        puts("\tpopfq\n\tleaq 128(%rsp), %rsp");
        *pending = 0u;
    }
}

static void report(void)
{
    // Immediately before wf_cc_main's exit_group call on success.
#if defined(BUSTER_WF_COUNT_FUNCTIONS)
    puts("\tpushq %rdx\n"
         "\tpushq %rsi\n"
         "\tpushq %rdi\n"
         "\tpushq %rax\n"
         "\tmovl $1, %eax\n"
         "\tmovl $2, %edi\n"
         "\tleaq .Lwf_total(%rip), %rsi\n"
         "\tmovl $(.Lwf_stop-.Lwf_total), %edx\n"
         "\tsyscall\n"
         "\tpopq %rax\n"
         "\tpopq %rdi\n"
         "\tpopq %rsi\n"
         "\tpopq %rdx");
#else
    // Send the count in hex to stderr without depending on glibc's startup.
    puts("\tpushq %rdx\n"
         "\tpushq %rsi\n"
         "\tpushq %rdi\n"
         "\tpushq %rax\n"
         "\tsubq $32, %rsp\n"
         "\tmovq .Lwf_total(%rip), %rax\n"
         "\tmovl $16, %ecx\n"
         "\tmovb $10, 16(%rsp)\n"
         ".Lwf_digits:\n"
         "\tmovl %eax, %edx\n"
         "\tandl $15, %edx\n"
         "\tcmpl $10, %edx\n"
         "\tjb .Lwf_decimal\n"
         "\taddl $39, %edx\n"
         ".Lwf_decimal:\n"
         "\taddl $48, %edx\n"
         "\tmovb %dl, -1(%rsp,%rcx)\n"
         "\tshrq $4, %rax\n"
         "\tdecl %ecx\n"
         "\tjnz .Lwf_digits\n"
         "\tmovl $1, %eax\n"
         "\tmovl $2, %edi\n"
         "\tmovq %rsp, %rsi\n"
         "\tmovl $17, %edx\n"
         "\tsyscall\n"
         "\taddq $32, %rsp\n"
         "\tpopq %rax\n"
         "\tpopq %rdi\n"
         "\tpopq %rsi\n"
         "\tpopq %rdx");
#endif
}

int main(void)
{
    static char line[1048576];
    unsigned pending = 0u;
    unsigned reports = 0u;
    unsigned functions = 0u;
    uint64_t insns = 0u;
    bool entry = false;
    bool exiting = false;
    bool active = false;
    bool ok = true;
#if defined(BUSTER_WF_COUNT_FUNCTIONS)
    char name[1024] = { 0 };
#endif
    while (ok && fgets(line, sizeof(line), stdin) != NULL)
    {
        const char* const first = line + strspn(line, " \t");
        const size_t width = strcspn(first, " \t\r\n#");
        const bool label = width != 0u && first[width - 1u] == ':';
        const bool start = strncmp(first, ".cfi_startproc", 14u) == 0;
        const bool end = strncmp(first, ".cfi_endproc", 12u) == 0;
        if (label || end)
        {
            record(&pending);
        }
        if (start)
        {
#if defined(BUSTER_WF_COUNT_FUNCTIONS)
            function_number = functions;
            ok = ok && name[0] != '\0';
            fprintf(stderr, "%s\n", name);
            name[0] = '\0';
#endif
            functions += 1u;
            active = true;
        }
        if (!active && label)
        {
            entry = strncmp(first, "wf_cc_main:", 11u) == 0;
#if defined(BUSTER_WF_COUNT_FUNCTIONS)
            if (width <= sizeof(name))
            {
                memcpy(name, first, width - 1u);
                name[width - 1u] = '\0';
            }
            else
            {
                ok = false;
            }
#endif
        }
        if (end)
        {
            active = false;
        }
        const bool inst = width != 0u && !label && *first != '.';
        if (active && inst)
        {
            ok = isalpha((unsigned char)*first) && (strcspn(first, ";") >= width || strncmp(first, "rep;", 4u) == 0);
            insns += 1u;
            pending += 1u;
            if (*first == 'j' || strncmp(first, "loop", 4u) == 0 || strncmp(first, "call", 4u) == 0 ||
                strncmp(first, "ret", 3u) == 0 || strncmp(first, "syscall", 7u) == 0 || strncmp(first, "ud2", 3u) == 0)
            {
                record(&pending);
            }
        }
        else if (!active && inst && strstr(first, " = ") == NULL)
        {
            ok = false;
        }
        if (!ok || strchr(line, '\n') == NULL)
        {
            fprintf(stderr, "unhandled: %.100s", line);
            ok = false;
        }
        if (entry && active && inst && strncmp(first, "movl", 4u) == 0 && strstr(first, "$231, %eax") != NULL)
        {
            exiting = true;
        }
        if (entry && active && exiting && strncmp(first, "syscall", 7u) == 0)
        {
            report();
            reports += 1u;
            exiting = false;
        }
        fputs(line, stdout);
    }
#if defined(BUSTER_WF_COUNT_FUNCTIONS)
    printf("\t.bss\n\t.p2align 3\n.Lwf_total:\n\t.zero %u\n.Lwf_stop:\n", functions * 8u);
#else
    puts("\t.bss\n\t.p2align 3\n.Lwf_total:\n\t.zero 8");
#endif
    fprintf(stderr, "%u functions, %llu instructions, %u reports\n", functions, (unsigned long long)insns, reports);
    return !ok || active || pending != 0u || reports != 1u || ferror(stdin) || ferror(stdout);
}
