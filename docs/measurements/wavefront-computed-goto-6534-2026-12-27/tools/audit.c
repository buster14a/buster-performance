// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Check a fixed-address luaV_execute comparison using the main file and its disassembly.
// Args: original, patched, hex .text address and hex .text file offset. See README for the listing.
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum
{
    MaxBytes = 1 << 20,
};
static unsigned char expected[MaxBytes];
static unsigned char observed[MaxBytes];

static void check(bool valid)
{
    if (!valid)
    {
        fputs("control is inconsistent with the original\n", stderr);
        exit(1);
    }
}

static size_t read_file(const char* path, unsigned char* bytes)
{
    FILE* const file = fopen(path, "rb");
    check(file != NULL);
    const size_t n = fread(bytes, 1, MaxBytes, file);
    check(n > 0 && feof(file) && !ferror(file) && fclose(file) == 0);
    return n;
}

static unsigned long hex(const char* s)
{
    char* end;
    const unsigned long value = strtoul(s, &end, 16);
    check(s != end && *end == 0 && value <= 0x7ffffffful);
    return value;
}

int main(int argc, char** argv)
{
    check(argc == 5);
    const size_t n = read_file(argv[1], expected);
    check(n == read_file(argv[2], observed));
    const unsigned long base = hex(argv[3]);
    const unsigned long off = hex(argv[4]);
    char line[1024];
    unsigned long hub = 0;
    unsigned short_count = 0;
    unsigned near_count = 0;
    while (fgets(line, sizeof(line), stdin))
    {
        char op[32];
        char arg[80];
        unsigned long addr;
        if (sscanf(line, " %lx: %31s %79s", &addr, op, arg) == 3 && strcmp(op, "jmp") == 0)
        {
            check(addr >= base && addr - base + off + 5 <= n);
            unsigned char* const bytes = expected + (addr - base + off);
            if (*arg == '*')
            {
                check(!hub && strcmp(arg, "*%rcx") == 0 && bytes[0] == 0xff && bytes[1] == 0xe1);
                hub = addr;
            }
            else
            {
                const size_t len = bytes[0] == 0xeb ? 2 : 5;
                check(len == 2 || bytes[0] == 0xe9);
                long disp = 0;
                for (size_t j = len; j > 1; j -= 1)
                {
                    disp = disp * 256 + bytes[j - 1];
                }
                if (bytes[len - 1] & 0x80)
                {
                    disp -= 1L << (8 * (len - 1));
                }
                const unsigned long target = hex(arg);
                check((long)addr + (long)len + disp == (long)target);
                if (target == hub)
                {
                    short_count += len == 2;
                    near_count += len == 5;
                    bytes[0] = 0xff;
                    bytes[1] = 0xe1;
                    memset(bytes + 2, 0xcc, len - 2);
                }
            }
        }
    }
    check(!ferror(stdin) && hub != 0 && short_count + near_count == 77 && memcmp(expected, observed, n) == 0);
    printf("%s\t%lx\t%u\t%u\t%zu\n", argv[1], hub, short_count, near_count, n);
    return 0;
}
