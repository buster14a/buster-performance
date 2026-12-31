// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Check the annotator's ordered operands against an independent LLVM disassembly
// of the original compiler. Compare the width of one element for gather/scatter.
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned matched;
static unsigned mismatches;
static unsigned stack;
static char original[1048576];
static char marked[1048576];

static unsigned width(const char* desc)
{
    static const char* const names[] = { "byte", "word", "dword", "qword", "xmmword", "ymmword", "zmmword" };
    unsigned result = 0u;
    for (unsigned i = 0u; i < sizeof(names) / sizeof(*names); i += 1u)
    {
        if (strncmp(desc, names[i], strlen(names[i])) == 0)
        {
            result = 1u << i;
            break;
        }
    }
    return result;
}

typedef struct Function Function;
struct Function
{
    char name[256];
    unsigned start;
    unsigned count;
    unsigned at;
    bool seen;
};

static Function functions[4096];
static unsigned char bytes[262144];
static unsigned nbytes;
static unsigned nfunctions;
static Function* current;

static void read_map(FILE* src, FILE* names)
{
    while (fgets(marked, sizeof(marked), names))
    {
        if (strstr(marked, " functions, "))
        {
            break;
        }
        if (nfunctions == 4096u || sscanf(marked, "%255s", functions[nfunctions].name) != 1)
        {
            exit(2);
        }
        nfunctions += 1u;
    }
    unsigned last = 0u;
    while (fgets(marked, sizeof(marked), src))
    {
        if (strcmp(marked, "\tmovq %rsi, wf_trace_si(%rip)\n") == 0)
        {
            unsigned desc = 0u;
            if (fgets(marked, sizeof(marked), src) == NULL || sscanf(marked, " movl $%u,", &desc) != 1)
            {
                exit(2);
            }
            const unsigned fn = desc >> 16;
            if (fn < last || fn >= nfunctions || nbytes == sizeof(bytes))
            {
                exit(2);
            }
            last = fn;
            Function* const f = &functions[fn];
            if (f->count == 0u)
            {
                f->start = nbytes;
            }
            const unsigned mode = (desc >> 7) & 15u;
            bytes[nbytes++] = mode < 9u ? (desc & 127u) : mode % 2u != 0u ? 4u : 8u;
            f->count += 1u;
        }
    }
    if (ferror(names) || fclose(names) || ferror(src) || fclose(src))
    {
        exit(2);
    }
}

static void select_function(const char* name)
{
    current = NULL;
    for (unsigned i = 0u; i < nfunctions; i += 1u)
    {
        if (strcmp(name, functions[i].name) == 0 && !functions[i].seen)
        {
            current = &functions[i];
            current->seen = true;
            break;
        }
    }
    if (current == NULL)
    {
        fprintf(stderr, "no function %s\n", name);
        exit(2);
    }
}

static void verify(unsigned n)
{
    if (!current || current->at >= current->count)
    {
        fprintf(stderr, "missing operand for %s", original);
        exit(2);
    }
    const unsigned actual = bytes[current->start + current->at++];
    if (n == 0u || actual != n)
    {
        if (mismatches < 4u)
        {
            fprintf(stderr, "%u wanted %u, traced %u at %s", matched + mismatches, n, actual, original);
        }
        mismatches += 1u;
    }
    else
    {
        matched += 1u;
    }
}

int main(int argc, char** argv)
{
    FILE* const src = argc == 3 ? fopen(argv[1], "r") : NULL;
    FILE* const names = argc == 3 ? fopen(argv[2], "r") : NULL;
    if (!src || !names)
    {
        exit(2);
    }
    read_map(src, names);
    while (fgets(original, sizeof(original), stdin))
    {
        char name[256];
        if (sscanf(original, " %*x <%255[^>]>", name) == 1)
        {
            select_function(name);
            continue;
        }
        char op[96];
        if (sscanf(original, " %*x: %95s", op) != 1 || strcmp(op, "nop") == 0 || strncmp(op, "prefetch", 8u) == 0)
        {
            continue;
        }
        const char* word = strstr(original, " ptr ");
        if (word)
        {
            while (word > original && word[-1] >= 'a' && word[-1] <= 'z')
            {
                word -= 1;
            }
            verify(width(word));
        }
        if (strcmp(op, "push") == 0 || strcmp(op, "pop") == 0 || strcmp(op, "ret") == 0 || strcmp(op, "call") == 0)
        {
            verify(8u);
            stack += 1u;
        }
    }
    bool extra = false;
    for (unsigned i = 0u; i < nfunctions; i += 1u)
    {
        extra |= !functions[i].seen || functions[i].count != functions[i].at;
    }
    printf("%u matched (%u stack), %u mismatches, trailing entry %u\n", matched, stack, mismatches, (unsigned)extra);
    return !matched || mismatches || extra || ferror(stdin);
}
