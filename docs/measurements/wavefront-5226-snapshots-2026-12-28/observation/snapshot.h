// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Versioned row store. Record and seal are separate from all readers.
// Only completed functions have epochs. A scope suspension is never visible.
enum {
    BIND, TAG, EXTRA, PROTO, SYMBOL, ASMNAME, LINK, STRUCTURE, FIELD, SIGNATURE,
    OVERFLOW, ARRAY, TYPE, TABLES
};

typedef struct { uint32_t id, epoch, previous; } Revision;
typedef struct { uint32_t epoch, definition; } Snapshot;

typedef struct
{
    const char* name;
    uint32_t width, limit[MAX_JOBS], count[MAX_JOBS];
    uint32_t* head;
    uint8_t* latest;
    uint8_t* base;
    Revision* log;
    uint8_t* values;
    uint32_t capacity, changes, jobs, appends, blocks;
} History;

static History tables[TABLES];
static WfRedeclared* completions;
static uint32_t completion_count;
static bool sealed;

// A future revision may exist in the log without being visible at this epoch.
static const void* version_at(const History* t, uint32_t id, uint32_t epoch)
{
    assert(sealed && epoch <= job_count);
    if (id >= t->limit[epoch]) return NULL;
    uint32_t h = t->head[id];
    while (h > t->count[epoch]) h = t->log[h].previous;
    assert(!h || (t->log[h].id == id && t->log[h].epoch <= epoch));
    assert(h || id < t->limit[0]);
    return h ? t->values+(size_t)h*t->width : t->base+(size_t)id*t->width;
}

static void record_table(unsigned key, const char* name, const void* ptr,
                         uint32_t width, uint32_t length, uint32_t epoch)
{
    assert(!sealed && key < TABLES && (!length || ptr));
    History* t = tables+key;
    const uint8_t* src = ptr;
    uint32_t old = epoch ? t->limit[epoch-1] : 0;
    assert(old <= length);
    if (!epoch)
    {
        t->name = name;
        t->width = width;
        t->base = duplicate_span(src,(size_t)length*width);
    }
    assert(width && width == t->width);
    if (length > old)
    {
        t->head = realloc(t->head,(size_t)length*sizeof(*t->head));
        t->latest = realloc(t->latest,(size_t)length*width);
        assert(t->head && t->latest);
        memset(t->head+old,0,(length-old)*sizeof(*t->head));
    }
    t->limit[epoch] = length;
    if (!epoch)
    {
        if (length) memcpy(t->latest,src,(size_t)length*width);
        return;
    }
    uint32_t stride = 256u/width;
    assert(stride);
    for (uint32_t a = 0; a < length; a += stride)
    {
        uint32_t b = a+stride < length ? a+stride : length;
        if (b <= old && !memcmp(t->latest+a*width,src+a*width,(b-a)*width)) continue;
        t->blocks++;
        for (uint32_t id = a; id < b; id++)
        {
            const uint8_t* row = src+id*width;
            if (id < old && !memcmp(t->latest+id*width,row,width)) continue;
            uint32_t h = ++t->changes;
            if (h >= t->capacity)
            {
                t->capacity = t->capacity ? 2*t->capacity : 64;
                t->log = realloc(t->log,t->capacity*sizeof(*t->log));
                t->values = realloc(t->values,(size_t)t->capacity*width);
                assert(t->values && t->log);
            }
            t->log[h] = (Revision){id,epoch,t->head[id]};
            t->head[id] = h;
            memcpy(t->values+(size_t)h*width,row,width);
            memcpy(t->latest+id*width,row,width);
            t->appends += id >= old;
        }
    }
    t->count[epoch] = t->changes;
    t->jobs += t->count[epoch] != t->count[epoch-1];
}

static void observe_tables(const WfEngine* s, uint32_t epoch)
{
    if (!epoch)
    {
        completion_count = s->redeclared_count;
        completions = duplicate_span(s->types->redeclared,completion_count*sizeof(*completions));
    }
    assert(!s->undo_count && !s->tag_undo_count);
    const uint32_t n = s->ident_count+1;
    // Most tables reserve slot zero. Overflow words use [0,used).
#define TRACK(key, field, length) record_table(key,#field,s->field,sizeof(*s->field),length,epoch)
    TRACK(BIND,binds,n);
    TRACK(TAG,tag_struct_id,n);
    TRACK(EXTRA,ident_ty_extra,n);
    TRACK(PROTO,fn_proto_idx,n);
    TRACK(SYMBOL,ident_sym_idx,n);
    TRACK(ASMNAME,ident_asm_off,n);
    TRACK(LINK,types->ident_link,n);
    TRACK(STRUCTURE,structs,s->struct_count+1);
    TRACK(FIELD,struct_fields,s->struct_field_count+1);
    TRACK(SIGNATURE,fn_sigs,s->fn_sig_count+1);
    TRACK(OVERFLOW,fn_sig_ext_words,s->fn_sig_ext_used);
    TRACK(ARRAY,arr_info,s->arr_count+1);
    TRACK(TYPE,types->slots,s->type_row_count+1);
#undef TRACK
}

// Source rank and publication epoch are different clocks.
static WfBind immutable_binding(Snapshot view, uint32_t id, uint16_t* extra)
{
    WfBind binding;
    const void* v = version_at(tables+BIND,id,view.epoch);
    const void* code = version_at(tables+EXTRA,id,view.epoch);
    assert(v && code && view.definition);
    memcpy(&binding,v,sizeof(binding));
    memcpy(extra,code,sizeof(*extra));
    for (uint32_t k = completion_count; k; --k)
    {
        const WfRedeclared* c = completions+k-1;
        if (c->id == id && c->held_back >= view.definition)
        {
            binding = c->before;
            *extra = (*extra & BUSTER_WF_IDENT_LINK_BIT) | c->before_code;
        }
    }
    return binding;
}

static void audit_history(void)
{
    sealed = true;
    size_t base = 0, deltas = 0, heads = 0;
    for (unsigned k = 0; k < TABLES; k++)
    {
        const History* t = tables+k;
        size_t initial = (size_t)t->width*t->limit[0];
        base += initial;
        heads += t->limit[job_count]*sizeof(*t->head);
        deltas += t->changes*(sizeof(Revision)+t->width);
        // Replay all boundary updates and verify both sides, including absence.
        uint8_t* mirror = malloc((size_t)t->limit[job_count]*t->width+1);
        assert(mirror);
        if (initial) memcpy(mirror,t->base,initial);
        for (uint32_t h = 1; h <= t->changes; ++h)
        {
            Revision change = t->log[h];
            uint8_t* row = mirror+(size_t)change.id*t->width;
            const void* before = version_at(t,change.id,change.epoch-1);
            if (change.id >= t->limit[change.epoch-1]) assert(before == NULL);
            else assert(before && !memcmp(row,before,t->width));
            memcpy(row,t->values+(size_t)h*t->width,t->width);
            assert(!memcmp(row,version_at(t,change.id,change.epoch),t->width));
        }
        for (uint32_t i = 0; i < t->limit[job_count]; i++)
            compare_span(t->name,0,t->latest+i*t->width,version_at(t,i,job_count),t->width);
        compare_span(t->name,0,mirror,t->latest,(size_t)t->limit[job_count]*t->width);
        free(mirror);
        printf("table=%s initial=%u width=%u updates=%u appends=%u changed_jobs=%u blocks=%u retained_changes=%u\n",
               t->name,t->limit[0],t->width,t->changes-t->appends,t->appends,t->jobs,t->blocks,t->count[kept]);
    }
    printf("history base=%zu delta=%zu head=%zu tracked_tables=%u\n",base,deltas,heads,TABLES);
}

static void free_history(void)
{
    for (uint32_t k = 0; k < TABLES; k++)
    {
        History* t = tables+k;
        free(t->head);
        free(t->latest);
        free(t->base);
        free(t->log);
        free(t->values);
    }
    free(completions);
}

#include "updates.h"
