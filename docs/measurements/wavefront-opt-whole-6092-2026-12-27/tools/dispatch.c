// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Count visits to unconditional jumps inside one disassembled function.
// The visit file on stdin comes from the earlier "insn CG ASM 1" reader.
// The other input uses objdump -dw --no-show-raw-insn --disassemble=luaV_execute.
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum
{
    MAX_OPS = 16384,
};

typedef struct Op
{
    unsigned long pc;
    unsigned long target;
    unsigned long visits;
    bool direct;
    bool indirect;
} Op;

static Op ops[MAX_OPS];
static unsigned used;

static void check(bool valid, const char* message)
{
    if (!valid)
    {
        fprintf(stderr, "%s\n", message);
        exit(1);
    }
}

static Op* locate(unsigned long pc)
{
    unsigned lo = 0;
    unsigned hi = used;
    while (lo < hi)
    {
        const unsigned mid = lo + (hi - lo) / 2;
        if (ops[mid].pc < pc)
        {
            lo = mid + 1;
        }
        else
        {
            hi = mid;
        }
    }
    return lo < used && ops[lo].pc == pc ? ops + lo : NULL;
}

static void listing(const char* name)
{
    FILE* const file = fopen(name, "r");
    check(file != NULL, "disassembly");
    char line[2048];
    unsigned long start = 0;
    while (fgets(line, sizeof(line), file))
    {
        check(strchr(line, '\n') != NULL, "truncated disassembly");
        if (strstr(line, " <luaV_execute>:"))
        {
            check(start == 0 && sscanf(line, "%lx", &start) == 1 && start != 0, "function start");
        }
        else if (strstr(line, ":\t"))
        {
            char mnemonic[64];
            char arg[256];
            check(used < MAX_OPS && start > 0, "function size");
            Op* const op = ops + used;
            const int n = sscanf(line, " %lx: %63s %255s", &op->pc, mnemonic, arg);
            check(n >= 2 && (used ? op->pc > ops[used - 1].pc : op->pc == start), "instruction address");
            if (strcmp(mnemonic, "jmp") == 0 || strcmp(mnemonic, "jmpq") == 0)
            {
                check(n == 3, "missing jump target");
                op->indirect = arg[0] == '*';
                op->direct = !op->indirect;
                if (op->direct)
                {
                    char* end = NULL;
                    op->target = strtoul(arg, &end, 16);
                    check(end != arg && *end == 0, "direct jump address");
                }
            }
            else
            {
                check(!strstr(line, "jmp ") && !strstr(line, "jmpq "), "unexpected jump spelling");
            }
            ++used;
        }
        else
        {
            check(!strstr(line, ">:"), "extra function");
        }
    }
    check(used > 0 && !ferror(file) && fclose(file) == 0, "incomplete disassembly");
}

int main(int argc, char** argv)
{
    check(argc == 4, "usage: dispatch ARM SCRIPT LISTING < visits");
    listing(argv[3]);

    unsigned long application = 0;
    unsigned long last = 0;
    char line[2048];
    while (fgets(line, sizeof(line), stdin))
    {
        unsigned long hits = 0;
        unsigned long pc = 0;
        int end = 0;
        const int fields = sscanf(line, "%lu %lx:%n", &hits, &pc, &end);
        check(fields == 2 && end > 0 && hits > 0 && pc > last && strchr(line, '\n'), "invalid visit row");
        last = pc;
        application += hits;
        if (pc >= ops[0].pc && pc <= ops[used - 1].pc)
        {
            Op* const op = locate(pc);
            check(op != NULL, "listing and visit addresses differ");
            op->visits = hits;
        }
    }
    check(!ferror(stdin), "reading visit rows");

    unsigned long function = 0;
    unsigned long direct = 0;
    unsigned long indirect = 0;
    unsigned long shared = 0;
    unsigned long active = 0;
    for (unsigned i = 0; i < used; ++i)
    {
        const Op* const op = ops + i;
        function += op->visits;
        if (op->indirect)
        {
            indirect += op->visits;
        }
        if (op->direct)
        {
            direct += op->visits;
            const Op* const next = locate(op->target);
            if (next != NULL && next->indirect)
            {
                shared += op->visits;
                active += op->visits > 0;
            }
        }
    }
    check(function > 0 && shared <= indirect, "inconsistent visits");
    printf("%s\t%s\t%lu\t%lu\t%lu\t%lu\t%lu\t%lu\n", argv[1], argv[2], application, function,
           direct, indirect, shared, active);
    check(fflush(stdout) == 0 && !ferror(stdout), "write");
    return 0;
}
