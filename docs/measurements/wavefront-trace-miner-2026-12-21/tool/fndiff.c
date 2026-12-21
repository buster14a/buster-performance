// fndiff: the per-function ledger of two traces of the same unit made by two builds of the compiler.
//
//   fndiff PREFIX_A NM_A PREFIX_B NM_B [TOP]
//
// Reads PREFIX.sites of each trace and the `nm -n` listing of the traced executable, sums executed instructions and
// modelled mispredicts by function (its loops included) and prints the TOP largest falls and rises in model cycles
// (0.19 x instructions + 30 x mispredicts), then the totals. Instruction counts are exact; a function's mispredicts move
// by a few hundred when code elsewhere moves (the predictor's tables are indexed by address), so read small mispredict
// deltas in functions the change did not touch as that, not as an effect.
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CYC_INS 0.19
#define CYC_MISP 30.0

typedef struct
{
    uint64_t addr;
    char name[96];
} Sym;

typedef struct
{
    char name[96];
    uint64_t ins[2];
    uint64_t misp[2];
    double delta;
} Row;

static Sym* g_sym[2];
static size_t g_sym_count[2];
static Row* g_row;
static size_t g_row_count;
static size_t g_row_cap;

static void load_syms(const char* path, uint32_t side)
{
    FILE* f = fopen(path, "r");
    if (f == NULL)
    {
        fprintf(stderr, "fndiff: cannot read %s\n", path);
        exit(2);
    }
    size_t cap = 1u << 14;
    g_sym[side] = calloc(cap, sizeof(Sym));
    char line[512];
    while (fgets(line, sizeof(line), f) != NULL)
    {
        uint64_t addr = 0u;
        char type = 0;
        char name[256];
        if (sscanf(line, "%" SCNx64 " %c %255s", &addr, &type, name) == 3 && (type == 't' || type == 'T' || type == 'w' || type == 'W'))
        {
            if (g_sym_count[side] == cap)
            {
                cap *= 2u;
                g_sym[side] = realloc(g_sym[side], cap * sizeof(Sym));
            }
            Sym* s = &g_sym[side][g_sym_count[side]];
            s->addr = addr;
            snprintf(s->name, sizeof(s->name), "%s", name);
            g_sym_count[side] += 1u;
        }
    }
    fclose(f);
}

// `nm -n` lists by address: the function of a pc is the last symbol at or below it
static const char* sym_of(uint64_t pc, uint32_t side)
{
    const char* result = "?";
    size_t lo = 0u;
    size_t hi = g_sym_count[side];
    while (lo < hi)
    {
        const size_t mid = lo + (hi - lo) / 2u;
        if (g_sym[side][mid].addr <= pc)
        {
            lo = mid + 1u;
        }
        else
        {
            hi = mid;
        }
    }
    if (lo > 0u)
    {
        result = g_sym[side][lo - 1u].name;
    }
    return result;
}

static Row* row_of(const char* name)
{
    Row* result = NULL;
    for (size_t i = 0u; i < g_row_count && result == NULL; i += 1u)
    {
        if (strcmp(g_row[i].name, name) == 0)
        {
            result = &g_row[i];
        }
    }
    if (result == NULL)
    {
        if (g_row_count == g_row_cap)
        {
            g_row_cap = g_row_cap ? g_row_cap * 2u : 4096u;
            g_row = realloc(g_row, g_row_cap * sizeof(Row));
        }
        result = &g_row[g_row_count];
        memset(result, 0, sizeof(*result));
        snprintf(result->name, sizeof(result->name), "%s", name);
        g_row_count += 1u;
    }
    return result;
}

static void load_sites(const char* prefix, uint32_t side)
{
    char path[1024];
    snprintf(path, sizeof(path), "%s.sites", prefix);
    FILE* f = fopen(path, "r");
    if (f == NULL)
    {
        fprintf(stderr, "fndiff: cannot read %s\n", path);
        exit(2);
    }
    static char line[1 << 16];
    const char* last_name = "";
    Row* last = NULL;
    while (fgets(line, sizeof(line), f) != NULL)
    {
        // pc fn size flags target exec taken misp ...
        uint64_t pc = 0u;
        uint64_t target = 0u;
        uint64_t exec = 0u;
        uint64_t taken = 0u;
        uint64_t misp = 0u;
        unsigned size = 0u;
        unsigned flags = 0u;
        char fn[64];
        if (sscanf(line, "%" SCNx64 " %63s %u %x %" SCNx64 " %" SCNu64 " %" SCNu64 " %" SCNu64, &pc, fn, &size, &flags, &target, &exec, &taken, &misp) == 8)
        {
            const char* name = sym_of(pc, side);
            if (last == NULL || name != last_name)
            {
                last = row_of(name);
                last_name = name;
            }
            last->ins[side] += exec;
            last->misp[side] += misp;
        }
    }
    fclose(f);
}

static int cmp_row(const void* a, const void* b)
{
    const double da = ((const Row*)a)->delta;
    const double db = ((const Row*)b)->delta;
    return da < db ? -1 : (da > db ? 1 : 0);
}

static void print_row(const Row* r)
{
    printf("%s\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%.1f\n", r->name, r->ins[0], r->ins[1], r->misp[0], r->misp[1], r->delta / 1000.0);
}

int main(int argc, char** argv)
{
    int result = 0;
    if (argc < 5)
    {
        fprintf(stderr, "usage: fndiff PREFIX_A NM_A PREFIX_B NM_B [TOP]\n");
        result = 2;
    }
    else
    {
        const size_t top = argc > 5 ? (size_t)strtoul(argv[5], NULL, 10) : 15u;
        load_syms(argv[2], 0u);
        load_syms(argv[4], 1u);
        load_sites(argv[1], 0u);
        load_sites(argv[3], 1u);
        Row total = {.name = "total"};
        for (size_t i = 0u; i < g_row_count; i += 1u)
        {
            Row* r = &g_row[i];
            r->delta = ((double)r->ins[1] - (double)r->ins[0]) * CYC_INS + ((double)r->misp[1] - (double)r->misp[0]) * CYC_MISP;
            total.ins[0] += r->ins[0];
            total.ins[1] += r->ins[1];
            total.misp[0] += r->misp[0];
            total.misp[1] += r->misp[1];
            total.delta += r->delta;
        }
        qsort(g_row, g_row_count, sizeof(Row), cmp_row);
        printf("function\tinstructions A\tinstructions B\tmispredicts A\tmispredicts B\tdelta K cycles (model)\n");
        for (size_t i = 0u; i < top && i < g_row_count; i += 1u)
        {
            print_row(&g_row[i]);
        }
        for (size_t i = g_row_count > top ? g_row_count - top : 0u; i < g_row_count; i += 1u)
        {
            if (i >= top)
            {
                print_row(&g_row[i]);
            }
        }
        print_row(&total);
    }
    return result;
}
