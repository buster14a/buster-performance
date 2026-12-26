// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Perfect-path instruction line reuse. The input is a chronological list of
// basic block identities, not PCs in the counting executable. Unseen branch
// targets, the launcher's code, libc and the kernel do not enter this model.
#include "read.h"

enum { Codes = 65536, Lines = 32768, Sets = 64, Capacity = 512, Origin = 0x400000 };
typedef struct Block Block;
struct Block
{
    uint32_t first;
    uint32_t end;
    uint32_t n;
    uint32_t live;
    uint64_t count;
    bool body;
    bool main_loop;
};

typedef struct Node Node;
struct Node
{
    uint16_t up;
    uint16_t down;
};
typedef struct Lru Lru;
struct Lru
{
    Node d[Lines];
    uint16_t head[Sets];
    uint16_t tail[Sets];
    uint16_t size[Sets];
    uint64_t fills;
    unsigned ways;
    unsigned mask;
};

// Each item is either detached or in its unique set. The zero line is
// reserved for links and stream separators.
static void clear(Lru* c, unsigned ways, unsigned sets)
{
    const uint64_t fills = c->fills;
    memset(c, 0, sizeof(*c));
    c->fills = fills;
    c->ways = ways;
    c->mask = sets - 1u;
}

static inline void access_line(Lru* c, unsigned line)
{
    const unsigned set = line & c->mask;
    const unsigned h = c->head[set];
    if (h != line)
    {
        Node* const n = c->d + line;
        if (n->up)
        {
            c->d[n->up].down = n->down;
            if (n->down)
            {
                c->d[n->down].up = n->up;
            }
            else
            {
                c->tail[set] = n->up;
            }
        }
        else
        {
            ++c->fills;
            if (c->size[set] < c->ways)
            {
                ++c->size[set];
                if (!h)
                {
                    c->tail[set] = line;
                }
            }
            else
            {
                Node* const tail = c->d + c->tail[set];
                c->tail[set] = tail->up;
                c->d[tail->up].down = 0u;
                tail->up = 0u;
            }
        }
        if (h)
        {
            c->d[h].up = line;
        }
        c->head[set] = line;
        n->up = 0u;
        n->down = h;
    }
}

typedef struct Future Future;
struct Future
{
    uint32_t next;
    uint16_t line;
};
typedef struct Heap Heap;
struct Heap
{
    Future item[Capacity + 1];
    uint16_t position[Lines];
    unsigned used;
};

static inline void put(Heap* h, unsigned i, Future item)
{
    h->item[i] = item;
    h->position[item.line] = i;
}

// Offline optimum, allowing bypass of incoming lines. Retain the C
// residents with nearest first reuse. A hit makes its next reuse later,
// so its heap key only increases. An eviction only decreases the root.
static uint64_t oracle(const uint16_t* line, uint32_t n, unsigned budget)
{
    uint32_t* const next = malloc((size_t)n * sizeof(*next));
    insist(next != NULL && budget && budget <= Capacity, "next uses");
    uint32_t last[Lines];
    memset(last, 255, sizeof(last));
    for (uint32_t t = n; t > 0u;)
    {
        --t;
        next[t] = last[line[t]];
        last[line[t]] = t;
    }
    Heap h = { 0 };
    uint64_t fills = 0u;
    for (uint32_t t = 0u; t < n; ++t)
    {
        const Future now = { next[t], line[t] };
        unsigned i = h.position[now.line];
        if (!i)
        {
            ++fills;
            if (now.next != UINT32_MAX)
            {
                if (h.used < budget)
                {
                    i = ++h.used;
                }
                else if (now.next < h.item[1].next)
                {
                    h.position[h.item[1].line] = 0u;
                    i = 1u;
                    while (2u * i <= h.used)
                    {
                        unsigned child = i * 2u;
                        if (child < h.used && h.item[child + 1u].next > h.item[child].next)
                        {
                            ++child;
                        }
                        if (now.next >= h.item[child].next)
                        {
                            break;
                        }
                        put(&h, i, h.item[child]);
                        i = child;
                    }
                    put(&h, i, now);
                    i = 0u;
                }
            }
        }
        else
        {
            insist(h.item[i].next == t, "next use invariant");
        }
        if (i)
        {
            while (i > 1u && h.item[i / 2u].next < now.next)
            {
                put(&h, i, h.item[i / 2u]);
                i /= 2u;
            }
            put(&h, i, now);
        }
    }
    free(next);
    return fills;
}

static Block blocks[Codes];
static uint64_t expected[Codes];
static uint32_t line_last[Lines];
static unsigned spare;
static Lru direct;
static Lru small;
static Lru mid;
static Lru large;
static Lru larger;
static Lru half;
static Lru quarter;
static Lru no_loop;
static Lru reserved;
static Lru dense;
static Lru warm;
static Lru free_seven;

typedef struct Count Count;
struct Count
{
    uint64_t processes;
    uint64_t visits;
    uint64_t instructions;
    uint64_t difference;
    uint64_t bytes;
    uint64_t references;
    uint64_t first;
    uint64_t optimal;
    uint64_t body;
    uint64_t entries;
    uint64_t seven;
};
static Count cost;
static uint16_t* stream;
static unsigned limit;
static unsigned length;
static unsigned previous;
static bool in_body;

static void start(void)
{
    clear(&direct, 8, 64);
    clear(&small, 192, 1);
    clear(&mid, Capacity, 1);
    clear(&large, 2 * Capacity, 1);
    clear(&larger, 4 * Capacity, 1);
    clear(&half, Capacity, 1);
    clear(&quarter, Capacity, 1);
    clear(&no_loop, Capacity, 1);
    clear(&reserved, Capacity - 192, 1);
    clear(&dense, Capacity, 1);
    clear(&free_seven, Capacity, 1);
    length = previous = 0u;
    in_body = false;
    ++cost.processes;
}

static void visit(Block* b)
{
    if (!b->live)
    {
        b->live = spare;
        spare += b->end - b->first;
        insist(spare < Lines * 64, "spare footprint");
    }
    const unsigned first = b->first >> 6;
    const unsigned last = (b->end - 1u) >> 6;
    cost.instructions += b->n;
    cost.bytes += b->end - b->first;
    cost.body += b->body ? b->n : 0u;
    cost.seven += b->main_loop ? b->n : 0u;
    cost.entries += b->body && !in_body;
    in_body = b->body;
    ++b->count;
    ++cost.visits;
    for (unsigned j = first; j <= last; ++j)
    {
        if (previous != j)
        {
            if (length == limit)
            {
                insist(limit < (1u << 30), "stream length");
                limit = limit ? 2u * limit : (1u << 18);
                stream = realloc(stream, (size_t)limit * sizeof(*stream));
                insist(stream != NULL, "line stream");
            }
            previous = j;
            stream[length++] = j;
            if (line_last[j] != cost.processes)
            {
                ++cost.first;
                line_last[j] = cost.processes;
            }
            access_line(&direct, j);
            access_line(&small, j);
            access_line(&mid, j);
            access_line(&large, j);
            access_line(&larger, j);
            access_line(&half, j >> 1);
            access_line(&quarter, j >> 2);
            access_line(&warm, j);
        }
        // A shared line can belong to two functions. Keep the line if
        // instructions in it are still needed by the remaining path.
        if (!b->body)
        {
            access_line(&no_loop, j);
            access_line(&reserved, j);
        }
        if (!b->main_loop)
        {
            access_line(&free_seven, j);
        }
    }
    const unsigned end = b->live + b->end - b->first - 1u;
    for (unsigned j = b->live >> 6; j <= (end >> 6); ++j)
    {
        access_line(&dense, j);
    }
}

static void read_map(const char* variant, const char* m, const char* p)
{
    char buf[8192];
    char* v[20];
    FILE* f = file_at("r", "data/tr.%s.%s", m, p);
    insist(fields(f, buf, v, 4) == 3 && !strcmp(v[0], "sites") && number(v[1]) < Codes, "counter header");
    while (fields(f, buf, v, 4))
    {
        unsigned site = (unsigned)number(v[0]);
        insist(site < Codes, "counter site");
        expected[site] = number(v[1]);
    }
    fclose(f);
    f = file_at("r", "dyna/%s-0.map", variant);
    unsigned packed = 64;
    int n = 0;
    while ((n = fields(f, buf, v, 20)))
    {
        insist(n == 14, "interval map");
        const unsigned site = (unsigned)number(v[3]);
        const uint64_t raw = number(v[1]);
        const unsigned len = (unsigned)number(v[2]);
        insist(site + 1u < Codes && raw >= Origin + 256 && raw + len <= Origin + 64u * Lines, "PC");
        const unsigned pc = (unsigned)(raw - Origin);
        Block* b = blocks + site + 1u;
        if (!b->n)
        {
            b->first = pc;
            b->live = expected[site] ? packed : 0u;
            b->body = !strcmp(v[13], "wf_lower_function_body_fast") || !strcmp(v[13], "wf_eval_expr");
            b->main_loop = b->body || !strcmp(v[13], "wf_lex_tile_core") || !strcmp(v[13], "wf_pp_expand_raw_to_tile") ||
                           !strcmp(v[13], "wf_encode_flush") || !strcmp(v[13], "wf_handle_directive") ||
                           !strcmp(v[13], "wf_warp_inactive_if");
        }
        else
        {
            insist(b->end == pc, "block is not contiguous");
        }
        b->end = pc + len;
        ++b->n;
        if (expected[site])
        {
            packed += len;
        }
    }
    fclose(f);
    insist(packed < Lines * 64, "packed footprint");
    spare = packed;
}

static void finish(void)
{
    insist(length, "empty stream");
    cost.references += length;
    cost.optimal += oracle(stream, length, Capacity);
}

static uint64_t measured_lines(const char* m, const char* p)
{
    char buf[8192];
    char* v[30];
    double lines = 0.;
    FILE* f = file_at("r", "tables/redirects.tsv");
    while (fields(f, buf, v, 30))
    {
        if (!strcmp(v[0], m) && !strcmp(v[1], p))
        {
            lines = strtod(v[2], NULL);
        }
    }
    fclose(f);
    f = file_at("r", "tables/metrics.tsv");
    uint64_t ins = 0;
    while (fields(f, buf, v, 30))
    {
        if (!strcmp(v[0], m) && !strcmp(v[1], p) && !strcmp(v[2], "ins_u"))
        {
            ins = (uint64_t)strtod(v[5], NULL);
        }
    }
    fclose(f);
    insist(ins > 0u && lines > 0., "PMU instruction fills");
    return (uint64_t)llround(lines * ins / 1000.);
}

static void report(const char* m, const char* p, bool local)
{
    for (unsigned k = 1u; k < Codes; ++k)
    {
        const Block* b = blocks + k;
        if (b->n)
        {
            const uint64_t predicted = expected[k - 1u];
            const uint64_t delta = predicted > b->count ? predicted - b->count : b->count - predicted;
            cost.difference += b->n * delta;
        }
    }
    insist(local || cost.difference < cost.instructions / 1000u, "path differs by more than 0.1% of dynamic instructions");
    const uint64_t fills = measured_lines(m, p);
    insist(cost.first <= cost.optimal && cost.optimal <= mid.fills && mid.fills <= small.fills &&
           small.fills <= cost.references && larger.fills <= large.fills && large.fills <= mid.fills,
           "capacity ordering");
    printf("%s\t%s\t%lu\t%lu\t%lu\t%lu\t%lu\t%lu\t%lu\t%lu\t%lu\t%lu\t%lu\t%lu\t%lu\t%lu\t%lu\t%lu"
           "\t%lu\t%lu\t%lu\t%lu\t%lu\t%lu\t%lu\t%lu\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\n",
           m, p, cost.processes, cost.visits, cost.instructions, cost.bytes, cost.difference,
           cost.references, cost.first, fills, direct.fills, small.fills, mid.fills, large.fills, larger.fills,
           cost.optimal, warm.fills, half.fills, quarter.fills, dense.fills, no_loop.fills, reserved.fills,
           free_seven.fills, cost.body, cost.entries, cost.seven,
           (double)direct.fills / fills, (double)cost.optimal / mid.fills, (double)no_loop.fills / mid.fills,
           (double)reserved.fills / mid.fills, (double)free_seven.fills / mid.fills,
           (double)cost.body / cost.instructions, (double)cost.body / cost.entries, (double)cost.seven / cost.instructions);
}

static void trace(const char* m, const char* p, bool local)
{
    read_map(!strcmp(m, "strict") ? "strict" : "base", m, p);
    clear(&warm, Capacity, 1);
    uint16_t buffer[32768];
    size_t n = 0;
    while ((n = fread(buffer, 1, sizeof(buffer), stdin)))
    {
        insist(!(n & 1u), "partial block ID");
        for (size_t j = 0; j < n / 2u; ++j)
        {
            if (buffer[j])
            {
                if (!length)
                {
                    start();
                }
                Block* const b = &blocks[buffer[j]];
                insist(b->n && b->end > b->first, "unknown basic block");
                visit(b);
            }
            else
            {
                finish();
                length = 0u;
            }
        }
    }
    insist(feof(stdin) && !length && cost.processes == (!strcmp(m, "cold") ? (uint64_t)units[project(p)] : 1u),
           "process framing");
    report(m, p, local);
    free(stream);
}

// Check against exhaustive replacement with bypass for small alphabets.
// These inputs test the arithmetic only. They are never used as workloads.
static unsigned best(const uint16_t* x, unsigned n, unsigned seen, unsigned budget)
{
    unsigned v = 0;
    if (n)
    {
        const unsigned bit = 1u << x[0];
        v = best(x + 1u, n - 1u, seen, budget);
        if (!(seen & bit))
        {
            if ((unsigned)__builtin_popcount(seen) < budget)
            {
                v = best(x + 1u, n - 1u, seen | bit, budget);
            }
            else
            {
                for (unsigned s = seen; s; s &= s - 1u)
                {
                    const unsigned candidate = best(x + 1u, n - 1u, (seen ^ (s & -s)) | bit, budget);
                    v = candidate < v ? candidate : v;
                }
            }
            ++v;
        }
    }
    return v;
}

static void check(void)
{
    uint16_t a[16];
    for (unsigned test = 0; test < 4096u; ++test)
    {
        for (unsigned j = 0; j < 6u; ++j)
        {
            a[j] = 1u + ((test >> (2u * j)) & 3u);
        }
        for (unsigned d = 2; d <= 3; ++d)
        {
            insist(best(a, 6, 0, d) == oracle(a, 6, d), "oracle self-test");
        }
    }
    for (unsigned g = 1u; g <= 4u; g *= 2u)
    {
        unsigned ref[4][7] = { { 0 } };
        unsigned state = 57u;
        uint64_t misses = 0;
        mid.fills = 0;
        clear(&mid, 7u, g);
        for (unsigned t = 0; t < 100000u; ++t)
        {
            state = state * 69069u + 12345u;
            const unsigned item = 1u + ((state >> 15) % 31u);
            unsigned* r = ref[item & (g - 1u)];
            unsigned i = 0;
            while (i < 7u && r[i] != item)
            {
                ++i;
            }
            if (i == 7u)
            {
                --i;
                ++misses;
            }
            for (; i; --i)
            {
                r[i] = r[i - 1u];
            }
            r[0] = item;
            access_line(&mid, item);
            insist(mid.fills == misses, "LRU self-test");
        }
    }
    puts("8192 oracle and 300000 LRU comparisons passed");
}

int main(int argc, char** argv)
{
    if (argc == 2 && !strcmp(argv[1], "check"))
    {
        check();
    }
    else if (argc == 2 && !strcmp(argv[1], "header"))
    {
        puts("mode\tproject\tprocesses\tvisits\tins\tbytes\tdelta_ins\tline_runs\tfirst_lines\tpmu_approx\tset_8w"
             "\tlru12\tlru32\tlru64\tlru128\toptimal\tacross_exec\thalf\tquarter\tlive_dense"
             "\tfree_body\treserve12\tfree_seven\tbody_ins\tbody_runs\tseven_ins"
             "\tset_over_pmu\topt_over_lru\tfree_ratio\treserved_ratio\tseven_ratio\tbody_share\tbody_length\tseven_share");
    }
    else
    {
        insist(argc == 3 || (argc == 4 && !strcmp(argv[3], "local")), "reuse mode project [local] < ordered.ids");
        trace(argv[1], argv[2], argc == 4);
    }
    return 0;
}
