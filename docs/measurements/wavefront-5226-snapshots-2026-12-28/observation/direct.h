// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#include "scanner.h"

static void closure_from_spans(const WfEngine* s)
{
    _Static_assert(WF_TOK_IDENT == 1, "identifier spelling changed");
    const WfDeferredInline* pool = (const WfDeferredInline*)s->inl_defs;
    unsigned words = 1+s->ident_count/32;
    uint32_t* open = calloc(words,sizeof(*open));
    uint32_t* order = malloc((defs_count+1)*sizeof(*order));
    assert(open && order);
    NameScan scan = {.max_id=s->ident_count,.remaining=open,.order=order,.capacity=defs_count};
    uint32_t initial = npredicted;
    for (unsigned i = 1; i <= defs_count; ++i)
        if (defs[i].candidate && !predicted[i])
        {
            unsigned name = defs[i].name;
            open[name>>5] |= UINT32_C(1)<<(name&31);
        }
    uint32_t parameters = 0, in_place = 0, far = 0;
    for (unsigned i = 0; i < npredicted; ++i)
    {
        unsigned id = guessed[i];
        const Definition x = defs[id];
        const WfDeferredInline* d = pool+id-1;
        bool in_tile = (d->inl_flags & BUSTER_WF_INL_IN_TILE) != 0;
        unsigned prev = scan.found;
        // The separate, expanded stream is used only by assertions.
        scan.oracle = uses;
        scan.checked = x.begin;
        scan.expected = x.body;
        if (x.lazy && d->nparams)
        {
            parameters += d->nparams;
            if (in_tile)
            {
                unsigned pos = d->param_off&BUSTER_WF_LAZY_OFF_MASK;
                const WfTile* t = s->main_tile;
                assert(pos <= t->count && d->nparams <= t->count-pos);
                stream_slice(&scan,t->kind_buf0+pos,t->data_buf0+pos,d->nparams,t->count-pos,false);
            }
            else
            {
                unsigned pos = d->param_off;
                assert(pos <= s->lazy_tok_used && d->nparams <= s->lazy_tok_used-pos);
                stream_slice(&scan,s->lazy_tok_k+pos,s->lazy_tok_d+pos,d->nparams,s->lazy_tok_used-pos,false);
            }
        }
        assert(scan.checked == x.body);
        scan.expected = x.end;
        if (in_tile)
        {
            const WfTile* t = s->main_tile;
            unsigned pos = d->tok_off;
            assert(pos <= t->count && d->tok_count <= t->count-pos);
            stream_slice(&scan,t->kind_buf0+pos,t->data_buf0+pos,d->tok_count,t->count-pos,false);
            ++in_place;
        }
        else if (x.packed)
        {
            unsigned p = d->data_off;
            assert(p <= s->inl_data_used && d->tok_off+d->tok_count <= p*4);
            stream_slice(&scan,(const uint8_t*)s->inl_data+d->tok_off,s->inl_data+p,
                         d->tok_count,s->inl_data_used-p,true);
            ++far;
        }
        else
        {
            assert(d->tok_count+d->tok_off <= s->inl_tok_used);
            stream_slice(&scan,s->inl_kind+d->tok_off,s->inl_data+d->data_off,d->tok_count,d->tok_count,false);
        }
        assert(scan.checked == x.end);
        for (unsigned k = prev; k < scan.found; ++k)
            for (unsigned dest = by_name[order[k]]; dest; dest = defs[dest].next) predict(dest);
    }
    assert(scan.matches == scan.found+scan.duplicates);
    // Compare the entire discovery order with a scalar reference, including
    // false positives, without using the reference to make a suggestion.
    static uint32_t expected[MAX_JOBS];
    static bool seen[MAX_JOBS];
    unsigned n = 0;
    for (unsigned i = 1; i <= defs_count; ++i)
        if (defs[i].root) { expected[n++] = i; seen[i] = true; }
    assert(n == initial);
    for (unsigned i = 0; i < n; ++i)
    {
        Definition d = defs[expected[i]];
        for (unsigned j = d.begin; j < d.end; ++j)
            for (unsigned id = by_name[uses[j]&USE_MASK]; id; id = defs[id].next)
                if (defs[id].candidate && !seen[id])
                {
                    expected[n++] = id;
                    seen[id] = true;
                }
    }
    assert(npredicted == n && !memcmp(guessed,expected,n*sizeof(uint32_t)));
    printf("stream\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\n",
           roots,n,in_place,far,parameters,scan.tokens,scan.dwords,scan.slices,scan.blocks,scan.packed,scan.partial,
           scan.empty,scan.vectors,scan.names,scan.matches,scan.found,scan.duplicates,words*4);
    free(order);
    free(open);
}
