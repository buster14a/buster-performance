// Standalone experiment for buster14a/buster#5692. See README.md for the pinned checkout and build command.
// Exercise both widths in the candidate with synthetic uses and definitions after DCE.
#define _GNU_SOURCE
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <buster/base.h>
#include <buster/compiler/c_wavefront_opt_b2_soa.c>
#include "wf_opt_b2_graphs.c"

#ifdef NDEBUG
#error This experiment requires assertions
#endif

#define BUSTER_WIDTH 513u
#define BUSTER_N 6u

typedef struct Graph Graph;
struct Graph
{
    B2Graph b2;
    uint32_t n;
    uint32_t order[BUSTER_N];
    uint32_t place[BUSTER_N];
    uint32_t succ[BUSTER_N];
    uint32_t pred[BUSTER_N];
    uint32_t dominated[BUSTER_N];
    uint32_t suffix[BUSTER_N];
    uint32_t natural[BUSTER_N];
    uint32_t region[BUSTER_N];
    bool reducible;
};

typedef struct Fact Fact;
struct Fact
{
    uint32_t gen;
    uint32_t kill;
    uint32_t live;
};

static uint32_t bit(uint32_t b)
{
    return UINT32_C(1) << b;
}

// Each mask here is a set of blocks. Targets themselves count even when they kill the incoming value.
static uint32_t before(const Graph* g, uint32_t targets, uint32_t allowed)
{
    uint32_t seen = targets;
    for (uint32_t todo = seen; todo != 0u;)
    {
        const uint32_t next = g->pred[__builtin_ctz(todo)] & allowed & ~seen;
        todo = (todo & (todo - 1u)) | next;
        seen |= next;
    }
    return seen;
}

static bool prepare(WfOptIrArena* arena, Graph* g, const B2GraphEdges* edges)
{
    wf_opt_ir_arena_reset(arena);
    memset(g, 0, sizeof(*g));
    g->n = edges->blocks;
    uint32_t count = 0u;
    assert(g->n <= BUSTER_N && b2g_make(arena, &g->b2, edges));
    assert(wf_b2_compute_rpo(arena, &g->b2.fn, g->order, g->place, &count));
    const bool reachable = count == g->n;
    if (reachable)
    {
        for (uint32_t b = 0u; b < count; b += 1u)
        {
            for (uint32_t i = 0u; i < edges->count[b]; i += 1u)
            {
                const uint32_t v = edges->to[b][i];
                g->succ[b] |= bit(v);
                g->pred[v] |= bit(b);
            }
        }
        uint32_t suffix = 0u;
        g->reducible = true;
        for (uint32_t ri = count; ri > 0u; ri -= 1u)
        {
            const uint32_t h = g->order[ri - 1u];
            suffix |= bit(h);
            g->suffix[h] = suffix;
            g->dominated[h] = (bit(count) - 1u) & ~b2g_reach(g->succ, h);
            const uint32_t tails = g->pred[h] & suffix;
            const uint32_t latches = tails & g->dominated[h];
            g->reducible = g->reducible && tails == latches;
            g->natural[h] = bit(h) | before(g, latches & ~bit(h), ~bit(h));
            g->region[h] = before(g, bit(h), suffix);
        }
        uint32_t inner[BUSTER_N + 1u] = { 0u };
        uint32_t parent[BUSTER_N + 2u] = { 0u };
        uint32_t sizes[BUSTER_N + 2u] = { 0u };
        assert(g->b2.fn.succ_count == 0u ||
               wf_b2_sweep_loops(&g->b2.fn, g->order, g->place, count, inner, parent, sizes) == g->reducible);
    }
    return reachable;
}

// Use the same ID assignment and 64-bit / ZMM dispatch as the compiler. Every fact has at least one use.
// The named strict-SSA fixtures use instruction IDs. The exhaustive transfer tables use home bits.
static void solve_b2(WfOptIrArena* arena, Graph* g, Fact* facts, uint32_t width, bool ssa)
{
    WfOptFunc* const fn = &g->b2.fn;
    WfOptHomeWrite writes[BUSTER_N * BUSTER_WIDTH];
    uint8_t active[BUSTER_N * BUSTER_WIDTH];
    uint32_t def[BUSTER_WIDTH] = { 0u };
    uint64_t pairs[BUSTER_N * BUSTER_WIDTH];
    WfB2SoaXbbAcc uses = { .up_pairs = pairs };
    WfB2SoaCtx ctx = {
        .inst_bb = def,
        .hw_live = active
    };
    const size_t saved = arena->used;
    uint32_t order[BUSTER_N];
    uint32_t place[BUSTER_N];
    uint32_t layout[BUSTER_N];
    uint32_t depth[BUSTER_N];
    memcpy(order, g->order, sizeof(order));
    memcpy(place, g->place, sizeof(place));
    WfOptB2FuncOut out = {
        .layout = layout,
        .rpo_count = g->n,
        .rpo_order = order,
        .rpo_num = place
    };
    assert(width <= BUSTER_WIDTH);
    assert(wf_b2_compute_exact_loop_depth(arena, fn, order, place, g->n, depth, layout, &ctx.loops));
    assert(g->reducible || ctx.loops.from == NULL);
    fn->home_write_count = 0u;
    fn->home_writes = writes;
    fn->inst_count = ssa ? width : 0u;
    fn->home_count = ssa ? 0u : width;
    for (uint32_t b = 0u; b < g->n; b += 1u)
    {
        WfOptBlock* const block = &fn->blocks[b];
        block->hw_count = 0u;
        block->hw_off = fn->home_write_count;
        for (uint32_t x = 0u; !ssa && x < width; x += 1u)
        {
            if ((facts[x].kill & bit(b)) != 0u)
            {
                writes[fn->home_write_count].home = x;
                writes[fn->home_write_count].val = 0u;
                active[fn->home_write_count] = 1u;
                fn->home_write_count += 1u;
                block->hw_count += 1u;
            }
        }
    }
    for (uint32_t x = 0u; x < width; x += 1u)
    {
        assert(facts[x].gen != 0u);
        if (ssa)
        {
            assert(__builtin_popcount(facts[x].kill) == 1 && (facts[x].gen & facts[x].kill) == 0u);
            def[x] = (uint32_t)__builtin_ctz(facts[x].kill);
            assert((facts[x].gen & ~g->dominated[def[x]]) == 0u);
        }
        for (uint32_t m = facts[x].gen; m != 0u; m &= m - 1u)
        {
            wf_b2_soa_add_xbb(&uses, (uint32_t)__builtin_ctz(m), x);
        }
    }
    if (!ssa)
    {
        WfOptSoAFunc sf = { .home_count = width, .val_count = width, .base_fn = fn };
        assert(wf_b2_soa_dce_homes_fixpoint(arena, &sf, fn, &out, &ctx, &uses, NULL));
    }
    assert(wf_b2_soa_live_dataflow(arena, fn, &ctx, &out, &uses, fn->inst_count, width, (width + 63u) & ~63u,
                                   (fn->flags & BUSTER_WF_IR_FN_ACYCLIC) != 0u));
    assert(out.live_in_xbb_count == width);
    assert(width != BUSTER_WIDTH || out.live_in_stride_u64 == 16u);
    for (uint32_t x = 0u; x < width; x += 1u)
    {
        assert(out.live_in_xbb_val[x] == x);
        facts[x].live = 0u;
        for (uint32_t b = 0u; b < g->n; b += 1u)
        {
            const uint64_t word = out.live_in_bits[b * out.live_in_stride_u64 + (x >> 6)];
            facts[x].live |= (uint32_t)((word >> (x & 63u)) & 1u) << b;
        }
    }
    fn->home_writes = NULL;
    arena->used = saved;
}

// A backward sweep from START. With shortcuts, an edge into a region from before its header also sees that header.
static uint32_t sweep(const Graph* g, Fact f, uint32_t start, const uint32_t* shortcuts)
{
    uint32_t live = start;
    for (uint32_t ri = g->n; ri > 0u; ri -= 1u)
    {
        const uint32_t b = g->order[ri - 1u];
        uint32_t next = g->succ[b];
        for (uint32_t j = ri; shortcuts != NULL && j < g->n; j += 1u)
        {
            const uint32_t h = g->order[j];
            if ((g->succ[b] & shortcuts[h]) != 0u)
            {
                next |= bit(h);
            }
        }
        if ((f.gen & bit(b)) != 0u || ((f.kill & bit(b)) == 0u && (next & live) != 0u))
        {
            live |= bit(b);
        }
    }
    return live;
}

static uint32_t fill(const Graph* g, uint32_t live, const uint32_t* region)
{
    for (uint32_t ri = 0u; ri < g->n; ri += 1u)
    {
        const uint32_t h = g->order[ri];
        if ((live & bit(h)) != 0u)
        {
            live |= region[h];
        }
    }
    return live;
}

// Exact extension. For strict SSA the regions depend only on the graph. The general construction needs extra
// reachability work per kill pattern. It is included to check the proof, with no claim about its cost.
static uint32_t extended(const Graph* g, Fact f, bool ssa)
{
    uint32_t clean[BUSTER_N] = { 0u };
    for (uint32_t h = 0u; !ssa && h < g->n; h += 1u)
    {
        clean[h] = before(g, bit(h), g->suffix[h] & ~f.kill);
    }
    const uint32_t* const region = ssa ? g->region : clean;
    return fill(g, sweep(g, f, 0u, region), region);
}

static void show(const char* label, const char* names, uint32_t mask)
{
    printf("  %-30s", label);
    for (uint32_t b = 0u; names[b] != '\0'; b += 1u)
    {
        if ((mask & bit(b)) != 0u)
        {
            printf(" %c", names[b]);
        }
    }
    putchar('\n');
}

static uint32_t blocks_named(const char* names, const char* selected)
{
    uint32_t result = 0u;
    for (uint32_t i = 0u; selected[i] != '\0'; i += 1u)
    {
        const char* const at = strchr(names, selected[i]);
        assert(at != NULL);
        result |= bit((uint32_t)(at - names));
    }
    return result;
}

static void example(WfOptIrArena* arena, const char* title, const char* names, const B2GraphEdges* edges,
                    const char* definitions, const char* uses, const char* expected, const char* proposed)
{
    Graph g;
    assert(strlen(names) == edges->blocks);
    assert(prepare(arena, &g, edges));
    const uint32_t kill = blocks_named(names, definitions);
    const bool ssa = __builtin_popcount(kill) == 1;
    Fact facts[BUSTER_WIDTH];
    for (uint32_t i = 0u; i < BUSTER_WIDTH; i += 1u)
    {
        facts[i].gen = blocks_named(names, uses);
        facts[i].kill = kill;
    }
    solve_b2(arena, &g, facts, BUSTER_WIDTH, ssa);
    for (uint32_t i = 0u; i < BUSTER_WIDTH; i += 1u)
    {
        assert(facts[i].live == blocks_named(names, expected));
    }
    const Fact f = facts[0];
    const uint32_t first = sweep(&g, f, 0u, NULL);
    const uint32_t second = sweep(&g, f, first, NULL);
    const uint32_t result = fill(&g, first, g.natural);
    assert(result == blocks_named(names, proposed));
    const bool flagged = (g.b2.fn.flags & BUSTER_WF_IR_FN_HAS_IRREDUCIBLE) != 0u;
    printf("%s (%s, B1 flag %s), RPO", title, g.reducible ? "reducible" : "irreducible", flagged ? "set" : "clear");
    for (uint32_t ri = 0u; ri < g.n; ri += 1u)
    {
        printf(" %c", names[g.order[ri]]);
    }
    putchar('\n');
    show("First sweep", names, first);
    show("First + natural-loop fill", names, result);
    show("First + DFS region fill", names, fill(&g, first, g.region));
    show("Two ordinary sweeps", names, second);
    show("B2 candidate", names, f.live);
    const uint32_t repaired = extended(&g, f, ssa);
    show("With entry and kill handling", names, repaired);
    assert(repaired == f.live);
}

// All labelled, entry-reachable directed graphs on 1..4 blocks. Include self edges. Each ordered pair
// has at most one edge, and successors are visited in increasing block order.
static void enumerate(WfOptIrArena* arena)
{
    uint64_t graphs = 0u;
    uint64_t irreducible = 0u;
    uint64_t transfers = 0u;
    uint64_t strict[2] = { 0u };
    uint64_t missed[2] = { 0u };
    uint64_t unflagged_misses = 0u;
    for (uint32_t n = 1u; n <= 4u; n += 1u)
    {
        for (uint32_t edges = 0u; edges < bit(n * n); edges += 1u)
        {
            B2GraphEdges e = { .blocks = n };
            for (uint32_t b = 0u; b < n; b += 1u)
            {
                for (uint32_t v = 0u; v < n; v += 1u)
                {
                    if ((edges & bit(b * n + v)) != 0u)
                    {
                        e.to[b][e.count[b]] = (uint8_t)v;
                        e.count[b] += 1u;
                    }
                }
            }
            Graph g;
            if (!prepare(arena, &g, &e))
            {
                continue;
            }
            graphs += 1u;
            const uint32_t multi = (uint32_t)!g.reducible;
            irreducible += multi;
            Fact facts[256];
            uint32_t width = 0u;
            for (uint32_t kill = 0u; kill < bit(n); kill += 1u)
            {
                for (uint32_t gen = 1u; gen < bit(n); gen += 1u)
                {
                    facts[width].kill = kill;
                    facts[width].gen = gen;
                    width += 1u;
                }
            }
            solve_b2(arena, &g, facts, width, false);
            transfers += width;
            Fact values[BUSTER_WIDTH];
            uint32_t used = 0u;
            for (uint32_t x = 0u; x < width; x += 1u)
            {
                const Fact f = facts[x];
                assert(f.live == before(&g, f.gen, ~f.kill));
                assert(f.live == extended(&g, f, false));
                if (__builtin_popcount(f.kill) == 1 && (f.gen & f.kill) == 0u &&
                    (f.gen & ~g.dominated[__builtin_ctz(f.kill)]) == 0u)
                {
                    values[used] = f;
                    used += 1u;
                    strict[multi] += 1u;
                    assert(f.live == extended(&g, f, true));
                    const uint32_t first = sweep(&g, f, 0u, NULL);
                    const uint32_t plain = fill(&g, first, g.natural);
                    assert((plain & ~f.live) == 0u);
                    missed[multi] += (uint64_t)(plain != f.live);
                    if (plain != f.live && (g.b2.fn.flags & BUSTER_WF_IR_FN_HAS_IRREDUCIBLE) == 0u)
                    {
                        unflagged_misses += 1u;
                    }
                }
            }
            if (used != 0u)
            {
                for (uint32_t x = used; x < BUSTER_WIDTH; x += 1u)
                {
                    values[x] = values[x % used];
                }
                for (uint32_t w = 64u; w <= BUSTER_WIDTH; w += BUSTER_WIDTH - 64u)
                {
                    solve_b2(arena, &g, values, w, true);
                    for (uint32_t x = 0u; x < w; x += 1u)
                    {
                        assert(values[x].live == before(&g, values[x].gen, ~values[x].kill));
                    }
                }
            }
        }
    }
    assert(missed[0] == 0u && missed[1] > 0u);
    printf("%lu graphs, %lu irreducible, %lu nonempty-GEN transfer cases\n", graphs, irreducible, transfers);
    printf("Natural-loop fill mismatches on strict SSA: %lu/%lu reducible, %lu/%lu irreducible\n",
           missed[0], strict[0], missed[1], strict[1]);
    printf("Mismatches with the B1 irreducibility flag clear: %lu\n", unflagged_misses);
    puts("All applicable extended results and path checks matched B2.");
}

int main(void)
{
    WfOptIrArena arena;
    assert(wf_opt_ir_arena_init(&arena, 1u << 20));
    const B2GraphEdges multi = {
        .blocks = 6u,
        .count = { 2, 2, 2, 1, 1, 0 },
        .to = { { 1, 4 }, { 2, 5 }, { 1, 3 }, { 2 }, { 3 }, { 0 } }
    };
    const B2GraphEdges loop = {
        .blocks = 6u,
        .count = { 1, 2, 1, 1, 1, 0 },
        .to = { { 1 }, { 2, 5 }, { 3 }, { 4 }, { 1 }, { 0 } }
    };
    const B2GraphEdges inner = {
        .blocks = 5u,
        .count = { 1, 2, 2, 2, 0 },
        .to = { { 1 }, { 2, 3 }, { 3, 4 }, { 2, 1 }, { 0 } }
    };
    const B2GraphEdges nested = {
        .blocks = 6u,
        .count = { 1, 2, 2, 1, 1, 0 },
        .to = { { 1 }, { 2, 5 }, { 3, 4 }, { 2 }, { 1 }, { 0 } }
    };
    example(&arena, "SSA with a side entrance", "EABCPX", &multi, "E", "A", "ABCP", "A");
    example(&arena, "SSA inside an outer loop", "EHABX", &inner, "H", "A", "AB", "A");
    example(&arena, "Home overwritten at D", "EHTDLX", &loop, "ED", "H", "HL", "HTDL");
    example(&arena, "SSA control", "EHTDLX", &loop, "E", "H", "HTDL", "HTDL");
    example(&arena, "Nested SSA control", "EHIJLX", &nested, "E", "H", "HIJL", "HIJL");
    enumerate(&arena);
    wf_opt_ir_arena_destroy(&arena);
    return 0;
}
