// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Independent event enumeration for five jobs. Id order is 1..5. Work can
// idle until an event. Every feasible subset of available jobs is tried.
// There is no assumption about priority, slot reservation or load balancing.
enum { TINY=5 };
typedef struct
{
    Tick clock, end[TINY+1], commit;
    unsigned emitted;
} Tiny;

static Tick best_end;
static unsigned explored;
static unsigned long long examined;

static void enumerate(Tiny x, Release mode, unsigned width, unsigned limit, Tick service)
{
    explored++;
    if (x.clock >= best_end) return;
    if (x.commit && x.clock == x.commit) { x.emitted++; x.commit = 0; }
    while (x.emitted < TINY && !x.commit && x.end[x.emitted+1] && x.end[x.emitted+1] <= x.clock)
    {
        if (service) x.commit = x.clock+service;
        else x.emitted++;
    }
    if (x.emitted == TINY)
    {
        best_end = x.clock;
        return;
    }
    unsigned held = 0, running = 0, ready = 0;
    for (unsigned i = 1; i <= TINY; ++i)
    {
        if (i > x.emitted && x.end[i]) held++;
        if (x.end[i] > x.clock) running++;
        if (!x.end[i] && (mode == KNOWN || !jobs[i].parent)) ready |= 1u<<i;
        if (mode == COMMITTED ? i <= x.emitted : x.end[i] && x.end[i] <= x.clock)
        {
            for (unsigned k = jobs[i].edge; k; k = edges[k].next)
                if (!x.end[edges[k].to]) ready |= 1u<<edges[k].to;
        }
    }
    assert(running <= width && held <= limit);
    for (unsigned mask = ready;; mask = (mask-1)&ready)
    {
        unsigned n = (unsigned)__builtin_popcount(mask);
        if (n+held <= limit && n+running <= width)
        {
            Tiny next = x;
            Tick event = x.commit ? x.commit : UINT64_MAX;
            for (unsigned j = 1; j <= TINY; ++j)
            {
                if (mask & (1u<<j)) next.end[j] = x.clock+jobs[j].cost;
                if (next.end[j] > x.clock && event > next.end[j]) event = next.end[j];
            }
            if (event != UINT64_MAX)
            {
                next.clock = event;
                enumerate(next,mode,width,limit,service);
            }
        }
        if (!mask) break;
    }
}

static void small_tests(void)
{
    unsigned tested = 0, exact = 0;
    count = TINY;
    // There are 1*2*3*4*5 choices of first naming parent, including root 0.
    // Later parents and back edges are added without changing first discovery.
    for (unsigned key = 0; key < 120; key++)
    for (unsigned shape = 0; shape < 3; shape++)
    {
        unsigned left = key, e = 0;
        sum = 0;
        for (unsigned j = 1; j <= TINY; j++)
        {
            jobs[j].parent = left%j;
            left /= j;
            jobs[j].edge = 0;
            jobs[j].cost = shape == 0 ? 2 : 1+((17*key+7*j+5*shape*j)%11);
            if (shape == 2 && j == 4) jobs[j].cost += 18;
            sum += jobs[j].cost;
        }
        assert(!left);
        for (unsigned j = 1; j <= TINY; j++)
        for (unsigned i = 1; i <= TINY; i++)
        {
            unsigned parent = jobs[j].parent;
            if (parent == i || (shape && i > parent && (key+3*i+j+shape)%4 == 0))
            {
                edges[++e] = (Edge){.to=j, .next=jobs[i].edge};
                jobs[i].edge = e;
            }
        }
        for (Release m = COMMITTED; m <= KNOWN; m++)
        for (unsigned w = 1; w <= 3; ++w)
        for (unsigned k = 1; k <= TINY; ++k)
        for (unsigned d = 0; d < 3; ++d)
        {
            best_end = UINT64_MAX;
            explored = 0;
            enumerate((Tiny){0},m,w,k,d);
            examined += explored;
            Tick span = bound(m,w,k,d);
            assert(span <= best_end && best_end <= sum+TINY*d);
            exact += best_end == span;
            tested++;
        }
    }
    printf("cases=%u states=%llu bound_exceeded_optimum=0 tight=%u\n",tested,examined,exact);
}
