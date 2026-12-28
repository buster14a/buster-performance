// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Scan every deferred token span once for offline analysis. A name match
// conveys no publishing rights. The serial walk uses actual symbol effects.
typedef struct
{
    uint32_t name, next, ordinal, parent, pass;
    uint32_t begin, body, end, tokens, body_offset;
    bool candidate, root, packed, lazy, c99;
} Definition;

#define AFTER_LPAREN UINT32_C(0x80000000)
#define USE_MASK UINT32_C(0x7fffffff)
static Definition defs[MAX_JOBS];
static uint32_t by_name[BUSTER_WF_MAX_IDENTS];
static uint32_t* uses;
static uint32_t names, name_cap, roots;
static uint32_t serial_id[MAX_JOBS];
static uint32_t packed_bodies;
static uint32_t in_tile_bodies;
static bool descending;
static uint8_t kinds[BUSTER_WF_TILE_MAX+BUSTER_WF_TILE_PAD] __attribute__((aligned(64)));
static uint32_t payload[BUSTER_WF_TILE_MAX+BUSTER_WF_TILE_PAD] __attribute__((aligned(64)));

static void scan_names(const WfEngine* s, const uint8_t* k, const uint32_t* p, uint32_t n)
{
    for (uint32_t a = 0; a < n; ++a)
    {
        if (k[a] != WF_TOK_IDENT) continue;
        assert(p[a] <= s->ident_count);
        if (names == name_cap)
        {
            name_cap = name_cap ? 2*name_cap : 4096;
            uses = realloc(uses,name_cap*sizeof(*uses));
            assert(uses);
        }
        uses[names++] = p[a] | (a+1 < n && k[a+1] == WF_TOK_LPAREN ? AFTER_LPAREN : 0);
    }
}

static void inventory(const WfEngine* s)
{
    descending = s->lazy_static_fns;
    for (uint32_t id = 1; id <= defs_count; ++id)
    {
        const WfDeferredInline* d = (const WfDeferredInline*)s->inl_defs+id-1;
        Definition* x = defs+id;
        assert(d->name_id && d->name_id <= s->ident_count && d->tok_count <= BUSTER_WF_TILE_MAX);
        x->name = d->name_id;
        x->next = by_name[x->name];
        by_name[x->name] = id;
        x->tokens = d->tok_count;
        x->packed = (d->inl_flags & BUSTER_WF_INL_DATA_PACKED) != 0;
        x->lazy = (d->inl_flags & BUSTER_WF_INL_PARAMS_LAZY) != 0;
        x->c99 = (d->inl_flags & BUSTER_WF_INL_C99_ONLY) != 0;
        uint32_t sym = s->ident_sym_idx[x->name];
        x->candidate = !d->emitted && (!x->c99 || wf_bind_fn_needs_extdef(s->binds[x->name])) &&
                       (!sym || s->syms[sym].shndx == SHN_UNDEF);
        bool forced = s->keep_fn_count > 32u;
        for (uint32_t k = 0; !forced && k < s->keep_fn_count; ++k)
            forced = s->keep_fn_ids[k] == x->name;
        for (uint32_t k = 0; !forced && k < s->sym_alias_count; ++k)
            forced = s->sym_aliases[k].target_id == x->name;
        x->root = x->candidate && (sym || x->c99 || forced);
        roots += x->root;
        x->begin = names;
#ifdef BUSTER_WF_INL_IN_TILE
        if (d->inl_flags & BUSTER_WF_INL_IN_TILE)
        {
            in_tile_bodies++;
            const WfTile* tile = s->main_tile;
            assert(tile && d->tok_off+d->tok_count <= tile->count);
            if (x->lazy && d->nparams)
            {
                uint32_t p = d->param_off & BUSTER_WF_LAZY_OFF_MASK;
                assert(p+d->nparams <= tile->count);
                scan_names(s,tile->kind_buf0+p,tile->data_buf0+p,d->nparams);
            }
            x->body = names;
            x->body_offset = d->tok_off;
            scan_names(s,tile->kind_buf0+d->tok_off,tile->data_buf0+d->tok_off,d->tok_count);
            x->end = names;
            continue;
        }
#endif
        if (x->lazy && d->nparams)
            scan_names(s,s->lazy_tok_k+d->param_off,s->lazy_tok_d+d->param_off,d->nparams);
        if (x->lazy && !descending) x->body_offset = 2+d->nparams;
        x->body = names;
        if (x->packed)
        {
            packed_bodies++;
            wf_inl_expand_data_cold((const uint8_t*)s->inl_data+d->tok_off,s->inl_data+d->data_off,
                                    kinds,payload,d->tok_count);
            scan_names(s,kinds,payload,d->tok_count);
        }
        else scan_names(s,s->inl_kind+d->tok_off,s->inl_data+d->data_off,d->tok_count);
        x->end = names;
    }
}

static void check_tokens(const WfEngine* s, uint32_t id)
{
    Definition* x = defs+id;
    const WfTile* tile = s->tile;
    uint32_t pos = x->body;
    assert(tile->count >= x->body_offset+x->tokens && !x->ordinal);
    for (uint32_t k = x->body_offset; k < x->body_offset+x->tokens; k++)
        if (tile->kind[k] == WF_TOK_IDENT)
        {
            assert(pos < x->end && (uses[pos]&USE_MASK) == tile->data[k]);
            pos++;
        }
    assert(pos == x->end);
    x->ordinal = job_count;
    serial_id[job_count] = id;
}

static void prescan(bool calls, bool parameters)
{
    static bool seen[MAX_JOBS];
    static uint32_t pending[MAX_JOBS];
    memset(seen,0,sizeof(seen));
    uint32_t n = 0, hits = 0, extras = 0, checks = 0, useful = 0, lost = 0, wrong = 0;
    uint32_t tokens = 0, inspected = 0, matched = 0;
    for (uint32_t i = 1; i <= defs_count; i++)
        if (defs[i].root) { pending[n++] = i; seen[i] = true; }
    for (uint32_t a = 0; a < n; a++)
    {
        const Definition* x = defs+pending[a];
        tokens += x->tokens;
        for (uint32_t k = parameters ? x->begin : x->body; k < x->end; ++k)
        {
            ++inspected;
            if (calls && !(uses[k] & AFTER_LPAREN)) continue;
            for (uint32_t dest = by_name[uses[k]&USE_MASK]; dest; dest = defs[dest].next)
            {
                ++matched;
                if (defs[dest].candidate && !seen[dest])
                {
                    assert(n < MAX_JOBS);
                    pending[n++] = dest;
                    seen[dest] = true;
                }
            }
        }
    }
    for (uint32_t id = 1; id <= defs_count; ++id)
    {
        const Definition* d = defs+id;
        if (d->ordinal && d->ordinal <= kept)
        {
            if (seen[id]) { hits++; useful += d->tokens; }
            else lost += d->tokens;
        }
        else if (seen[id])
        {
            extras++;
            checks += d->ordinal != 0;
            wrong += d->tokens;
        }
    }
    assert(tokens == useful+wrong && hits+extras == n);
    printf("scan=%s%s total=%u hits=%u misses=%u extra=%u of_which_checks=%u tokens=%u extra_tokens=%u missing_tokens=%u identifiers=%u matches=%u\n",
           calls ? "calls" : "names",parameters ? "+params" : "",n,hits,kept-hits,extras,checks,
           tokens,wrong,lost,inspected,matched);
}

typedef struct
{
    uint64_t bits[MAX_JOBS/64];
    uint32_t cursor, pass;
} Walker;

static void offer(Walker* w, uint32_t id)
{
    assert(id && id <= defs_count);
    w->bits[(id-1)/64] |= UINT64_C(1) << ((id-1)%64);
}

static uint32_t highest(const Walker* w, uint32_t at)
{
    while (at)
    {
        uint32_t i = (at-1)/64;
        uint64_t mask = UINT64_MAX >> (63-(at-1)%64);
        uint64_t v = w->bits[i]&mask;
        if (v) return i*64+64-(uint32_t)__builtin_clzll(v);
        at = i*64;
    }
    return 0;
}

static uint32_t lowest(const Walker* w, uint32_t at)
{
    assert(at);
    while (at <= defs_count)
    {
        uint32_t i = (at-1)/64;
        uint64_t v = w->bits[i] & (UINT64_MAX << ((at-1)%64));
        if (v) return i*64+1+(uint32_t)__builtin_ctzll(v);
        at = (i+1)*64+1;
    }
    return 0;
}

static uint32_t advance(Walker* w)
{
    uint32_t id = descending ? highest(w,w->cursor) : lowest(w,w->cursor);
    if (!id)
    {
        id = descending ? highest(w,defs_count) : lowest(w,1);
        if (!id) return 0;
        ++w->pass;
    }
    w->bits[(id-1)/64] &= ~(UINT64_C(1) << ((id-1)%64));
    w->cursor = descending ? id-1 : id+1;
    return id;
}

static void ready_after(Walker* w, uint32_t ordinal, uint32_t parent)
{
    const History* sym = tables+SYMBOL;
    for (uint32_t h = sym->count[ordinal-1]+1; h <= sym->count[ordinal]; h++)
    {
        uint32_t name = sym->log[h].id;
        uint32_t sid;
        memcpy(&sid,sym->values+(size_t)h*sym->width,sizeof(sid));
        assert(sid < BUSTER_WF_MAX_SYMS);
        if (!sid || requests[sid].shndx != SHN_UNDEF) continue;
        for (uint32_t x = by_name[name]; x; x = defs[x].next)
            if (defs[x].candidate && !defs[x].root)
            {
                assert(!defs[x].parent || defs[x].parent == parent);
                defs[x].parent = parent;
                offer(w,x);
            }
    }
}

static void walk(const WfEngine* s)
{
    Walker w = { .cursor=descending ? defs_count : 1, .pass=1 };
    for (uint32_t i = 1; i <= defs_count; i++)
        if (defs[i].root) offer(&w,i);
    prepare_output(s);
    for (uint32_t ordinal = 1; ordinal <= kept; ordinal++)
    {
        uint32_t id = advance(&w);
        if (!id || id != serial_id[ordinal])
            fprintf(stderr,"walker ordinal %u expected %u saw %u\n",ordinal,serial_id[ordinal],id);
        assert(id && id == serial_id[ordinal]); // verification only
        defs[id].pass = w.pass;
        publish_one(ordinal);
        ready_after(&w,ordinal,id);
    }
    assert(!advance(&w));
    printf("walk roots=%u passes=%u packed=%u bits_bytes=%u initial_tokens_checked=1\n",
           roots,w.pass,packed_bodies,8*((defs_count+63)/64));
    if (in_tile_bodies || !descending) printf("store ascending=%u in_tile=%u\n",!descending,in_tile_bodies);
}

#include "validation.h"
