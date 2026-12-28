// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// In the disposable experiment only, resolve selected file-scope records
// between checkpoints. Each body still sees immutable pages. No declaration
// id or assumption in these decisions comes from the reference run.
typedef struct
{
    uint32_t last, mentions, demands, tokens;
    bool wanted;
} Demand;
static Demand *struct_demand, *proto_demand;
static FILE* demands;
static unsigned window, min_mentions, epochs, coordinator_structs, coordinator_protos;
static unsigned explicit_structs, explicit_protos, predicted_structs, predicted_protos;
static uint64_t coordinator_tokens, independent_tokens, forced_tokens;
static Counts at_file_end;

static void remember(Demand* d, unsigned id)
{
    if (d->last != id)
    {
        d->last = id;
        d->mentions++;
    }
}

static void potential_type(uint32_t sid, unsigned id)
{
    if (sid && sid < tables[STRUCTURE].limit[0] && pending_struct[sid])
        remember(struct_demand+sid,id);
}

static void rank_mentions(const WfEngine* s)
{
    for (unsigned j = 0; j < npredicted; ++j)
    {
        unsigned id = guessed[j];
        const Definition* d = defs+id;
        for (unsigned k = d->begin; k < d->end; ++k)
        {
            unsigned name = uses[k]&USE_MASK;
            if (pending_proto[name]) remember(proto_demand+name,id);
            potential_type(s->tag_struct_id[name],id);
            WfBind b = s->binds[name];
            uint32_t kind = wf_bind_sym_kind(b);
            if (kind == WF_SYM_TYPEDEF || kind == WF_SYM_GLOBAL_DATA || kind == WF_SYM_TLS || kind == WF_SYM_FUNC)
            {
                uint32_t t = (uint32_t)(b>>8)&BUSTER_WF_TY_MASK;
                if ((t&(BUSTER_WF_TY_STRUCT|BUSTER_WF_TY_VOID|BUSTER_WF_TY_ARRAY)) == BUSTER_WF_TY_STRUCT)
                    potential_type((t&BUSTER_WF_TY_SID_MASK)>>BUSTER_WF_TY_ID_SHIFT,id);
            }
        }
    }
}

static void resolve_selected(WfEngine* s)
{
    // When declaration visibility can change by source position a broader
    // preparation experiment would first need an equivalent clocked view.
    assert(!s->redeclared_count && !s->undo_count && !s->tag_undo_count && !s->emitting_deferred);
    WfObjMark a = wf_obj_mark(s);
    unsigned changes = coordinator_structs+coordinator_protos;
    for (unsigned st = 1; st < tables[STRUCTURE].limit[0]; ++st)
    {
        if (struct_demand[st].wanted && s->structs[st].has_lazy)
        {
            ++explicit_structs;
            wf_materialize_struct_cold(s,st);
            assert(!s->failed && !s->structs[st].has_lazy);
        }
        struct_demand[st].wanted = false;
    }
    for (unsigned name = 1; name < tables[PROTO].limit[0]; ++name)
    {
        if (proto_demand[name].wanted && s->fn_proto_idx[name])
        {
            ++explicit_protos;
            wf_materialize_fn_proto_cold(s,name);
            assert(!s->failed && !s->fn_proto_idx[name]);
        }
        proto_demand[name].wanted = false;
    }
    WfObjMark b = wf_obj_mark(s);
    assert(a.sym_count == b.sym_count && a.text_used == b.text_used && a.data_used == b.data_used);
    assert(a.rodata_used == b.rodata_used && a.bss_used == b.bss_used && !s->undo_count && !s->tag_undo_count);
    assert(at_file_end.identifiers == s->ident_count && at_file_end.strings == s->str_pool_used && !s->mop_count);
    for (unsigned st = 1; st < tables[STRUCTURE].limit[0]; ++st)
        if (pending_struct[st] && !s->structs[st].has_lazy)
        {
            coordinator_structs++;
            coordinator_tokens += struct_demand[st].tokens;
            pending_struct[st] = false;
        }
    for (unsigned name = 1; name < tables[PROTO].limit[0]; ++name)
        if (pending_proto[name] && !s->fn_proto_idx[name])
        {
            coordinator_protos++;
            coordinator_tokens += proto_demand[name].tokens;
            pending_proto[name] = 0;
        }
    epochs += changes != coordinator_structs+coordinator_protos;
}

static void begin_preparation(WfEngine* s)
{
    const char* freq = getenv("ISOLATE_WINDOW");
    const char* density = getenv("ISOLATE_MIN");
    const char* path = getenv("ISOLATE_DEMANDS");
    if (path)
    {
        demands = fopen(path,"w");
        assert(demands);
        fputs("kind\tid\ttokens\tmentions\tprivate_jobs\tresolved\n",demands);
    }
    window = freq ? (unsigned)strtoul(freq,NULL,10) : 0;
    min_mentions = density ? (unsigned)strtoul(density,NULL,10) : 0;
    assert(!window || !strcmp(independent_order,"cursor"));
    at_file_end = counts(s);
    unsigned st_n = tables[STRUCTURE].limit[0], pr_n = tables[PROTO].limit[0];
    struct_demand = calloc(st_n,sizeof(*struct_demand));
    proto_demand = calloc(pr_n,sizeof(*proto_demand));
    pending_struct = calloc(st_n,sizeof(*pending_struct));
    pending_proto = calloc(pr_n,sizeof(*pending_proto));
    assert(struct_demand && proto_demand && pending_struct && pending_proto);
    for (unsigned i = 1; i < st_n; ++i)
    {
        pending_struct[i] = s->structs[i].has_lazy;
        if (pending_struct[i]) struct_demand[i].tokens = s->lazy_structs[i].tok_len;
    }
    for (unsigned i = 1; i < pr_n; ++i)
    {
        pending_proto[i] = s->fn_proto_idx[i];
        if (pending_proto[i]) proto_demand[i].tokens = s->lazy_protos[pending_proto[i]].tok_len;
    }
    rank_mentions(s);
    if (min_mentions)
    {
        for (unsigned i = 1; i < st_n; ++i)
            if (struct_demand[i].mentions >= min_mentions)
            {
                struct_demand[i].wanted = true;
                ++predicted_structs;
            }
        for (unsigned i = 1; i < pr_n; ++i)
            if (proto_demand[i].mentions >= min_mentions)
            {
                proto_demand[i].wanted = true;
                ++predicted_protos;
            }
        resolve_selected(s);
    }
}

static void requested(const Capsule* c)
{
    for (unsigned j = 0; j < c->h.lazy_structs; j++)
    {
        unsigned st = c->forced[j];
        assert(st && st < tables[STRUCTURE].limit[0]);
        Demand* d = struct_demand+st;
        d->demands++;
        d->wanted = true;
        independent_tokens += d->tokens;
        forced_tokens += d->tokens;
    }
    for (unsigned j = 0; j < c->h.changed_protos; j++)
    {
        unsigned name = c->cleared[j];
        assert(name && name < tables[PROTO].limit[0]);
        Demand* d = proto_demand+name;
        d->demands++;
        d->wanted = true;
        independent_tokens += d->tokens;
    }
}

static void finish_preparation(const WfEngine* s)
{
    Counts now = counts(s);
    printf("preparation min=%u window=%u versions=%u selected_structs=%u selected_protos=%u explicit_structs=%u explicit_protos=%u resolved_structs=%u resolved_protos=%u fields=%u sigs=%u private_fields=%u private_sigs=%u estimated_private_tokens=%llu estimated_coordinator_tokens=%llu estimated_private_struct_tokens=%llu\n",
           min_mentions,window,epochs,predicted_structs,predicted_protos,explicit_structs,explicit_protos,
           coordinator_structs,coordinator_protos,now.fields-at_file_end.fields,now.signatures-at_file_end.signatures,
           private_fields,private_sigs,(unsigned long long)independent_tokens,(unsigned long long)coordinator_tokens,
           (unsigned long long)forced_tokens);
    if (demands)
    {
        for (unsigned kind = 0; kind < 2; ++kind)
        {
            Demand* list = kind ? proto_demand : struct_demand;
            unsigned n = tables[kind ? PROTO : STRUCTURE].limit[0];
            for (unsigned i = 1; i < n; ++i)
            {
                Demand d = list[i];
                if (!d.tokens && !d.demands && !d.mentions) continue;
                fprintf(demands,"%s\t%u\t%u\t%u\t%u\t%u\n",kind ? "proto":"struct",i,d.tokens,
                        d.mentions,d.demands,kind ? !pending_proto[i] : !pending_struct[i]);
            }
        }
        assert(!fclose(demands));
    }
    free(pending_struct);
    free(pending_proto);
    free(struct_demand);
    free(proto_demand);
}
