// Development tool: one front (a tree's c_direct_lex.c) behind one function, so that two trees' fronts link into one
// fuzz driver. Compiled once a tree with -DFRONT_NAME=front_base or front_head.
#define _GNU_SOURCE
#include "buster/compiler/c_direct.h"
#include "buster/compiler/c_direct_lex.c"

static uint64_t canon_hash(const void* bytes, uint64_t length, uint64_t seed)
{
    const uint8_t* p = (const uint8_t*)bytes;
    uint64_t h = UINT64_C(0xcbf29ce484222325) ^ seed;
    for (uint64_t i = 0; i < length; i += 1) { h = (h ^ p[i]) * UINT64_C(0x100000001b3); }
    return h;
}

static uint32_t answer(void* context, uint32_t query, const uint8_t* name, uint32_t length)
{
    (void)context; (void)query; (void)name;
    return length & 1u;
}

// The token stream of `text` (not the main file: a buffer), each token's kind and a value that compares across fronts
// (a name by its text, a string by its bytes, a pooled number by its value). Returns the count, UINT32_MAX where the
// front's setup failed; *bail is the reason the front left, or NULL. flags: 1 small table, 2 C23, 4 strict ISO,
// 8 raw strings refused. `include_dir`: a directory for #include, or NULL. `line_out`: the file's line where it ended.
uint32_t FRONT_NAME(const char* text, uint64_t length, uint32_t step, uint32_t flags, const char* include_dir, uint8_t* kinds, uint64_t* canon, uint32_t capacity,
                    const char** bail)
{
    static FastArena arena;
    static FastArena scratch;
    static bool made;
    uint32_t count = UINT32_MAX;
    *bail = NULL;
    if (!made)
    {
        made = fast_arena_init(&arena, UINT64_C(32) * 1024u * 1024u, true) && fast_arena_init(&scratch, UINT64_C(6) * 1024u * 1024u, true);
    }
    if (made)
    {
        // The arenas again from their start, their pages zero as a new arena's are.
        if (arena.used != 0) { madvise(arena.base, arena.committed, MADV_DONTNEED); }
        if (scratch.used != 0) { madvise(scratch.base, scratch.committed, MADV_DONTNEED); }
        arena.used = 0;
        scratch.used = 0;
        FastPP* pp = (FastPP*)fast_arena_alloc(&scratch, sizeof(FastPP), 64);
        if (pp != NULL && fast_pp_init(pp, &arena, &scratch, (flags & 1u) != 0))
        {
            fast_pp_set_language(pp, (flags & 2u) != 0, (flags & 4u) != 0, (flags & 4u) != 0, false, (flags & 8u) != 0 ? 1u : 0u);
            pp->feature_query = answer;
            pp->base_file = "<fuzz>";
            if (include_dir != NULL) { fast_pp_add_dir(pp, include_dir, false); }
#ifdef BUSTER_FSCAN_STEP_BLOCKS
            if (step != 0) { pp->scan_step = step; }
#else
            (void)step;
#endif
            const bool ok = fast_pp_run_buffer(pp, "<fuzz>", text, length);
            count = pp->out_count < capacity ? pp->out_count : capacity;
            for (uint32_t i = 0; i < count; i += 1)
            {
                const uint8_t kind = pp->out_kind[i];
                const uint32_t data = pp->out_data[i];
                uint64_t value = data;
                if (kind == FTOK_IDENT)
                {
                    const FastIdentEntry* e = &pp->idents.entries[data];
                    value = canon_hash(pp->idents.strings + e->str_offset, e->length, e->length);
                }
                else if (kind == FTOK_STR_LIT)
                {
                    const FastLitSlice sl = pp->lit_slices[data];
                    value = canon_hash(pp->lit_bytes + sl.offset, sl.length, ((uint64_t)sl.length << 2) | ((uint64_t)sl.escaped << 1) | ((pp->lit_coded[data >> 6] >> (data & 63u)) & 1u));
                }
                else if (kind == FTOK_INT_I64 || kind == FTOK_INT_U64 || kind == FTOK_FLOAT_LIT || kind == FTOK_FLOAT80)
                {
                    value = pp->num_pool[data];
                }
                else if ((flags & 16u) != 0 && (kind == FTOK_KW_FOR || kind == FTOK_KW_WHILE || kind == FTOK_LPAREN))
                {
                    // A text whose last tokens are fast_lex_one's: a loop keyword's place and a '(''s mark depend on
                    // whether a macro's call before them went by the window's ready-made paths or the engine's.
                    value = 0;
                }
                else if ((kind == FTOK_KW_FOR || kind == FTOK_KW_WHILE) && (data & BUSTER_FTOK_PLACED) != 0 && (data & BUSTER_FTOK_PLACED_MAIN) == 0)
                {
                    // Its address's bits: a file is mapped anew by each front, a page's offset stays.
                    value = (data & ~BUSTER_FTOK_PLACED_ADDRESS) | (data & 0xfffu);
                }
                else if (kind >= 64u)
                {
                    // A keyword's data is its name's id from the text and nothing from a macro's ready-made tokens.
                    value = 0;
                }
                kinds[i] = kind;
                canon[i] = value;
            }
            fast_pp_release_files(pp);
            if (pp->bailout || !ok)
            {
                *bail = pp->bailout_reason != NULL ? pp->bailout_reason : "(failed)";
                extern uint32_t front_bail_line;
                front_bail_line = pp->files[0].line;
            }
        }
    }
    return count;
}
