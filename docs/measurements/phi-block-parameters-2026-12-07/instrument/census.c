// The phi/block-parameter evaluation's census: reads the dump phi_census.inc appends (F, B and P lines) and prints
// the shapes of the joins, by stage. A throwaway tool of one record; what each line counts is beside it.
//   cc -O2 -o census census.c && ./census STAGE < dump.txt
#include <inttypes.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum
{
    OP_BR = 48,
    OP_CBR = 49,
    OP_SWITCH = 50,
    OP_BR_INDIRECT = 56,
    BUCKETS = 9,
    TOP = 12,
};

static const char* const bucket_names[BUCKETS] = { "1", "2", "3", "4", "5-8", "9-16", "17-32", "33-64", "65+" };

static uint32_t bucket(uint64_t n)
{
    return n <= 4 ? (uint32_t)n - 1 : n <= 8 ? 4 : n <= 16 ? 5 : n <= 32 ? 6 : n <= 64 ? 7 : 8;
}

typedef struct Block
{
    uint32_t terminator;
    uint32_t successors;
    uint32_t duplicates;
    uint32_t predecessors;
    uint32_t phis;
    uint32_t first_successor;
} Block;

typedef struct Top
{
    uint64_t weight;
    uint32_t function;
    uint32_t block;
    uint32_t predecessors;
    uint32_t phis;
    uint32_t instructions;
} Top;

typedef struct Totals
{
    uint64_t functions, with_phis, instructions, blocks, edges, duplicates, extra, calls, call_arguments;
    uint64_t joins, joins_with_phis, single_predecessor_phis, phis, pairs;
    uint64_t by_predecessors_joins[BUCKETS], by_predecessors_phis[BUCKETS], by_predecessors_pairs[BUCKETS];
    uint64_t by_phis_joins[BUCKETS], by_phis_edges[BUCKETS], by_phis_pairs[BUCKETS];
    uint64_t edges_carrying, carrying_from[4], critical, critical_pairs;
    uint64_t sorted_phis, unsorted_phis, same_order_joins, mixed_order_joins;
    uint64_t kind_constant, kind_undef, kind_phi, kind_parameter, kind_other, self, passed_phi, local, elsewhere;
    uint64_t distinct[4];
    uint64_t square;
    uint64_t terminators_with_lists[4], lists[4];
    uint64_t entry_predecessors;
    Top top[TOP];
} Totals;

static Totals totals;
static Block* blocks;
static uint32_t block_capacity;
static uint32_t* successors;
static uint32_t successor_capacity;
static uint32_t successor_count;
static uint32_t block_count;
static uint32_t function_instructions;
static bool function_has_phis;
// One join's phis, kept until its block changes: each phi's predecessor order and operands.
static uint32_t* join_values;
static uint32_t* join_predecessors;
static uint32_t join_capacity;
static uint32_t join_block = UINT32_MAX;
static uint32_t join_phis;
static uint32_t join_width;
static bool join_same_order;

static void top_add(uint32_t block, uint32_t predecessors, uint32_t phis)
{
    Top entry = { (uint64_t)predecessors * phis, (uint32_t)totals.functions, block, predecessors, phis, function_instructions };
    for (uint32_t i = 0; i < TOP; i += 1)
    {
        if (entry.weight > totals.top[i].weight)
        {
            const Top held = totals.top[i];
            totals.top[i] = entry;
            entry = held;
        }
    }
}

static uint32_t terminator_class(uint32_t op)
{
    return op == OP_BR ? 0 : op == OP_CBR ? 1 : op == OP_SWITCH ? 2 : 3;
}

static void join_finish(void)
{
    if (join_block != UINT32_MAX)
    {
        const uint32_t p = join_width;
        const uint32_t k = join_phis;
        totals.joins_with_phis += 1;
        totals.single_predecessor_phis += p == 1 ? k : 0;
        totals.by_predecessors_joins[bucket(p)] += 1;
        totals.by_predecessors_phis[bucket(p)] += k;
        totals.by_predecessors_pairs[bucket(p)] += (uint64_t)p * k;
        totals.by_phis_joins[bucket(k)] += 1;
        totals.by_phis_edges[bucket(k)] += p;
        totals.by_phis_pairs[bucket(k)] += (uint64_t)p * k;
        totals.edges_carrying += p;
        totals.square += (uint64_t)p * p * k;
        totals.same_order_joins += join_same_order ? 1 : 0;
        totals.mixed_order_joins += join_same_order ? 0 : 1;
        blocks[join_block].phis = k;
        for (uint32_t j = 0; j < p; j += 1)
        {
            const uint32_t source = join_predecessors[j];
            const uint32_t class = terminator_class(blocks[source].terminator);
            totals.carrying_from[class] += 1;
            if (blocks[source].successors > 1)
            {
                totals.critical += 1;
                totals.critical_pairs += k;
            }
        }
        top_add(join_block, p, k);
        join_block = UINT32_MAX;
    }
}

static void function_finish(void)
{
    join_finish();
    if (block_count != 0)
    {
        totals.with_phis += function_has_phis ? 1 : 0;
        totals.entry_predecessors += blocks[0].predecessors != 0 ? 1 : 0;
        for (uint32_t b = 0; b < block_count; b += 1)
        {
            totals.joins += blocks[b].predecessors >= 2 ? 1 : 0;
            // A terminator of several targets with block arguments would carry one list for each target that has
            // parameters: how many such terminators, and how many lists.
            uint32_t lists = 0;
            for (uint32_t e = 0; e < blocks[b].successors; e += 1)
            {
                lists += blocks[successors[blocks[b].first_successor + e]].phis != 0 ? 1 : 0;
            }
            if (lists != 0)
            {
                const uint32_t class = terminator_class(blocks[b].terminator);
                totals.terminators_with_lists[class] += 1;
                totals.lists[class] += lists;
            }
        }
    }
    block_count = 0;
    successor_count = 0;
    function_has_phis = false;
}

static double percent(uint64_t part, uint64_t whole)
{
    return whole == 0 ? 0.0 : 100.0 * (double)part / (double)whole;
}

int main(int argc, char** argv)
{
    const char* const stage = argc > 1 ? argv[1] : "final";
    char* line = 0;
    size_t capacity = 0;
    bool taken = false;
    while (getline(&line, &capacity, stdin) > 0)
    {
        char* cursor = line + 2;
        if (line[0] == 'F')
        {
            function_finish();
            char name[32];
            uint32_t instructions = 0, count = 0, extra = 0, calls = 0;
            unsigned long long arguments = 0;
            sscanf(cursor, "%31s %u %u %u %u %llu", name, &instructions, &count, &extra, &calls, &arguments);
            taken = strcmp(name, stage) == 0;
            if (taken)
            {
                totals.functions += 1;
                totals.instructions += instructions;
                totals.blocks += count;
                totals.extra += extra;
                totals.calls += calls;
                totals.call_arguments += arguments;
                function_instructions = instructions;
                if (count + 1 > block_capacity)
                {
                    block_capacity = (count + 1) * 2;
                    blocks = realloc(blocks, block_capacity * sizeof(Block));
                }
                memset(blocks, 0, ((size_t)count + 1) * sizeof(Block));
                block_count = count;
            }
        }
        else if (taken && line[0] == 'B')
        {
            const uint32_t b = (uint32_t)strtoul(cursor, &cursor, 10);
            strtoul(cursor, &cursor, 10);
            strtoul(cursor, &cursor, 10);
            blocks[b].terminator = (uint32_t)strtoul(cursor, &cursor, 10);
            blocks[b].successors = (uint32_t)strtoul(cursor, &cursor, 10);
            blocks[b].duplicates = (uint32_t)strtoul(cursor, &cursor, 10);
            blocks[b].first_successor = successor_count;
            totals.edges += blocks[b].successors;
            totals.duplicates += blocks[b].duplicates;
            if (successor_count + blocks[b].successors + 1 > successor_capacity)
            {
                successor_capacity = (successor_count + blocks[b].successors + 1) * 2;
                successors = realloc(successors, successor_capacity * sizeof(uint32_t));
            }
            for (uint32_t e = 0; e < blocks[b].successors; e += 1)
            {
                const uint32_t s = (uint32_t)strtoul(cursor, &cursor, 10);
                successors[successor_count++] = s;
                blocks[s].predecessors += 1;
            }
        }
        else if (taken && line[0] == 'P')
        {
            const uint32_t b = (uint32_t)strtoul(cursor, &cursor, 10);
            const uint32_t row = (uint32_t)strtoul(cursor, &cursor, 10);
            strtoul(cursor, &cursor, 10);
            const uint32_t count = (uint32_t)strtoul(cursor, &cursor, 10);
            if (b != join_block)
            {
                join_finish();
                join_block = b;
                join_phis = 0;
                join_width = count;
                join_same_order = true;
            }
            if (count + 1 > join_capacity)
            {
                join_capacity = (count + 1) * 2;
                join_values = realloc(join_values, join_capacity * sizeof(uint32_t));
                join_predecessors = realloc(join_predecessors, join_capacity * sizeof(uint32_t));
            }
            function_has_phis = true;
            totals.phis += 1;
            totals.pairs += count;
            bool sorted = true;
            uint32_t previous = 0;
            uint32_t distinct = 0;
            for (uint32_t p = 0; p < count; p += 1)
            {
                const uint32_t predecessor = (uint32_t)strtoul(cursor, &cursor, 10);
                const uint32_t value = (uint32_t)strtoul(cursor, &cursor, 10);
                const uint32_t home = (uint32_t)strtoul(cursor, &cursor, 10);
                while (*cursor == ' ')
                {
                    cursor += 1;
                }
                const char kind = *cursor++;
                sorted = sorted && (p == 0 || predecessor > previous);
                previous = predecessor;
                join_same_order = join_same_order && (join_phis == 0 || join_predecessors[p] == predecessor);
                join_predecessors[p] = predecessor;
                totals.kind_constant += kind == 'c' ? 1 : 0;
                totals.kind_undef += kind == 'u' ? 1 : 0;
                totals.kind_phi += kind == 'p' ? 1 : 0;
                totals.kind_parameter += kind == 'a' ? 1 : 0;
                totals.kind_other += kind == 'o' ? 1 : 0;
                totals.self += value == row ? 1 : 0;
                totals.passed_phi += kind == 'p' && value != row && home == predecessor ? 1 : 0;
                totals.local += kind != 'p' && home == predecessor ? 1 : 0;
                totals.elsewhere += value != row && home != predecessor ? 1 : 0;
                // The distinct operands of this phi other than itself, by a scan of the ones before.
                bool repeated = value == row;
                for (uint32_t q = 0; !repeated && q < distinct; q += 1)
                {
                    repeated = join_values[q] == value;
                }
                if (!repeated)
                {
                    join_values[distinct++] = value;
                }
            }
            totals.distinct[distinct <= 1 ? 0 : distinct == 2 ? 1 : distinct == 3 ? 2 : 3] += 1;
            totals.sorted_phis += sorted ? 1 : 0;
            totals.unsorted_phis += sorted ? 0 : 1;
            join_phis += 1;
        }
    }
    function_finish();
    const Totals* const t = &totals;
    const uint64_t row_bytes = t->instructions * 16;
    const uint64_t extra_bytes = t->extra * 4;
    printf("stage %s\n", stage);
    printf("functions %" PRIu64 ", with a phi %" PRIu64 " (%.1f%%)\n", t->functions, t->with_phis, percent(t->with_phis, t->functions));
    printf("rows %" PRIu64 ", blocks %" PRIu64 ", distinct edges %" PRIu64 ", duplicate targets folded into them %" PRIu64 "\n", t->instructions, t->blocks, t->edges, t->duplicates);
    printf("functions whose entry block has a predecessor %" PRIu64 "\n", t->entry_predecessors);
    printf("blocks with two predecessors or more %" PRIu64 " (%.1f%% of blocks); of them with a phi %" PRIu64 " (%.1f%%)\n", t->joins, percent(t->joins, t->blocks), t->joins_with_phis,
           percent(t->joins_with_phis, t->joins));
    printf("phis %" PRIu64 " (%.2f%% of rows), operand pairs %" PRIu64 " (%.2f a phi); phis of a one-predecessor block %" PRIu64 "\n", t->phis, percent(t->phis, t->instructions), t->pairs,
           t->phis == 0 ? 0.0 : (double)t->pairs / (double)t->phis, t->single_predecessor_phis);
    printf("extra words %" PRIu64 ": pairs take %" PRIu64 " (%.1f%%), calls' arguments %" PRIu64 " (%.1f%%)\n", t->extra, 2 * t->pairs, percent(2 * t->pairs, t->extra), t->call_arguments,
           percent(t->call_arguments, t->extra));
    printf("bytes: rows %" PRIu64 ", extra %" PRIu64 "; phi rows and pairs %" PRIu64 " (%.2f%% of both); one word an operand would save %" PRIu64 " (%.2f%%)\n", row_bytes, extra_bytes,
           t->phis * 16 + t->pairs * 8, percent(t->phis * 16 + t->pairs * 8, row_bytes + extra_bytes), t->pairs * 4, percent(t->pairs * 4, row_bytes + extra_bytes));
    printf("\npredecessors of a join with phis (P): joins, phis, operands\n");
    for (uint32_t i = 0; i < BUCKETS; i += 1)
    {
        printf("  %-6s %8" PRIu64 " %5.1f%% %8" PRIu64 " %5.1f%% %8" PRIu64 " %5.1f%%\n", bucket_names[i], t->by_predecessors_joins[i], percent(t->by_predecessors_joins[i], t->joins_with_phis),
               t->by_predecessors_phis[i], percent(t->by_predecessors_phis[i], t->phis), t->by_predecessors_pairs[i], percent(t->by_predecessors_pairs[i], t->pairs));
    }
    printf("\nphis of a join (K), which is the values each of its edges passes: joins, edges, operands\n");
    for (uint32_t i = 0; i < BUCKETS; i += 1)
    {
        printf("  %-6s %8" PRIu64 " %5.1f%% %8" PRIu64 " %5.1f%% %8" PRIu64 " %5.1f%%\n", bucket_names[i], t->by_phis_joins[i], percent(t->by_phis_joins[i], t->joins_with_phis), t->by_phis_edges[i],
               percent(t->by_phis_edges[i], t->edges_carrying), t->by_phis_pairs[i], percent(t->by_phis_pairs[i], t->pairs));
    }
    printf("\nedges that pass values %" PRIu64 " (%.1f%% of edges), %.2f values an edge\n", t->edges_carrying, percent(t->edges_carrying, t->edges),
           t->edges_carrying == 0 ? 0.0 : (double)t->pairs / (double)t->edges_carrying);
    printf("  from br %" PRIu64 ", cbr %" PRIu64 ", switch %" PRIu64 ", br_indirect %" PRIu64 "\n", t->carrying_from[0], t->carrying_from[1], t->carrying_from[2], t->carrying_from[3]);
    printf("  critical (the source has another successor) %" PRIu64 " (%.1f%%), with %" PRIu64 " operands (%.1f%%)\n", t->critical, percent(t->critical, t->edges_carrying), t->critical_pairs,
           percent(t->critical_pairs, t->pairs));
    printf("terminators that would carry argument lists, and the lists: br %" PRIu64 "/%" PRIu64 ", cbr %" PRIu64 "/%" PRIu64 ", switch %" PRIu64 "/%" PRIu64 ", br_indirect %" PRIu64 "/%" PRIu64 "\n",
           t->terminators_with_lists[0], t->lists[0], t->terminators_with_lists[1], t->lists[1], t->terminators_with_lists[2], t->lists[2], t->terminators_with_lists[3], t->lists[3]);
    printf("\npair order: phis with ascending predecessors %" PRIu64 " (%.1f%%), others %" PRIu64 "; joins whose phis agree on the order %" PRIu64 ", that differ %" PRIu64 "\n", t->sorted_phis,
           percent(t->sorted_phis, t->phis), t->unsorted_phis, t->same_order_joins, t->mixed_order_joins);
    printf("operands: constant %.1f%%, undef %.1f%%, parameter %.1f%%, phi %.1f%% (the phi itself %.1f%%, a phi of the predecessor %.1f%%), other %.1f%%\n", percent(t->kind_constant, t->pairs),
           percent(t->kind_undef, t->pairs), percent(t->kind_parameter, t->pairs), percent(t->kind_phi, t->pairs), percent(t->self, t->pairs), percent(t->passed_phi, t->pairs),
           percent(t->kind_other, t->pairs));
    printf("operands defined in the predecessor itself, other than its phis %.1f%%; defined in another block %.1f%%\n", percent(t->local, t->pairs), percent(t->elsewhere, t->pairs));
    printf("distinct operands of a phi other than itself: one or none %" PRIu64 " (%.1f%%), two %" PRIu64 " (%.1f%%), three %" PRIu64 " (%.1f%%), more %" PRIu64 " (%.1f%%)\n", t->distinct[0],
           percent(t->distinct[0], t->phis), t->distinct[1], percent(t->distinct[1], t->phis), t->distinct[2], percent(t->distinct[2], t->phis), t->distinct[3], percent(t->distinct[3], t->phis));
    printf("sum of P*P*K %" PRIu64 " (%.1f times the operands): what an edge's values cost by a search of each phi's pairs\n", t->square, t->pairs == 0 ? 0.0 : (double)t->square / (double)t->pairs);
    printf("\nlargest joins by P*K: function (its rows), block, P, K\n");
    for (uint32_t i = 0; i < TOP && t->top[i].weight != 0; i += 1)
    {
        printf("  #%u (%u rows) block %u: P %u, K %u, %" PRIu64 " operands\n", t->top[i].function, t->top[i].instructions, t->top[i].block, t->top[i].predecessors, t->top[i].phis, t->top[i].weight);
    }
    free(line);
    return 0;
}
