// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Included in encode.h. Effects that are not in the mop stream come from
// serial lowering. We require append-only data. Check every prefix each time.
typedef struct
{
    uint8_t* data;
    uint8_t* rob;
    WfObjReloc* drel;
    WfObjMark after;
} Effects;

static Effects data_effects[MAX_JOBS];
static WfEngine writer;
static uint8_t* first_elf;
static uint32_t first_size;
static uint8_t* prefix_text;
static WfObjReloc* prefix_rel;
static WfObjReloc* prefix_tls;
static uint8_t* fixed_data;
static uint8_t* fixed_ro;
static WfObjReloc* fixed_drel;

static void save_data(const WfEngine* s, uint32_t index)
{
    WfObjMark zero = {0};
    const WfObjMark* last = index ? &jobs[index-1].obj : &zero;
    const WfObjMark mark = jobs[index].obj;
    if (index == 0)
    {
        prefix_text = duplicate_span(s->text, mark.text_used);
        prefix_rel = duplicate_span(s->relocs, mark.reloc_count*sizeof(*prefix_rel));
        prefix_tls = duplicate_span(s->tls_relocs, mark.tls_reloc_count*sizeof(*prefix_tls));
        fixed_data = malloc(writer.data_cap);
        fixed_ro = malloc(writer.rodata_cap);
        fixed_drel = malloc(writer.data_reloc_cap*sizeof(*fixed_drel));
        assert(fixed_data && fixed_ro && fixed_drel);
    }
    assert(mark.data_used >= last->data_used && mark.rodata_used >= last->rodata_used &&
           mark.data_reloc_count >= last->data_reloc_count && mark.bss_used >= last->bss_used);
    assert(mark.tdata_used == 0 && mark.tbss_used >= last->tbss_used && !mark.other_reloc_count);
    assert(!mark.sec_obj_count && !s->init_fn_count && !s->pragma_weak_count);
    for (uint32_t a = 0; a < s->sym_alias_count; a++)
        assert(s->sym_aliases[a].kind == BUSTER_WF_ALIAS_FUNC && !s->sym_aliases[a].is_ifunc);
    assert(mark.data_used <= writer.data_cap && mark.rodata_used <= writer.rodata_cap &&
           mark.data_reloc_count <= writer.data_reloc_cap);
    compare_span("prior data",index,fixed_data,s->data_sec,last->data_used);
    compare_span("prior ro",index,fixed_ro,s->rodata,last->rodata_used);
    compare_span("prior drel",index,fixed_drel,s->data_relocs,last->data_reloc_count*sizeof(*fixed_drel));
    Effects* e = data_effects+index;
    e->after = mark;
    e->data = fixed_data+last->data_used;
    e->rob = fixed_ro+last->rodata_used;
    e->drel = fixed_drel+last->data_reloc_count;
    memcpy(e->data, s->data_sec+last->data_used, mark.data_used-last->data_used);
    memcpy(e->rob, s->rodata+last->rodata_used, mark.rodata_used-last->rodata_used);
    memcpy(e->drel, s->data_relocs+last->data_reloc_count,
           (mark.data_reloc_count-last->data_reloc_count)*sizeof(*e->drel));
}

static void append_relocs(WfObjReloc* out, uint32_t* length, uint32_t capacity,
                          uint32_t base, const WfObjReloc* src, uint32_t n, uint32_t symbols)
{
    assert(n <= capacity-*length);
    for (uint32_t i = 0; i < n; ++i)
    {
        WfObjReloc r = src[i];
        // The high bit distinguishes a section reference from a symbol id.
        assert(((r.sym_idx & UINT32_C(0x80000000)) || r.sym_idx < symbols) && r.offset <= UINT32_MAX-base);
        r.offset += base;
        out[(*length)++] = r;
    }
}

static void append_effects(WfEngine* w, uint32_t i)
{
    const Effects* e = data_effects+i;
    const WfObjMark* m = &e->after;
    assert(m->sym_count >= w->sym_count && m->sym_count <= w->sym_cap);
    assert(m->data_used >= w->data_used && m->rodata_used >= w->rodata_used &&
           m->data_reloc_count >= w->data_reloc_count);
    memcpy(w->syms+w->sym_count,requests+w->sym_count,(m->sym_count-w->sym_count)*sizeof(*requests));
    w->sym_count = m->sym_count;
    w->local_sym_count = m->local_sym_count;
    memcpy(w->data_sec+w->data_used,e->data,m->data_used-w->data_used);
    memcpy(w->rodata+w->rodata_used,e->rob,m->rodata_used-w->rodata_used);
    append_relocs(w->data_relocs,&w->data_reloc_count,w->data_reloc_cap,0,e->drel,
                  m->data_reloc_count-w->data_reloc_count,w->sym_count);
    w->data_reloc_max_off = m->data_reloc_max_off;
    w->data_used = m->data_used;
    w->rodata_used = m->rodata_used;
    w->bss_used = m->bss_used;
    w->tbss_used = m->tbss_used;
    w->init_other.used = m->other_used;
    w->text_align = m->text_align;
    w->rodata_align = m->rodata_align;
    w->data_align = m->data_align;
    w->bss_align = m->bss_align;
    w->tdata_align = m->tdata_align;
    w->tbss_align = m->tbss_align;
}

static void init_writer(void)
{
    assert(wf_engine_init_ex(&writer,BUSTER_WF_SLAB_BYTES,BUSTER_WF_INIT_UNITY));
}

static void detach_effects(uint32_t i, Contribution* c)
{
    const Effects* e = data_effects+i;
    const WfObjMark* last = &jobs[i-1].obj;
    for (unsigned k = 0; k < STREAMS; ++k)
    {
        assert(extent(&e->after,k) >= extent(last,k));
        c->count[k] = extent(&e->after,k) - extent(last,k);
    }
    c->definition = ticket(c,SYMBOL_REQUEST,jobs[i].fn.sym_idx);
    c->nlocals = e->after.local_sym_count-last->local_sym_count;
    c->symbols = duplicate_span(requests+last->sym_count,c->count[SYMBOL_REQUEST]*sizeof(*c->symbols));
    for (uint32_t k = 0; k < c->count[SYMBOL_REQUEST]; k++)
    {
        WfObjSym* sym = c->symbols+k;
        if (sym->shndx && sym->shndx != BUSTER_WF_SH_TEXT)
            sym->value = ticket(c,section_kind(sym->shndx),sym->value);
    }
    c->data = duplicate_span(e->data,c->count[DATA_BYTES]);
    c->ro = duplicate_span(e->rob,c->count[READONLY_BYTES]);
    c->ndrel = e->after.data_reloc_count-last->data_reloc_count;
    c->drel = duplicate_span(e->drel,c->ndrel*sizeof(*c->drel));
    for (uint32_t k = 0; k < c->ndrel; k++)
    {
        WfObjReloc* r = c->drel+k;
        assert(r->offset >= last->data_used && r->offset < e->after.data_used);
        r->offset -= last->data_used;
        split_reference(c,r);
    }
}

static void prepare_output(const WfEngine* s)
{
    WfEngine* w = &writer;
    const WfObjMark* z = &jobs[0].obj;
    // Already-frozen names only. The test deliberately reuses recorded
    // interned ids. No private instance may mutate the observed source.
    assert(s->elf_map == NULL && !s->elf_direct_data);
    while (w->ident_cap <= s->ident_count) assert(wf_grow_ident_tables_cold(w));
    const uint32_t ids = s->ident_count+1;
    memcpy(w->ident_str_off,s->ident_str_off,ids*sizeof(*w->ident_str_off));
    memcpy(w->ident_str_len,s->ident_str_len,ids*sizeof(*w->ident_str_len));
    w->src = s->src;
    w->str_pool = s->str_pool;
    w->str_pool_used = s->str_pool_used;
    w->asm_str_top = s->asm_str_top;
    memcpy(w->ident_sym_idx,s->ident_sym_idx,ids*sizeof(*w->ident_sym_idx));
    memcpy(w->ident_ty_extra,s->ident_ty_extra,ids*sizeof(*w->ident_ty_extra));
    memcpy(w->ident_asm_off,s->ident_asm_off,ids*sizeof(*w->ident_asm_off));
    w->sym_alias_count = s->sym_alias_count;
    memcpy(w->sym_aliases,s->sym_aliases,s->sym_alias_count*sizeof(*w->sym_aliases));
    w->ident_count = s->ident_count;
    w->link_log_count = s->link_log_count;
    memcpy(w->types->ident_link,s->types->ident_link,s->ident_count+1);
    memcpy(w->types->link_log,s->types->link_log,s->link_log_count*sizeof(uint32_t));
    w->attr_weak_count = s->attr_weak_count;
    w->fn_align_count = s->fn_align_count;
    memcpy(w->fn_align_ids, s->fn_align_ids, sizeof(w->fn_align_ids));
    memcpy(w->fn_align_vals, s->fn_align_vals, sizeof(w->fn_align_vals));
    w->outside_fns = w->outside_fns_seen = s->outside_fns;
    assert(w->text_cap >= s->text_used && w->sym_cap >= s->sym_count && s->sym_count);
    while (w->reloc_cap < s->reloc_count+s->tls_reloc_count) assert(wf_grow_relocs_cold(w));
    if (s->tls_reloc_count > w->tls_reloc_cap)
    {
        w->tls_relocs = wf_slab_alloc(&w->slab,(uint64_t)s->tls_reloc_count*sizeof(*w->tls_relocs),64);
        w->tls_reloc_cap = s->tls_reloc_count;
        assert(w->tls_relocs);
    }
    w->data_used = w->rodata_used = w->data_reloc_count = w->sym_count = 0;
    append_effects(w,0);
    memset(placement,0,sizeof(placement));
    for (unsigned k = 0; k < STREAMS; k++) placement[0].end[k] = extent(z,k);
    placement[0].published = true;
    w->reloc_count = w->tls_reloc_count = 0;
    w->text_used = z->text_used;
    memcpy(w->text,prefix_text,z->text_used);
    append_relocs(w->relocs,&w->reloc_count,w->reloc_cap,0,prefix_rel,z->reloc_count,w->sym_count);
    append_relocs(w->tls_relocs,&w->tls_reloc_count,w->tls_reloc_cap,0,prefix_tls,z->tls_reloc_count,w->sym_count);
    w->realign_fn_count = z->realign_fn_count;
}

static void publish_one(uint32_t i)
{
    WfEngine* w = &writer;
    const Observation* j = jobs+i;
    const Fragment* f = result+i;
    uint32_t pad = j->align > 1 ? (-w->text_used)&(j->align-1) : 0;
    const Contribution* c = &f->c;
    assert(w->text_used+pad+f->size <= w->text_cap);
    assert(c->count[SYMBOL_REQUEST] <= w->sym_cap-w->sym_count && c->count[DATA_BYTES] <= w->data_cap-w->data_used);
    assert(c->count[READONLY_BYTES] <= w->rodata_cap-w->rodata_used && c->ndrel <= w->data_reloc_cap-w->data_reloc_count);
    assert(f->nrel <= w->reloc_cap-w->reloc_count && f->ntls <= w->tls_reloc_cap-w->tls_reloc_count);
    WfObjMark before = wf_obj_mark(w);
    Placement* here = placement+j->id;
    assert(!here->published);
    for (unsigned k = 0; k < STREAMS; ++k)
    {
        here->base[k] = extent(&before,k);
        here->end[k] = here->base[k]+c->count[k];
    }
    here->published = true;
    for (uint32_t k = 0; k < c->count[SYMBOL_REQUEST]; k++)
    {
        WfObjSym sym = c->symbols[k];
        if (sym.shndx && sym.shndx != BUSTER_WF_SH_TEXT)
            sym.value = resolve(c,sym.value,section_kind(sym.shndx));
        w->syms[w->sym_count++] = sym;
    }
    w->local_sym_count += c->nlocals;
    if (c->count[DATA_BYTES]) memcpy(w->data_sec+w->data_used,c->data,c->count[DATA_BYTES]);
    if (c->count[READONLY_BYTES]) memcpy(w->rodata+w->rodata_used,c->ro,c->count[READONLY_BYTES]);
    for (uint32_t k = 0; k < c->ndrel; k++)
        w->data_relocs[w->data_reloc_count++] = rebase(c,c->drel[k],w->data_used,false);
    w->data_used = here->end[DATA_BYTES];
    w->rodata_used = here->end[READONLY_BYTES];
    w->bss_used = here->end[BSS_BYTES];
    w->tbss_used = here->end[THREAD_BSS];
    w->data_reloc_max_off = j->obj.data_reloc_max_off;
    w->text_align = j->obj.text_align;
    w->rodata_align = j->obj.rodata_align;
    w->data_align = j->obj.data_align;
    w->bss_align = j->obj.bss_align;
    w->tdata_align = j->obj.tdata_align;
    w->tbss_align = j->obj.tbss_align;
    memset(w->text+w->text_used,0xcc,pad);
    w->text_used += pad;
    memcpy(w->text+w->text_used,f->text,f->size);
    WfObjSym sym = j->definition;
    sym.value = w->text_used;
    sym.size = f->size;
    w->syms[resolve(c,c->definition,SYMBOL_REQUEST)] = sym;
    for (uint32_t k = 0; k < f->nrel; k++)
        w->relocs[w->reloc_count++] = rebase(c,f->rel[k],w->text_used,true);
    for (uint32_t k = 0; k < f->ntls; k++)
        w->tls_relocs[w->tls_reloc_count++] = rebase(c,f->tls[k],w->text_used,true);
    w->realign_fn_count += j->realign;
    w->text_used += f->size;
}

static void check_layout(const WfEngine* s)
{
    WfEngine* w = &writer;
    assert(s->text_used == w->text_used && s->data_used == w->data_used && s->rodata_used == w->rodata_used);
    assert(s->bss_used == w->bss_used && s->sym_count == w->sym_count && s->local_sym_count == w->local_sym_count);
    assert(s->tbss_used == w->tbss_used && s->tdata_used == w->tdata_used);
    assert(s->reloc_count == w->reloc_count && s->data_reloc_count == w->data_reloc_count);
    assert(s->tls_reloc_count == w->tls_reloc_count && s->realign_fn_count == w->realign_fn_count);
    compare_span("text",0,s->text,w->text,s->text_used);
    compare_span("data",0,s->data_sec,w->data_sec,s->data_used);
    compare_span("rodata",0,s->rodata,w->rodata,s->rodata_used);
    compare_span("symbols",0,s->syms,w->syms,s->sym_count*sizeof(*w->syms));
    compare_span("relocations",0,s->relocs,w->relocs,s->reloc_count*sizeof(*w->relocs));
    compare_span("tls",0,s->tls_relocs,w->tls_relocs,s->tls_reloc_count*sizeof(*w->tls_relocs));
    compare_span("drel",0,s->data_relocs,w->data_relocs,s->data_reloc_count*sizeof(*w->data_relocs));
}

static void check_output(const WfEngine* s, const char* order)
{
    WfEngine* w = &writer;
    check_layout(s);
    assert(wf_build_elf(w));
    assert(w->elf_out_size && w->elf_out_size < UINT32_MAX);
    if (!first_elf)
    {
        first_size = w->elf_out_size;
        first_elf = duplicate_span(w->elf_out,first_size);
    }
    assert(first_size == w->elf_out_size);
    compare_span("publication",0,first_elf,w->elf_out,first_size);
    printf("replay order=%s retained=%u pre_elf_equal=1 elf_bytes=%u\n",order,kept,first_size);
}

static void verify_driver(const WfEngine* s)
{
    assert(first_elf && s->elf_out_size == first_size);
    compare_span("serial ELF",0,s->elf_out,first_elf,first_size);
    printf("serial_elf_equal=1\n");
    const char* path = getenv("REPLAY_OBJECT");
    if (path)
    {
        FILE* file = fopen(path,"wb");
        assert(file && fwrite(first_elf,1,first_size,file) == first_size && !fclose(file));
    }
    free(first_elf);
    free(prefix_text);
    free(prefix_rel);
    free(prefix_tls);
    free(fixed_data);
    free(fixed_ro);
    free(fixed_drel);
    wf_engine_destroy(&writer);
}
