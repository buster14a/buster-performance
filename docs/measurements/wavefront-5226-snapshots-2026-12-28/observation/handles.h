// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Use a local ticket for each recorded reference. A ticket identifies
// a definition and an offset within that definition's request stream.
// Origin 0 is the prefix emitted before deferred work. This conversion
// uses the recorded owner, so it does not solve independent interning.
enum { SYMBOL_REQUEST, READONLY_BYTES, DATA_BYTES, BSS_BYTES, THREAD_BSS, STREAMS };
typedef struct { uint32_t owner, relative, kind; } Ticket;
typedef struct { uint32_t base[STREAMS], end[STREAMS]; bool published; } Placement;
static Placement placement[MAX_JOBS];

typedef struct
{
    Ticket* tickets;
    uint32_t ntickets, capacity;
    uint32_t definition, count[STREAMS], ndrel, nlocals;
    WfObjSym* symbols;
    WfObjReloc* drel;
    uint8_t* data;
    uint8_t* ro;
} Contribution;

static uint32_t extent(const WfObjMark* m, uint32_t kind)
{
    switch (kind)
    {
        case SYMBOL_REQUEST: return m->sym_count;
        case READONLY_BYTES: return m->rodata_used;
        case DATA_BYTES: return m->data_used;
        case BSS_BYTES: return m->bss_used;
        case THREAD_BSS: return m->tbss_used;
        default: abort();
    }
}

static uint32_t section_kind(uint32_t sh)
{
    switch (sh)
    {
        case BUSTER_WF_SH_RODATA: return READONLY_BYTES;
        case BUSTER_WF_SH_DATA: return DATA_BYTES;
        case BUSTER_WF_SH_BSS: return BSS_BYTES;
        case BUSTER_WF_SH_TBSS: return THREAD_BSS;
        default: abort();
    }
}

static uint32_t ticket(Contribution* c, uint32_t kind, uint32_t pos)
{
    uint32_t lo = 0, hi = kept;
    while (lo < hi)
    {
        uint32_t mid = lo+(hi-lo)/2;
        if (pos < extent(&jobs[mid].obj,kind)) hi = mid;
        else lo = mid+1;
    }
    assert(pos < extent(&jobs[lo].obj,kind));
    uint32_t start = lo ? extent(&jobs[lo-1].obj,kind) : 0;
    assert(pos >= start);
    if (c->ntickets == c->capacity)
    {
        c->capacity = c->capacity ? c->capacity*2 : 16;
        c->tickets = realloc(c->tickets,c->capacity*sizeof(*c->tickets));
        assert(c->tickets);
    }
    c->tickets[c->ntickets++] = (Ticket){jobs[lo].id,pos-start,kind};
    return c->ntickets;
}

static uint32_t resolve(const Contribution* c, uint32_t handle, uint32_t kind)
{
    assert(handle && handle <= c->ntickets);
    Ticket h = c->tickets[handle-1];
    const Placement* p = placement+h.owner;
    assert(h.kind == kind && p->published && h.relative < p->end[kind]-p->base[kind]);
    return p->base[kind]+h.relative;
}

static uint64_t local_operand(Contribution* c, uint64_t op)
{
    uint32_t lo = (uint32_t)op;
    if (lo & (BUSTER_WF_MOP_FLAG_RELOC << 20))
    {
        bool ro = (lo & 63u) == WF_MOP_LEA_RIP && ((lo>>16)&15u);
        uint32_t id = ticket(c,ro ? READONLY_BYTES : SYMBOL_REQUEST,(uint32_t)(op>>32));
        op = ((uint64_t)id << 32)|lo;
    }
    return op;
}

static void split_reference(Contribution* c, WfObjReloc* r)
{
    if (r->sym_idx & UINT32_C(0x80000000))
    {
        uint32_t section = r->sym_idx & UINT32_C(0x7fffffff);
        assert(r->addend >= 0);
        r->addend = (int32_t)ticket(c,section_kind(section),(uint32_t)r->addend);
    }
    else r->sym_idx = ticket(c,SYMBOL_REQUEST,r->sym_idx);
}

static WfObjReloc rebase(const Contribution* c, WfObjReloc r, uint32_t base, bool in_code)
{
    if (r.sym_idx & UINT32_C(0x80000000))
    {
        uint32_t section = r.sym_idx & UINT32_C(0x7fffffff);
        int32_t bias = in_code ? 4 : 0;
        assert(!in_code || section == BUSTER_WF_SH_RODATA);
        r.addend = (int32_t)resolve(c,(uint32_t)(r.addend+bias),section_kind(section))-bias;
    }
    else r.sym_idx = resolve(c,r.sym_idx,SYMBOL_REQUEST);
    assert(r.offset <= UINT32_MAX-base);
    r.offset += base;
    return r;
}

static void free_contribution(Contribution* c)
{
    free(c->tickets);
    free(c->symbols);
    free(c->drel);
    free(c->data);
    free(c->ro);
}
