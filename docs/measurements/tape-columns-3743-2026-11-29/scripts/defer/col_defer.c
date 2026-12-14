// col_defer.c: "compile statements in a cheap order", emulated in the tape generator (included by c_tape_cc.c before
// tape_cc_function; the hooks are col_defer_early.h's and defer/patch.py's).
//
// The statement loop stays the one pass in source order. Where it meets an expression statement or an if head whose
// tokens say it can wait (its end is within 64 tokens and no token before it needs the statement's place: a brace,
// a record's or enum's keyword), it writes nothing: the defer step records the statement (its first token, the
// code's offset, the frame's depth, its function), a key (its first eight tokens' kinds, six bits each) and the
// binding of each of its names as it is now, and goes on to the next statement. At a function's end, where enough
// statements wait, the flush sorts the keys (a radix sort of 64-bit items), compiles the statements in that order
// with the generator's own expression compiler, each name read from the snapshot, into a span of their own, and
// links: the code's growth before each hole, every jump of the first pass moved by the growth between its field
// and its target, the first pass's code and the fragments gathered into the final code, the relocations' and the
// fixups' offsets moved, the functions' places and frames set.
//
// What is emulated and what is real. The defer step, the sort and the second pass are the real work on the real
// tokens: the second pass's code is the generator's (col_main's --defer-dump writes each fragment's length, which
// analysis compares with the same statement's code in the unchanged compile). The link does the real amount of
// work over the real counts (every jump field, every relocation, every byte), but not to a valid object: the first
// pass still writes its own code where it always did and patches its jumps as if nothing were missing, a jump's
// two hole counts come from two lists read side by side rather than one record, and the gathered code goes to a
// span no one reads. So the emulation measures time, and its output is not a program.
#ifndef COL_DEFER_C
#define COL_DEFER_C

#define COL_DEFER_MAX (UINT32_C(1) << 16)
#ifndef COL_DEFER_CLOSES
#define COL_DEFER_CLOSES 6u   // the closing parentheses an if head's end is looked for among
#endif

static inline __attribute__((always_inline)) uint64_t col_defer_clock(void)
{
    return col_trace.page != NULL ? col_counter() : 0;
}

static void col_defer_setup(ColDefer* d, TapeCC* cc, TapeArena* arena)
{
    d->keys = (uint64_t*)tape_arena_span(arena, (uint64_t)(COL_DEFER_MAX + 64u) * 8u);
    d->keys_other = (uint64_t*)tape_arena_span(arena, (uint64_t)(COL_DEFER_MAX + 64u) * 8u);
    d->records = (ColDeferred*)tape_arena_span(arena, (uint64_t)COL_DEFER_MAX * sizeof(ColDeferred));
    d->placed = (ColPlaced*)tape_arena_span(arena, (uint64_t)COL_DEFER_MAX * sizeof(ColPlaced));
    d->cum = (uint32_t*)tape_arena_span(arena, (uint64_t)(COL_DEFER_MAX + 1u) * 4u);
    d->delta = (uint32_t*)tape_arena_span(arena, (uint64_t)(COL_DEFER_MAX + 1u) * 4u);
    d->snapshot = tape_arena_span(arena, (uint64_t)COL_DEFER_MAX * 64u * sizeof(TapeValue));
    d->shadow = (uint32_t*)tape_arena_span(arena, (UINT64_C(1) << 22) * 4u);
    d->jumps = (ColJump*)tape_arena_span(arena, (UINT64_C(1) << 20) * sizeof(ColJump));
    d->patches = (ColJump*)tape_arena_span(arena, (UINT64_C(1) << 20) * sizeof(ColJump));
    d->functions = (ColFunction*)tape_arena_span(arena, (uint64_t)COL_DEFER_MAX * sizeof(ColFunction));
    d->reloc_tags = (uint16_t*)tape_arena_span(arena, (uint64_t)BUSTER_TAPE_RELOCS_MAX * 2u);
    d->fixup_tags = (uint16_t*)tape_arena_span(arena, (uint64_t)BUSTER_TAPE_RELOCS_MAX * 2u);
    d->linked = (uint8_t*)tape_arena_span(arena, UINT64_C(1) << 26);
    d->scratch = (uint32_t*)tape_arena_span(arena, (uint64_t)BUSTER_TAPE_RELOCS_MAX * 4u);
    // The fragments' span: far up .text's own reservation, so that a code offset reaches it.
    d->fragments = cc->text + BUSTER_TAPE_TEXT_MAX / 2u;
    d->relocs_first = cc->compiled->reloc_counts[TAPE_SECTION_TEXT];
    d->fixups_first = cc->compiled->fixup_count;
    d->text_first = (uint32_t)(cc->cp - cc->text);
    d->count = 0;
    d->tag = 0;
    d->snapshot_used = 0;
    d->jump_count = 0;
    d->patch_count = 0;
    d->function_count = 0;
    d->function_holes = 0;
    d->linked_used = 0;
    d->shadow_bias = cc->pos;
    d->statements = 0;
    d->if_heads = 0;
    d->tokens = 0;
    d->names = 0;
    d->refused = 0;
    d->refused_ifs = 0;
    d->flushes = 0;
    d->fragment_bytes = 0;
    d->jumps_linked = 0;
    d->relocs_linked = 0;
    d->cycles_sort = 0;
    d->cycles_second = 0;
    d->cycles_link = 0;
    // A token kind's class: six bits for the key; bit 7 where the token keeps a statement in its place.
    for (uint32_t k = 0; k < 128u; k += 1)
    {
        uint32_t c = k;
        if (k >= TAPE_KW_VOID && k <= TAPE_KW_FLOAT128) { c = 52; }
        else if (k >= TAPE_KW_STRUCT && k <= TAPE_KW_ENUM) { c = 53 | 0x80u; }
        else if (k >= TAPE_KW_TYPEOF && k <= TAPE_KW_ATOMIC) { c = 54; }
        else if (k >= TAPE_KW_TYPEDEF && k <= TAPE_KW_STATIC_ASSERT) { c = 55 | 0x80u; }
        else if (k == TAPE_KW_IF) { c = 56 | 0x80u; }
        else if (k > TAPE_KW_IF && k < TAPE_KW_SIZEOF) { c = 57 | 0x80u; }
        else if (k >= TAPE_KW_SIZEOF) { c = k - TAPE_KW_SIZEOF + 58u < 63u ? k - TAPE_KW_SIZEOF + 58u : 63u; }
        if (k == TAPE_END || k == TAPE_EOF || k == TAPE_LBRACE || k == TAPE_RBRACE || k >= TAPE_KIND_COUNT) { c |= 0x80u; }
        d->classes[k] = (uint8_t)c;
    }
}

// The step's common part: the record, the key and the names' bindings of the `length` tokens at `pos`.
static inline __attribute__((always_inline)) uint32_t col_defer_record(TapeCC* cc, ColDefer* d, uint32_t pos, uint32_t length, __m512i kinds, __m512i classes)
{
    const uint32_t index = d->count;
    uint64_t first = (uint64_t)_mm_cvtsi128_si64(_mm512_castsi512_si128(classes)) & UINT64_C(0x3f3f3f3f3f3f3f3f);
    first = _bzhi_u64(first, (length < 8u ? length : 8u) * 8u);
    const uint32_t key_tokens = d->key_tokens;
    first = _bzhi_u64(first, key_tokens * 8u);
    const uint64_t key = _pext_u64(__builtin_bswap64(first), UINT64_C(0x3f3f3f3f3f3f3f3f));
    d->keys[index] = (key << 16) | index;
    ColDeferred* const r = d->records + index;
    r->pos = pos;
    r->hole = (uint32_t)(cc->cp - cc->text);
    r->locals = cc->locals;
    r->function = d->function_count;
    r->names = d->snapshot_used;
    // The names: each one's binding now, in the order they come; shadow says where by token.
    const uint64_t names = (uint64_t)_mm512_cmpeq_epi8_mask(kinds, _mm512_set1_epi8((char)TAPE_IDENT)) & _bzhi_u64(~UINT64_C(0), length);
    const __m512i iota = _mm512_setr_epi32(0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15);
    TapeValue* const snapshot = (TapeValue*)d->snapshot;
    const TapeValue* const bindings = cc->bindings;
    uint32_t used = d->snapshot_used;
    uint32_t* const shadow = d->shadow + (pos - d->shadow_bias);
    uint32_t block = 0;
    do
    {
        const __mmask16 mask = (__mmask16)(names >> block);
        const __m512i ids = _mm512_maskz_compress_epi32(mask, _mm512_loadu_si512(cc->data + pos + block));
        _mm512_storeu_si512(shadow + block, _mm512_maskz_expand_epi32(mask, _mm512_add_epi32(iota, _mm512_set1_epi32((int)used))));
        uint32_t list[16];
        _mm512_storeu_si512(list, ids);
        const uint32_t n = (uint32_t)__builtin_popcount(mask);
        for (uint32_t i = 0; i < 8u; i += 1)
        {
            _mm_storeu_si128((__m128i*)(snapshot + used + i), _mm_loadu_si128((const __m128i*)(bindings + list[i])));
        }
        if (__builtin_expect(n > 8u, 0))
        {
            for (uint32_t i = 8; i < 16u; i += 1)
            {
                _mm_storeu_si128((__m128i*)(snapshot + used + i), _mm_loadu_si128((const __m128i*)(bindings + list[i])));
            }
        }
        used += n;
        block += 16;
    } while (block < length);
#ifdef COL_DEFER_STATS
    d->names += used - d->snapshot_used;
    d->tokens += length;
#endif
    d->snapshot_used = used;
    d->count = index + 1u;
    d->tag = index + 1u;
    return index;
}

// An expression statement at the current token set aside: true where it was (the token is then past its `;`).
static inline __attribute__((always_inline)) bool col_defer_statement(TapeCC* cc)
{
    ColDefer* const d = &col_defer;
    bool deferred = false;
    if (d->mode != 0)
    {
        const uint32_t pos = cc->pos;
        const __m512i kinds = _mm512_loadu_si512(cc->kinds + pos);
        const __m512i classes = _mm512_permutex2var_epi8(_mm512_load_si512(d->classes), kinds, _mm512_load_si512(d->classes + 64));
        const uint64_t stop = (uint64_t)_mm512_movepi8_mask(classes);
        const uint64_t semi = (uint64_t)_mm512_cmpeq_epi8_mask(kinds, _mm512_set1_epi8((char)TAPE_SEMI));
        if (__builtin_expect(semi != 0 && (stop & (semi ^ (semi - 1u))) == 0 && d->count < COL_DEFER_MAX - 1u, 1))
        {
            const uint32_t length = (uint32_t)_tzcnt_u64(semi) + 1u;
            (void)col_defer_record(cc, d, pos, length, kinds, classes);
            d->statements += 1;
            cc->pos = pos + length;
            deferred = true;
        }
#ifdef COL_DEFER_STATS
        else
        {
            d->refused += 1;
        }
#endif
    }
    return deferred;
}

// An if head at the current token (`if`) set aside: its record's index and one, or 0 (the token is then past the
// head's `)`). The closing parenthesis is the first whose count equals the opening ones' before it; six are tried.
static inline __attribute__((always_inline)) uint32_t col_defer_if(TapeCC* cc)
{
    ColDefer* const d = &col_defer;
    uint32_t record = 0;
    if (d->mode != 0 && d->ifs != 0)
    {
        const uint32_t pos = cc->pos;
        const __m512i kinds = _mm512_loadu_si512(cc->kinds + pos);
        const __m512i classes = _mm512_permutex2var_epi8(_mm512_load_si512(d->classes), kinds, _mm512_load_si512(d->classes + 64));
        const uint64_t stop = (uint64_t)_mm512_movepi8_mask(classes) & ~UINT64_C(1);
        const uint64_t opens = (uint64_t)_mm512_cmpeq_epi8_mask(kinds, _mm512_set1_epi8((char)TAPE_LPAREN));
        uint64_t closes = (uint64_t)_mm512_cmpeq_epi8_mask(kinds, _mm512_set1_epi8((char)TAPE_RPAREN));
        uint32_t found = 64;
        for (uint32_t k = 1; k <= COL_DEFER_CLOSES; k += 1)
        {
            const uint32_t j = (uint32_t)_tzcnt_u64(closes);
            const uint64_t below = _bzhi_u64(~UINT64_C(0), j);
            const bool match = closes != 0 && (uint32_t)__builtin_popcountll(opens & below) == k;
            found = match && found == 64u ? j : found;
            closes &= closes - 1u;
        }
        if (__builtin_expect(found != 64u && (opens & 2u) != 0 && (stop & _bzhi_u64(~UINT64_C(0), found)) == 0 && d->count < COL_DEFER_MAX - 1u, 1))
        {
            const uint32_t length = found + 1u;
            record = col_defer_record(cc, d, pos, length, kinds, classes) + 1u;
            d->if_heads += 1;
            cc->pos = pos + length;
        }
#ifdef COL_DEFER_STATS
        else
        {
            d->refused_ifs += 1;
        }
#endif
    }
    return record;
}

// The keys sorted: a radix sort by bytes from the lowest of the key's 48 bits (an item's low 16 are its record's
// index and stay with it), a byte all the keys share skipped. Returns the span that holds the result.
static __attribute__((noinline)) uint64_t* col_defer_sort(uint64_t* keys, uint64_t* other, uint32_t n)
{
    uint32_t counts[6][256];
    memset(counts, 0, sizeof(counts));
    for (uint32_t i = 0; i < n; i += 1)
    {
        const uint64_t k = keys[i];
        counts[0][(k >> 16) & 255u] += 1;
        counts[1][(k >> 24) & 255u] += 1;
        counts[2][(k >> 32) & 255u] += 1;
        counts[3][(k >> 40) & 255u] += 1;
        counts[4][(k >> 48) & 255u] += 1;
        counts[5][(k >> 56) & 255u] += 1;
    }
    uint64_t* from = keys;
    uint64_t* to = other;
    for (uint32_t pass = 0; pass < 6u; pass += 1)
    {
        const uint32_t shift = 16u + pass * 8u;
        uint32_t* const c = counts[pass];
        if (c[(from[0] >> shift) & 255u] != n)
        {
            uint32_t sum = 0;
            for (uint32_t b = 0; b < 256u; b += 1)
            {
                const uint32_t count = c[b];
                c[b] = sum;
                sum += count;
            }
            for (uint32_t i = 0; i < n; i += 1)
            {
                const uint64_t k = from[i];
                const uint32_t b = (uint32_t)(k >> shift) & 255u;
                to[c[b]] = k;
                c[b] += 1;
            }
            uint64_t* const swap = from;
            from = to;
            to = swap;
        }
    }
    return from;
}

// The keys sorted by 12-bit digits, for the orders that take fewer passes than the bytes' six (order: 1, the first
// four tokens' kinds exactly and then a 12-bit hash of the whole key, three passes; 2, the first two tokens' kinds
// and the hash, two passes; 3, the whole key, four passes). The hash keeps statements with one key together and
// puts the groups that differ after the exact part in no order.
static __attribute__((noinline)) uint64_t* col_defer_sort_wide(uint64_t* keys, uint64_t* other, uint32_t n, uint32_t order)
{
    static uint16_t counts[4][4096];
    const uint32_t passes = order == 1u ? 3u : order == 2u ? 2u : 4u;
    memset(counts, 0, (size_t)passes * sizeof(counts[0]));
    for (uint32_t i = 0; i < n; i += 1)
    {
        uint64_t k = keys[i];
        if (order != 3u)
        {
            const uint64_t hash = ((k >> 16) * UINT64_C(0x9e3779b97f4a7c15)) >> 52;
            const uint64_t exact = order == 1u ? k >> 40 : k >> 52;
            k = (exact << 28) | (hash << 16) | (k & 0xffffu);
            keys[i] = k;
        }
        counts[0][(k >> 16) & 4095u] += 1;
        counts[1][(k >> 28) & 4095u] += 1;
        if (passes > 2u)
        {
            counts[2][(k >> 40) & 4095u] += 1;
            if (passes > 3u)
            {
                counts[3][(k >> 52) & 4095u] += 1;
            }
        }
    }
    uint64_t* from = keys;
    uint64_t* to = other;
    for (uint32_t pass = 0; pass < passes; pass += 1)
    {
        const uint32_t shift = 16u + pass * 12u;
        uint16_t* const c = counts[pass];
        if (c[(from[0] >> shift) & 4095u] != n)
        {
            uint32_t sum = 0;
            for (uint32_t b = 0; b < 4096u; b += 1)
            {
                const uint32_t count = c[b];
                c[b] = (uint16_t)sum;
                sum += count;
            }
            for (uint32_t i = 0; i < n; i += 1)
            {
                const uint64_t k = from[i];
                const uint32_t b = (uint32_t)(k >> shift) & 4095u;
                to[c[b]] = k;
                c[b] += 1;
            }
            uint64_t* const swap = from;
            from = to;
            to = swap;
        }
    }
    return from;
}

// `length` bytes copied forward, 64 at a time: the bytes past them are written later or are no one's.
static inline __attribute__((always_inline)) void col_defer_copy(uint8_t* to, const uint8_t* from, uint32_t length)
{
    _mm512_storeu_si512(to, _mm512_loadu_si512(from));
    if (__builtin_expect(length > 64u, 0))
    {
        for (uint32_t at = 64; at < length; at += 64)
        {
            _mm512_storeu_si512(to + at, _mm512_loadu_si512(from + at));
        }
    }
}

// The waiting statements compiled in their keys' order and linked into the code.
static __attribute__((noinline)) void col_defer_flush(TapeCC* cc)
{
    ColDefer* const d = &col_defer;
    TapeCompiled* const compiled = cc->compiled;
    const uint32_t n = d->count;
    if (n != 0 && d->second != 0)
    {
        const uint64_t t0 = col_defer_clock();
        uint64_t* const order = d->sorted == 0 ? d->keys : d->order == 0 ? col_defer_sort(d->keys, d->keys_other, n) : col_defer_sort_wide(d->keys, d->keys_other, n, d->order);
        const uint64_t t1 = col_defer_clock();

        // The second pass.
        const uint32_t pos = cc->pos;
        uint8_t* const cp = cc->cp;
        const int32_t locals = cc->locals;
        const uint32_t scope_depth = cc->scope_depth;
        const uint32_t jumps_first = d->jump_count < d->patch_count ? d->jump_count : d->patch_count;
        const uint32_t relocs_second = compiled->reloc_counts[TAPE_SECTION_TEXT];
        const uint32_t fixups_second = compiled->fixup_count;
        cc->view = (const TapeValue*)d->snapshot;
        cc->view_data = (const uint32_t*)((uintptr_t)d->shadow - (uintptr_t)d->shadow_bias * 4u);
        cc->scope_depth = 1;
        uint8_t* at = d->fragments;
        const uint32_t ahead = d->prefetch;
        memset(order + n, 0, 64u * 8u);
        for (uint32_t i = 0; i < n && cc->bail == NULL; i += 1)
        {
            const uint32_t index = (uint32_t)(order[i] & 0xffffu);
            ColDeferred* const r = d->records + index;
            if (ahead != 0)
            {
                // The record of the statement twice as far ahead; the tokens, the names and the function of the one
                // `ahead` ahead, whose record came in that way.
                _mm_prefetch((const char*)(d->records + (order[i + 2u * ahead] & 0xffffu)), _MM_HINT_T0);
                const ColDeferred* const next = d->records + (order[i + ahead] & 0xffffu);
                const uint32_t next_pos = next->pos;
                _mm_prefetch((const char*)(cc->kinds + next_pos), _MM_HINT_T0);
                _mm_prefetch((const char*)(cc->pairs + next_pos), _MM_HINT_T0);
                _mm_prefetch((const char*)(cc->data + next_pos), _MM_HINT_T0);
                _mm_prefetch((const char*)(cc->data + next_pos + 16u), _MM_HINT_T0);
                _mm_prefetch((const char*)(cc->view_data + next_pos), _MM_HINT_T0);
                _mm_prefetch((const char*)(cc->view_data + next_pos + 16u), _MM_HINT_T0);
                _mm_prefetch((const char*)((const TapeValue*)d->snapshot + next->names), _MM_HINT_T0);
                _mm_prefetch((const char*)((const TapeValue*)d->snapshot + next->names + 4u), _MM_HINT_T0);
                _mm_prefetch((const char*)(d->functions + next->function), _MM_HINT_T0);
            }
            ColFunction* const f = d->functions + r->function;
            cc->pos = r->pos;
            cc->locals = r->locals;
            cc->temps = r->locals;
            cc->frame_max = f->frame_max;
            cc->out_args_max = f->out_args_max;
            cc->va_save = f->va_save;
            cc->va_gp = f->va_gp;
            cc->va_fp = f->va_fp;
            cc->va_stack = f->va_stack;
            cc->function_type = f->function_type;
            cc->cp = at;
            d->tag = index;
#ifdef COL_DEFER_STATS
            // (A statement that starts with a temporary's register still taken: the statement before left it so.)
            if (cc->gp_free != BUSTER_TAPE_GP_TEMPS && d->dump != NULL)
            {
                fprintf(stderr, "registers %x free, not %x, at the statement at token %u after the one at token %u\n", cc->gp_free, (unsigned)BUSTER_TAPE_GP_TEMPS, r->pos, i != 0 ? d->records[order[i - 1u] & 0xffffu].pos : 0u);
            }
#endif
            if (cc->kinds[r->pos] == TAPE_KW_IF)
            {
                cc->pos += 1;
                const uint32_t chain = tape_cc_condition(cc);
                // (The head's false jumps go to its if's end, known since the first pass: one walk of the chain.)
                tape_cc_patch_chain(cc, chain, r->label != 0 ? r->label : tape_cc_here(cc));
            }
            else
            {
                tape_cc_expression_statement(cc);
                tape_cc_expect(cc, TAPE_SEMI, "expected ; after an expression");
            }
            f->frame_max = cc->frame_max;
            f->out_args_max = cc->out_args_max;
            d->placed[index] = (ColPlaced){ .fragment = (uint32_t)(at - d->fragments), .length = (uint32_t)(cc->cp - at) };
            if (__builtin_expect(d->dump != NULL, 0))
            {
                fprintf(d->dump, "%u %u\n", r->pos, (uint32_t)(cc->cp - at));
            }
            at = cc->cp;
        }
        d->fragment_bytes += (uint64_t)(at - d->fragments);
        const uint32_t relocs_end = compiled->reloc_counts[TAPE_SECTION_TEXT];
        const uint32_t fixups_end = compiled->fixup_count;
        cc->view = cc->bindings;
        cc->view_data = cc->data;
        cc->scope_depth = scope_depth;
        cc->pos = pos;
        cc->cp = cp;
        cc->locals = locals;
        cc->temps = locals;
        const uint64_t t2 = col_defer_clock();

        // The link. The growth before each hole; where each fragment's code goes.
        uint32_t growth = 0;
        const uint32_t fragments_at = (uint32_t)(d->fragments - cc->text);
        for (uint32_t i = 0; i < n; i += 1)
        {
            const ColDeferred* const r = d->records + i;
            d->cum[i] = growth;
            d->delta[i] = r->hole + growth - (fragments_at + d->placed[i].fragment);
            growth += d->placed[i].length;
        }
        d->cum[n] = growth;
        // Every jump of the first pass: its displacement grows by the code between its field and its target.
        for (uint32_t j = 0; j < jumps_first; j += 1)
        {
            int32_t rel;
            uint8_t* const field = cc->text + d->jumps[j].field;
            memcpy(&rel, field, 4);
            rel += (int32_t)(d->cum[d->patches[j].holes] - d->cum[d->jumps[j].holes]);
            memcpy(field, &rel, 4);
        }
        d->jumps_linked += jumps_first;
        // The code gathered: the first pass's stretch before each hole, then the hole's fragment.
        uint8_t* out = d->linked + d->linked_used;
        const uint8_t* const text = cc->text;
        uint32_t from = d->text_first;
        for (uint32_t i = 0; i < n; i += 1)
        {
            const ColDeferred* const r = d->records + i;
            const uint32_t stretch = r->hole - from;
            col_defer_copy(out, text + from, stretch);
            out += stretch;
            col_defer_copy(out, d->fragments + d->placed[i].fragment, d->placed[i].length);
            out += d->placed[i].length;
            from = r->hole;
        }
        const uint32_t end = (uint32_t)(cp - text);
        for (uint32_t done = from; done < end; done += 64)
        {
            _mm512_storeu_si512(out + (done - from), _mm512_loadu_si512(text + done));
        }
        out += end - from;
        d->linked_used = (uint32_t)(out - d->linked);
        // The relocations and the fixups: the first pass's move by the growth before them, a fragment's with it.
        // (The moved offsets go to a span of their own, and a fragment's entry gets its hole's offset: the object's
        // tables then stay ones tape_object_finish can walk, though not a program's.)
        TapeReloc* const relocs = compiled->relocs[TAPE_SECTION_TEXT];
        uint32_t* const moved = d->scratch;
        for (uint32_t k = d->relocs_first; k < relocs_second; k += 1)
        {
            moved[k] = relocs[k].offset + d->cum[d->reloc_tags[k]];
        }
        for (uint32_t k = relocs_second; k < relocs_end; k += 1)
        {
            moved[k] = relocs[k].offset + d->delta[d->reloc_tags[k]];
            relocs[k].offset = d->records[d->reloc_tags[k]].hole;
        }
        for (uint32_t k = d->fixups_first; k < fixups_second; k += 1)
        {
            moved[k] = compiled->fixups[k].offset + d->cum[d->fixup_tags[k]];
        }
        for (uint32_t k = fixups_second; k < fixups_end; k += 1)
        {
            moved[k] = compiled->fixups[k].offset + d->delta[d->fixup_tags[k]];
            compiled->fixups[k].offset = d->records[d->fixup_tags[k]].hole;
        }
        d->relocs_linked += (relocs_end - d->relocs_first) + (fixups_end - d->fixups_first);
        // The functions: their places, their sizes and their frames.
        uint64_t check = 0;
        for (uint32_t i = 0; i < d->function_count; i += 1)
        {
            const ColFunction* const f = d->functions + i;
            const uint32_t frame = ((uint32_t)f->frame_max + f->out_args_max + 15u) & ~15u;
            const uint32_t start = f->start + d->cum[f->holes_start];
            const uint32_t holes_end = i + 1u < d->function_count ? d->functions[i + 1u].holes_start : n;
            const uint32_t size = f->end - f->start + d->cum[holes_end] - d->cum[f->holes_start];
            memcpy(d->linked + (d->linked_used - (end - d->text_first) - growth) + (f->frame_patch - d->text_first) + d->cum[f->holes_start], &frame, 4);
            check += start + size;
        }
        // (What the object's tables would take; the emulation leaves the generator's own values in them.)
        __asm__ volatile("" : : "r"(check) : "memory");
        const uint64_t t3 = col_defer_clock();
        d->cycles_sort += t1 - t0;
        d->cycles_second += t2 - t1;
        d->cycles_link += t3 - t2;
        d->flushes += 1;
        // The second pass's relocations and fixups stay in the tables with the fragments' offsets; the object is
        // not a program either way.
    }
    d->count = 0;
    d->tag = 0;
    d->snapshot_used = 0;
    d->jump_count = 0;
    d->patch_count = 0;
    d->function_count = 0;
    d->function_holes = 0;
    d->relocs_first = compiled->reloc_counts[TAPE_SECTION_TEXT];
    d->fixups_first = compiled->fixup_count;
    d->text_first = (uint32_t)(cc->cp - cc->text);
    d->shadow_bias = cc->pos;
}

static inline void col_defer_function_end(TapeCC* cc, uint32_t sym, uint32_t start)
{
    ColDefer* const d = &col_defer;
    if (d->mode != 0)
    {
        d->functions[d->function_count] = (ColFunction){ .sym = sym, .start = start, .end = tape_cc_here(cc), .holes_start = d->function_holes, .frame_patch = cc->frame_patch, .frame_max = cc->frame_max,
                                                         .out_args_max = cc->out_args_max, .va_save = cc->va_save, .va_gp = cc->va_gp, .va_fp = cc->va_fp, .va_stack = cc->va_stack,
                                                         .return_slot = cc->return_slot, .function_type = cc->function_type };
        d->function_count += 1;
        d->function_holes = d->count;
        if (d->count >= d->batch || d->function_count >= COL_DEFER_MAX - 1u)
        {
            col_defer_flush(cc);
        }
    }
}

static inline void col_defer_unit_end(TapeCC* cc)
{
    if (col_defer.mode != 0)
    {
        col_defer_flush(cc);
    }
}
#endif
