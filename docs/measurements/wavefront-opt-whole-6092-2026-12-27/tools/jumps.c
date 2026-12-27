// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// objdump -dw --no-show-raw-insn --disassemble=luaV_execute EXE | jumps ARM LAYOUT
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum
{
    MAX_JUMPS = 4096,
};

typedef struct Jump
{
    unsigned long address;
    unsigned long target;
    int incoming;
    bool indirect;
    bool memory;
} Jump;

static Jump jumps[MAX_JUMPS];

static void check(bool valid)
{
    if (!valid)
    {
        fputs("expected one GNU objdump listing for luaV_execute, x86-64, AT&T syntax\n", stderr);
        exit(1);
    }
}

int main(int argc, char** argv)
{
    check(argc == 3);
    char line[2048];
    int count = 0;
    int rows = 0;
    unsigned long start = 0;
    unsigned long last = 0;
    while (fgets(line, sizeof(line), stdin))
    {
        check(strchr(line, '\n') != NULL);
        if (strstr(line, " <luaV_execute>:"))
        {
            check(start == 0 && sscanf(line, "%lx", &start) == 1 && start != 0);
        }
        else if (strstr(line, ":\t"))
        {
            unsigned long pc = 0;
            char op[64];
            char arg[256];
            const int n = sscanf(line, " %lx: %63s %255s", &pc, op, arg);
            check(n >= 2 && start != 0 && (rows == 0 ? pc == start : pc > last));
            last = pc;
            ++rows;
            if (strcmp(op, "jmp") == 0 || strcmp(op, "jmpq") == 0)
            {
                check(n == 3 && count < MAX_JUMPS);
                Jump* j = jumps + count++;
                j->address = pc;
                if (arg[0] == '*')
                {
                    check(arg[1] != '\0');
                    j->indirect = true;
                    j->memory = arg[1] != '%';
                }
                else
                {
                    char* end = NULL;
                    j->target = strtoul(arg, &end, 16);
                    check(end != arg && *end == 0);
                }
            }
            else
            {
                check(!strstr(line, "jmp ") && !strstr(line, "jmpq "));
            }
        }
        else
        {
            check(!strstr(line, ">:"));
        }
    }
    check(!ferror(stdin) && rows > 0 && count > 0);

    // Count only direct jmp instructions landing on the actual indirect jump.
    // A branch to a preceding load or move is a different machine-code shape.
    int indirect = 0;
    int memory = 0;
    int shared = 0;
    int largest = 0;
    for (int i = 0; i < count; ++i)
    {
        Jump* j = jumps + i;
        if (j->indirect)
        {
            ++indirect;
            memory += j->memory;
            for (int k = 0; k < count; ++k)
            {
                if (!jumps[k].indirect && jumps[k].target == j->address)
                {
                    ++j->incoming;
                    ++shared;
                }
            }
            if (j->incoming > largest)
            {
                largest = j->incoming;
            }
        }
    }
    printf("%s\t%s\t%lx\t%d\t%d\t%d\t%d\t%d\t%d\n", argv[1], argv[2], start, rows,
           count - indirect, indirect - memory, memory, shared, largest);
    check(fflush(stdout) == 0 && !ferror(stdout));
    return 0;
}
