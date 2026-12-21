// distill: turns valtrace's tables into priced candidate classes.
//   distill PREFIX NM_FILE [TOP]
// Prices: a retired instruction 0.19 cycles and a mispredict 30 cycles (25.6 to 35), the two-term rule that fits
// every stage row of buster-performance's wavefront-5221-lex-intern-9700x-2026-12-20 record within 4%.
// Every table states what it would cost to use the information it is built from.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>

#define NSTAGE 10
#define CYC_INS 0.19
#define CYC_MISP 30.0
#define ARM_MAX 8u

enum
{
    SF_COND = 1u << 0,
    SF_IND = 1u << 1,
    SF_CALL = 1u << 2,
    SF_RET = 1u << 3,
    SF_LOAD = 1u << 4,
    SF_STORE = 1u << 5,
    SF_STACK = 1u << 6,
    SF_SIMD = 1u << 7,
    SF_OUT = 1u << 8,
    SF_GATHER = 1u << 9,
    SF_DIV = 1u << 10,
    SF_REP = 1u << 11,
    SF_COMPRESS_MEM = 1u << 12,
    SF_JMP = 1u << 13,
    SF_LOADVAL = 1u << 14
};

typedef struct Site
{
    uint64_t pc;
    uint64_t target;
    uint32_t size;
    uint32_t flags;
    uint64_t exec;
    uint64_t taken;
    uint64_t misp;
    uint32_t misp_stage[NSTAGE];
    uint64_t out_n;
    uint32_t varied;
    uint64_t lvp_hits;
    uint64_t mem_n;
    uint64_t redundant;
    uint64_t silent;
    char* text;
    uint32_t cls;
    uint32_t arm;
    double net;
    uint64_t back_taken; // of a loop header: its back-edges taken, all of them
} Site;

typedef struct Region
{
    uint64_t addr;
    uint32_t is_loop;
    uint64_t calls, incl_ins, self_ins, incl_misp;
    uint64_t rep_calls[3], rep_ins[3], rep_misp[3];
    uint64_t rep_in, rep_out, all_in, all_out, out_mismatch, rax_mismatch, pure_calls;
    uint32_t rax_varied;
    uint64_t cred_calls, cred_ins, cred_misp, guard_misp, guard_flips, cguard_misp, x_calls, x_ins, x_misp;
    double net_content;
    double net_strict;
    double net_disjoint;
} Region;

typedef struct Sym
{
    uint64_t addr;
    char* name;
} Sym;

static Site* g_site;
static size_t g_site_count;
static Region* g_region;
static size_t g_region_count;
static Sym* g_sym;
static size_t g_sym_count;
static const char* g_stage_name[NSTAGE] = {"READ", "LEX", "INTERN", "PP", "STRUCT", "FILE_SCOPE", "FUNC_BODY", "ENCODE", "ELF_WRITE", "start"};

static int cmp_site_pc(const void* a, const void* b)
{
    const Site* x = a;
    const Site* y = b;
    return x->pc < y->pc ? -1 : x->pc > y->pc;
}

static int cmp_sym(const void* a, const void* b)
{
    const Sym* x = a;
    const Sym* y = b;
    return x->addr < y->addr ? -1 : x->addr > y->addr;
}

static const char* sym_of(uint64_t addr, char* buf, size_t cap)
{
    size_t lo = 0u;
    size_t hi = g_sym_count;
    while (lo < hi)
    {
        const size_t mid = (lo + hi) / 2u;
        if (g_sym[mid].addr <= addr)
        {
            lo = mid + 1u;
        }
        else
        {
            hi = mid;
        }
    }
    if (lo == 0u)
    {
        snprintf(buf, cap, "%#lx", (unsigned long)addr);
    }
    else if (g_sym[lo - 1u].addr == addr)
    {
        snprintf(buf, cap, "%s", g_sym[lo - 1u].name);
    }
    else
    {
        snprintf(buf, cap, "%s+%#lx", g_sym[lo - 1u].name, (unsigned long)(addr - g_sym[lo - 1u].addr));
    }
    return buf;
}

static Site* site_at(uint64_t pc)
{
    Site key;
    key.pc = pc;
    return bsearch(&key, g_site, g_site_count, sizeof(Site), cmp_site_pc);
}

static char* next_field(char** cursor)
{
    char* start = *cursor;
    char* tab = start ? strpbrk(start, "\t\n") : NULL;
    if (tab != NULL)
    {
        *tab = 0;
        *cursor = tab + 1;
    }
    else
    {
        *cursor = NULL;
    }
    return start ? start : "";
}

static void load_sites(const char* prefix)
{
    char path[1024];
    snprintf(path, sizeof(path), "%s.sites", prefix);
    FILE* in = fopen(path, "r");
    char* line = NULL;
    size_t cap = 0u;
    size_t room = 1u << 17;
    g_site = calloc(room, sizeof(Site));
    if (in == NULL)
    {
        perror(path);
        exit(1);
    }
    getline(&line, &cap, in);
    while (getline(&line, &cap, in) > 0)
    {
        char* c = line;
        if (g_site_count == room)
        {
            room *= 2u;
            g_site = realloc(g_site, room * sizeof(Site));
        }
        Site* s = &g_site[g_site_count];
        memset(s, 0, sizeof(*s));
        s->pc = strtoull(next_field(&c), NULL, 16);
        next_field(&c);
        s->size = (uint32_t)strtoul(next_field(&c), NULL, 10);
        s->flags = (uint32_t)strtoul(next_field(&c), NULL, 16);
        s->target = strtoull(next_field(&c), NULL, 16);
        s->exec = strtoull(next_field(&c), NULL, 10);
        s->taken = strtoull(next_field(&c), NULL, 10);
        s->misp = strtoull(next_field(&c), NULL, 10);
        char* stages = next_field(&c);
        for (int k = 0; k < NSTAGE && stages != NULL; k += 1)
        {
            s->misp_stage[k] = (uint32_t)strtoul(stages, &stages, 10);
            stages = *stages == ',' ? stages + 1 : stages;
        }
        s->out_n = strtoull(next_field(&c), NULL, 10);
        s->varied = (uint32_t)strtoul(next_field(&c), NULL, 10);
        s->lvp_hits = strtoull(next_field(&c), NULL, 10);
        s->mem_n = strtoull(next_field(&c), NULL, 10);
        s->redundant = strtoull(next_field(&c), NULL, 10);
        s->silent = strtoull(next_field(&c), NULL, 10);
        s->text = strdup(next_field(&c));
        g_site_count += 1u;
    }
    fclose(in);
    qsort(g_site, g_site_count, sizeof(Site), cmp_site_pc);
}

static void load_regions(const char* prefix)
{
    char path[1024];
    snprintf(path, sizeof(path), "%s.fns", prefix);
    FILE* in = fopen(path, "r");
    char* line = NULL;
    size_t cap = 0u;
    size_t room = 1u << 12;
    g_region = calloc(room, sizeof(Region));
    if (in == NULL)
    {
        perror(path);
        exit(1);
    }
    getline(&line, &cap, in);
    while (getline(&line, &cap, in) > 0)
    {
        char* c = line;
        if (g_region_count == room)
        {
            room *= 2u;
            g_region = realloc(g_region, room * sizeof(Region));
        }
        Region* r = &g_region[g_region_count];
        memset(r, 0, sizeof(*r));
        r->addr = strtoull(next_field(&c), NULL, 16);
        r->is_loop = (uint32_t)strtoul(next_field(&c), NULL, 10);
        r->calls = strtoull(next_field(&c), NULL, 10);
        r->incl_ins = strtoull(next_field(&c), NULL, 10);
        r->self_ins = strtoull(next_field(&c), NULL, 10);
        r->incl_misp = strtoull(next_field(&c), NULL, 10);
        for (int k = 0; k < 3; k += 1)
        {
            r->rep_calls[k] = strtoull(next_field(&c), NULL, 10);
            r->rep_ins[k] = strtoull(next_field(&c), NULL, 10);
            r->rep_misp[k] = strtoull(next_field(&c), NULL, 10);
        }
        r->rep_in = strtoull(next_field(&c), NULL, 10);
        r->rep_out = strtoull(next_field(&c), NULL, 10);
        r->all_in = strtoull(next_field(&c), NULL, 10);
        r->all_out = strtoull(next_field(&c), NULL, 10);
        r->out_mismatch = strtoull(next_field(&c), NULL, 10);
        r->rax_mismatch = strtoull(next_field(&c), NULL, 10);
        r->pure_calls = strtoull(next_field(&c), NULL, 10);
        r->rax_varied = (uint32_t)strtoul(next_field(&c), NULL, 10);
        r->cred_calls = strtoull(next_field(&c), NULL, 10);
        r->cred_ins = strtoull(next_field(&c), NULL, 10);
        r->cred_misp = strtoull(next_field(&c), NULL, 10);
        r->guard_misp = strtoull(next_field(&c), NULL, 10);
        r->guard_flips = strtoull(next_field(&c), NULL, 10);
        r->cguard_misp = strtoull(next_field(&c), NULL, 10);
        r->x_calls = strtoull(next_field(&c), NULL, 10);
        r->x_ins = strtoull(next_field(&c), NULL, 10);
        r->x_misp = strtoull(next_field(&c), NULL, 10);
        g_region_count += 1u;
    }
    fclose(in);
}

static void load_syms(const char* path)
{
    FILE* in = fopen(path, "r");
    char* line = NULL;
    size_t cap = 0u;
    size_t room = 1u << 14;
    g_sym = calloc(room, sizeof(Sym));
    if (in == NULL)
    {
        perror(path);
        exit(1);
    }
    while (getline(&line, &cap, in) > 0)
    {
        unsigned long addr;
        char type;
        char name[512];
        if (sscanf(line, "%lx %c %511s", &addr, &type, name) == 3 && (type == 't' || type == 'T' || type == 'W' || type == 'w' || type == 'i'))
        {
            if (g_sym_count == room)
            {
                room *= 2u;
                g_sym = realloc(g_sym, room * sizeof(Sym));
            }
            g_sym[g_sym_count].addr = addr;
            g_sym[g_sym_count].name = strdup(name);
            g_sym_count += 1u;
        }
    }
    fclose(in);
    qsort(g_sym, g_sym_count, sizeof(Sym), cmp_sym);
}

// Branch classes. A hammock is what a compiler or a person can turn into selects without moving code:
//   1 loop      a taken-backward branch: its mispredicts are the trip count's entropy
//   2 then      forward over at most ARM_MAX straight-line instructions with no store
//   3 then+st   the same with a store in the arm (needs a select of the stored value)
//   4 diamond   two such arms joined by one jump
//   5 far       everything else: the arms hold calls, branches or more than ARM_MAX instructions
enum
{
    BC_NONE,
    BC_LOOP,
    BC_THEN,
    BC_THEN_STORE,
    BC_DIAMOND,
    BC_FAR,
    BC_COUNT
};
static const char* g_class_name[BC_COUNT] = {"-", "loop back-edge", "hammock (then)", "hammock with store", "diamond", "far arms"};

// Walks straight-line code from `from` to `to`; false when it meets control flow, a gap or more than ARM_MAX instructions.
static bool walk_arm(uint64_t from, uint64_t to, uint32_t* count, bool* store, uint64_t* jump_to)
{
    bool ok = true;
    uint64_t pc = from;
    *count = 0u;
    *store = false;
    *jump_to = 0u;
    while (ok && pc < to)
    {
        const Site* s = site_at(pc);
        if (s == NULL || *count > ARM_MAX)
        {
            ok = false;
        }
        else if ((s->flags & SF_JMP) != 0u && s->pc + s->size == to && s->target > to)
        {
            *jump_to = s->target;
            pc = to;
        }
        else if ((s->flags & (SF_COND | SF_IND | SF_CALL | SF_RET | SF_JMP | SF_DIV | SF_REP | SF_GATHER)) != 0u)
        {
            ok = false;
        }
        else
        {
            *count += 1u;
            *store |= (s->flags & SF_STORE) != 0u;
            pc = s->pc + s->size;
        }
    }
    return ok && pc == to && *count <= ARM_MAX;
}

static void classify_branches(void)
{
    for (size_t i = 0u; i < g_site_count; i += 1u)
    {
        Site* s = &g_site[i];
        if ((s->flags & SF_COND) != 0u)
        {
            uint32_t n1 = 0u;
            uint32_t n2 = 0u;
            bool st1 = false;
            bool st2 = false;
            uint64_t join = 0u;
            uint64_t join2 = 0u;
            s->cls = BC_FAR;
            if (s->target <= s->pc)
            {
                s->cls = BC_LOOP;
            }
            else if (walk_arm(s->pc + s->size, s->target, &n1, &st1, &join))
            {
                if (join == 0u)
                {
                    s->cls = st1 ? BC_THEN_STORE : BC_THEN;
                    s->arm = n1;
                    // branch-free form: the arm runs on every execution instead of the not-taken ones, plus one select
                    s->net = (double)s->misp * CYC_MISP - ((double)s->taken * n1 + (double)s->exec) * CYC_INS;
                }
                else if (walk_arm(s->target, join, &n2, &st2, &join2) && join2 == 0u)
                {
                    s->cls = BC_DIAMOND;
                    s->arm = n1 + n2;
                    s->net = (double)s->misp * CYC_MISP - ((double)s->taken * n1 + (double)(s->exec - s->taken) * n2 + (double)s->exec) * CYC_INS;
                }
            }
        }
    }
}

static int cmp_site_misp(const void* a, const void* b)
{
    const Site* const* x = a;
    const Site* const* y = b;
    return (*x)->misp > (*y)->misp ? -1 : (*x)->misp < (*y)->misp;
}

static int cmp_site_red(const void* a, const void* b)
{
    const Site* const* x = a;
    const Site* const* y = b;
    return (*x)->redundant > (*y)->redundant ? -1 : (*x)->redundant < (*y)->redundant;
}

static int cmp_site_loop(const void* a, const void* b)
{
    const Site* const* x = a;
    const Site* const* y = b;
    return (*x)->net > (*y)->net ? -1 : (*x)->net < (*y)->net;
}

static int cmp_region_net(const void* a, const void* b)
{
    const Region* const* x = a;
    const Region* const* y = b;
    return (*x)->net_strict > (*y)->net_strict ? -1 : (*x)->net_strict < (*y)->net_strict;
}

static int cmp_region_content(const void* a, const void* b)
{
    const Region* const* x = a;
    const Region* const* y = b;
    return (*x)->net_content > (*y)->net_content ? -1 : (*x)->net_content < (*y)->net_content;
}

// What a memo of one region nets, instructions and mispredicts together. A key word costs 3 instructions to load, mix
// and compare, the probe 12, a replayed output word 2, an insert 2 a word plus 10; the guard is a branch whose misses
// are those of a local-history predictor on the region's own hit/miss sequence.
static double memo_net(const Region* r, uint64_t hit_calls, uint64_t hit_ins, uint64_t hit_misp, uint64_t all_hits, uint64_t guard)
{
    const double in_words = r->calls ? (double)r->all_in / (double)r->calls : 0.0;
    const double out_words = r->calls ? (double)r->all_out / (double)r->calls : 0.0;
    const double key = (double)r->calls * (3.0 * in_words + 12.0);
    const double replay = (double)hit_calls * 2.0 * out_words;
    const double insert = (double)(r->calls - all_hits) * (2.0 * (in_words + out_words) + 10.0);
    return ((double)hit_ins - key - replay - insert) * CYC_INS + ((double)hit_misp - (double)guard) * CYC_MISP;
}

int main(int argc, char** argv)
{
    int result = 0;
    if (argc < 3)
    {
        fprintf(stderr, "usage: distill PREFIX NM_FILE [TOP]\n");
        result = 2;
    }
    else
    {
        const size_t top = argc > 3 ? (size_t)strtoul(argv[3], NULL, 10) : 20u;
        char name[600];
        char name2[600];
        load_sites(argv[1]);
        load_regions(argv[1]);
        load_syms(argv[2]);
        classify_branches();

        uint64_t ins = 0u;
        uint64_t misp = 0u;
        uint64_t stage_misp[NSTAGE] = {0};
        for (size_t i = 0u; i < g_site_count; i += 1u)
        {
            ins += g_site[i].exec;
            misp += g_site[i].misp;
            for (int k = 0; k < NSTAGE; k += 1)
            {
                stage_misp[k] += g_site[i].misp_stage[k];
            }
        }
        const double total = (double)ins * CYC_INS + (double)misp * CYC_MISP;
        printf("# totals\ninstructions\t%lu\nmodelled mispredicts\t%lu\nmodelled user cycles (0.19 x ins + 30 x misp)\t%.2f M\n", (unsigned long)ins, (unsigned long)misp, total / 1e6);
        printf("of which instructions\t%.2f M\t%.1f%%\nof which mispredicts\t%.2f M\t%.1f%%\n", (double)ins * CYC_INS / 1e6, 100.0 * (double)ins * CYC_INS / total,
               (double)misp * CYC_MISP / 1e6, 100.0 * (double)misp * CYC_MISP / total);

        // ---- 1. mispredicts by branch class and stage
        printf("\n# 1. modelled mispredicts by branch class and stage\nclass\tsites\texecutions\tmispredicts\tshare");
        for (int k = 1; k < 9; k += 1)
        {
            printf("\t%s", g_stage_name[k]);
        }
        printf("\n");
        uint64_t ind_misp = 0u;
        uint64_t ind_sites = 0u;
        uint64_t ind_exec = 0u;
        uint64_t ind_stage[NSTAGE] = {0};
        for (uint32_t c = BC_LOOP; c < BC_COUNT; c += 1u)
        {
            uint64_t n = 0u;
            uint64_t ex = 0u;
            uint64_t m = 0u;
            uint64_t by[NSTAGE] = {0};
            for (size_t i = 0u; i < g_site_count; i += 1u)
            {
                const Site* s = &g_site[i];
                if (s->cls == c && s->exec != 0u)
                {
                    n += 1u;
                    ex += s->exec;
                    m += s->misp;
                    for (int k = 0; k < NSTAGE; k += 1)
                    {
                        by[k] += s->misp_stage[k];
                    }
                }
            }
            printf("%s\t%lu\t%lu\t%lu\t%.1f%%", g_class_name[c], (unsigned long)n, (unsigned long)ex, (unsigned long)m, 100.0 * (double)m / (double)misp);
            for (int k = 1; k < 9; k += 1)
            {
                printf("\t%lu", (unsigned long)by[k]);
            }
            printf("\n");
        }
        for (size_t i = 0u; i < g_site_count; i += 1u)
        {
            const Site* s = &g_site[i];
            if ((s->flags & SF_IND) != 0u && s->exec != 0u)
            {
                ind_sites += 1u;
                ind_exec += s->exec;
                ind_misp += s->misp;
                for (int k = 0; k < NSTAGE; k += 1)
                {
                    ind_stage[k] += s->misp_stage[k];
                }
            }
        }
        printf("indirect\t%lu\t%lu\t%lu\t%.1f%%", (unsigned long)ind_sites, (unsigned long)ind_exec, (unsigned long)ind_misp, 100.0 * (double)ind_misp / (double)misp);
        for (int k = 1; k < 9; k += 1)
        {
            printf("\t%lu", (unsigned long)ind_stage[k]);
        }
        printf("\nall\t\t\t%lu\t100.0%%", (unsigned long)misp);
        for (int k = 1; k < 9; k += 1)
        {
            printf("\t%lu", (unsigned long)stage_misp[k]);
        }
        printf("\n");

        // ---- 2. what branch-free hammocks are worth
        {
            double gain = 0.0;
            uint64_t gain_misp = 0u;
            uint64_t gain_sites = 0u;
            uint64_t added_ins = 0u;
            uint64_t all_misp = 0u;
            for (size_t i = 0u; i < g_site_count; i += 1u)
            {
                const Site* s = &g_site[i];
                if (s->cls == BC_THEN || s->cls == BC_THEN_STORE || s->cls == BC_DIAMOND)
                {
                    all_misp += s->misp;
                    if (s->net > 0.0)
                    {
                        gain += s->net;
                        gain_misp += s->misp;
                        gain_sites += 1u;
                        added_ins += (uint64_t)(((double)s->misp * CYC_MISP - s->net) / CYC_INS);
                    }
                }
            }
            printf("\n# 2. hammocks made branch-free (each site alone: its mispredicts x 30 minus the arm run every time and a select, x 0.19)\n");
            printf("mispredicts at hammocks\t%lu\nsites that net a gain\t%lu\ntheir mispredicts\t%lu\ninstructions added\t%lu\nnet cycles\t%.2f M\t%.2f%% of the compile\n",
                   (unsigned long)all_misp, (unsigned long)gain_sites, (unsigned long)gain_misp, (unsigned long)added_ins, gain / 1e6, 100.0 * gain / total);
            printf("cost of the information: one traced compile per corpus unit (20 s) and the predictor model; no hardware counter is needed to rank sites\n");
        }

        // ---- 3. top mispredicting sites
        {
            Site** order = calloc(g_site_count, sizeof(Site*));
            for (size_t i = 0u; i < g_site_count; i += 1u)
            {
                order[i] = &g_site[i];
            }
            qsort(order, g_site_count, sizeof(Site*), cmp_site_misp);
            printf("\n# 3. top mispredicting sites\nsite\tclass\tarm\texecutions\ttaken\tmispredicts\tcumulative\tnet if branch-free (K cycles)\tinstruction\n");
            uint64_t cum = 0u;
            for (size_t i = 0u; i < top * 2u && i < g_site_count; i += 1u)
            {
                const Site* s = order[i];
                cum += s->misp;
                printf("%s\t%s\t%u\t%lu\t%.3f\t%lu\t%.1f%%\t%.0f\t%s\n", sym_of(s->pc, name, sizeof(name)), (s->flags & SF_IND) ? "indirect" : g_class_name[s->cls], s->arm,
                       (unsigned long)s->exec, s->exec ? (double)s->taken / (double)s->exec : 0.0, (unsigned long)s->misp, 100.0 * (double)cum / (double)misp, s->net / 1e3, s->text);
            }
            // how flat the tail is
            const size_t marks[5] = {10u, 30u, 100u, 300u, 1000u};
            cum = 0u;
            size_t m = 0u;
            printf("\nconcentration: top N sites hold\n");
            for (size_t i = 0u; i < g_site_count && m < 5u; i += 1u)
            {
                cum += order[i]->misp;
                if (i + 1u == marks[m])
                {
                    printf("%zu\t%.1f%%\n", marks[m], 100.0 * (double)cum / (double)misp);
                    m += 1u;
                }
            }
            free(order);
        }

        // ---- 4. recomputation
        {
            uint64_t cred_ins = 0u;
            uint64_t cred_misp = 0u;
            uint64_t cred_calls = 0u;
            uint64_t calls = 0u;
            uint64_t strict_calls = 0u;
            uint64_t mism = 0u;
            double pos = 0.0;
            size_t pos_n = 0u;
            Region** order = calloc(g_region_count, sizeof(Region*));
            for (size_t i = 0u; i < g_region_count; i += 1u)
            {
                Region* r = &g_region[i];
                order[i] = r;
                cred_ins += r->cred_ins;
                cred_misp += r->cred_misp;
                cred_calls += r->cred_calls;
                calls += r->calls;
                strict_calls += r->rep_calls[0];
                mism += r->out_mismatch;
                r->net_strict = memo_net(r, r->rep_calls[0], r->rep_ins[0], r->rep_misp[0], r->rep_calls[0], r->guard_misp);
                r->net_disjoint = memo_net(r, r->cred_calls, r->cred_ins, r->cred_misp, r->rep_calls[0], r->guard_misp);
                r->net_content = memo_net(r, r->rep_calls[1], r->rep_ins[1], r->rep_misp[1], r->rep_calls[1], r->cguard_misp);
                if (r->net_disjoint > 0.0)
                {
                    pos += r->net_disjoint;
                    pos_n += 1u;
                }
            }
            printf("\n# 4. recomputation: invocations (calls and loop iterations) whose inputs were seen before\n");
            printf("regions\t%zu\ninvocations\t%lu\nstrict repeats\t%lu\t%.1f%%\nstrict repeats whose outputs differed (inputs the signature misses)\t%lu\t%.3f%%\n", g_region_count,
                   (unsigned long)calls, (unsigned long)strict_calls, 100.0 * (double)strict_calls / (double)calls, (unsigned long)mism,
                   strict_calls ? 100.0 * (double)mism / (double)strict_calls : 0.0);
            printf("outermost repeating invocations\t%lu\n", (unsigned long)cred_calls);
            printf("gross, outermost repeat only: instructions\t%lu\t%.2f%%\tmispredicts\t%lu\t%.2f%%\tcycles\t%.2f M\t%.2f%%\n", (unsigned long)cred_ins,
                   100.0 * (double)cred_ins / (double)ins, (unsigned long)cred_misp, 100.0 * (double)cred_misp / (double)misp,
                   ((double)cred_ins * CYC_INS + (double)cred_misp * CYC_MISP) / 1e6, 100.0 * ((double)cred_ins * CYC_INS + (double)cred_misp * CYC_MISP) / total);
            printf("net of keys, replays, inserts and guards, regions that gain only\t%zu regions\t%.2f M cycles\t%.2f%%\n", pos_n, pos / 1e6, 100.0 * pos / total);
            qsort(order, g_region_count, sizeof(Region*), cmp_region_net);
            printf("region\tkind\tinvocations\tinclusive ins\tstrict repeats\trepeat ins\trepeat misp\tinputs/call\toutputs/call\tguard misp\tnet alone (K cycles)\tnet disjoint (K cycles)\n");
            for (size_t i = 0u; i < top && i < g_region_count; i += 1u)
            {
                const Region* r = order[i];
                printf("%s\t%s\t%lu\t%lu\t%lu\t%lu\t%lu\t%.1f\t%.1f\t%lu\t%.0f\t%.0f\n", sym_of(r->addr, name, sizeof(name)), r->is_loop ? "loop" : "call", (unsigned long)r->calls,
                       (unsigned long)r->incl_ins, (unsigned long)r->rep_calls[0], (unsigned long)r->rep_ins[0], (unsigned long)r->rep_misp[0],
                       r->calls ? (double)r->all_in / (double)r->calls : 0.0, r->calls ? (double)r->all_out / (double)r->calls : 0.0, (unsigned long)r->guard_misp,
                       r->net_strict / 1e3, r->net_disjoint / 1e3);
            }
            qsort(order, g_region_count, sizeof(Region*), cmp_region_content);
            printf("\ncontent repeats (same loaded values in order, addresses and registers ignored: an upper bound for any key on what a region reads); regions overlap\n");
            {
                // regions overlap, so the best single region is the honest figure; the sum of gaining regions over-counts nested ones
                double best = 0.0;
                double sum = 0.0;
                size_t gain = 0u;
                for (size_t i = 0u; i < g_region_count; i += 1u)
                {
                    best = g_region[i].net_content > best ? g_region[i].net_content : best;
                    sum += g_region[i].net_content > 0.0 ? g_region[i].net_content : 0.0;
                    gain += g_region[i].net_content > 0.0 ? 1u : 0u;
                }
                printf("net of keys, replays, inserts and guards: %zu regions gain; their sum (nested regions counted twice)\t%.2f M\t%.2f%%\tbest single region\t%.2f M\n", gain,
                       sum / 1e6, 100.0 * sum / total, best / 1e6);
            }
            printf("region\tkind\tinvocations\tinclusive ins\tcontent repeats\trepeat ins\trepeat misp\tshare of region ins\tinputs/call\toutputs/call\tguard misp\tnet alone (K cycles)\n");
            for (size_t i = 0u; i < top && i < g_region_count; i += 1u)
            {
                const Region* r = order[i];
                printf("%s\t%s\t%lu\t%lu\t%lu\t%lu\t%lu\t%.1f%%\t%.1f\t%.1f\t%lu\t%.0f\n", sym_of(r->addr, name, sizeof(name)), r->is_loop ? "loop" : "call", (unsigned long)r->calls,
                       (unsigned long)r->incl_ins, (unsigned long)r->rep_calls[1], (unsigned long)r->rep_ins[1], (unsigned long)r->rep_misp[1],
                       r->incl_ins ? 100.0 * (double)r->rep_ins[1] / (double)r->incl_ins : 0.0, r->calls ? (double)r->all_in / (double)r->calls : 0.0,
                       r->calls ? (double)r->all_out / (double)r->calls : 0.0, (unsigned long)r->cguard_misp, r->net_content / 1e3);
            }
            // pure regions with one result: dead or foldable calls
            printf("\ncalls that store nothing outside their frame and always return the same value\nregion\tcalls\tinclusive ins\n");
            for (size_t i = 0u; i < g_region_count; i += 1u)
            {
                const Region* r = &g_region[i];
                if (!r->is_loop && r->calls >= 16u && r->pure_calls == r->calls && r->rax_varied == 0u)
                {
                    printf("%s\t%lu\t%lu\n", sym_of(r->addr, name, sizeof(name)), (unsigned long)r->calls, (unsigned long)r->incl_ins);
                }
            }
            free(order);
        }

        // ---- 5. loads that reread unchanged memory, silent stores, invariant results
        {
            uint64_t loads = 0u;
            uint64_t red_stack = 0u;
            uint64_t red_other = 0u;
            uint64_t stores = 0u;
            uint64_t silent = 0u;
            uint64_t inv = 0u;
            uint64_t inv_load = 0u;
            uint64_t lvp = 0u;
            uint64_t outs = 0u;
            uint64_t stack_ins = 0u;
            Site** order = calloc(g_site_count, sizeof(Site*));
            size_t n = 0u;
            for (size_t i = 0u; i < g_site_count; i += 1u)
            {
                Site* s = &g_site[i];
                if ((s->flags & SF_LOAD) != 0u)
                {
                    loads += s->mem_n;
                    if ((s->flags & SF_STACK) != 0u)
                    {
                        red_stack += s->redundant;
                    }
                    else
                    {
                        red_other += s->redundant;
                        order[n] = s;
                        n += 1u;
                    }
                }
                if ((s->flags & SF_STORE) != 0u && (s->flags & SF_LOAD) == 0u)
                {
                    stores += s->mem_n;
                    silent += s->silent;
                }
                if ((s->flags & (SF_OUT | SF_LOADVAL)) != 0u && s->out_n >= 2u)
                {
                    outs += s->out_n;
                    lvp += s->lvp_hits;
                    if (s->varied == 0u)
                    {
                        inv += s->out_n;
                        inv_load += (s->flags & SF_LOADVAL) ? s->out_n : 0u;
                    }
                }
                if ((s->flags & SF_STACK) != 0u && (s->flags & (SF_LOAD | SF_STORE)) != 0u && (s->flags & (SF_CALL | SF_RET)) == 0u)
                {
                    stack_ins += s->exec;
                }
            }
            printf("\n# 5. value redundancy (instructions; x 0.19 for cycles, and only if the instruction, not just its memory operand, goes away)\n");
            printf("loads traced\t%lu\nrereads of unchanged memory at the same address, stack\t%lu\t%.2f%% of instructions\nrereads of unchanged memory, not stack\t%lu\t%.2f%% of instructions\n",
                   (unsigned long)loads, (unsigned long)red_stack, 100.0 * (double)red_stack / (double)ins, (unsigned long)red_other, 100.0 * (double)red_other / (double)ins);
            printf("stores traced (plain)\t%lu\nsilent stores\t%lu\t%.2f%% of instructions\n", (unsigned long)stores, (unsigned long)silent, 100.0 * (double)silent / (double)ins);
            printf("instructions with a stack memory operand (pushes, pops, spills, reloads)\t%lu\t%.2f%%\n", (unsigned long)stack_ins, 100.0 * (double)stack_ins / (double)ins);
            printf("results tracked\t%lu\nresults of sites that produced one value all run\t%lu\t%.2f%% of instructions\tof which plain loads\t%lu\nresults equal to the site's previous one\t%lu\t%.2f%%\n",
                   (unsigned long)outs, (unsigned long)inv, 100.0 * (double)inv / (double)ins, (unsigned long)inv_load, (unsigned long)lvp, 100.0 * (double)lvp / (double)ins);
            qsort(order, n, sizeof(Site*), cmp_site_red);
            printf("top non-stack rereads\nsite\texecutions\trereads\tinstruction\n");
            for (size_t i = 0u; i < top && i < n; i += 1u)
            {
                printf("%s\t%lu\t%lu\t%s\n", sym_of(order[i]->pc, name, sizeof(name)), (unsigned long)order[i]->exec, (unsigned long)order[i]->redundant, order[i]->text);
            }
            free(order);
        }

        // ---- 6. tight scalar loops and slow instructions
        {
            Site** order = calloc(g_site_count, sizeof(Site*));
            size_t n = 0u;
            uint64_t scalar_loop_ins = 0u;
            uint64_t slow[4] = {0};
            for (size_t i = 0u; i < g_site_count; i += 1u)
            {
                const Site* s = &g_site[i];
                Site* header = s->cls == BC_LOOP && s->taken != 0u ? (Site*)site_at(s->target) : NULL;
                if (header != NULL)
                {
                    header->back_taken += s->taken;
                }
            }
            for (size_t i = 0u; i < g_site_count; i += 1u)
            {
                Site* s = &g_site[i];
                slow[0] += (s->flags & SF_GATHER) ? s->exec : 0u;
                slow[1] += (s->flags & SF_DIV) ? s->exec : 0u;
                slow[2] += (s->flags & SF_REP) ? s->exec : 0u;
                slow[3] += (s->flags & SF_COMPRESS_MEM) ? s->exec : 0u;
                if (s->cls == BC_LOOP && s->taken != 0u)
                {
                    // the body is the straight run of sites from the target to the branch
                    uint64_t body = 0u;
                    uint64_t body_exec = 0u;
                    bool simd = false;
                    bool call = false;
                    bool gap = false;
                    uint64_t pc = s->target;
                    while (pc <= s->pc && !gap && body <= 24u)
                    {
                        const Site* b = site_at(pc);
                        if (b == NULL)
                        {
                            gap = true;
                        }
                        else
                        {
                            body += 1u;
                            body_exec += b->exec;
                            simd |= (b->flags & SF_SIMD) != 0u;
                            call |= (b->flags & (SF_CALL | SF_IND | SF_RET)) != 0u;
                            pc = b->pc + b->size;
                        }
                    }
                    s->arm = (uint32_t)body;
                    s->net = 0.0;
                    if (!gap && !call && !simd && body <= 24u)
                    {
                        s->net = (double)body_exec;
                        scalar_loop_ins += body_exec;
                        order[n] = s;
                        n += 1u;
                    }
                }
            }
            qsort(order, n, sizeof(Site*), cmp_site_loop);
            printf("\n# 6. tight scalar loops (at most 24 instructions, no call, no vector register): candidates for a vector kernel\n");
            printf("instructions inside them\t%lu\t%.2f%%\nloop\tbody\tback-edges taken\tentries\tmean trip\tinstructions\tback-edge mispredicts\n", (unsigned long)scalar_loop_ins,
                   100.0 * (double)scalar_loop_ins / (double)ins);
            for (size_t i = 0u; i < top && i < n; i += 1u)
            {
                const Site* s = order[i];
                // Entries are the header's executions that no back-edge led to: a loop may leave from its middle.
                const Site* header = site_at(s->target);
                const uint64_t entries = header != NULL && header->exec > header->back_taken ? header->exec - header->back_taken : 0u;
                printf("%s -> %s\t%u\t%lu\t%lu\t%.1f\t%.0f\t%lu\n", sym_of(s->pc, name, sizeof(name)), sym_of(s->target, name2, sizeof(name2)), s->arm, (unsigned long)s->taken,
                       (unsigned long)entries, entries ? (double)header->exec / (double)entries : 0.0, s->net, (unsigned long)s->misp);
            }
            printf("\nslow instruction classes executed: gather/scatter %lu, div %lu, rep string %lu, compress/expand with a memory operand %lu\n", (unsigned long)slow[0],
                   (unsigned long)slow[1], (unsigned long)slow[2], (unsigned long)slow[3]);
            for (size_t i = 0u; i < g_site_count; i += 1u)
            {
                const Site* s = &g_site[i];
                if ((s->flags & (SF_GATHER | SF_DIV | SF_REP | SF_COMPRESS_MEM)) != 0u && s->exec >= 1000u)
                {
                    printf("%s\t%lu\t%s\n", sym_of(s->pc, name, sizeof(name)), (unsigned long)s->exec, s->text);
                }
            }
            free(order);
        }
    }
    return result;
}
