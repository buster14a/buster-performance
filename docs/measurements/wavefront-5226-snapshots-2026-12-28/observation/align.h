// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Proof for this restricted layout: every local data allocation asks for
// exactly 16-byte alignment, and every section starts with a named object.
// Recompute the first gap. The rest of the contribution shifts as a unit.
static uint32_t shifted_data, shifted_bss;
static uint32_t align16(uint32_t pos)
{
    assert(pos < UINT32_MAX-15);
    return (pos+15u)&~15u;
}

static bool movable(const Capsule* c, bool data)
{
    const Summary* h = &c->h;
    WfObjMark a = h->from, b = h->to;
    uint32_t n = data ? a.data_used : a.bss_used;
    uint32_t end = data ? b.data_used : b.bss_used;
    uint32_t first = align16(n);
    uint32_t max_align = data ? b.data_align : b.bss_align;
    if (max_align != 16 || end <= first || !h->requests || h->uses_section_alignment) return false;
    bool starts_here = false;
    for (unsigned j = 0; j < b.sym_count-a.sym_count; j++)
    {
        WfObjSym r = c->symbols[j];
        if (r.shndx != (data ? BUSTER_WF_SH_DATA : BUSTER_WF_SH_BSS)) continue;
        if (r.value < first || r.value > end || r.size > end-r.value || (r.value&15)) return false;
        starts_here |= r.value == first;
    }
    return starts_here;
}

static void slide_section(Capsule* c, bool data, uint32_t actual)
{
    WfObjMark* a = &c->h.from;
    WfObjMark* b = &c->h.to;
    uint32_t n = data ? a->data_used : a->bss_used;
    uint32_t end = data ? b->data_used : b->bss_used;
    if (n == end || n == actual) return;
    assert(movable(c,data) && actual >= n);
    uint32_t prefix = align16(n)-n;
    uint32_t gap = align16(actual)-actual;
    uint32_t shift = align16(actual)-align16(n);
    assert(end < UINT32_MAX-shift && n+prefix < end);
    unsigned sh = data ? BUSTER_WF_SH_DATA : BUSTER_WF_SH_BSS;
    for (unsigned j = 0; j < b->sym_count-a->sym_count; j++)
        if (c->symbols[j].shndx == sh) c->symbols[j].value += shift;
    for (unsigned j = 0; j < b->data_reloc_count-a->data_reloc_count; j++)
    {
        WfObjReloc* r = c->data_relocs+j;
        if (data)
        {
            assert(r->offset >= n+prefix && r->offset < end);
            r->offset += shift;
        }
        if (r->sym_idx == (UINT32_C(0x80000000)|sh) && r->addend >= 0 && (uint32_t)r->addend >= n)
        {
            assert((uint32_t)r->addend >= n+prefix && (uint32_t)r->addend <= end);
            r->addend = (int32_t)((uint32_t)r->addend+shift);
        }
    }
    if (data)
    {
        uint32_t size = end-n-prefix;
        uint8_t* copy = calloc(1,size+gap);
        assert(copy);
        memcpy(copy+gap,c->data+prefix,size);
        free(c->data);
        c->data = copy;
        a->data_used = actual;
        b->data_used = end+shift;
        if (a->data_reloc_count != b->data_reloc_count) b->data_reloc_max_off += shift;
        ++shifted_data;
    }
    else
    {
        a->bss_used = actual;
        b->bss_used = end+shift;
        ++shifted_bss;
    }
}
