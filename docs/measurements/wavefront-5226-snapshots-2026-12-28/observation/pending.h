// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Bounded pending results for the serial checkpoint trial. The publisher
// always has one direct path, even if a single body exceeds the whole arena.
// No durations, serial ordinals or final layout are inputs to this code.
enum { MAX_SLOTS = 256 };
typedef struct
{
    uint32_t id, pos, len;
} Slot;

typedef struct
{
    Walker hinted, closed;
    const char* mode;
    bool use_edges, use_scan, compact;
    Slot held[MAX_SLOTS];
    uint8_t* store;
    uint32_t slots, limit, n, used, peak_count, peak_bytes;
    uint32_t block, free_head, current, *next, *owner;
    uint32_t cursor_len, peak_live, peak_padding, bytes;
    uint32_t confirmed, speculative, hits, check_hits, dropped, oversize, fragmented;
    uint32_t compactions, largest_packet, largest_direct, blocked_head, direct;
    uint64_t hit_tokens, useful_tokens, dropped_tokens, unused_tokens, in_bytes, out_bytes, moved;
} Pending;
static Pending q;

// For the alternative layout each slab is identified by its ordinal.
// The extra owner vector is a test oracle for aliasing and double release.
static uint32_t charge(uint32_t n)
{
    return q.block ? (n+q.block-1u)&~(q.block-1u) : n;
}

static void live_storage(unsigned extra)
{
    unsigned n = q.used+q.cursor_len+extra;
    if (n > q.peak_live) q.peak_live = n;
}

static uint32_t take_blocks(unsigned id, unsigned len)
{
    unsigned first = q.free_head, end = UINT32_MAX;
    for (unsigned pos = 0; pos < len; pos += q.block)
    {
        end = q.free_head;
        assert(end < q.limit/q.block && !q.owner[end]);
        q.owner[end] = id;
        q.free_head = q.next[end];
    }
    assert(end != UINT32_MAX);
    q.next[end] = UINT32_MAX;
    return first;
}

static void return_blocks(Slot s)
{
    unsigned b = s.pos;
    for (unsigned pos = 0; pos < s.len; pos += q.block)
    {
        assert(b < q.limit/q.block && q.owner[b] == s.id);
        unsigned next = q.next[b];
        q.owner[b] = 0;
        q.next[b] = q.free_head;
        q.free_head = b;
        b = next;
    }
    assert(b == UINT32_MAX);
}

// All fields that leave the single active collector. The envelope contains
// no engine pointers. A failed result holds the header alone. Read via
// memcpy so no packed section alignment is assumed.
typedef enum { LENGTH, SAVE, LOAD } Transfer;

static size_t pack_span(Transfer op, uint8_t* arena, size_t offset, size_t capacity,
                        uint8_t* src, size_t bytes)
{
    assert(offset <= capacity && bytes <= capacity-offset);
    if (op == LENGTH) return offset+bytes;
    while (bytes)
    {
        size_t take = bytes;
        uint8_t* dst = NULL;
        if (q.block)
        {
            unsigned place = (unsigned)offset&(q.block-1);
            assert(q.current < q.limit/q.block && q.owner[q.current]);
            dst = q.store+q.current*q.block+place;
            if (take >= q.block-place)
            {
                take = q.block-place;
                q.current = q.next[q.current];
            }
        }
        else dst = arena+offset;
        if (op == SAVE) memcpy(dst,src,take);
        else memcpy(src,dst,take);
        offset += take;
        src += take;
        bytes -= take;
    }
    return offset;
}

static uint32_t packet(Transfer op, Capsule* c, uint8_t* bytes, size_t limit)
{
    size_t off = pack_span(op,bytes,0,limit,(uint8_t*)&c->h,sizeof(c->h));
    if (c->h.failed) return (uint32_t)off;
    WfObjMark a = c->h.from, b = c->h.to;
#define STORE_FIELD(member, count) do { \
    size_t len = (size_t)(count)*sizeof(*c->member); \
    assert(len <= limit-off); \
    if (op == LOAD && len) { assert(!c->member); c->member = malloc(len); assert(c->member); } \
    off = pack_span(op,bytes,off,limit,(uint8_t*)c->member,len); \
} while (0)
    STORE_FIELD(text,c->h.fn.size);
    STORE_FIELD(data,b.data_used-a.data_used);
    STORE_FIELD(ro,b.rodata_used-a.rodata_used);
    STORE_FIELD(code_relocs,b.reloc_count-a.reloc_count);
    STORE_FIELD(data_relocs,b.data_reloc_count-a.data_reloc_count);
    STORE_FIELD(tls_relocs,b.tls_reloc_count-a.tls_reloc_count);
    STORE_FIELD(symbols,b.sym_count-a.sym_count);
    STORE_FIELD(identifiers,b.sym_count-a.sym_count);
    STORE_FIELD(dead,c->h.dead);
    STORE_FIELD(forced,c->h.lazy_structs);
    STORE_FIELD(cleared,c->h.changed_protos);
    STORE_FIELD(spellings,c->h.string_bytes);
#undef STORE_FIELD
    assert(off <= UINT32_MAX);
    return (uint32_t)off;
}

static uint32_t option(const char* name, unsigned ceiling)
{
    const char* env = getenv(name);
    assert(env && *env);
    char* end = NULL;
    unsigned long n = strtoul(env,&end,10);
    assert(!*end && n && n <= ceiling);
    return (uint32_t)n;
}

static void start_pending(void)
{
    q.mode = getenv("ISOLATE_RELEASE");
    assert(q.mode);
    q.use_edges = !strcmp(q.mode,"hints");
    q.use_scan = !strcmp(q.mode,"names");
    q.compact = getenv("ISOLATE_COMPACT") != NULL;
    assert(q.use_edges || q.use_scan || !strcmp(q.mode,"ready"));
    q.slots = option("ISOLATE_SLOTS",MAX_SLOTS);
    q.limit = option("ISOLATE_KIB",16384)*1024;
    if (getenv("ISOLATE_BLOCK"))
    {
        q.block = option("ISOLATE_BLOCK",4096);
        assert(!q.compact && !(q.block&(q.block-1)) && q.block >= 64 && !(q.limit%q.block));
        unsigned n = q.limit/q.block;
        q.owner = calloc(n,sizeof(*q.owner));
        q.next = malloc(n*sizeof(*q.next));
        assert(q.owner && q.next);
        for (unsigned j = 0; j < n; ++j) q.next[j] = j+1;
        q.next[n-1] = UINT32_MAX;
    }
    q.store = malloc(q.limit);
    assert(q.store);
    // Pre-touch only the bounded result arena in the experiment's coordinator.
    for (unsigned j = 0; j < q.limit; j += 4096) ((volatile uint8_t*)q.store)[j] = 0;
    if (q.use_scan)
        for (unsigned i = 0; i < npredicted; ++i) offer(&q.hinted,guessed[i]);
}

static void invariant(void)
{
    unsigned total = 0, requested = 0, end = 0;
    for (unsigned j = 0; j < q.n; ++j)
    {
        Slot s = q.held[j];
        if (!q.block) assert(s.pos >= end && s.pos <= q.limit && s.len <= q.limit-s.pos);
        else assert(s.pos < q.limit/q.block && q.owner[s.pos] == s.id);
        assert(s.len && issued[s.id] && !committed[s.id]);
        total += charge(s.len);
        requested += s.len;
        end = s.pos+s.len;
    }
    assert(q.n < q.slots && total == q.used && total <= q.limit);
    assert(requested == q.bytes && q.bytes <= q.used);
}

// Best fit over the sorted occupied ranges. Reclaim a sparse arena by
// sliding occupied bytes down only when total free space actually suffices.
static bool hold(uint32_t id, Capsule* c, uint32_t len)
{
    if (charge(len) > q.limit-q.used)
    {
        q.oversize += len > q.limit;
        return false;
    }
    unsigned at = 0, gap = UINT32_MAX, start = 0, end = 0;
    if (q.block)
    {
        start = take_blocks(id,len);
        at = q.n;
        gap = len;
    }
    else for (unsigned j = 0; j <= q.n; ++j)
    {
        unsigned next = j == q.n ? q.limit : q.held[j].pos;
        if (next-end >= len && next-end < gap)
        {
            gap = next-end;
            at = j;
            start = end;
        }
        if (j < q.n) end = q.held[j].pos+q.held[j].len;
    }
    if (gap == UINT32_MAX)
    {
        ++q.fragmented;
        if (!q.compact) return false;
        ++q.compactions;
        at = q.n;
        for (unsigned j = 0; j < q.n; j++)
        {
            Slot* s = q.held+j;
            assert(s->pos >= start);
            if (s->pos != start)
            {
                memmove(q.store+start,q.store+s->pos,s->len);
                q.moved += s->len;
                s->pos = start;
            }
            start += s->len;
        }
        assert(start == q.used);
    }
    assert(q.n+1 < q.slots && (q.block || len <= q.limit-start));
    memmove(q.held+at+1,q.held+at,(q.n-at)*sizeof(Slot));
    q.held[at] = (Slot){id,start,len};
    q.current = start;
    assert(packet(SAVE,c,q.block ? NULL : q.store+start,len) == len);
    ++q.n;
    q.used += charge(len);
    q.bytes += len;
    live_storage(len);
    q.in_bytes += len;
    if (q.used > q.peak_bytes) q.peak_bytes = q.used;
    if (q.used-q.bytes > q.peak_padding) q.peak_padding = q.used-q.bytes;
    if (q.n > q.peak_count) q.peak_count = q.n;
    issued[id] = true;
    invariant();
    return true;
}

static void detach(uint32_t id)
{
    unsigned i = 0;
    while (i < q.n && q.held[i].id != id) ++i;
    assert(i < q.n && issued[id]);
    Slot s = q.held[i];
    q.current = s.pos;
    assert(packet(LOAD,private_job+id,q.block ? NULL : q.store+s.pos,s.len) == s.len);
    live_storage(s.len);
    if (q.block) return_blocks(s);
    q.out_bytes += s.len;
    q.bytes -= s.len;
    q.used -= charge(s.len);
    --q.n;
    memmove(q.held+i,q.held+i+1,(q.n-i)*sizeof(Slot));
    invariant();
}

static void collect_edges(const Capsule* c)
{
    if (!q.use_edges || c->h.failed) return;
    for (unsigned j = 0; j < c->h.to.sym_count-c->h.from.sym_count; j++)
        if (c->symbols[j].shndx == SHN_UNDEF)
            for (unsigned d = by_name[c->identifiers[j]]; d; d = defs[d].next)
                if (defs[d].candidate && !committed[d]) offer(&q.hinted,d);
}

static void fill_pending(const Walker* actual)
{
    // Use the current real cursor to choose a provisional next ID.
    // Always try confirmed work before predicted work. The snapshot for
    // declaration lookup is frozen throughout this trial.
    while (q.n+1 < q.slots && q.limit-q.used >= sizeof(Summary))
    {
        Walker ahead = *actual;
        size_t words = (defs_count+63u)/64;
        for (unsigned k = 0; k < words; ++k) ahead.bits[k] &= ~q.closed.bits[k];
        unsigned id = advance(&ahead);
        bool confirmed = id != 0;
        if (!id)
        {
            ahead = *actual;
            for (unsigned k = 0; k < words; ++k) ahead.bits[k] = q.hinted.bits[k]&~q.closed.bits[k];
            id = advance(&ahead);
        }
        if (!id) break;
        assert(defs[id].candidate && !issued[id] && !committed[id] && !defs[id].ordinal);
        offer(&q.closed,id);
        if (confirmed) ++q.confirmed;
        else ++q.speculative;
        Capsule x = {0};
        lower_private(id,&x,section_bases(&writer));
        uint32_t len = packet(LENGTH,&x,NULL,SIZE_MAX);
        live_storage(len);
        if (len > q.largest_packet) q.largest_packet = len;
        eager_failures += x.h.failed;
        bool stored = hold(id,&x,len);
        if (stored) collect_edges(&x);
        else
        {
            ++q.dropped;
            q.dropped_tokens += defs[id].tokens;
            warnings_suppressed += x.h.failed;
        }
        free_capsule(&x);
        // No repeated guess after a miss. If required, it runs directly.
        if (!stored) break;
    }
}

static void before_admit(unsigned id, bool checks, const Walker* w)
{
    offer(&q.closed,id);
    if (!checks) q.useful_tokens += defs[id].tokens;
    if (issued[id])
    {
        detach(id);
        q.cursor_len = packet(LENGTH,private_job+id,NULL,SIZE_MAX);
        if (checks) ++q.check_hits;
        else
        {
            ++q.hits;
            q.hit_tokens += defs[id].tokens;
        }
    }
    else
    {
        ++q.direct;
        if (q.n+1 == q.slots && q.n) ++q.blocked_head;
    }
    if (!checks) fill_pending(w);
}

static void active_bytes(Capsule* c)
{
    uint32_t size = packet(LENGTH,c,NULL,SIZE_MAX);
    live_storage(size);
    q.cursor_len = size;
    if (size > q.largest_direct) q.largest_direct = size;
}

static void finish_pending(unsigned discarded)
{
    assert(!q.used && !q.n && q.in_bytes == q.out_bytes);
    assert(independent_count == q.hits+q.check_hits+q.direct);
    assert(q.confirmed+q.speculative == q.hits+q.check_hits+discarded+q.dropped);
    assert(q.use_edges || q.use_scan || (!q.speculative && !discarded));
    assert(q.compactions <= q.fragmented);
    if (q.block)
    {
        uint32_t free_pages = 0;
        for (uint32_t k = q.free_head; k != UINT32_MAX; k = q.next[k])
        {
            assert(k < q.limit/q.block && !q.owner[k]);
            assert(++free_pages <= q.limit/q.block);
        }
        assert(free_pages == q.limit/q.block && !q.fragmented && !q.moved);
    }
    printf("pending\t%s\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%u\t%u\t%u\t%u\t%u\n",
           q.mode,q.slots,q.limit,q.compact,q.peak_count,q.peak_bytes,q.confirmed,q.speculative,q.hits,q.check_hits,
           q.direct,q.blocked_head,q.dropped,q.oversize,q.fragmented,q.compactions,discarded,accepted_count,
           independent_count-accepted_count,replay_count,replay_tokens,q.largest_packet,q.largest_direct,
           (unsigned long long)q.hit_tokens,(unsigned long long)q.useful_tokens,(unsigned long long)q.dropped_tokens,
           (unsigned long long)q.unused_tokens,(unsigned long long)q.in_bytes,(unsigned long long)q.out_bytes,
           (unsigned long long)q.moved,min_mentions,raw_retries,q.block,q.peak_live,q.peak_padding);
    free(q.owner);
    free(q.next);
    free(q.store);
}
