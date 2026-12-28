// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Included in observe.c. Test whether each already-lowered span encodes on its
// own. The original, unpatched encoder runs with private labels and storage.
#include "handles.h"

typedef struct
{
    Contribution c;
    uint8_t* text;
    WfObjReloc* rel;
    WfObjReloc* tls;
    uint32_t size;
    uint32_t nrel;
    uint32_t ntls;
    uint32_t flushes;
    uint32_t wasted;
} Fragment;

static WfEngine local_encoder;
static Fragment result[MAX_JOBS];

static void* duplicate_span(const void* bytes, size_t count)
{
    void* p = count ? malloc(count) : NULL;
    if (count)
    {
        assert(p && bytes);
        memcpy(p, bytes, count);
    }
    return p;
}

static void compare_span(const char* type, uint32_t ordinal, const void* original, const void* replay, size_t n)
{
    const uint8_t* a = original;
    const uint8_t* b = replay;
    if (n && memcmp(a, b, n))
    {
        size_t pos = 0;
        while (pos < n && a[pos] == b[pos]) ++pos;
        fprintf(stderr, "%s #%u (id %u) at byte %zu of %zu, expected %02x, got %02x\n",
                type, ordinal, jobs[ordinal].id, pos, n, a[pos], b[pos]);
        abort();
    }
}

static void flush_private(WfEngine* e, Fragment* f)
{
    if (e->mop_count)
    {
        ++f->flushes;
        f->wasted += (0u - e->mop_count) & 15u;
        wf_encode_flush(e);
    }
    if (e->raw_reloc_count) wf_drain_raw_relocs_cold(e);
    assert(!e->failed);
}

// Same two relative jumps required by wf_realign_frame_cold. Their distances
// follow from the local labels, independently of preceding text or alignment.
static void finish_frame(const Observation* j, WfEngine* e)
{
    if (j->realign)
    {
        uint32_t at = 5;
        for (uint32_t k = 0; k < j->callee; k++)
            if (ops[j->start+3+k]) at += 2;
        uint32_t stub = e->label_off[j->fn.end_lbl+1];
        uint32_t end = e->text_used;
        assert(at+7 <= stub && stub+4 <= end && !memcmp(e->text+at, "\x48\x81\xec", 3));
        int32_t there = (int32_t)stub - (int32_t)(at+5);
        int32_t back = (int32_t)(at+7) - (int32_t)end;
        e->text[at] = 0xe9;
        memcpy(e->text+at+1, &there, 4);
        e->text[at+5] = 0x66;
        e->text[at+6] = 0x90;
        memcpy(e->text+end-4, &back, 4);
    }
}

static void detach_effects(uint32_t i, Contribution* c);

static void encode_one(uint32_t ordinal)
{
    WfEngine* e = &local_encoder;
    const Observation* j = jobs + ordinal;
    Fragment* f = result + ordinal;
    assert(!f->text && !e->mop_count && !e->patch_count && !e->raw_reloc_count && !e->label_count);
    detach_effects(ordinal,&f->c);
    e->text_used = e->reloc_count = e->tls_reloc_count = 0;
    e->last_mop = 0;
    assert(j->labels <= BUSTER_WF_MAX_LABELS);
    e->label_count = j->labels;
    memset(e->label_off, 0xff, (j->labels+1)*sizeof(*e->label_off));
    for (uint32_t i = j->start; i < j->end; i++)
    {
        uint64_t op = local_operand(&f->c,ops[i]);
        if (j->frame_fix && i == j->start + 3u + j->callee)
            op = ((uint64_t)j->frame_fix << 32) | (uint32_t)op;
        if (raw_label(op))
        {
            if (e->raw_reloc_count == BUSTER_WF_MAX_RAW_RELOCS) flush_private(e,f);
            uint32_t r = e->raw_reloc_count++;
            e->raw_relocs[r] = raw[i];
            e->raw_relocs[r].sym_idx = ticket(&f->c,SYMBOL_REQUEST,raw[i].sym_idx);
            op = ((uint64_t)(BUSTER_WF_RAW_RELOC_LBL_BASE+r) << 32) | (uint32_t)op;
        }
        e->mops[e->mop_count++] = op;
        if (e->mop_count == BUSTER_WF_MOP_MID_FLUSH_AT) flush_private(e,f);
    }
    flush_private(e,f);
    assert(e->label_off[j->fn.start_lbl] == 0 && e->label_off[j->fn.end_lbl] == e->text_used);
    for (uint32_t i = 0; i < e->patch_count; i++)
        assert(e->patches[i].text_off+4 <= e->text_used && e->patches[i].label_id < j->labels &&
               e->label_off[e->patches[i].label_id] <= e->text_used);
    wf_flush_and_patch_tile(e);
    assert(!e->failed);
    finish_frame(j,e);
    f->size = e->text_used;
    f->nrel = e->reloc_count;
    f->ntls = e->tls_reloc_count;
    f->text = duplicate_span(e->text, f->size);
    f->rel = duplicate_span(e->relocs, f->nrel*sizeof(*f->rel));
    f->tls = duplicate_span(e->tls_relocs, f->ntls*sizeof(*f->tls));
}

static void check_fragments(const WfEngine* s)
{
    uint32_t text = 0, rel = 0, tls = 0, frames = 0, flushes = 0, wasted = 0;
    for (uint32_t i = 1; i <= kept; ++i)
    {
        const Observation* j = jobs+i;
        const WfObjSym* sym = s->syms+j->fn.sym_idx;
        const Fragment* f = result+i;
        assert(sym->value+sym->size <= s->text_used);
        if (f->size != sym->size)
            fprintf(stderr, "job %u id %u differs in size %u vs %u\n", i, j->id, f->size, sym->size);
        assert(f->size == sym->size);
        compare_span("fragment",i,s->text+sym->value,f->text,f->size);
        text += f->size;
        rel += f->nrel;
        tls += f->ntls;
        frames += j->frame_fix != 0;
        flushes += f->flushes;
        wasted += f->wasted;
    }
    printf("encoded text=%u rels=%u tls=%u frames=%u flushes=%u unused_lanes=%u\n",text,rel,tls,frames,flushes,wasted);
    fflush(stdout);
}

static void release_fragments(void)
{
    for (uint32_t i = 1; i <= kept; ++i)
    {
        Fragment* f = result+i;
        free(f->text);
        free(f->rel);
        free(f->tls);
        free_contribution(&f->c);
        *f = (Fragment){0};
    }
}

#include "publish.h"
#include "snapshot.h"
#include "graph.h"
#include "metrics.h"

static void experiment(const WfEngine* s)
{
    assert(!events.label_data && !s->failed && !s->null_tests);
    audit_history();
    describe_updates();
    prescan(true,false);
    prescan(false,false);
    prescan(false,true);
    assert(wf_engine_init_ex(&local_encoder, BUSTER_WF_SLAB_BYTES, BUSTER_WF_INIT_UNITY));
    const char* labels[] = {"serial","reverse","shuffle1","shuffle2","shuffle3","shuffle4"};
    for (uint32_t p = 0; p < sizeof(labels)/sizeof(*labels); p++)
    {
        static uint32_t sequence[MAX_JOBS];
        for (uint32_t i = 1; i <= kept; i++) sequence[i] = (p == 1) ? kept+1-i : i;
        if (p >= 2)
        {
            uint32_t seed = p-1;
            for (uint32_t i = kept; i > 1; i--)
            {
                seed = seed*1664525u+1013904223u;
                uint32_t j = 1+seed%i;
                uint32_t tmp = sequence[j];
                sequence[j] = sequence[i];
                sequence[i] = tmp;
            }
        }
        for (uint32_t i = 1; i <= kept; i++)
        {
            check_view(sequence[i],p == 0);
            encode_one(sequence[i]);
        }
        if (!p)
        {
            view_report();
            check_fragments(s);
            printf("serial_flushes=%u serial_unused_lanes=%u retained_mops=%u\n",retained_flushes,retained_waste,jobs[kept].end);
        }
        walk(s);
        if (!p) export_jobs();
        check_output(s,labels[p]);
        release_fragments();
    }
    wf_engine_destroy(&local_encoder);
}
