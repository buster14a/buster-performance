// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Supplemental sampling of scalar accesses on 560d650c9. Clang emits callbacks
// for selected loads/stores of 1,2,4,8,16 bytes. It can miss memory intrinsics,
// vector operations, assembly or optimized-away loads. This is diagnostic only.
enum { WATCH_PAGES = 1u<<16, WATCH_ROWS = 1u<<17 };
typedef struct
{
    uint64_t before, written;
    uint32_t ordinal;
} Touched;

typedef struct
{
    uintptr_t base, end;
    Touched* rows;
    uint32_t nrows;
    uint32_t reads, writes, first, updates, jobs, changed;
} Watched;
typedef struct { uint32_t kind, id; } Key;
typedef struct
{
    uint32_t use[TABLES], write[TABLES], previous[TABLES];
    uint32_t plan, index, state, symbols, names, all;
    uint32_t initial, appended, table, row;
} Sample;

static Watched track[TABLES];
static uint16_t page_candidates[WATCH_PAGES];
static Key touched[WATCH_ROWS];
static Sample sample[MAX_JOBS];
static uint32_t tracking, ntouched;

static uintptr_t address_of(const WfEngine* s, unsigned key)
{
    const void* ptr[TABLES] = {
        s->binds, s->tag_struct_id, s->ident_ty_extra, s->fn_proto_idx, s->ident_sym_idx,
        s->ident_asm_off, s->types->ident_link, s->structs, s->struct_fields, s->fn_sigs,
        s->fn_sig_ext_words, s->arr_info, s->types->slots
    };
    return (uintptr_t)ptr[key];
}

static void start_watching(const WfEngine* s)
{
    assert(!tracking && job_count+1 < MAX_JOBS);
    memset(page_candidates,0,sizeof(page_candidates));
    ntouched = 0;
    for (unsigned key = 0; key < TABLES; key++)
    {
        const History* t = tables+key;
        Watched* w = track+key;
        w->base = address_of(s,key);
        uint32_t n = t->limit[job_count];
        w->end = w->base+(size_t)n*t->width;
        assert(t->width <= 64 && (!n || w->base));
        if (w->nrows < n)
        {
            w->rows = realloc(w->rows,(size_t)n*sizeof(*w->rows));
            assert(w->rows);
            memset(w->rows+w->nrows,0,(n-w->nrows)*sizeof(*w->rows));
            w->nrows = n;
        }
        for (uintptr_t page = w->base>>12; page <= (w->end>>12); page++)
            page_candidates[page&(WATCH_PAGES-1)] |= (uint16_t)(1u<<key);
    }
    tracking = job_count+1;
}

PASSIVE static inline void access_range(const void* ptr, unsigned width, bool write)
{
    if (!tracking || in_hook) return;
    uintptr_t first = (uintptr_t)ptr;
    uintptr_t end = first+width;
    uint32_t mask = page_candidates[(first>>12)&(WATCH_PAGES-1)] |
                    page_candidates[((end-1)>>12)&(WATCH_PAGES-1)];
    while (mask)
    {
        unsigned key = (unsigned)__builtin_ctz(mask);
        mask &= mask-1;
        Watched* w = track+key;
        if (end <= w->base || first >= w->end) continue;
        if (write) w->writes++;
        else w->reads++;
        uint32_t step = tables[key].width;
        uintptr_t a = first < w->base ? w->base : first;
        uintptr_t b = end > w->end ? w->end : end;
        while (a < b)
        {
            uint32_t id = (uint32_t)((a-w->base)/step);
            uint32_t off = (uint32_t)(a-w->base)-id*step;
            uint32_t n = (uint32_t)(b-a);
            if (n > step-off) n = step-off;
            assert(n && n <= 16 && id < w->nrows);
            uint64_t bits = ((UINT64_C(1)<<n)-1)<<off;
            Touched* r = w->rows+id;
            if (r->ordinal != tracking)
            {
                *r = (Touched){.ordinal=tracking};
                assert(ntouched < WATCH_ROWS);
                touched[ntouched++] = (Key){key,id};
            }
            if (write) r->written |= bits;
            else r->before |= bits & ~r->written;
            a += n;
        }
    }
}

#define OBSERVE(N) \
    PASSIVE void __sanitizer_cov_load##N(const void* p) {access_range(p,N,false);} \
    PASSIVE void __sanitizer_cov_store##N(const void* p) {access_range(p,N,true);}
OBSERVE(1)
OBSERVE(2)
OBSERVE(4)
OBSERVE(8)
OBSERVE(16)
#undef OBSERVE

static void later(uint32_t* previous, uint32_t candidate)
{
    if (*previous < candidate) *previous = candidate;
}

static bool plan_only(const uint8_t* a, const uint8_t* b)
{
    WfFnSig x,y;
    memcpy(&x,a,sizeof(x));
    memcpy(&y,b,sizeof(y));
    return !memcmp(x.param_words,y.param_words,sizeof(x.param_words)) &&
           x.nparams == y.nparams && x.ext_off == y.ext_off &&
           !((x.abi_meta^y.abi_meta)&BUSTER_WF_SIG_META_VARIADIC);
}

static bool index_only(const uint8_t* a, const uint8_t* b)
{
    WfStructInfo x;
    memcpy(&x,a,sizeof(x));
    x.overlap_flags |= BUSTER_WF_STRUCT_MEMBERS_INDEXED;
    return !memcmp(&x,b,sizeof(x));
}

static void dependency(Sample* row, unsigned key, uint32_t id, uint64_t mask)
{
    const History* t = tables+key;
    for (uint32_t h = t->head[id]; h; h = t->log[h].previous)
    {
        Revision r = t->log[h];
        if (r.epoch >= job_count) continue;
        const uint8_t* b = t->values+(size_t)h*t->width;
        const uint8_t* a = r.previous ? t->values+(size_t)r.previous*t->width :
                           id < t->limit[0] ? t->base+(size_t)id*t->width : NULL;
        bool change = !a;
        for (uint32_t k = 0; !change && k < t->width; k++)
            if ((mask & (UINT64_C(1)<<k)) && a[k] != b[k]) change = true;
        if (!change) continue;
        later(row->previous+key,r.epoch);
        later(&row->all,r.epoch);
        if (key == SYMBOL) later(&row->symbols,r.epoch);
        else if (key == SIGNATURE && a && plan_only(a,b)) later(&row->plan,r.epoch);
        else if (key == STRUCTURE && a && index_only(a,b)) later(&row->index,r.epoch);
        else
        {
            later(id < t->limit[0] ? &row->initial : &row->appended,r.epoch);
            // Choose the lowest table and row for ties, for repeatable attribution.
            if (r.epoch > row->state || (r.epoch == row->state && (key+1 < row->table ||
                (key+1 == row->table && id < row->row))))
            {
                row->state = r.epoch;
                row->table = key+1;
                row->row = id;
            }
            if (key <= PROTO) later(&row->names,r.epoch);
        }
    }
}

static void stop_watching(const WfEngine* s)
{
    assert(job_count && tracking == job_count);
    tracking = 0;
    Sample* row = sample+job_count;
    for (unsigned k = 0; k < TABLES; ++k)
    {
        if (track[k].base != address_of(s,k))
        {
            fprintf(stderr,"table moved during job %u: %s\n",job_count,tables[k].name);
            abort();
        }
    }
    for (uint32_t j = 0; j < ntouched; j++)
    {
        Key key = touched[j];
        const Touched* r = &track[key.kind].rows[key.id];
        if (r->before)
        {
            row->use[key.kind]++;
            dependency(row,key.kind,key.id,r->before);
        }
        row->write[key.kind] += r->written != 0;
    }
    for (unsigned k = 0; k < TABLES; ++k)
    {
        track[k].first += row->use[k];
        track[k].updates += row->write[k];
        track[k].jobs += row->use[k] != 0;
        track[k].changed += row->previous[k] != 0;
    }
}

static void summarize_accesses(void)
{
    assert(!tracking);
    const char* path = getenv("REPLAY_READS");
    FILE* f = path ? fopen(path,"w") : NULL;
    assert(f);
    fputs("ordinal\tid\tlexical\tname_rows\tstate\tplan\tindex\tsymbol\tall",f);
    for (unsigned k = 0; k < TABLES; k++) fprintf(f,"\t%s",tables[k].name);
    fputs("\tinitial\tappended\twitness_table\twitness_row\n",f);
    for (uint32_t j = 1; j <= kept; j++)
    {
        const Sample* r = sample+j;
        assert(r->all < j && r->names <= r->state && r->state <= r->all);
        assert(r->state == (r->initial > r->appended ? r->initial : r->appended));
        if (r->state) assert(r->table && r->table <= TABLES && r->previous[r->table-1] >= r->state);
        fprintf(f,"%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u",
                j,jobs[j].id,last_revision[j],r->names,r->state,r->plan,r->index,r->symbols,r->all);
        for (unsigned k = 0; k < TABLES; k++) fprintf(f,"\t%u",r->previous[k]);
        fprintf(f,"\t%u\t%u\t%u\t%u\n",r->initial,r->appended,r->table,r->row);
    }
    assert(!fclose(f));
    for (uint32_t k = 0; k < TABLES; k++)
    {
        const Watched* w = track+k;
        printf("access=%s loads=%u stores=%u read_rows=%u written_rows=%u reading_jobs=%u affected_jobs=%u\n",
               tables[k].name,w->reads,w->writes,w->first,w->updates,w->jobs,w->changed);
        free(w->rows);
    }
}
