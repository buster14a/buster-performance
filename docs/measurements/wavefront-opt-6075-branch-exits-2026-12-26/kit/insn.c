// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Callgrind instruction counts at linked non-PIE addresses, joined with GNU objdump -d -Mintel --no-show-raw-insn.
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { BASE = 0x400000, SPAN = 0x400000 };
static unsigned long count[SPAN];

typedef struct Row Row;
struct Row
{
    char op[32];
    char operands[224];
    unsigned long count;
};

static const char *names[] = {
    "exe", "jcc", "jmp", "call", "setcc", "cmov", "test", "cmp", "imm01", "zext", "sext", "lea", "imul", "reg_mov",
    "stack_src", "stack_dst", "mem_src", "mem_dst", "wide_reg", "set_zext_test_jcc", "set_test_jcc",
    "imm01_test_jcc", "cmp_test_jcc", "indexed", "load_test", "load_cmp", "jmp_indirect", "xor_zero", "push_pop",
    "test8", "endbr"
};

static bool is(const Row *r, const char *op)
{
    return strcmp(r->op, op) == 0;
}

static bool starts(const char *s, const char *what)
{
    return strncmp(s, what, strlen(what)) == 0;
}

static bool imm01(const Row *r)
{
    const char *sep = strchr(r->operands, ',');
    return is(r, "mov") && sep != NULL && (strcmp(sep, ",0x0") == 0 || strcmp(sep, ",0x1") == 0);
}

static bool matches(const Row *r, const char *s)
{
    const size_t n = strcspn(r->operands, ",");
    return n > 0 && strncmp(r->operands, s, n) == 0 && (s[n] == 0 || s[n] == ',');
}

static bool self(const Row *r)
{
    const char *sep = strchr(r->operands, ',');
    return sep != NULL && matches(r, sep + 1);
}

static bool reg_mov(const Row *r)
{
    return is(r, "mov") && !strchr(r->operands, '[') && !strstr(r->operands, "0x");
}

static void record(const Row *p, const Row *q, const Row *r, const Row *s, unsigned long *total)
{
    const bool jcc = s->op[0] == 'j' && !is(s, "jmp");
    const char *mem = strchr(s->operands, '[');
    const char *sep = strchr(s->operands, ',');
    const bool stack = mem && (starts(mem, "[rsp") || starts(mem, "[rbp"));
    const bool src = mem && sep && mem > sep && !is(s, "lea");
    const bool dst = mem && sep && mem < sep && !is(s, "cmp") && !is(s, "test") && !is(s, "nop");
    const bool test = jcc && is(r, "test") && self(r);
    const char *qr = strchr(q->operands, ',');
    const char *rs = strchr(r->operands, ',');
    const bool zext_test = test && is(q, "movzx") && qr && matches(q, r->operands) && matches(p, qr + 1);
    const bool load = starts(r->op, "mov") && rs && strchr(rs, '[');
    const size_t arglen = strcspn(s->operands, ",");
    const bool flags[] = {
        true,
        jcc,
        is(s, "jmp"),
        is(s, "call"),
        starts(s->op, "set"),
        starts(s->op, "cmov"),
        is(s, "test"),
        is(s, "cmp"),
        imm01(s),
        is(s, "movzx"),
        starts(s->op, "movsx"),
        is(s, "lea"),
        is(s, "imul"),
        reg_mov(s),
        src && stack,
        dst && stack,
        src && !stack,
        dst && !stack,
        strstr(s->operands, "ymm") || strstr(s->operands, "zmm"),
        zext_test && starts(p->op, "set") && p->count == s->count && q->count == s->count && r->count == s->count,
        test && starts(q->op, "set") && matches(q, r->operands) && q->count == s->count && r->count == s->count,
        test && imm01(q) && matches(q, r->operands) && q->count == s->count && r->count == s->count,
        jcc && (is(r, "cmp") || is(r, "test")),
        mem && strchr(mem, '*'),
        load && is(s, "test") && matches(r, s->operands),
        load && is(s, "cmp") && (matches(r, s->operands) || (sep && matches(r, sep + 1))),
        is(s, "jmp") && (mem || s->operands[0] == 'r'),
        is(s, "xor") && self(s),
        is(s, "push") || is(s, "pop"),
        is(s, "test") && self(s) && arglen && (s->operands[arglen-1]=='b' || s->operands[arglen-1]=='l' || s->operands[arglen-1]=='h'),
        starts(s->op, "endbr")
    };
    _Static_assert(sizeof(flags) / sizeof(*flags) == sizeof(names) / sizeof(*names), "counter names");
    for (unsigned i = 0; i < sizeof(flags) / sizeof(*flags); ++i)
    {
        total[i] += flags[i] * s->count;
    }
}

int main(int argc, char **argv)
{
    unsigned long total[sizeof(names) / sizeof(*names)] = {0};
    unsigned long summary = 0;
    char line[2048];
    bool child = false;
    bool ok = argc >= 3;
    FILE *cg = ok ? fopen(argv[1], "r") : NULL;
    FILE *dis = ok ? fopen(argv[2], "r") : NULL;
    ok = cg && dis;
    while (ok && fgets(line, sizeof(line), cg))
    {
        if (starts(line, "summary:"))
        {
            summary = strtoul(line + 8, NULL, 10);
        }
        else if (starts(line, "calls="))
        {
            child = true;
        }
        else if (starts(line, "0x"))
        {
            char *end;
            const unsigned long pc = strtoul(line, &end, 16);
            (void)strtoul(end, &end, 10);
            const unsigned long n = strtoul(end, NULL, 10);
            if (!child && pc >= BASE && pc < BASE + SPAN)
            {
                count[pc - BASE] += n;
            }
            child = false;
        }
    }
    Row rows[4] = {0};
    unsigned i = 0;
    const unsigned long floor = argc > 3 ? strtoul(argv[3], NULL, 10) : 0;
    while (ok && fgets(line, sizeof(line), dis))
    {
        unsigned long pc;
        Row s = {0};
        if (sscanf(line, " %lx: %31s %223[^#\n]", &pc, s.op, s.operands) >= 2 && pc >= BASE && pc < BASE + SPAN)
        {
            size_t end = strlen(s.operands);
            while (end && s.operands[end - 1] == ' ')
            {
                s.operands[--end] = 0;
            }
            s.count = count[pc - BASE];
            if (s.count && s.count >= floor && floor)
            {
                printf("%lu\t%s", s.count, line);
            }
            record(&rows[(i+1)%4], &rows[(i+2)%4], &rows[(i+3)%4], &s, total);
            rows[i%4] = s;
            ++i;
        }
        else if (strchr(line, '<'))
        {
            memset(rows, 0, sizeof(rows));
        }
    }
    if (!floor && ok)
    {
        printf("summary\t%lu\n", summary);
        for (i = 0; i < sizeof(names) / sizeof(*names); ++i)
        {
            printf("%s\t%lu\n", names[i], total[i]);
        }
    }
    return ok && summary >= total[0] && total[0] ? 0 : 1;
}
