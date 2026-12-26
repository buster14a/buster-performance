// Analyze one hot function in a local diagnostic build. No timing.
// Regenerate the function with clang -S. Compare its uninstrumented machine code
// byte for byte with the original first. Always check output object parity.
// Count each block and each conditional jump's fallthrough. Probes preserve flags,
// do not touch the stack, only use %rax after saving it, and are single-threaded.
// The assembly only targets the static wf_cc entry (write a row to fd 3 on exit).
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct Block Block;
struct Block
{
    unsigned first;
    unsigned insns;
    unsigned moves;
    unsigned stack;
    unsigned branches;
    unsigned jumps;
    unsigned calls;
    unsigned edge;
};

enum { BUSTER_MAX_BLOCKS = 8192 };
static Block blocks[BUSTER_MAX_BLOCKS];
static unsigned used;

static unsigned counter(FILE* out)
{
    if (used == BUSTER_MAX_BLOCKS)
    {
        abort();
    }
    const unsigned i = used++;
    fprintf(out, "\tmovq %%rax,.Lcount_save(%%rip)\n"
                 "\tmovq .Lcount_data+%u(%%rip),%%rax\n"
                 "\tleaq 1(%%rax),%%rax\n"
                 "\tmovq %%rax,.Lcount_data+%u(%%rip)\n"
                 "\tmovq .Lcount_save(%%rip),%%rax\n", i * 8u, i * 8u);
    return i;
}

static void dump_at_exit(FILE* out)
{
    fputs("\tmovq %rdi,.Lcount_save(%rip)\n"
          "\tmovl $1,%eax\n\tmovl $3,%edi\n"
          "\tleaq .Lcount_data(%rip),%rsi\n\tmovl $.Lcount_bytes,%edx\n\tsyscall\n"
          "\tmovq .Lcount_save(%rip),%rdi\n", out);
}

static void instrument(FILE* src, FILE* out, FILE* db, const char* symbol)
{
    static char buffer[262144];
    unsigned line = 0u;
    unsigned n = 0u;
    unsigned dumps = 0u;
    int engine = 0;
    int function = 0;
    int leader = 0;
    while (fgets(buffer, sizeof(buffer), src))
    {
        ++line;
        if (strchr(buffer, '\n') == NULL)
        {
            abort();
        }
        if (!strncmp(buffer, ".Lfunc_end", 10))
        {
            engine = 0;
            function = 0;
        }
        if (!strncmp(buffer, symbol, strlen(symbol)) && buffer[strlen(symbol)] == ':')
        {
            function = 1;
            leader = 1;
        }
        if (!strncmp(buffer, "wf_cc_main:", 11) || !strncmp(buffer, "wf_cc_start_engine:", 19))
        {
            engine = 1;
        }
        if (engine && strstr(buffer, "movl\t$231, %eax"))
        {
            dump_at_exit(out);
            ++dumps;
        }
        if (function && buffer[0] == '.' && strchr(buffer, ':') != NULL)
        {
            leader = 1;
        }
        const int instruction = function && buffer[0] == '\t' && buffer[1] >= 'a' && buffer[1] <= 'z';
        if (instruction && leader)
        {
            n = counter(out);
            blocks[n].first = line;
            leader = 0;
        }
        fputs(buffer, out);
        if (instruction)
        {
            Block* b = &blocks[n];
            ++b->insns;
            b->stack += strstr(buffer, "(%rsp") != NULL;
            b->moves += !strncmp(buffer + 1, "mov", 3);
            b->calls += !strncmp(buffer + 1, "call", 4);
            if (buffer[1] == 'j')
            {
                leader = 1;
                if (!strncmp(buffer + 1, "jmp", 3))
                {
                    ++b->jumps;
                }
                else
                {
                    ++b->branches;
                    b->edge = counter(out);
                }
            }
            if (!strncmp(buffer + 1, "ret", 3))
            {
                leader = 1;
            }
        }
    }
    if (!used || !dumps)
    {
        abort();
    }
    fprintf(out, "\t.bss\n\t.p2align 6\n.Lcount_save:\n\t.zero 8\n"
                 ".Lcount_data:\n\t.zero %u\n\t.set .Lcount_bytes,%u\n", 8u * used, 8u * used);
    if (fwrite(blocks, sizeof(Block), used, db) != used || ferror(src) || ferror(out))
    {
        abort();
    }
}

static void summarize(FILE* db, FILE* raw)
{
    static const char* const project[] = {
        "sqlite3", "shell", "lua33", "musl1336",
        "ctest220", "raddbg", "radbin", "lnk",
    };
    uint64_t counts[BUSTER_MAX_BLOCKS];
    used = (unsigned)fread(blocks, sizeof(Block), BUSTER_MAX_BLOCKS, db);
    unsigned total = 0u;
    for (unsigned i = 0u; i < used; ++i)
    {
        total += blocks[i].insns;
    }
    fprintf(stderr, "%u static instructions, %u counters\n", total, used);
    puts("project\tentry\tinsns\tmov\tstack\tbranch\tjump\tcall\tminority");
    for (unsigned c = 0u; c < 8u; ++c)
    {
        if (!used || fread(counts, sizeof(uint64_t), used, raw) != used)
        {
            abort();
        }
        uint64_t sums[8] = { counts[0] };
        for (unsigned i = 0u; i < used; ++i)
        {
            const Block b = blocks[i];
            const uint64_t k = counts[i];
            sums[1] += b.insns * k;
            sums[2] += b.moves * k;
            sums[3] += b.stack * k;
            sums[4] += b.branches * k;
            sums[5] += b.jumps * k;
            sums[6] += b.calls * k;
            if (b.edge)
            {
                const uint64_t f = counts[b.edge];
                if (f > k)
                {
                    abort();
                }
                sums[7] += f < k - f ? f : k - f;
            }
            if (b.insns)
            {
                fprintf(stderr, "%s\t%u\t%lu\t%lu\t%lu\t%lu\n", project[c], b.first, k, b.insns * k, b.stack * k, b.edge ? k - counts[b.edge] : 0u);
            }
        }
        printf("%s", project[c]);
        for (unsigned j = 0u; j < 8u; ++j)
        {
            printf("\t%lu", sums[j]);
        }
        putchar('\n');
    }
    if (fgetc(raw) != EOF || ferror(raw))
    {
        abort();
    }
}

int main(int argc, char** argv)
{
    int result = 0;
    if (argc == 5)
    {
        FILE* in = fopen(argv[1], "r");
        FILE* out = fopen(argv[2], "w");
        FILE* db = fopen(argv[3], "wb");
        if (!in || !out || !db)
        {
            abort();
        }
        instrument(in, out, db, argv[4]);
        result = fclose(in) || fclose(out) || fclose(db);
    }
    else if (argc == 3)
    {
        FILE* db = fopen(argv[1], "rb");
        FILE* raw = fopen(argv[2], "rb");
        if (!db || !raw)
        {
            abort();
        }
        summarize(db, raw);
        result = fclose(db) || fclose(raw);
    }
    else
    {
        result = 1;
    }
    return result;
}
