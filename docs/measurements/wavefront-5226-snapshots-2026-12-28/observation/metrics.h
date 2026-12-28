// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Measurements of counts and sizes only. No instrumentation clock is used.
static uint32_t sid_definition[BUSTER_WF_MAX_SYMS];
static uint8_t causes[MAX_JOBS];
enum { TEXT_EDGE = 1, DATA_EDGE = 2, FIRST_NAME = 4 };

static void record_edges(const Contribution* c, const WfObjReloc* r, uint32_t n, uint8_t kind)
{
    for (uint32_t i = 0; i < n; ++i)
    {
        if (r[i].sym_idx & UINT32_C(0x80000000)) continue;
        uint32_t sid = resolve(c,r[i].sym_idx,SYMBOL_REQUEST);
        assert(sid < BUSTER_WF_MAX_SYMS);
        uint32_t target = sid_definition[sid];
        if (target) causes[target] |= kind;
    }
}

static void export_jobs(void)
{
    const char* job_path = getenv("REPLAY_JOBS");
    const char* edge_path = getenv("REPLAY_EDGES");
    FILE* out = job_path ? fopen(job_path,"w") : NULL;
    FILE* edges = edge_path ? fopen(edge_path,"w") : NULL;
    assert((!job_path || out) && (!edge_path || edges));
    if (out)
        fputs("ordinal\tid\tparent\tpass\ttokens\tmops\tpayload\tlast_revision\ttext\trelocs\ttls\tro\tdata\tbss\tsyms\tdrel\ttickets\trefs\tlazy\tstale_mask\tframe_patch\trealign\tflushes\tunused_lanes\tlog_bytes\n",out);
    if (edges) fputs("from\tto\tcause\n",edges);
    for (uint32_t i = 1; i <= kept; ++i)
    {
        uint32_t sid = jobs[i].fn.sym_idx;
        assert(sid < BUSTER_WF_MAX_SYMS && !sid_definition[sid]);
        sid_definition[sid] = jobs[i].id;
    }
    uint32_t maximum = 0, maximum_id = 0, large = 0, total = 0, count = 0, initial = 0;
    uint32_t no_reloc = 0, no_text = 0, first = 0, handles = 0, mixed = 0, reused_ro = 0;
    uint32_t log_total = 0, assign_max = 0;
    for (uint32_t i = 1; i <= kept; ++i)
    {
        const Observation* j = jobs+i;
        const Definition* d = defs+j->id;
        const Fragment* f = result+i;
        const Contribution* c = &f->c;
        uint32_t nops = j->end-j->start;
        uint32_t nreads = reference_offset[i+1]-reference_offset[i];
        uint32_t bytes = f->size + c->count[READONLY_BYTES]+c->count[DATA_BYTES] +
                         (f->nrel+f->ntls+c->ndrel)*sizeof(WfObjReloc) +
                         c->count[SYMBOL_REQUEST]*sizeof(WfObjSym)+c->ntickets*sizeof(Ticket);
        uint32_t log_bytes = 0;
        for (unsigned k = 0; k < TABLES; k++)
        {
            const History* t = tables+k;
            log_bytes += (t->count[i]-t->count[i-1])*(sizeof(Revision)+t->width);
        }
        total += bytes;
        log_total += log_bytes;
        if (bytes > maximum) { maximum = bytes; maximum_id = j->id; }
        if (bytes > 256u*1024u) large++;
        if (bytes+log_bytes > assign_max) assign_max = bytes+log_bytes;
        if (d->root) initial += j->tok_count;
        handles += c->ntickets;
        for (uint32_t k = 0; k < c->ntickets; k++)
        {
            Ticket h = c->tickets[k];
            if (h.owner && h.owner != j->id)
            {
                mixed++;
                reused_ro += h.kind == READONLY_BYTES;
            }
        }
        assert((d->root && !d->parent) || (!d->root && d->parent));
        assert(last_revision[i] < i);
        if (out)
            fprintf(out,"%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\n",
                    i,j->id,d->parent,d->pass,j->tok_count,nops,bytes,last_revision[i],
                    f->size,f->nrel,f->ntls,c->count[READONLY_BYTES],c->count[DATA_BYTES],c->count[BSS_BYTES],
                    c->count[SYMBOL_REQUEST],c->ndrel,c->ntickets,nreads,j->params_lazy,stale[i],
                    j->frame_fix != 0,j->realign,f->flushes,f->wasted,log_bytes);
        memset(causes,0,sizeof(causes));
        record_edges(c,f->rel,f->nrel,TEXT_EDGE);
        record_edges(c,f->tls,f->ntls,TEXT_EDGE);
        record_edges(c,c->drel,c->ndrel,DATA_EDGE);
        for (uint32_t dst = 1; dst <= defs_count; dst++)
        {
            if (defs[dst].parent == j->id)
            {
                first++;
                no_reloc += !causes[dst];
                no_text += !(causes[dst]&TEXT_EDGE);
                causes[dst] |= FIRST_NAME;
            }
            if (causes[dst])
            {
                count++;
                if (edges) fprintf(edges,"%u\t%u\t%u\n",j->id,dst,causes[dst]);
            }
        }
    }
    assert(first+roots == kept);
    if (edges) assert(!fclose(edges));
    if (out) assert(!fclose(out));
    printf("payload=%u peak=%u peak_id=%u above_256KiB=%u history=%u peak_with_log=%u tickets=%u cross_body=%u cross_body_ro=%u\n",
           total,maximum,maximum_id,large,log_total,assign_max,handles,mixed,reused_ro);
    printf("edges=%u first=%u no_text=%u no_reloc=%u tokens_roots=%u\n",count,first,no_text,no_reloc,initial);
}
