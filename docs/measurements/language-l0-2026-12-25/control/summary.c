// Read the tab-separated samples printed by count.h, ignoring host receipts.
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
enum
{
    LIMIT = 129,
    CELLS = 1024,
    ROWS = 6
};
typedef struct Cell Cell;
struct Cell
{
    char variant[64], state[64];
    unsigned pad, count;
    uint64_t units;
    double row[ROWS][LIMIT];
};
static Cell cells[CELLS];
static unsigned used;
static void require(bool b)
{
    if (!b)
    {
        fprintf(stderr, "incomplete or inconsistent meter table\n");
        exit(1);
    }
}
static int order(const void* a, const void* b)
{
    double x = *(const double*)a, y = *(const double*)b;
    return (x > y) - (x < y);
}
static int keys(const void* a, const void* b)
{
    const Cell* x = a;
    const Cell* y = b;
    int k = strcmp(x->variant, y->variant);
    if (!k)
    {
        k = strcmp(x->state, y->state);
    }
    if (!k)
    {
        k = (x->pad > y->pad) - (x->pad < y->pad);
    }
    return k;
}
static double median(const double* v, unsigned n)
{
    return (v[n / 2] + v[(n - 1) / 2]) * 0.5;
}
// Number of order statistics on each side inside 2.5% binomial
// tails with p=1/2. Under independent draws the included interval
// covers the median with probability at least 95%. Zero means unbounded.
static unsigned covered(unsigned n)
{
    double weight = 1;
    for (unsigned i = 0; i < n; ++i)
    {
        weight *= 0.5;
    }
    double tail = 0;
    unsigned included = 0;
    while (included < n && tail + weight <= 0.025)
    {
        tail += weight;
        weight *= ((double)n - included) / (included + 1);
        ++included;
    }
    return included;
}
int main(int argc, char** argv)
{
    require(argc == 3);
    unsigned rounds = strtoul(argv[1], NULL, 10), expected = strtoul(argv[2], NULL, 10);
    char line[4096];
    while (fgets(line, sizeof(line), stdin))
    {
        Cell item = {0};
        unsigned r;
        uint64_t ns, cycles, ins, branches, misses, enabled, running;
        if (sscanf(line, "%63s%u%63s%u%lu%lu%lu%lu%lu%lu%lu%lu", item.variant, &item.pad, item.state, &r, &item.units, &ns, &cycles, &ins, &branches, &misses,
                   &enabled, &running) == 12)
        {
            unsigned i = 0;
            while (i < used && keys(cells + i, &item))
            {
                ++i;
            }
            if (i == used)
            {
                require(used < CELLS);
                cells[used++] = item;
            }
            Cell* c = &cells[i];
            require(c->units && c->units == item.units && r == c->count && r < LIMIT && cycles && ns && running && running <= enabled &&
                    running * 1000 >= enabled * 995);
            double units = c->units;
            c->row[0][r] = cycles / units;
            c->row[1][r] = ns / units;
            c->row[2][r] = ins / units;
            c->row[3][r] = branches / units;
            c->row[4][r] = misses / units;
            c->row[5][r] = (double)cycles / ns;
            ++c->count;
        }
    }
    require(!ferror(stdin) && rounds && used == expected);
    qsort(cells, used, sizeof(Cell), keys);
    puts("variant\tstate\tpad\tn\tunits\tcycles\tq1\tq3\tns\tinstructions\tbranches\tmisses\tcycles_per_ns\tcycles_lo95\tcycles_hi95\tipc");
    unsigned k = covered(rounds);
    for (unsigned i = 0; i < used; ++i)
    {
        Cell* c = cells + i;
        require(c->count == rounds);
        for (unsigned j = 0; j < ROWS; ++j)
        {
            qsort(c->row[j], rounds, sizeof(double), order);
        }
        printf("%s\t%s\t%u\t%u\t%lu\t%.5f\t%.5f\t%.5f", c->variant, c->state, c->pad, rounds, c->units, median(c->row[0], rounds), c->row[0][rounds / 4],
               c->row[0][3 * rounds / 4]);
        for (unsigned j = 1; j < ROWS; ++j)
        {
            printf("\t%.5f", median(c->row[j], rounds));
        }
        if (k)
        {
            printf("\t%.5f\t%.5f", c->row[0][k - 1], c->row[0][rounds - k]);
        }
        else
        {
            printf("\tNA\tNA");
        }
        printf("\t%.5f\n", median(c->row[2], rounds) / median(c->row[0], rounds));
    }
    return ferror(stdout) != 0;
}
