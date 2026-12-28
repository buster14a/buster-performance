// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

// A lexical read projection for validation, not a complete C read set. It can
// include shadowed identifiers and omit dependencies introduced by lazy parsing.
typedef struct
{
    WfBind bind;
    uint32_t tag;
    uint16_t code, proto;
} Projection;

typedef struct
{
    uint32_t name;
    Projection expected;
} Reference;

static Reference* references;
static uint32_t reference_count;
static uint32_t reference_offset[MAX_JOBS+1];
static uint32_t last_seen[BUSTER_WF_MAX_IDENTS];
static uint32_t parameter_changes;
static uint32_t parameter_jobs;
static uint32_t visibility_checks, visibility_differences;
static uint32_t stale[MAX_JOBS];
static uint32_t last_revision[MAX_JOBS];
static const uint32_t leads[] = {1,7,63,255,UINT32_MAX};
static uint32_t stale_jobs[5], stale_tokens[5];

static Projection from_history(Snapshot view, uint32_t id)
{
    Projection p;
    p.bind = immutable_binding(view,id,&p.code);
    memcpy(&p.proto,version_at(tables+PROTO,id,view.epoch),sizeof(p.proto));
    memcpy(&p.tag,version_at(tables+TAG,id,view.epoch),sizeof(p.tag));
    return p;
}

static bool same_projection(Projection a, Projection b)
{
    return a.bind == b.bind && a.tag == b.tag && a.proto == b.proto && a.code == b.code;
}

static void record_inputs(const WfEngine* s, uint32_t ordinal)
{
    const Definition* x = defs+jobs[ordinal].id;
    if (!references)
        references = calloc((size_t)names+defs_count,sizeof(*references));
    assert(references && !sealed);
    reference_offset[ordinal] = reference_count;
    bool different = false;
    for (uint32_t j = x->begin; j <= x->end; ++j)
    {
        uint32_t name = j == x->end ? x->name : (uses[j]&USE_MASK);
        if (last_seen[name] == ordinal) continue;
        last_seen[name] = ordinal;
        // Save an independent copy of the previous committed file view,
        // before any parameter parsing by the next function.
        Projection p;
        memcpy(&p.bind,tables[BIND].latest+name*sizeof(p.bind),sizeof(p.bind));
        memcpy(&p.tag,tables[TAG].latest+name*sizeof(p.tag),sizeof(p.tag));
        memcpy(&p.code,tables[EXTRA].latest+name*sizeof(p.code),sizeof(p.code));
        memcpy(&p.proto,tables[PROTO].latest+name*sizeof(p.proto),sizeof(p.proto));
        if (completion_count)
        {
            // Save the engine's actual source-position view, not a second
            // calculation using the history rules under test.
            for (unsigned k = 0; k < completion_count; ++k)
                if (name == completions[k].id)
                {
                    visibility_checks++;
                    visibility_differences += p.bind != s->binds[name] || p.code != s->ident_ty_extra[name];
                    p.bind = s->binds[name];
                    p.code = s->ident_ty_extra[name];
                    break;
                }
        }
        assert(reference_count < names+defs_count);
        references[reference_count++] = (Reference){name,p};
        Projection at_body = {s->binds[name],s->tag_struct_id[name],s->ident_ty_extra[name],s->fn_proto_idx[name]};
        if (!same_projection(p,at_body))
        {
            parameter_changes++;
            different = true;
        }
    }
    parameter_jobs += different;
    reference_offset[ordinal+1] = reference_count;
}

static void check_view(uint32_t ordinal, bool profile)
{
    assert(sealed);
    Snapshot view = {ordinal-1,jobs[ordinal].id};
    for (uint32_t j = reference_offset[ordinal]; j < reference_offset[ordinal+1]; ++j)
    {
        Reference r = references[j];
        Projection p = from_history(view,r.name);
        assert(same_projection(p,r.expected));
        if (profile)
        {
            for (unsigned k = BIND; k <= PROTO; ++k)
            {
                const History* t = tables+k;
                uint32_t h = t->head[r.name];
                while (h > t->count[view.epoch]) h = t->log[h].previous;
                if (h && last_revision[ordinal] < t->log[h].epoch) last_revision[ordinal] = t->log[h].epoch;
            }
        }
        for (unsigned k = 0; profile && k < 5; k++)
        {
            if (stale[ordinal] & (1u<<k)) continue;
            Snapshot ahead = {view.epoch > leads[k] ? view.epoch-leads[k] : 0,view.definition};
            if (!same_projection(p,from_history(ahead,r.name)))
            {
                stale[ordinal] |= 1u<<k;
                stale_jobs[k]++;
                stale_tokens[k] += jobs[ordinal].tok_count;
            }
        }
    }
}

static void view_report(void)
{
    if (completion_count)
        printf("completions=%u visibility_checked=%u different_from_file_end=%u\n",
               completion_count,visibility_checks,visibility_differences);
    printf("projected_reads=%u before_body_changes=%u before_body_jobs=%u\n",
           reference_offset[kept+1],parameter_changes,parameter_jobs);
    for (unsigned k = 0; k < 5; ++k)
        printf("publication_lead=%u stale_jobs=%u stale_tokens=%u\n",leads[k],stale_jobs[k],stale_tokens[k]);
}
