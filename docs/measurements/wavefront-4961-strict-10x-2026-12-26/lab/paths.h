// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Included only for untimed inventories. No stdio or allocation before libc.
typedef struct Inventory Inventory;
struct Inventory
{
    uint64_t headers;
    uint64_t header_bytes;
    uint64_t mapped_bytes;
    uint64_t lexed;
    uint64_t tokens;
    uint64_t tiles;
    uint64_t overlap;
    uint64_t pack;
    uint64_t literals;
    uint64_t body;
    uint64_t functions;
    uint64_t biggest;
    uint64_t mops;
    uint64_t positions;
    uint64_t contractions;
    uint64_t reductions;
    uint64_t assignment;
    uint64_t binary;
    uint64_t lines;
    uint64_t queries;
    uint64_t query_bytes;
    uint64_t false_guards;
    uint64_t closed;
    uint64_t close_bytes;
    uint64_t special;
    uint64_t raw;
    uint64_t zero_len;
    uint64_t gline[16];
};
static Inventory work;

static void work_note(WfEngine* e, const char* path)
{
    uint32_t footprint = 0;
    for (unsigned i = 0; i < 16; ++i)
    {
        footprint += (uint32_t)__builtin_popcountll(work.gline[i]);
    }
    const uint64_t fields[] = {
        work.headers,
        work.header_bytes,
        work.mapped_bytes,
        work.lexed,
        work.tokens,
        work.tiles,
        work.overlap,
        work.pack,
        work.literals,
        work.body,
        work.functions,
        work.biggest,
        work.mops,
        e->text_used,
        e->elf_out_size,
        e->stats.total_tokens,
        e->stats.total_idents,
        e->sym_count,
        e->reloc_count,
        sizeof(WfTile),
        sizeof(WfEngine),
        work.positions,
        work.contractions,
        work.reductions,
        work.assignment,
        work.binary,
        work.lines,
        work.queries,
        work.query_bytes,
        work.false_guards,
        work.closed,
        work.close_bytes,
        work.special,
        work.raw,
        work.zero_len,
        footprint,
    };
    char text[1024] = "work\t";
    size_t n = 5u;
    const char* base = strrchr(path, '/');
    base = base ? base + 1 : path;
    if (strlen(base) > 255u)
    {
        wf_sys_exit(80);
    }
    memcpy(text + n, base, strlen(base));
    n += strlen(base);
    for (size_t i = 0u; i < sizeof(fields) / sizeof(fields[0]); ++i)
    {
        char digits[24];
        size_t used = 0;
        uint64_t v = fields[i];
        do
        {
            digits[used++] = (char)('0' + v % 10);
            v /= 10;
        }
        while (v != 0u);
        text[n++] = '\t';
        while (used)
        {
            text[n++] = digits[--used];
        }
    }
    text[n++] = '\n';
    if (wf_sys_call3(SYS_write, 2, (long)text, (long)n) != (long)n)
    {
        wf_sys_exit(81);
    }
    work = (Inventory){ 0 };
}
