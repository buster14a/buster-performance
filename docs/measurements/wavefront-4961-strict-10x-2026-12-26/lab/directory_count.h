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
    uint64_t considered;
    uint64_t possible;
    uint64_t occupied;
    uint64_t accepted;
    uint64_t narrow;
    uint64_t miss_probes;
    uint64_t lookup_hits;
    uint64_t observed;
    uint64_t tested;
};
static Inventory work;
static uint8_t catalog_seen[2048];

static void work_note(WfEngine* e, const char* path)
{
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
        work.considered,
        work.possible,
        work.occupied,
        work.accepted,
        work.narrow,
        work.miss_probes,
        work.lookup_hits,
        work.observed,
        work.tested,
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
    memset(catalog_seen, 0, sizeof(catalog_seen));
}
