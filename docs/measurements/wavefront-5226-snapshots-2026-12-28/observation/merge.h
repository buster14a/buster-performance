// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Consume symbol requests only when the coordinator reaches this definition.
// Request ids below "from" already belong to the immutable file prefix.
static uint32_t rejected_names, accepted_names, owned_symbols;
static uint32_t remapped, nrequests;
static uint8_t* owned_spellings;
static uint32_t local_to_published[BUSTER_WF_MAX_SYMS];

static uint32_t locate(const Summary* h, uint32_t local)
{
    assert(local && local < h->to.sym_count);
    return local < h->from.sym_count ? local : local_to_published[local];
}

static void relocate_stream(WfEngine* w, const Capsule* c, const WfObjReloc* src, uint32_t n,
                            WfObjReloc* dest, uint32_t* length, uint32_t cap, bool text, uint32_t entry)
{
    const Summary* h = &c->h;
    WfObjMark a = h->from, b = h->to;
    assert(*length <= cap && n <= cap-*length);
    for (unsigned j = 0; j < n; ++j)
    {
        WfObjReloc r = src[j];
        uint32_t start = text ? h->fn.value : a.data_used;
        assert(r.offset >= start && r.offset < (text ? b.text_used : b.data_used));
        r.offset = entry+(r.offset-start);
        if (r.sym_idx & UINT32_C(0x80000000))
        {
            uint32_t section = r.sym_idx & UINT32_C(0x7fffffff);
            if (section == BUSTER_WF_SH_RODATA)
            {
                int64_t offset = (int64_t)r.addend+(text ? 4 : 0);
                assert(offset >= 0 && offset < b.rodata_used);
                if (offset >= a.rodata_used)
                    r.addend = (int32_t)((int64_t)r.addend+w->rodata_used-a.rodata_used);
            }
            else
            {
                assert(!text && ((section == BUSTER_WF_SH_DATA && a.data_used == w->data_used) ||
                                 (section == BUSTER_WF_SH_BSS && a.bss_used == w->bss_used)));
            }
        }
        else
        {
            uint32_t dest_id = locate(h,r.sym_idx);
            assert(dest_id && dest_id < w->sym_count);
            remapped += dest_id != r.sym_idx;
            nrequests++;
            r.sym_idx = dest_id;
        }
        dest[(*length)++] = r;
    }
}

static void integrate(WfEngine* w, uint32_t id, const Capsule* c)
{
    const Summary* h = &c->h;
    WfObjMark a = h->from, b = h->to;
    assert(!h->failed && w->sym_count >= a.sym_count && b.sym_count <= BUSTER_WF_MAX_SYMS);
    uint32_t named = w->ident_sym_idx[defs[id].name];
    assert(named && named < w->sym_count && w->syms[named].shndx == SHN_UNDEF);
    uint32_t names_at = w->str_pool_used;
    if (h->string_bytes)
    {
        assert(names_at >= h->string_begin && h->string_bytes <= UINT32_MAX-names_at);
        assert(names_at+h->string_bytes < w->asm_str_top);
        uint8_t* block = malloc(names_at+h->string_bytes);
        assert(block);
        memcpy(block,w->str_pool,names_at);
        memcpy(block+names_at,c->spellings,h->string_bytes);
        free(owned_spellings);
        owned_spellings = w->str_pool = block;
        w->str_pool_used = names_at+h->string_bytes;
    }
    for (unsigned local = a.sym_count; local < b.sym_count; ++local)
    {
        unsigned name = c->identifiers[local-a.sym_count];
        uint32_t sid = name ? w->ident_sym_idx[name] : 0;
        WfObjSym r = c->symbols[local-a.sym_count];
        if (r.name_off && !(r.name_off & BUSTER_WF_IDENT_SRC_BIT) && r.name_off >= h->string_begin)
        {
            assert(name && !sid && r.name_off-h->string_begin < h->string_bytes);
            r.name_off = names_at+(r.name_off-h->string_begin);
            w->ident_asm_off[name] = r.name_off;
        }
        if (sid)
        {
            assert(sid < w->sym_count);
            assert(r.shndx == SHN_UNDEF || (sid == named && local == h->function));
            rejected_names++;
        }
        else
        {
            assert(w->sym_count < w->sym_cap);
            sid = w->sym_count++;
            if (name)
            {
                w->ident_sym_idx[name] = sid;
                accepted_names++;
            }
            else owned_symbols++;
            if (r.shndx == BUSTER_WF_SH_RODATA && r.value >= a.rodata_used)
                r.value += w->rodata_used-a.rodata_used;
            if (r.shndx == BUSTER_WF_SH_DATA) assert(w->data_used == a.data_used);
            if (r.shndx == BUSTER_WF_SH_BSS) assert(w->bss_used == a.bss_used);
            w->syms[sid] = r;
            w->local_sym_count += r.bind == STB_LOCAL;
        }
        local_to_published[local] = sid;
    }
    assert(locate(h,h->function) == named);
    uint32_t pad = h->align > 1 ? (-w->text_used)&(h->align-1) : 0;
    assert(w->text_used+pad+h->fn.size <= w->text_cap);
    memset(w->text+w->text_used,0xcc,pad);
    w->text_used += pad;
    memcpy(w->text+w->text_used,c->text,h->fn.size);
    if (w->syms[named].bind == STB_LOCAL) w->local_sym_count--;
    w->local_sym_count += h->fn.bind == STB_LOCAL;
    assert(h->fn.name_off == w->syms[named].name_off);
    // The local extern request may already carry visibility, even if a
    // private definition created with a temporary local name does not.
    uint8_t visibility = wf_sym_vis(&w->syms[named]);
    w->syms[named] = h->fn;
    if (visibility != STV_DEFAULT) wf_sym_set_vis(&w->syms[named],visibility);
    w->syms[named].value = w->text_used;
    w->realign_fn_count += h->realigned;

    uint32_t ncode = b.reloc_count-a.reloc_count;
    uint32_t ndata = b.data_reloc_count-a.data_reloc_count;
    uint32_t ntls = b.tls_reloc_count-a.tls_reloc_count;
    while (w->reloc_count+ncode > w->reloc_cap) assert(wf_grow_relocs_cold(w));
    if (w->tls_reloc_count+ntls > w->tls_reloc_cap)
    {
        uint32_t cap = 2*(w->tls_reloc_count+ntls);
        WfObjReloc* next = wf_slab_alloc(&w->slab,(uint64_t)cap*sizeof(*next),64);
        assert(next);
        if (w->tls_reloc_count) memcpy(next,w->tls_relocs,w->tls_reloc_count*sizeof(*next));
        w->tls_relocs = next;
        w->tls_reloc_cap = cap;
    }
    relocate_stream(w,c,c->code_relocs,ncode,w->relocs,&w->reloc_count,w->reloc_cap,true,w->text_used);
    relocate_stream(w,c,c->tls_relocs,ntls,w->tls_relocs,&w->tls_reloc_count,w->tls_reloc_cap,true,w->text_used);
    relocate_stream(w,c,c->data_relocs,ndata,w->data_relocs,&w->data_reloc_count,w->data_reloc_cap,false,w->data_used);
    if (ndata) w->data_reloc_max_off = b.data_reloc_max_off;
    w->text_used += h->fn.size;
    uint32_t nr = b.rodata_used-a.rodata_used, nd = b.data_used-a.data_used;
    assert(nr <= w->rodata_cap-w->rodata_used && nd <= w->data_cap-w->data_used);
    if (nr) memcpy(w->rodata+w->rodata_used,c->ro,nr);
    if (nd) memcpy(w->data_sec+w->data_used,c->data,nd);
    w->rodata_used += nr;
    w->data_used += nd;
    w->bss_used += b.bss_used-a.bss_used;
    w->tbss_used += b.tbss_used-a.tbss_used;
#define MAX_ALIGN(k) if (b.k > w->k) w->k = b.k
    MAX_ALIGN(text_align);
    MAX_ALIGN(data_align);
    MAX_ALIGN(rodata_align);
    MAX_ALIGN(bss_align);
    MAX_ALIGN(tbss_align);
#undef MAX_ALIGN
}
