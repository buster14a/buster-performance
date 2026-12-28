// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Discrete-event replay. All scheduling uses definition ids. The independent
// order oracle can reject an incorrect publication but cannot select a job.
#include "trace_reader.h"
#include <stdbool.h>
#include <inttypes.h>

enum { IDS=16384, LINKS=32000, LANES=16, MiB=1024*1024 };
typedef struct
{
    uint32_t tokens, mops, bytes, revised, link;
    Tick ticks;
    bool root;
} Input;
typedef struct { uint32_t target, next; } Link;
typedef struct { uint64_t bits[IDS/64]; } Set;
typedef enum { WAIT, HINT } Release;
typedef enum { TICKS, TOKENS, MOPS } Unit;
typedef enum { NEAR, LONG } Priority;
typedef struct
{
    unsigned lanes, slots, budget, service, multiplier;
    Release release;
    Unit unit;
    Priority priority;
    bool validate, grow;
} Policy;

typedef enum { IDLE, BUSY, READY, PUBLISHING, PUBLISHED, SPILLED } State;
typedef struct
{
    State state;
    Tick end;
    uint32_t epoch, grant;
    bool reserve;
} Slot;

typedef struct
{
    Tick now, pub_end, total, replay, stall;
    uint32_t published, pass, cursor, publishing;
    uint32_t running[LANES], busy, held, peak, reserved, used, high;
    uint32_t retries, spills, misses, admissions, expanded;
    uint32_t worst_id, worst_epoch, worst_position;
    Tick retry_work;
    Set authoritative, pending;
    Slot status[IDS];
} Machine;
static Input input[IDS];
static Link graph[LINKS];
static unsigned nlinks, length;
static uint32_t expected[IDS], expected_pass[IDS], expected_parent[IDS];
static uint32_t first_by[IDS];
static Machine machine;

static void reset_input(void)
{
    memset(input,0,sizeof(input));
    length = nlinks = 0;
}

static void record_expected(uint32_t id, uint32_t pass, uint32_t parent)
{
    assert(id && id < IDS && length+1 < IDS && pass && parent < IDS);
    expected[++length] = id;
    expected_pass[length] = pass;
    expected_parent[length] = parent;
}

static void connect(uint32_t a, uint32_t b)
{
    assert(a && a < IDS && b && b < IDS && nlinks+1 < LINKS);
    assert(input[a].tokens && input[b].tokens);
    graph[++nlinks] = (Link){b,input[a].link};
    input[a].link = nlinks;
}

static void original(const char* label, const char* data, const char* refs)
{
    reset_input();
    load(label,data,refs);
    for (unsigned j = 1; j <= count; j++)
    {
        const Job* x = jobs+j;
        input[x->id] = (Input){.tokens=x->tokens, .ticks=x->cost, .root=!x->parent};
        record_expected(x->id,x->pass,jobs[x->parent].id);
    }
    for (unsigned j = 1; j <= count; j++)
        for (unsigned k = jobs[j].edge; k; k = edges[k].next)
            connect(jobs[j].id,jobs[edges[k].to].id);
}

static FILE* table(const char* directory, const char* label, const char* suffix)
{
    char path[4096], header[512];
    int n = snprintf(path,sizeof(path),"%s/%s.%s.tsv",directory,label,suffix);
    assert(n > 0 && (size_t)n < sizeof(path));
    FILE* f = fopen(path,"r");
    assert(f && fgets(header,sizeof(header),f));
    return f;
}

static void observed(const char* dir, const char* label)
{
    reset_input();
    char line[512];
    FILE* f = table(dir,label,"jobs");
    while (fgets(line,sizeof(line),f))
    {
        unsigned v[25];
        char* p = line;
        for (unsigned i = 0; i < 25; ++i)
        {
            char* next;
            unsigned long a = strtoul(p,&next,10);
            assert(a <= UINT32_MAX && next != p && *next == (i == 24 ? '\n':'\t'));
            v[i] = (unsigned)a;
            p = next+1;
        }
        unsigned id = v[1];
        assert(v[0] == length+1 && v[4] && v[5] && id < IDS && !input[id].tokens);
        assert(v[6] == v[8]+v[11]+v[12]+16*(v[9]+v[10]+v[14]+v[15])+12*v[16]);
        assert(v[7] <= length && v[6]+v[24] <= MiB);
        input[id] = (Input){.tokens=v[4],.mops=v[5],.bytes=v[6]+v[24],.revised=v[7],.root=!v[2]};
        record_expected(id,v[3],v[2]);
    }
    assert(feof(f) && length && !fclose(f));
    f = table(dir,label,"edges");
    while (fgets(line,sizeof(line),f))
    {
        unsigned a,b,cause;
        assert(sscanf(line,"%u%u%u",&a,&b,&cause) == 3 && cause && cause < 8);
        connect(a,b);
    }
    assert(feof(f) && nlinks && !fclose(f));
}

static void add(Set* set, uint32_t id)
{
    assert(id && id < IDS);
    set->bits[id>>6] |= UINT64_C(1) << (id&63);
}

static void erase(Set* set, uint32_t id)
{
    set->bits[id>>6] &= ~(UINT64_C(1) << (id&63));
}

static bool contains(const Set* set, uint32_t id)
{
    return (set->bits[id>>6] >> (id&63)) & 1;
}

// Highest id strictly below cursor, or zero. Id zero is never offered.
static uint32_t below(const Set* set, uint32_t cursor)
{
    while (cursor)
    {
        uint32_t w = (cursor-1)>>6;
        uint64_t v = set->bits[w] & (UINT64_MAX >> (63-((cursor-1)&63)));
        if (v) return 64*w+63-(unsigned)__builtin_clzll(v);
        cursor = 64*w;
    }
    return 0;
}

static uint32_t pick(const Set* set, uint32_t cursor)
{
    uint32_t near = below(set,cursor);
    return near ? near : below(set,IDS);
}

static Tick work(uint32_t id, Unit cost)
{
    return cost == TICKS ? input[id].ticks : cost == MOPS ? input[id].mops : input[id].tokens;
}

static void show(Machine* m, uint32_t parent, bool commit)
{
    for (uint32_t k = input[parent].link; k; k = graph[k].next)
    {
        unsigned id = graph[k].target;
        if (m->status[id].state == PUBLISHED) continue;
        if (commit && !contains(&m->authoritative,id))
        {
            first_by[id] = parent;
            add(&m->authoritative,id);
        }
        if (m->status[id].state == IDLE) add(&m->pending,id);
    }
}

// Input token count is available at dispatch. Actual output and revision
// information are only consulted at completion and ordered validation.
static uint32_t grant(uint32_t id, Policy p)
{
    return p.budget ? (192u + p.multiplier*input[id].tokens + 63u)&~63u : 0;
}

static uint32_t candidate(const Machine* m, Policy p, uint32_t head)
{
    // One slot is reserved when the next publication is absent.
    bool missing = m->status[head].state == IDLE || m->status[head].state == SPILLED;
    if (missing && (m->held+1 == p.slots || m->status[head].state == SPILLED)) return head;
    if (!p.budget && p.priority == NEAR) return pick(&m->pending,m->cursor);
    uint32_t best = 0;
    for (unsigned pass = 0; pass < 2; pass++)
    {
        uint32_t start = pass ? IDS : m->cursor;
        uint32_t last = pass ? m->cursor : 1;
        for (uint32_t i = below(&m->pending,start); i >= last; i = below(&m->pending,i))
        {
            if (i != head && grant(i,p) > p.budget-m->used) continue;
            if (p.priority == NEAR) return i;
            if (!best || input[i].tokens > input[best].tokens) best = i;
        }
    }
    return best;
}

static void dispatch(Machine* m, Policy p, uint32_t id, uint32_t head)
{
    Slot* s = m->status+id;
    assert(s->state == IDLE || (s->state == SPILLED && id == head));
    if (s->state == SPILLED) m->replay += work(id,p.unit);
    s->state = BUSY;
    s->epoch = m->published;
    s->end = m->now+work(id,p.unit);
    // The head may always run in the separate 1 MiB progress area.
    s->reserve = p.budget && id == head;
    if (s->reserve) { assert(!m->reserved); m->reserved = id; }
    s->grant = s->reserve ? 0 : grant(id,p);
    m->used += s->grant;
    assert(m->used <= p.budget);
    if (m->used > m->high) m->high = m->used;
    m->admissions++;
    erase(&m->pending,id);
    m->running[m->busy++] = id;
    ++m->held;
    if (m->held > m->peak) m->peak = m->held;
}

static void release_slot(Machine* m, uint32_t id, State next)
{
    Slot* s = m->status+id;
    assert(m->held && m->used >= s->grant);
    m->held--;
    m->used -= s->grant;
    if (s->reserve) { assert(id == m->reserved); m->reserved = 0; }
    s->state = next;
}

static void complete_jobs(Machine* m, Policy p)
{
    for (unsigned k = 0; k < m->busy;)
    {
        uint32_t id = m->running[k];
        Slot* s = m->status+id;
        if (s->end != m->now) { k++; continue; }
        assert(s->state == BUSY);
        m->running[k] = m->running[--m->busy];
        if (p.budget && p.grow && !s->reserve)
        {
            // Ideal segmented arena. Reclaim slack and charge any extension
            // at completion. This does not model copying or fragmentation.
            uint32_t need = (input[id].bytes+63u)&~63u;
            if (need <= p.budget-(m->used-s->grant))
            {
                m->expanded += need > s->grant;
                m->used = m->used-s->grant+need;
                s->grant = need;
                if (m->high < m->used) m->high = m->used;
            }
        }
        if (p.budget && !s->reserve && input[id].bytes > s->grant)
        {
            ++m->spills;
            release_slot(m,id,SPILLED);
        }
        else
        {
            assert(!s->reserve || input[id].bytes <= MiB);
            s->state = READY;
            if (p.release == HINT) show(m,id,false);
        }
    }
}

static void commit_job(Machine* m)
{
    unsigned id = m->publishing;
    assert(id && contains(&m->authoritative,id) && m->status[id].state == PUBLISHING);
    if (id >= m->cursor) m->pass++;
    m->cursor = id;
    m->published++;
    assert(id == expected[m->published] && expected_pass[m->published] == m->pass);
    assert(expected_parent[m->published] == first_by[id]);
    release_slot(m,id,PUBLISHED);
    erase(&m->authoritative,id);
    show(m,id,true);
    m->publishing = 0;
    m->pub_end = UINT64_MAX;
}

static const Machine* simulate(Policy p)
{
    Machine* m = &machine;
    assert(p.slots && p.lanes && p.lanes <= LANES);
    memset(m,0,sizeof(*m));
    memset(first_by,0,sizeof(first_by));
    m->cursor = IDS;
    m->pass = 1;
    m->pub_end = UINT64_MAX;
    for (unsigned id = 1; id < IDS; ++id)
    {
        m->total += work(id,p.unit);
        if (input[id].root)
        {
            add(&m->authoritative,id);
            add(&m->pending,id);
        }
    }
    for (;;)
    {
        complete_jobs(m,p);
        if (m->pub_end == m->now) commit_job(m);
        unsigned head = pick(&m->authoritative,m->cursor);
        while (head && !m->publishing && m->status[head].state == READY)
        {
            if (p.validate && m->status[head].epoch < input[head].revised)
            {
                ++m->retries;
                m->retry_work += work(head,p.unit);
                if (!m->worst_id || work(m->worst_id,p.unit) < work(head,p.unit))
                {
                    m->worst_id = head;
                    m->worst_epoch = m->status[head].epoch;
                    m->worst_position = m->published+1;
                }
                release_slot(m,head,SPILLED);
                break;
            }
            m->publishing = head;
            m->status[head].state = PUBLISHING;
            m->pub_end = m->now+p.service;
            if (p.service) break;
            commit_job(m);
            head = pick(&m->authoritative,m->cursor);
        }
        if (!head) break;
        while (m->busy < p.lanes && m->held < p.slots)
        {
            unsigned next = candidate(m,p,head);
            if (!next) break;
            dispatch(m,p,next,head);
        }
        Tick when = m->pub_end;
        for (unsigned i = 0; i < m->busy; ++i)
        {
            Tick end = m->status[m->running[i]].end;
            if (end < when) when = end;
        }
        assert(when != UINT64_MAX && when > m->now);
        if (!m->publishing) m->stall += when-m->now;
        if (m->held == p.slots) m->misses++;
        m->now = when;
    }
    assert(length == m->published && !m->held && !m->busy && !m->publishing && !m->reserved && !m->used);
    assert(m->peak <= p.slots && m->admissions == length+m->retries+m->spills);
    assert(m->retry_work <= m->replay && (m->spills || m->retry_work == m->replay));
    assert(m->now*p.lanes >= m->total+m->replay);
    assert(m->now == m->stall+(Tick)length*p.service);
    return m;
}

static void historical_runs(FILE* f, unsigned x, const char* label)
{
    static const double cold[] = {34.573,9.745,12.221};
    unsigned lanes[] = {1,2,4,8,16,7};
    unsigned budgets[] = {1,16,64,256,8192};
    unsigned ns[] = {0,100,250,500,1000,2000};
    for (unsigned r = WAIT; r <= HINT; r++)
    for (unsigned q = NEAR; q <= LONG; q++)
    for (unsigned b = 0; b < sizeof(budgets)/sizeof(*budgets); b++)
    for (unsigned l = 0; l < sizeof(lanes)/sizeof(*lanes); l++)
    for (unsigned a = 0; a < (lanes[l] == 7 ? sizeof(ns)/sizeof(*ns) : 1); a++)
    {
        Policy p = {.lanes=lanes[l],.slots=budgets[b],.release=(Release)r,.unit=TICKS,
                    .priority=(Priority)q,.service=ns[a]*38/10};
        const Machine* m = simulate(p);
        assert(m->total == sum);
        if (p.slots == 1) assert(m->now == sum+(Tick)length*p.service);
        double ms = cold[x]+((double)m->now-m->total)/3800000;
        double saving = 100*(1-ms/cold[x]);
        double slack = 1000*(cold[x]*0.85-ms);
        double phase = (0.5*m->total-m->now)/3800;
        fprintf(f,"%s\t%s\t%s\t%u\t%u\t%u\t%u\t%"PRIu64"\t%.4f\t%.4f\t%.3f\t%.2f\n",label,
                r == HINT ? "hint":"committed",q == NEAR ? "cursor":"longest",
                p.lanes,p.slots,ns[a],m->peak,m->now,(double)m->total/m->now,ms,saving,slack<phase?slack:phase);
    }
}

static void capacity_runs(FILE* f, FILE* elastic, const char* label)
{
    unsigned limits[] = {1,16,64,256,16384};
    unsigned budgets[] = {0,64,256,1024,4096};
    unsigned rates[] = {4,6,8};
    for (unsigned cost = TOKENS; cost <= MOPS; cost++)
    for (unsigned r = WAIT; r <= HINT; r++)
    for (unsigned b = 0; b < sizeof(limits)/sizeof(*limits); b++)
    for (unsigned k = 0; k < sizeof(budgets)/sizeof(*budgets); k++)
    for (unsigned rate = 0; rate < (budgets[k] ? sizeof(rates)/sizeof(*rates) : 1); rate++)
    for (unsigned validate = 0; validate <= 1; validate++)
    {
        Policy p = {.lanes=7,.slots=limits[b],.budget=budgets[k]*1024,.multiplier=budgets[k]?rates[rate]:0,
                    .release=(Release)r,.unit=(Unit)cost,.priority=NEAR,.validate=validate != 0};
        const Machine* m = simulate(p);
        if (p.slots == 1) assert(m->now == m->total && !m->spills && !m->retries);
        fprintf(f,"%s\t%s\t%s\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%"PRIu64"\t%"PRIu64"\t%"PRIu64"\t%.4f\n",
                label,cost == TOKENS ? "token":"mop",r == HINT ? "hint":"committed",
                p.slots,budgets[k],p.multiplier,validate,m->peak,m->high,m->spills,m->retries,
                m->total,m->replay,m->now,(double)m->total/m->now);
        if (p.budget && p.slots > 1)
        {
            Tick fixed = m->now;
            p.grow = true;
            m = simulate(p);
            fprintf(elastic,"%s\t%s\t%s\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%"PRIu64"\t%"PRIu64"\t%"PRIu64"\t%.4f\t%.4f\n",
                    label,cost == TOKENS ? "token":"mop",r == HINT ? "hint":"committed",
                    p.slots,budgets[k],p.multiplier,validate,m->peak,m->high,m->expanded,m->spills,m->retries,
                    m->total,m->replay,m->now,(double)m->total/m->now,(double)fixed/m->now);
        }
    }
}

#include "revisions.h"

int main(int argc, char** argv)
{
    assert(argc == 8);
    FILE* times = fopen(argv[4],"w");
    FILE* capacity = fopen(argv[5],"w");
    FILE* elastic = fopen(argv[6],"w");
    FILE* revisions = fopen(argv[7],"w");
    assert(times && capacity && elastic && revisions);
    fputs("input\tunit\trelease\tslots\tarena_KiB\tvalidate\taffected\tspills\tstale\twork\treplayed\tretry_work\tspan\twork_over_span\tworst_ordinal\tworst_id\tworst_work\tissued_after\trevised_after\twriter_id\n",revisions);
    fputs("input\tunit\trelease\tslots\tarena_KiB\tbytes_per_token\tvalidate\tpeak_slots\tpeak_grant\tgrew\tspills\tstale\twork\treplayed\tspan\twork_over_span\tfixed_over_growing_span\n",elastic);
    fputs("input\trelease\tpriority\tworkers\tslots\tservice_ns\tpeak\tticks\tphase_x\tmodel_ms\tcold_saving_pct\tslack_us_both\n",times);
    fputs("input\tunit\trelease\tslots\tarena_KiB\tbytes_per_token\tvalidate\tpeak_slots\tpeak_grant\tspills\tstale\twork\treplayed\tspan\twork_over_span\n",capacity);
    const char* labels[] = {"raddbg","radbin","lnk"};
    for (unsigned i = 0; i < 3; i++)
    {
        original(labels[i],argv[1],argv[2]);
        historical_runs(times,i,labels[i]);
        observed(argv[3],labels[i]);
        capacity_runs(capacity,elastic,labels[i]);
        revision_runs(revisions,argv[3],labels[i]);
    }
    assert(!fclose(times) && !fclose(capacity) && !fclose(elastic) && !fclose(revisions));
    return 0;
}
