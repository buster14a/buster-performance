// stamp.c: what stamping a statement from a template costs, in source order and grouped (buster#3743, measurement 2).
//   stamp CAPTURE TEMPLATES [--repeat N] [--min-code 1]
// CAPTURE is col_main's dump of the stream (kinds, data, bindings, symbols, the code as each statement left it);
// TEMPLATES is learn.py's output: templates.txt (a key's first instance's bytes and the fields that differ between
// instances) and bodies.txt (every statement body in source order with its template, 0 for none).
//
// The passes, each timed with the thread's counters (user mode), N times, medians:
//   words      a token's word for a semantic key from its binding (four tokens a step)
//   lookup     every body: the hash of its kinds and words, its bucket: the template's id (0: the general way)
//   source     lookup, and each body with a template stamped where the generator wrote it: the template's bytes
//              copied, its fields filled from the statement's bindings
//   group      the bodies' indices template by template (a counting sort of the ids lookup found)
//   grouped    template by template, each instance stamped into a buffer of fragments one after another
//   gather     the fragments copied to their places in source order, the fields that depend on the place filled
//   placed     template by template, each instance stamped straight to its place under a mask (no fragments)
//   bind       resolve's column: every identifier token's 16-byte binding copied beside the token, three ways
// The stamped code is compared with the generator's own, byte for byte, for every stamped body, both ways.
// The stamped bodies are also split by how many instances their template has, each class timed alone:
// `source` with only that class stamped (less `lookup` alone), and `grouped` over that class's templates.
#define _GNU_SOURCE
#include <immintrin.h>
#include <linux/perf_event.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/syscall.h>
#include <unistd.h>

enum { K_END = 0, K_EOF = 1, K_IDENT = 2, K_INT = 3, K_NUMBER = 4, K_STRING = 5, K_DOT = 16, K_ARROW = 17 };
enum { V_IMM = 1, V_LOCAL = 2, V_GLOBAL = 3, V_ADDR_LOCAL = 9, V_ADDR_GLOBAL = 10, V_GLOBAL_GOT = 14, V_BUILTIN = 15 };

typedef struct Binding Binding;
struct Binding
{
    uint32_t type;
    uint8_t kind;
    uint8_t reg;
    uint8_t index;
    uint8_t flags;
    int32_t disp;
    uint32_t sym;
};

typedef struct Sym Sym;
struct Sym
{
    uint64_t value;
    uint32_t size;
    uint32_t ident;
    uint32_t name;
    uint32_t type;
    uint32_t align;
    uint8_t section;
    uint8_t flags;
    uint16_t pad;
};

typedef struct Reloc Reloc;
struct Reloc
{
    uint32_t offset;
    uint32_t sym;
    int32_t addend;
    uint32_t type;
};

// A field of a template other than a local's one-byte displacement.
enum { F_DISP1, F_DISP4, F_FRAME1, F_FRAME4, F_BASE, F_CALL, F_RELOC_TOKEN, F_RELOC_SAME, F_RELOC_STRING, F_FIXUP_TOKEN, F_FIXUP_SAME };
typedef struct Field Field;
struct Field
{
    uint16_t pos;
    uint8_t kind;
    uint8_t tok;
    int32_t add;
    uint32_t sym;
    uint32_t rtype;
};

#define SLOTS 4u
typedef struct Template Template;
struct Template
{
    uint32_t code;         // its bytes' offset in the templates' code (64 readable bytes there, and 64 more a step)
    uint16_t length;
    uint8_t others;        // fields that are not a local's one-byte displacement, or such fields past the fourth
    uint8_t placed;        // of `others`, how many depend on the statement's place (base, call, a record's offset)
    uint32_t first_other;
    uint32_t count;        // instances
    // The first four one-byte displacements, filled without a test: an unused slot writes the byte after the code.
    uint16_t slot_pos[SLOTS];
    uint8_t slot_tok[SLOTS];
    int8_t slot_add[SLOTS];
};
_Static_assert(sizeof(Template) == 32u, "a template's head is half a cache line");

typedef struct Body Body;
struct Body
{
    uint32_t p0;
    uint32_t p1;
    uint32_t cp0;
    uint32_t cp1;
    int32_t locals;
    uint32_t tpl;          // learn.py's
    uint32_t context;
    uint32_t pad;
};

#define COUNTERS 4
static const char* const counter_names[COUNTERS] = { "cycles", "instructions", "misses", "branches" };
static int counter_fds[COUNTERS] = { -1, -1, -1, -1 };
static void counters_open(void)
{
    static const uint64_t configs[COUNTERS] = { PERF_COUNT_HW_CPU_CYCLES, PERF_COUNT_HW_INSTRUCTIONS, PERF_COUNT_HW_BRANCH_MISSES, PERF_COUNT_HW_BRANCH_INSTRUCTIONS };
    for (uint32_t i = 0; i < COUNTERS; i += 1)
    {
        struct perf_event_attr attr;
        memset(&attr, 0, sizeof(attr));
        attr.type = PERF_TYPE_HARDWARE;
        attr.size = sizeof(attr);
        attr.config = configs[i];
        attr.exclude_kernel = 1;
        attr.exclude_hv = 1;
        counter_fds[i] = (int)syscall(SYS_perf_event_open, &attr, 0, -1, -1, 0);
    }
}
static void counters_read(uint64_t* values)
{
    for (uint32_t i = 0; i < COUNTERS; i += 1)
    {
        values[i] = 0;
        if (counter_fds[i] >= 0 && read(counter_fds[i], &values[i], 8) != 8) { values[i] = 0; }
    }
}

static void* slurp(const char* dir, const char* name, uint64_t* size, uint64_t pad)
{
    char path[4096];
    snprintf(path, sizeof(path), "%s/%s", dir, name);
    FILE* const f = fopen(path, "rb");
    if (f == NULL) { fprintf(stderr, "can't read %s\n", path); exit(2); }
    fseek(f, 0, SEEK_END);
    const long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    uint8_t* const bytes = (uint8_t*)aligned_alloc(64, ((uint64_t)n + pad + 63u) & ~UINT64_C(63));
    memset(bytes + n, 0, pad);
    if (fread(bytes, 1, (size_t)n, f) != (size_t)n) { fprintf(stderr, "short read of %s\n", path); exit(2); }
    fclose(f);
    *size = (uint64_t)n;
    return bytes;
}

// ---------------------------------------------------------------------------------------------------------------------
// The semantic key (classify.c's, with the binding's flags byte in the word: how a function's name is called).

static inline uint32_t word_of(uint32_t kind, uint32_t previous, uint32_t data, const Binding* binding)
{
    uint32_t word = 0;
    if (kind == K_INT || kind == K_NUMBER)
    {
        word = data;
    }
    else if (kind == K_IDENT)
    {
        if (previous == K_DOT || previous == K_ARROW)
        {
            word = data ^ 0x80000000u;
        }
        else
        {
            const bool valued = binding->kind == V_IMM || binding->kind == V_BUILTIN;
            const uint32_t payload = valued ? (uint32_t)binding->disp * 0x9e3779b1u : (uint32_t)(binding->disp >= -128) & (uint32_t)(binding->kind == V_LOCAL || binding->kind == V_ADDR_LOCAL);
            word = (binding->type * 0x85ebca6bu) ^ ((uint32_t)binding->kind << 27) ^ ((uint32_t)binding->flags << 19) ^ payload ^ (binding->kind == 0 ? data : 0);
        }
    }
    return word;
}

static __attribute__((noinline)) void pass_words(const uint8_t* kinds, const uint32_t* data, const Binding* bindings, uint32_t count, uint32_t* words)
{
    const __m128i k_ident = _mm_set1_epi32(K_IDENT);
    const __m128i k_int = _mm_set1_epi32(K_INT);
    const __m128i k_number = _mm_set1_epi32(K_NUMBER);
    const __m128i k_dot = _mm_set1_epi32(K_DOT);
    const __m128i k_arrow = _mm_set1_epi32(K_ARROW);
    const __m512i pick_type = _mm512_set_epi32(0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 12, 8, 4, 0);
    const __m512i pick_kind = _mm512_set_epi32(0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 13, 9, 5, 1);
    const __m512i pick_disp = _mm512_set_epi32(0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 14, 10, 6, 2);
    for (uint32_t i = 0; i < count; i += 4)
    {
        const __m512i b = _mm512_loadu_si512(bindings + i);
        const __m128i type = _mm512_castsi512_si128(_mm512_permutexvar_epi32(pick_type, b));
        const __m128i kind_word = _mm512_castsi512_si128(_mm512_permutexvar_epi32(pick_kind, b));
        const __m128i disp = _mm512_castsi512_si128(_mm512_permutexvar_epi32(pick_disp, b));
        const __m128i value_kind = _mm_and_si128(kind_word, _mm_set1_epi32(0xff));
        const __m128i flags = _mm_slli_epi32(_mm_srli_epi32(kind_word, 24), 19);
        const __m128i k = _mm_cvtepu8_epi32(_mm_cvtsi32_si128((int)*(const uint32_t*)(const void*)(kinds + i)));
        const __m128i previous = _mm_cvtepu8_epi32(_mm_cvtsi32_si128((int)*(const uint32_t*)(const void*)(kinds + i - 1)));
        const __m128i d = _mm_loadu_si128((const __m128i*)(const void*)(data + i));
        const __mmask8 is_ident = _mm_cmpeq_epi32_mask(k, k_ident);
        const __mmask8 is_constant = _mm_cmpeq_epi32_mask(k, k_int) | _mm_cmpeq_epi32_mask(k, k_number);
        const __mmask8 is_member = is_ident & (_mm_cmpeq_epi32_mask(previous, k_dot) | _mm_cmpeq_epi32_mask(previous, k_arrow));
        const __mmask8 is_valued = _mm_cmpeq_epi32_mask(value_kind, _mm_set1_epi32(V_IMM)) | _mm_cmpeq_epi32_mask(value_kind, _mm_set1_epi32(V_BUILTIN));
        const __mmask8 is_local = _mm_cmpeq_epi32_mask(value_kind, _mm_set1_epi32(V_LOCAL)) | _mm_cmpeq_epi32_mask(value_kind, _mm_set1_epi32(V_ADDR_LOCAL));
        const __mmask8 is_none = _mm_cmpeq_epi32_mask(value_kind, _mm_setzero_si128());
        const __mmask8 near = _mm_cmpgt_epi32_mask(disp, _mm_set1_epi32(-129));
        __m128i payload = _mm_maskz_set1_epi32(is_local & near, 1);
        payload = _mm_mask_mullo_epi32(payload, is_valued, disp, _mm_set1_epi32((int)0x9e3779b1u));
        __m128i word = _mm_xor_si128(_mm_xor_si128(_mm_mullo_epi32(type, _mm_set1_epi32((int)0x85ebca6bu)), _mm_slli_epi32(value_kind, 27)), _mm_xor_si128(payload, flags));
        word = _mm_mask_xor_epi32(word, is_none, word, d);
        word = _mm_maskz_mov_epi32(is_ident, word);
        word = _mm_mask_xor_epi32(word, is_member, d, _mm_set1_epi32((int)0x80000000u));
        word = _mm_mask_mov_epi32(word, is_constant, d);
        _mm_storeu_si128((__m128i*)(void*)(words + i), word);
    }
}

typedef struct Bucket Bucket;
struct Bucket
{
    uint64_t hash[4];
    uint32_t id[4];        // 0: an empty slot
    uint32_t pad[4];
};
_Static_assert(sizeof(Bucket) == 64u, "a bucket is a cache line");

static inline __attribute__((always_inline)) uint32_t bucket_find(const Bucket* table, uint32_t mask, uint64_t hash)
{
    const Bucket* const bucket = table + ((hash >> 24) & mask);
    const __mmask8 hit = _mm256_cmpeq_epi64_mask(_mm256_loadu_si256((const __m256i*)(const void*)bucket->hash), _mm256_set1_epi64x((long long)hash));
    return (uint32_t)_mm_cvtsi128_si32(_mm_maskz_compress_epi32(hit, _mm_loadu_si128((const __m128i*)(const void*)bucket->id)));
}

// A statement's key: its kinds (64 at most), its words, its length and its context, by AES rounds.
static inline __attribute__((always_inline)) uint64_t key_of(const uint8_t* kinds, const uint32_t* words, uint32_t start, uint32_t length, uint32_t context)
{
    const __m512i round1 = _mm512_set_epi64(0x243f6a8885a308d3, 0x13198a2e03707344, 0x4a4093822299f31d, 0x0082efa98ec4e6c8, 0x452821e638d01377, 0x3be5466cf34e90c6, 0x4c0ac29b7c97c50d, 0x53f84c7f4a7c15ee);
    const __m512i round2 = _mm512_set_epi64(0x6a09e667f3bcc908, 0x3b67ae8584caa73b, 0x3c6ef372fe94f82b, 0x254ff53a5f1d36f1, 0x510e527fade682d1, 0x1b05688c2b3e6c1f, 0x1f83d9abfb41bd6b, 0x5be0cd19137e2179);
    const uint64_t keep = _bzhi_u64(~UINT64_C(0), length);
    __m512i h = _mm512_aesenc_epi128(_mm512_maskz_loadu_epi8(keep, kinds + start), round1);
    h = _mm512_aesenc_epi128(_mm512_xor_si512(h, _mm512_maskz_loadu_epi32((__mmask16)keep, words + start)), round2);
    if (__builtin_expect(length > 16u, 0))
    {
        h = _mm512_aesenc_epi128(_mm512_xor_si512(h, _mm512_maskz_loadu_epi32((__mmask16)(keep >> 16), words + start + 16)), round2);
        h = _mm512_aesenc_epi128(_mm512_xor_si512(h, _mm512_maskz_loadu_epi32((__mmask16)(keep >> 32), words + start + 32)), round2);
        h = _mm512_aesenc_epi128(_mm512_xor_si512(h, _mm512_maskz_loadu_epi32((__mmask16)(keep >> 48), words + start + 48)), round2);
    }
    __m128i x = _mm_xor_si128(_mm_xor_si128(_mm512_castsi512_si128(h), _mm512_extracti32x4_epi32(h, 1)), _mm_xor_si128(_mm512_extracti32x4_epi32(h, 2), _mm512_extracti32x4_epi32(h, 3)));
    // (The context goes where both rounds spread it: a round key's high half reaches the low 64 bits only in part.)
    x = _mm_aesenc_si128(x, _mm_set_epi64x(0x3f84d5b5b5470917, (long long)((uint64_t)length ^ ((uint64_t)context * UINT64_C(0x9e3779b97f4a7c15)))));
    x = _mm_aesenc_si128(x, _mm_set_epi64x(0x1f83d9abfb41bd6b, 0x5be0cd19137e2179));
    return (uint64_t)_mm_cvtsi128_si64(x) | 1u;
}

// ---------------------------------------------------------------------------------------------------------------------
// Stamping.

typedef struct Tables Tables;
struct Tables
{
    const Template* templates;
    const Field* fields;
    const uint8_t* codes;
    const Binding* bindings;
    const Sym* syms;
    const uint32_t* data;
};

// A template's other fields. `placed`: the statement's place is known (`cp`): every field; otherwise the fields that
// don't depend on it, or (`only_placed`) those that do.
static __attribute__((noinline)) Reloc* stamp_others(const Tables* t, const Template* tpl, const Body* body, uint8_t* dst, uint32_t cp, Reloc* records, bool do_free, bool do_placed)
{
    const Field* f = t->fields + tpl->first_other;
    const Binding* const bindings = t->bindings + body->p0;
    for (uint32_t i = 0; i < tpl->others; i += 1, f += 1)
    {
        switch (f->kind)
        {
            case F_DISP1:
                if (do_free) { dst[f->pos] = (uint8_t)(bindings[f->tok].disp + f->add); }
                break;
            case F_DISP4:
                if (do_free) { const int32_t v = bindings[f->tok].disp + f->add; memcpy(dst + f->pos, &v, 4); }
                break;
            case F_FRAME1:
                if (do_free) { dst[f->pos] = (uint8_t)(f->add - body->locals); }
                break;
            case F_FRAME4:
                if (do_free) { const int32_t v = f->add - body->locals; memcpy(dst + f->pos, &v, 4); }
                break;
            case F_BASE:
                if (do_placed) { const int32_t v = (int32_t)cp + f->add; memcpy(dst + f->pos, &v, 4); }
                break;
            case F_CALL:
                if (do_placed) { const int32_t v = (int32_t)t->syms[bindings[f->tok].sym].value + f->add - (int32_t)cp; memcpy(dst + f->pos, &v, 4); }
                break;
            case F_RELOC_TOKEN:
            case F_FIXUP_TOKEN:
                if (do_placed) { *records++ = (Reloc){ .offset = cp + f->pos, .sym = bindings[f->tok].sym, .addend = f->add, .type = f->rtype }; }
                break;
            case F_RELOC_SAME:
            case F_FIXUP_SAME:
                if (do_placed) { *records++ = (Reloc){ .offset = cp + f->pos, .sym = f->sym, .addend = f->add, .type = f->rtype }; }
                break;
            default:
                // A string's place in its section: the token's word stands for it here.
                if (do_placed) { *records++ = (Reloc){ .offset = cp + f->pos, .sym = f->sym, .addend = (int32_t)t->data[body->p0 + f->tok], .type = f->rtype }; }
                break;
        }
    }
    return records;
}

// One statement from its template at `dst`: the bytes, then the first four one-byte displacements without a test.
static inline __attribute__((always_inline)) void stamp_code(const Tables* t, const Template* tpl, const Body* body, uint8_t* dst)
{
    const uint8_t* const src = t->codes + tpl->code;
    _mm512_storeu_si512(dst, _mm512_loadu_si512(src));
    if (__builtin_expect(tpl->length > 64u, 0))
    {
        for (uint32_t o = 64; o < tpl->length; o += 64)
        {
            _mm512_storeu_si512(dst + o, _mm512_loadu_si512(src + o));
        }
    }
    const Binding* const bindings = t->bindings + body->p0;
    for (uint32_t s = 0; s < SLOTS; s += 1)
    {
        dst[tpl->slot_pos[s]] = (uint8_t)(bindings[tpl->slot_tok[s]].disp + tpl->slot_add[s]);
    }
}

// lookup: every body's template id by its key.
static __attribute__((noinline)) void pass_lookup(const uint8_t* kinds, const uint32_t* words, const Body* bodies, uint32_t count, const Bucket* table, uint32_t mask, uint32_t* ids)
{
    for (uint32_t j = 0; j < count; j += 1)
    {
        const Body* const body = bodies + j;
        const uint32_t length = body->p1 - body->p0;
        const uint32_t id = bucket_find(table, mask, key_of(kinds, words, body->p0, length, body->context));
        ids[j] = length <= 64u ? id : 0;
    }
}

// source: lookup and stamp, body by body. `stampable[id]` says whether a template is stamped in this run.
static __attribute__((noinline)) Reloc* pass_source(const Tables* t, const uint8_t* kinds, const uint32_t* words, const Body* bodies, uint32_t count, const Bucket* table, uint32_t mask,
                                                    const uint8_t* stampable, uint8_t* out, Reloc* records, uint32_t* ids)
{
    for (uint32_t j = 0; j < count; j += 1)
    {
        const Body* const body = bodies + j;
        const uint32_t length = body->p1 - body->p0;
        uint32_t id = bucket_find(table, mask, key_of(kinds, words, body->p0, length, body->context));
        id = length <= 64u ? id : 0;
        ids[j] = id;
        if (stampable[id] != 0)
        {
            const Template* const tpl = t->templates + id;
            uint8_t* const dst = out + body->cp0;
            stamp_code(t, tpl, body, dst);
            if (tpl->others != 0)
            {
                records = stamp_others(t, tpl, body, dst, body->cp0, records, true, true);
            }
        }
    }
    return records;
}

// group: the bodies' indices, template by template (starts[id] is where template id's begin).
static __attribute__((noinline)) void pass_group(const uint32_t* ids, uint32_t count, uint32_t templates, uint32_t* starts, uint32_t* order)
{
    memset(starts, 0, ((uint64_t)templates + 3u) * sizeof(uint32_t));
    for (uint32_t j = 0; j < count; j += 1)
    {
        starts[ids[j] + 1u] += 1;
    }
    uint32_t sum = 0;
    for (uint32_t s = 0; s <= templates + 2u; s += 1)
    {
        const uint32_t c = starts[s];
        starts[s] = sum;
        sum += c;
    }
    for (uint32_t j = 0; j < count; j += 1)
    {
        const uint32_t at = starts[ids[j] + 1u];
        starts[ids[j] + 1u] = at + 1u;
        order[at] = j;
    }
}

// grouped: template by template, every instance into the fragments, one after another; a body's fragment's place is
// written beside it. Returns the fragments' end.
static __attribute__((noinline)) uint32_t pass_grouped(const Tables* t, const Body* bodies, const uint32_t* starts, const uint32_t* order, uint32_t first, uint32_t last, const uint8_t* stampable,
                                                       uint8_t* fragments, uint32_t* places)
{
    uint32_t used = 0;
    for (uint32_t id = first; id <= last; id += 1)
    {
        if (stampable[id] == 0) { continue; }
        const Template* const tpl = t->templates + id;
        const uint32_t end = starts[id + 1u];
        const uint32_t length = tpl->length;
        const bool others = tpl->others != tpl->placed;
        for (uint32_t at = starts[id]; at < end; at += 1)
        {
            const uint32_t j = order[at];
            const Body* const body = bodies + j;
            uint8_t* const dst = fragments + used;
            stamp_code(t, tpl, body, dst);
            if (others)
            {
                (void)stamp_others(t, tpl, body, dst, 0, NULL, true, false);
            }
            places[j] = used;
            used += length;
        }
    }
    return used;
}

// placed: template by template, every instance straight to its place in .text (known once every statement's length
// is: a template's is its own), its bytes stored under a mask of their length so that nothing beside them is
// touched, every field filled. No fragments, no gather.
static __attribute__((noinline)) Reloc* pass_placed(const Tables* t, const Body* bodies, const uint32_t* starts, const uint32_t* order, uint32_t first, uint32_t last, const uint8_t* stampable,
                                                    uint8_t* out, Reloc* records)
{
    for (uint32_t id = first; id <= last; id += 1)
    {
        if (stampable[id] == 0) { continue; }
        const Template* const tpl = t->templates + id;
        const uint32_t end = starts[id + 1u];
        const uint32_t length = tpl->length;
        const __mmask64 keep = _bzhi_u64(~UINT64_C(0), length);
        const uint8_t* const src = t->codes + tpl->code;
        const __m512i code = _mm512_loadu_si512(src);
        for (uint32_t at = starts[id]; at < end; at += 1)
        {
            const Body* const body = bodies + order[at];
            uint8_t* const dst = out + body->cp0;
            _mm512_mask_storeu_epi8(dst, keep, code);
            if (__builtin_expect(length > 64u, 0))
            {
                memcpy(dst + 64, src + 64, length - 64u);
            }
            const Binding* const bindings = t->bindings + body->p0;
            for (uint32_t s = 0; s < SLOTS; s += 1)
            {
                // An unused slot's byte is the one after the code: written back as it was.
                const uint32_t pos = tpl->slot_pos[s];
                const uint8_t value = (uint8_t)(bindings[tpl->slot_tok[s]].disp + tpl->slot_add[s]);
                dst[pos] = pos < length ? value : dst[pos];
            }
            if (tpl->others != 0)
            {
                records = stamp_others(t, tpl, body, dst, body->cp0, records, true, true);
            }
        }
    }
    return records;
}

// bind: resolve's column. Every identifier token's binding copied from the table by identifier beside the token
// (16 bytes). Three ways: a test a token (what a loop over tokens that asks "is it a name" compiles to); the same
// with the test as a mask on the index; and sixteen tokens a step, the names' ids under a compare's mask and the
// bindings' two halves by gathers.
static __attribute__((noinline)) void pass_bind_test(const uint8_t* kinds, const uint32_t* data, const Binding* by_ident, uint32_t count, Binding* column)
{
    for (uint32_t i = 0; i < count; i += 1)
    {
        if (kinds[i] == K_IDENT)
        {
            _mm_storeu_si128((__m128i*)(void*)(column + i), _mm_loadu_si128((const __m128i*)(const void*)(by_ident + data[i])));
        }
    }
}

static __attribute__((noinline)) void pass_bind_mask(const uint8_t* kinds, const uint32_t* data, const Binding* by_ident, uint32_t count, Binding* column)
{
    for (uint32_t i = 0; i < count; i += 1)
    {
        const uint32_t id = data[i] & (0u - (uint32_t)(kinds[i] == K_IDENT));
        __asm__ volatile("" ::: "memory");   // (keeps the compiler from turning the mask back into a jump)
        _mm_storeu_si128((__m128i*)(void*)(column + i), _mm_loadu_si128((const __m128i*)(const void*)(by_ident + id)));
    }
}

static __attribute__((noinline)) void pass_bind_gather(const uint8_t* kinds, const uint32_t* data, const Binding* by_ident, uint32_t count, Binding* column)
{
    const __m128i k_ident = _mm_set1_epi8(K_IDENT);
    const __m512i low = _mm512_set_epi64(11, 3, 10, 2, 9, 1, 8, 0);
    const __m512i high = _mm512_set_epi64(15, 7, 14, 6, 13, 5, 12, 4);
    for (uint32_t i = 0; i < count; i += 16)
    {
        const __mmask16 is_ident = _mm_cmpeq_epi8_mask(_mm_loadu_si128((const __m128i*)(const void*)(kinds + i)), k_ident);
        const __m512i ids = _mm512_slli_epi32(_mm512_maskz_loadu_epi32(is_ident, data + i), 1);
        const __m256i ids0 = _mm512_castsi512_si256(ids);
        const __m256i ids1 = _mm512_extracti64x4_epi64(ids, 1);
        const __m512i a0 = _mm512_i32gather_epi64(ids0, (const void*)by_ident, 8);
        const __m512i b0 = _mm512_i32gather_epi64(ids0, (const void*)((const uint8_t*)by_ident + 8), 8);
        const __m512i a1 = _mm512_i32gather_epi64(ids1, (const void*)by_ident, 8);
        const __m512i b1 = _mm512_i32gather_epi64(ids1, (const void*)((const uint8_t*)by_ident + 8), 8);
        _mm512_storeu_si512(column + i, _mm512_permutex2var_epi64(a0, low, b0));
        _mm512_storeu_si512(column + i + 4u, _mm512_permutex2var_epi64(a0, high, b0));
        _mm512_storeu_si512(column + i + 8u, _mm512_permutex2var_epi64(a1, low, b1));
        _mm512_storeu_si512(column + i + 12u, _mm512_permutex2var_epi64(a1, high, b1));
    }
}

// gather: the fragments to their places in source order, and what depends on the place.
static __attribute__((noinline)) Reloc* pass_gather(const Tables* t, const Body* bodies, uint32_t count, const uint32_t* ids, const uint8_t* stampable, const uint8_t* fragments, const uint32_t* places,
                                                    uint8_t* out, Reloc* records)
{
    for (uint32_t j = 0; j < count; j += 1)
    {
        const uint32_t id = ids[j];
        if (stampable[id] != 0)
        {
            const Template* const tpl = t->templates + id;
            const Body* const body = bodies + j;
            const uint8_t* const src = fragments + places[j];
            uint8_t* const dst = out + body->cp0;
            _mm512_storeu_si512(dst, _mm512_loadu_si512(src));
            if (__builtin_expect(tpl->length > 64u, 0))
            {
                for (uint32_t o = 64; o < tpl->length; o += 64)
                {
                    _mm512_storeu_si512(dst + o, _mm512_loadu_si512(src + o));
                }
            }
            if (tpl->placed != 0)
            {
                records = stamp_others(t, tpl, body, dst, body->cp0, records, false, true);
            }
        }
    }
    return records;
}

// ---------------------------------------------------------------------------------------------------------------------

static int compare_u64(const void* a, const void* b)
{
    const uint64_t x = *(const uint64_t*)a;
    const uint64_t y = *(const uint64_t*)b;
    return x < y ? -1 : x > y;
}

static uint32_t check(const char* what, const Body* bodies, uint32_t count, const uint32_t* ids, const uint8_t* stampable, const Template* templates, const uint8_t* out, const uint8_t* snap)
{
    uint32_t wrong = 0;
    for (uint32_t j = 0; j < count; j += 1)
    {
        if (stampable[ids[j]] != 0)
        {
            const Body* const body = bodies + j;
            if (body->cp1 - body->cp0 != templates[ids[j]].length || memcmp(out + body->cp0, snap + body->cp0, body->cp1 - body->cp0) != 0)
            {
                if (wrong < 4u) { fprintf(stderr, "%s: body %u (tokens %u to %u, template %u) is not the generator's code\n", what, j, body->p0, body->p1, ids[j]); }
                wrong += 1;
            }
        }
    }
    return wrong;
}

#define CLASSES 6u
static const uint32_t class_low[CLASSES] = { 256, 64, 16, 4, 2, 0 };
static const char* const class_names[CLASSES] = { "256 or more", "64 to 255", "16 to 63", "4 to 15", "2 to 3", "all" };

int main(int argc, char** argv)
{
    const char* capture = NULL;
    const char* tdir = NULL;
    uint32_t repeat = 31;
    uint32_t min_code = 1;
    for (int i = 1; i < argc; i += 1)
    {
        if (strcmp(argv[i], "--repeat") == 0) { repeat = (uint32_t)atoi(argv[++i]); }
        else if (strcmp(argv[i], "--min-code") == 0) { min_code = (uint32_t)atoi(argv[++i]); }
        else if (capture == NULL) { capture = argv[i]; }
        else { tdir = argv[i]; }
    }
    if (capture == NULL || tdir == NULL) { fprintf(stderr, "usage: stamp CAPTURE TEMPLATES [--repeat N] [--min-code BYTES]\n"); return 2; }
    if (repeat > 1024u) { repeat = 1024; }
    uint64_t size;
    uint8_t* const kinds_raw = (uint8_t*)slurp(capture, "kinds.bin", &size, 192);
    const uint32_t count = (uint32_t)size;
    uint8_t* const kinds_block = (uint8_t*)aligned_alloc(64, ((uint64_t)count + 256u) & ~UINT64_C(63));
    memset(kinds_block, 0, ((uint64_t)count + 256u) & ~UINT64_C(63));
    memcpy(kinds_block + 64, kinds_raw, count);
    const uint8_t* const kinds = kinds_block + 64;
    const uint32_t* const data = (const uint32_t*)slurp(capture, "data.bin", &size, 256);
    Binding* const bindings = (Binding*)slurp(capture, "bindings.bin", &size, 256);
    const Sym* const syms = (const Sym*)slurp(capture, "syms.bin", &size, 256);
    const uint32_t sym_count = (uint32_t)(size / sizeof(Sym));
    const uint8_t* const snap = (const uint8_t*)slurp(capture, "snap.bin", &size, 256);
    const uint32_t text_size = (uint32_t)size;

    // The templates and the bodies.
    char path[4096];
    snprintf(path, sizeof(path), "%s/templates.txt", tdir);
    FILE* f = fopen(path, "r");
    if (f == NULL) { fprintf(stderr, "can't read %s\n", path); return 2; }
    uint32_t template_capacity = 1u << 16;
    Template* const templates = (Template*)aligned_alloc(64, (uint64_t)template_capacity * sizeof(Template));
    memset(templates, 0, (uint64_t)template_capacity * sizeof(Template));
    Field* const fields = (Field*)calloc(1u << 18, sizeof(Field));
    uint8_t* const codes = (uint8_t*)aligned_alloc(64, 1u << 22);
    memset(codes, 0, 1u << 22);
    uint32_t template_count = 0;
    uint32_t field_count = 0;
    uint32_t code_used = 0;
    uint32_t slots_used = 0;
    char line[8192];
    Template* tpl = NULL;
    while (fgets(line, sizeof(line), f) != NULL)
    {
        if (line[0] == 'T')
        {
            unsigned id, instances, tokens, length, nfields;
            char hex[4096];
            if (sscanf(line, "T %u %u %u %u %u %4095s", &id, &instances, &tokens, &length, &nfields, hex) != 6 || id >= template_capacity) { fprintf(stderr, "bad template line\n"); return 2; }
            tpl = templates + id;
            template_count = id;
            tpl->code = code_used;
            tpl->length = (uint16_t)length;
            tpl->count = instances;
            tpl->first_other = field_count;
            for (uint32_t i = 0; i < length; i += 1) { unsigned byte; sscanf(hex + i * 2u, "%2x", &byte); codes[code_used + i] = (uint8_t)byte; }
            code_used += (length + 127u) & ~63u;
            slots_used = 0;
            // An unused slot writes the byte after the code (inside the 64 a copy brings, past the statement's).
            for (uint32_t s = 0; s < SLOTS; s += 1) { tpl->slot_pos[s] = (uint16_t)length; tpl->slot_tok[s] = 0; tpl->slot_add[s] = 0; }
        }
        else if (line[0] == 'F')
        {
            char kind[32];
            int pos, width, tok, add;
            if (sscanf(line, "F %31s %d %d %d %d", kind, &pos, &width, &tok, &add) != 5 || tpl == NULL) { fprintf(stderr, "bad field line\n"); return 2; }
            if (strcmp(kind, "disp") == 0 && width == 1 && slots_used < SLOTS && add >= -128 && add <= 127 && tok < 256)
            {
                tpl->slot_pos[slots_used] = (uint16_t)pos; tpl->slot_tok[slots_used] = (uint8_t)tok; tpl->slot_add[slots_used] = (int8_t)add; slots_used += 1;
            }
            else
            {
                Field* const field = fields + field_count++;
                field->pos = (uint16_t)pos; field->tok = (uint8_t)tok; field->add = add;
                if (strcmp(kind, "disp") == 0) { field->kind = width == 4 ? F_DISP4 : F_DISP1; }
                else if (strcmp(kind, "frame") == 0) { field->kind = width == 4 ? F_FRAME4 : F_FRAME1; }
                else if (strcmp(kind, "base") == 0) { field->kind = F_BASE; tpl->placed += 1; }
                else if (strcmp(kind, "call") == 0) { field->kind = F_CALL; tpl->placed += 1; }
                else { fprintf(stderr, "unknown field %s\n", kind); return 2; }
                tpl->others += 1;
            }
        }
        else if (line[0] == 'R')
        {
            char what[32], src[32], addk[32];
            int pos, rtype, srcv, addv;
            if (sscanf(line, "R %31s %d %d %31s %d %31s %d", what, &pos, &rtype, src, &srcv, addk, &addv) != 7 || tpl == NULL) { fprintf(stderr, "bad record line\n"); return 2; }
            Field* const field = fields + field_count++;
            field->pos = (uint16_t)pos; field->rtype = (uint32_t)rtype; field->add = addv;
            const bool fixup = strcmp(what, "fixup") == 0;
            if (strcmp(addk, "string") == 0) { field->kind = F_RELOC_STRING; field->sym = (uint32_t)srcv; field->tok = 0; }
            else if (strcmp(src, "token") == 0) { field->kind = fixup ? F_FIXUP_TOKEN : F_RELOC_TOKEN; field->tok = (uint8_t)srcv; }
            else { field->kind = fixup ? F_FIXUP_SAME : F_RELOC_SAME; field->sym = (uint32_t)srcv; }
            tpl->others += 1;
            tpl->placed += 1;
        }
    }
    fclose(f);
    snprintf(path, sizeof(path), "%s/bodies.txt", tdir);
    f = fopen(path, "r");
    if (f == NULL) { fprintf(stderr, "can't read %s\n", path); return 2; }
    Body* const bodies = (Body*)aligned_alloc(64, (uint64_t)(1u << 17) * sizeof(Body));
    uint32_t body_count = 0;
    {
        unsigned p0, p1, c0, c1, tid, context;
        int locals;
        while (fscanf(f, "%u %u %u %u %d %u %u", &p0, &p1, &c0, &c1, &locals, &tid, &context) == 7 && body_count < (1u << 17))
        {
            bodies[body_count++] = (Body){ .p0 = p0, .p1 = p1, .cp0 = c0, .cp1 = c1, .locals = locals, .tpl = tid, .context = context };
        }
    }
    fclose(f);

    // How a global's name is used, in its binding's flags byte (a real binding would carry it): static, a function,
    // and code already written where the statement starts.
    for (uint32_t j = 0; j < body_count; j += 1)
    {
        for (uint32_t i = bodies[j].p0; i < bodies[j].p1; i += 1)
        {
            Binding* const b = bindings + i;
            if (kinds[i] == K_IDENT && (b->kind == V_GLOBAL || b->kind == V_ADDR_GLOBAL || b->kind == V_GLOBAL_GOT) && b->sym < sym_count)
            {
                const Sym* const s = syms + b->sym;
                b->flags = (uint8_t)((s->flags & 0x0cu) | (uint32_t)(s->section == 1u && (s->flags & 1u) != 0 && s->value < bodies[j].cp0));
            }
        }
    }
    uint32_t* const words = (uint32_t*)aligned_alloc(64, ((uint64_t)count + 128u) * 4u);
    memset(words, 0, ((uint64_t)count + 128u) * 4u);
    pass_words(kinds, data, bindings, count, words);
    for (uint32_t i = 0; i < count; i += 1)
    {
        const uint32_t reference = word_of(kinds[i], kinds[i - 1], data[i], bindings + i);
        if (reference != words[i]) { fprintf(stderr, "words: token %u is %08x by vectors, %08x by the reference\n", i, words[i], reference); return 1; }
    }

    // The table: a key's hash to its template. A hash that two templates share (the harness's word is coarser than
    // learn.py's key there) or that a body without a template has is left out, and its bodies take the general way.
    uint32_t mask = 1;
    while (mask < template_count * 2u) { mask <<= 1; }
    mask -= 1;
    Bucket* const table = (Bucket*)aligned_alloc(64, ((uint64_t)mask + 1u) * sizeof(Bucket));
    memset(table, 0, ((uint64_t)mask + 1u) * sizeof(Bucket));
    uint32_t conflicts = 0;
    uint32_t dropped = 0;
    uint64_t* const hashes = (uint64_t*)malloc((uint64_t)body_count * 8u);
    for (uint32_t j = 0; j < body_count; j += 1)
    {
        hashes[j] = key_of(kinds, words, bodies[j].p0, bodies[j].p1 - bodies[j].p0, bodies[j].context);
    }
    for (uint32_t pass = 0; pass < 2; pass += 1)
    {
        for (uint32_t j = 0; j < body_count; j += 1)
        {
            const uint32_t length = bodies[j].p1 - bodies[j].p0;
            const uint32_t want = length <= 64u ? bodies[j].tpl : 0;
            Bucket* const bucket = table + ((hashes[j] >> 24) & mask);
            uint32_t slot = 0;
            while (slot < 4u && bucket->hash[slot] != hashes[j] && bucket->hash[slot] != 0) { slot += 1; }
            if (pass == 0)
            {
                if (want == 0) { continue; }
                if (slot == 4u) { dropped += 1; }
                else if (bucket->hash[slot] == 0) { bucket->hash[slot] = hashes[j]; bucket->id[slot] = want; }
                else if (bucket->id[slot] != want && bucket->id[slot] != UINT32_MAX) { if (getenv("CONFLICTS") != NULL) { fprintf(stderr, "conflict: body %u (tokens %u to %u) template %u, the table has %u\n", j, bodies[j].p0, bodies[j].p1, want, bucket->id[slot]); } bucket->id[slot] = UINT32_MAX; conflicts += 1; }
            }
            else if (slot < 4u && bucket->hash[slot] == hashes[j] && bucket->id[slot] != want && bucket->id[slot] != UINT32_MAX)
            {
                if (getenv("CONFLICTS") != NULL) { fprintf(stderr, "conflict: body %u (tokens %u to %u) has no template, the table has %u\n", j, bodies[j].p0, bodies[j].p1, bucket->id[slot]); }
                bucket->id[slot] = UINT32_MAX;
                conflicts += 1;
            }
        }
    }
    for (uint32_t b = 0; b <= mask; b += 1) { for (uint32_t s = 0; s < 4u; s += 1) { if (table[b].id[s] == UINT32_MAX) { table[b].id[s] = 0; } } }

    const Tables tables = { .templates = templates, .fields = fields, .codes = codes, .bindings = bindings, .syms = syms, .data = data };
    uint32_t* const ids = (uint32_t*)aligned_alloc(64, ((uint64_t)body_count + 64u) * 4u);
    uint32_t* const order = (uint32_t*)aligned_alloc(64, ((uint64_t)body_count + 64u) * 4u);
    uint32_t* const places = (uint32_t*)aligned_alloc(64, ((uint64_t)body_count + 64u) * 4u);
    uint32_t* const starts = (uint32_t*)aligned_alloc(64, ((uint64_t)template_count + 64u) * 4u);
    uint8_t* const out = (uint8_t*)aligned_alloc(64, ((uint64_t)text_size + 4096u) & ~UINT64_C(63));
    uint8_t* const fragments = (uint8_t*)aligned_alloc(64, ((uint64_t)text_size + 4096u) & ~UINT64_C(63));
    Reloc* const records = (Reloc*)aligned_alloc(64, (uint64_t)(1u << 20) * sizeof(Reloc));
    memset(out, 0, ((uint64_t)text_size + 4096u) & ~UINT64_C(63));
    memset(fragments, 0, ((uint64_t)text_size + 4096u) & ~UINT64_C(63));
    memset(records, 0, (uint64_t)(1u << 20) * sizeof(Reloc));
    // stampable[class][id]: a template with code (min_code bytes or more) and its class's count of instances.
    uint8_t* stampable[CLASSES + 1u];
    for (uint32_t c = 0; c <= CLASSES; c += 1)
    {
        stampable[c] = (uint8_t*)calloc(template_count + 2u, 1);
    }
    for (uint32_t id = 1; id <= template_count; id += 1)
    {
        if (templates[id].length >= min_code)
        {
            stampable[CLASSES - 1u][id] = 1;
            for (uint32_t c = 0; c + 1u < CLASSES; c += 1)
            {
                if (templates[id].count >= class_low[c] && (c == 0 || templates[id].count < class_low[c - 1u])) { stampable[c][id] = 1; }
            }
        }
    }
    const uint8_t* const none = stampable[CLASSES];

    // Once, checked.
    pass_lookup(kinds, words, bodies, body_count, table, mask, ids);
    uint32_t found = 0;
    uint32_t lost = 0;
    uint64_t found_tokens = 0;
    uint32_t class_bodies[CLASSES] = { 0 };
    uint64_t class_tokens[CLASSES] = { 0 };
    uint64_t class_bytes[CLASSES] = { 0 };
    for (uint32_t j = 0; j < body_count; j += 1)
    {
        if (ids[j] != 0 && ids[j] != bodies[j].tpl) { fprintf(stderr, "lookup: body %u found template %u, learn.py has %u\n", j, ids[j], bodies[j].tpl); return 1; }
        if (ids[j] == 0 && bodies[j].tpl != 0) { lost += 1; }
        if (ids[j] != 0) { found += 1; found_tokens += bodies[j].p1 - bodies[j].p0; }
        for (uint32_t c = 0; c < CLASSES; c += 1)
        {
            if (stampable[c][ids[j]] != 0) { class_bodies[c] += 1; class_tokens[c] += bodies[j].p1 - bodies[j].p0; class_bytes[c] += bodies[j].cp1 - bodies[j].cp0; }
        }
    }
    const uint8_t* const all = stampable[CLASSES - 1u];
    Reloc* end = pass_source(&tables, kinds, words, bodies, body_count, table, mask, all, out, records, ids);
    uint32_t wrong = check("source", bodies, body_count, ids, all, templates, out, snap);
    const uint32_t source_records = (uint32_t)(end - records);
    memset(out, 0, text_size);
    pass_group(ids, body_count, template_count, starts, order);
    const uint32_t used = pass_grouped(&tables, bodies, starts, order, 1, template_count, all, fragments, places);
    end = pass_gather(&tables, bodies, body_count, ids, all, fragments, places, out, records);
    wrong += check("grouped", bodies, body_count, ids, all, templates, out, snap);
    memset(out, 0, text_size);
    (void)pass_placed(&tables, bodies, starts, order, 1, template_count, all, out, records);
    wrong += check("placed", bodies, body_count, ids, all, templates, out, snap);
    // resolve's table: an identifier's binding (the last the capture saw), and the column it fills.
    uint32_t ident_count = 1;
    for (uint32_t i = 0; i < count; i += 1) { if (kinds[i] == K_IDENT && data[i] >= ident_count) { ident_count = data[i] + 1u; } }
    Binding* const by_ident = (Binding*)aligned_alloc(64, ((uint64_t)ident_count * sizeof(Binding) + 127u) & ~UINT64_C(63));
    memset(by_ident, 0, ((uint64_t)ident_count * sizeof(Binding) + 127u) & ~UINT64_C(63));
    for (uint32_t i = 0; i < count; i += 1) { if (kinds[i] == K_IDENT) { by_ident[data[i]] = bindings[i]; } }
    Binding* const column = (Binding*)aligned_alloc(64, ((uint64_t)count * sizeof(Binding) + 1151u) & ~UINT64_C(63));
    memset(column, 0, ((uint64_t)count * sizeof(Binding) + 1151u) & ~UINT64_C(63));
    {
        Binding* const reference = (Binding*)aligned_alloc(64, ((uint64_t)count * sizeof(Binding) + 1151u) & ~UINT64_C(63));
        memset(reference, 0, ((uint64_t)count * sizeof(Binding) + 1151u) & ~UINT64_C(63));
        pass_bind_test(kinds, data, by_ident, count, reference);
        pass_bind_mask(kinds, data, by_ident, count, column);
        if (memcmp(reference, column, (uint64_t)count * sizeof(Binding)) != 0) { fprintf(stderr, "bind: the mask's column differs\n"); return 1; }
        memset(column, 0xff, (uint64_t)count * sizeof(Binding));
        pass_bind_gather(kinds, data, by_ident, count, column);
        if (memcmp(reference, column, (uint64_t)count * sizeof(Binding)) != 0) { fprintf(stderr, "bind: the gathers' column differs\n"); return 1; }
        free(reference);
    }
    printf("%u tokens, %u bodies, %u templates (%u hashes shared by two keys, %u without room: %u bodies lost to the general way)\n", count, body_count, template_count, conflicts, dropped, lost);
    printf("lookup finds a template for %u bodies (%llu tokens); with code: %u bodies, %llu tokens, %llu bytes of code, %u bytes of fragments, %u records (%u in source order)\n", found,
           (unsigned long long)found_tokens, class_bodies[CLASSES - 1u], (unsigned long long)class_tokens[CLASSES - 1u], (unsigned long long)class_bytes[CLASSES - 1u], used, (uint32_t)(end - records), source_records);
    if (wrong != 0) { fprintf(stderr, "%u stamped bodies differ from the generator's code\n", wrong); return 1; }
    printf("every stamped body is the generator's code, byte for byte, all three ways; %u identifiers\n", ident_count - 1u);

    counters_open();
    enum { ROWS = 8u + 4u * CLASSES };
    static uint64_t samples[ROWS][COUNTERS][1024];
    static char row_names[ROWS][64];
    static uint32_t row_bodies[ROWS];
    for (uint32_t r = 0; r < repeat; r += 1)
    {
        uint64_t a[COUNTERS];
        uint64_t b[COUNTERS];
        uint32_t row = 0;
#define TIMED(name, units, call) do { counters_read(a); call; counters_read(b); for (uint32_t k = 0; k < COUNTERS; k += 1) { samples[row][k][r] = b[k] - a[k]; } \
                                      snprintf(row_names[row], sizeof(row_names[row]), "%s", name); row_bodies[row] = units; row += 1; } while (0)
        TIMED("words (a token)", count, pass_words(kinds, data, bindings, count, words));
        TIMED("lookup (a body)", body_count, pass_lookup(kinds, words, bodies, body_count, table, mask, ids));
        TIMED("lookup again, nothing stamped", body_count, (void)pass_source(&tables, kinds, words, bodies, body_count, table, mask, none, out, records, ids));
        TIMED("group (a body)", body_count, pass_group(ids, body_count, template_count, starts, order));
        for (uint32_t c = 0; c < CLASSES; c += 1)
        {
            char name[64];
            snprintf(name, sizeof(name), "source, %s", class_names[c]);
            TIMED(name, class_bodies[c], (void)pass_source(&tables, kinds, words, bodies, body_count, table, mask, stampable[c], out, records, ids));
            snprintf(name, sizeof(name), "grouped, %s", class_names[c]);
            TIMED(name, class_bodies[c], (void)pass_grouped(&tables, bodies, starts, order, 1, template_count, stampable[c], fragments, places));
            snprintf(name, sizeof(name), "gather, %s", class_names[c]);
            TIMED(name, class_bodies[c], (void)pass_gather(&tables, bodies, body_count, ids, stampable[c], fragments, places, out, records));
            snprintf(name, sizeof(name), "placed, %s", class_names[c]);
            TIMED(name, class_bodies[c], (void)pass_placed(&tables, bodies, starts, order, 1, template_count, stampable[c], out, records));
        }
        TIMED("gather, nothing stamped", body_count, (void)pass_gather(&tables, bodies, body_count, ids, none, fragments, places, out, records));
        // (Last: each writes an 11 MB column, which leaves the passes after it nothing in the caches.)
        TIMED("bind, a test a token", count, pass_bind_test(kinds, data, by_ident, count, column));
        TIMED("bind, a mask a token", count, pass_bind_mask(kinds, data, by_ident, count, column));
        TIMED("bind, 16 tokens by gathers", count, pass_bind_gather(kinds, data, by_ident, count, column));
#undef TIMED
    }
    uint64_t medians[ROWS][COUNTERS];
    for (uint32_t row = 0; row < ROWS; row += 1)
    {
        for (uint32_t k = 0; k < COUNTERS; k += 1)
        {
            qsort(samples[row][k], repeat, sizeof(uint64_t), compare_u64);
            medians[row][k] = samples[row][k][repeat / 2u];
        }
    }
    for (uint32_t row = 0; row < ROWS; row += 1)
    {
        printf("%-30s %6u units:", row_names[row], row_bodies[row]);
        for (uint32_t k = 0; k < COUNTERS; k += 1)
        {
            printf("  %s %9llu (%.2f)", counter_names[k], (unsigned long long)medians[row][k], row_bodies[row] != 0 ? (double)medians[row][k] / (double)row_bodies[row] : 0.0);
        }
        printf("\n");
    }
    // A class's stamping alone: source less the lookup with nothing stamped; gather less the gather with nothing.
    printf("a stamped body, by its template's instances: bodies, tokens, code bytes; then cycles and mispredictions a body: stamped in source order (over the lookup), stamped grouped, gathered, stamped grouped straight to its place\n");
    for (uint32_t c = 0; c < CLASSES; c += 1)
    {
        const double n = class_bodies[c] != 0 ? (double)class_bodies[c] : 1.0;
        const uint32_t source = 4u + 4u * c;
        printf("  %-12s %6u %7llu %7llu   source %6.1f cyc %5.2f miss   grouped %6.1f cyc %5.2f miss   gather %6.1f cyc %5.2f miss   placed %6.1f cyc %5.2f miss\n", class_names[c], class_bodies[c],
               (unsigned long long)class_tokens[c], (unsigned long long)class_bytes[c], ((double)medians[source][0] - (double)medians[2][0]) / n, ((double)medians[source][2] - (double)medians[2][2]) / n,
               (double)medians[source + 1u][0] / n, (double)medians[source + 1u][2] / n, ((double)medians[source + 2u][0] - (double)medians[ROWS - 4u][0]) / n,
               ((double)medians[source + 2u][2] - (double)medians[ROWS - 4u][2]) / n, (double)medians[source + 3u][0] / n, (double)medians[source + 3u][2] / n);
    }
    return 0;
}
