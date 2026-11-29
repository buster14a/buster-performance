// classify.c: what classifying a token stream by vectors costs (buster#3743, measurement 1).
//   classify DIR [--repeat N] [--top K]
// DIR is a capture of col_main (kinds.bin, data.bin, bindings.bin). The passes, each timed with the thread's
// counters (user mode) over the whole stream, N times, medians:
//   ends     64 kinds a step: the masks of ( ) ; { }, the parenthesis depth of every token by a prefix sum inside the
//            vector with the carry kept by two population counts, the ; { } at depth zero, their positions by one
//            vpcompressb. A piece is the tokens up to and with such an end.
//   keys     a piece a step: its kinds (64 at most; a longer piece is "long") loaded under a mask of its length,
//            hashed by three AES rounds, looked up in a two-way table of the stream's shapes with the whole 64 bytes
//            compared: the piece's shape id.
//   words    a token a step: the word a semantic key needs from the token's binding (resolve's output, here the
//            capture's): a constant's value, a member's name, a name's binding kind, type handle and, for a local,
//            whether its displacement fits a byte.
//   keys1    a piece a step: the hash of its kinds and of its words (64 words at most), looked up in a table of the
//            stream's semantic keys.
//   group    the pieces counted by shape id and their indices written shape by shape (a counting sort).
//   sort     the pieces in the order of their first eight kinds (a sort by bytes of a 64-bit key), for compiling
//            like after like without a table of shapes.
// Every pass's output is checked against a scalar reference before the timing.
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

// The tape's kinds this harness names (c_tape_base.c's order).
enum { K_END = 0, K_EOF = 1, K_IDENT = 2, K_INT = 3, K_NUMBER = 4, K_STRING = 5, K_LPAREN = 6, K_RPAREN = 7, K_LBRACKET = 8, K_RBRACKET = 9, K_LBRACE = 10, K_RBRACE = 11, K_SEMI = 12,
       K_DOT = 16, K_ARROW = 17 };
enum { V_IMM = 1, V_LOCAL = 2, V_ADDR_LOCAL = 9 };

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
// ends: the pieces' last tokens. `kinds` has 64 bytes of K_END after its `count`; `ends` room for 64 past its use.

static __attribute__((noinline)) uint32_t pass_ends(const uint8_t* kinds, uint32_t count, uint32_t* ends)
{
    const __m512i k_lparen = _mm512_set1_epi8(K_LPAREN);
    const __m512i k_rparen = _mm512_set1_epi8(K_RPAREN);
    const __m512i k_semi = _mm512_set1_epi8(K_SEMI);
    const __m512i k_lbrace = _mm512_set1_epi8(K_LBRACE);
    const __m512i k_rbrace = _mm512_set1_epi8(K_RBRACE);
    const __m512i zero = _mm512_setzero_si512();
    const __m512i iota = _mm512_set_epi8(63, 62, 61, 60, 59, 58, 57, 56, 55, 54, 53, 52, 51, 50, 49, 48, 47, 46, 45, 44, 43, 42, 41, 40, 39, 38, 37, 36, 35, 34, 33, 32,
                                         31, 30, 29, 28, 27, 26, 25, 24, 23, 22, 21, 20, 19, 18, 17, 16, 15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 0);
    // A quadword's low byte to its eight bytes (within each 128-bit lane: bytes 0 and 8).
    const __m512i spread = _mm512_set4_epi32(0x08080808, 0x08080808, 0x00000000, 0x00000000);
    uint32_t n = 0;
    int32_t depth = 0;
    for (uint32_t i = 0; i < count; i += 64)
    {
        const __m512i k = _mm512_loadu_si512(kinds + i);
        const __mmask64 lparen = _mm512_cmpeq_epi8_mask(k, k_lparen);
        const __mmask64 rparen = _mm512_cmpeq_epi8_mask(k, k_rparen);
        const __mmask64 candidates = _mm512_cmpeq_epi8_mask(k, k_semi) | _mm512_cmpeq_epi8_mask(k, k_lbrace) | _mm512_cmpeq_epi8_mask(k, k_rbrace);
        // +1 at a `(`, -1 at a `)`; summed from the block's start: inside each quadword by three shifted adds, then
        // the quadwords' totals summed across by three more and spread back over their bytes.
        __m512i d = _mm512_sub_epi8(_mm512_movm_epi8(rparen), _mm512_movm_epi8(lparen));
        d = _mm512_add_epi8(d, _mm512_slli_epi64(d, 8));
        d = _mm512_add_epi8(d, _mm512_slli_epi64(d, 16));
        d = _mm512_add_epi8(d, _mm512_slli_epi64(d, 32));
        __m512i before = _mm512_alignr_epi64(_mm512_srli_epi64(d, 56), zero, 7);
        before = _mm512_add_epi64(before, _mm512_alignr_epi64(before, zero, 7));
        before = _mm512_add_epi64(before, _mm512_alignr_epi64(before, zero, 6));
        before = _mm512_add_epi64(before, _mm512_alignr_epi64(before, zero, 4));
        d = _mm512_add_epi8(d, _mm512_shuffle_epi8(before, spread));
        d = _mm512_add_epi8(d, _mm512_set1_epi8((char)depth));
        const __mmask64 found = candidates & _mm512_cmpeq_epi8_mask(d, zero);
        const __m512i positions = _mm512_maskz_compress_epi8(found, iota);
        const uint32_t c = (uint32_t)_mm_popcnt_u64(found);
        const __m512i base = _mm512_set1_epi32((int)i);
        _mm512_storeu_si512(ends + n, _mm512_add_epi32(_mm512_cvtepu8_epi32(_mm512_castsi512_si128(positions)), base));
        if (__builtin_expect(c > 16u, 0))
        {
            _mm512_storeu_si512(ends + n + 16u, _mm512_add_epi32(_mm512_cvtepu8_epi32(_mm512_extracti32x4_epi32(positions, 1)), base));
            _mm512_storeu_si512(ends + n + 32u, _mm512_add_epi32(_mm512_cvtepu8_epi32(_mm512_extracti32x4_epi32(positions, 2)), base));
            _mm512_storeu_si512(ends + n + 48u, _mm512_add_epi32(_mm512_cvtepu8_epi32(_mm512_extracti32x4_epi32(positions, 3)), base));
        }
        n += c;
        depth += (int32_t)_mm_popcnt_u64(lparen) - (int32_t)_mm_popcnt_u64(rparen);
    }
    return n;
}

static uint32_t reference_ends(const uint8_t* kinds, uint32_t count, uint32_t* ends)
{
    uint32_t n = 0;
    int32_t depth = 0;
    for (uint32_t i = 0; i < count; i += 1)
    {
        const uint8_t k = kinds[i];
        depth += (k == K_LPAREN) - (k == K_RPAREN);
        if ((k == K_SEMI || k == K_LBRACE || k == K_RBRACE) && (int8_t)depth == 0) { ends[n++] = i; }
    }
    return n;
}

// ---------------------------------------------------------------------------------------------------------------------
// keys: a piece's shape. A shape of the table is its 64 kinds (zero past its length), its length and its id.

// A table of hashes: a bucket is one cache line of four hashes and their ids, compared at once.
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

static inline __attribute__((always_inline)) uint64_t hash_kinds(__m512i v, uint32_t length)
{
    const __m512i round1 = _mm512_set_epi64(0x243f6a8885a308d3, 0x13198a2e03707344, 0x4a4093822299f31d, 0x0082efa98ec4e6c8, 0x452821e638d01377, 0x3be5466cf34e90c6, 0x4c0ac29b7c97c50d, 0x53f84c7f4a7c15ee);
    const __m512i h = _mm512_aesenc_epi128(v, round1);
    __m128i x = _mm_xor_si128(_mm_xor_si128(_mm512_castsi512_si128(h), _mm512_extracti32x4_epi32(h, 1)), _mm_xor_si128(_mm512_extracti32x4_epi32(h, 2), _mm512_extracti32x4_epi32(h, 3)));
    x = _mm_aesenc_si128(x, _mm_set_epi64x(0x3f84d5b5b5470917, (long long)length));
    x = _mm_aesenc_si128(x, _mm_set_epi64x(0x1f83d9abfb41bd6b, 0x5be0cd19137e2179));
    return (uint64_t)_mm_cvtsi128_si64(x) | 1u;   // never 0, an empty slot's
}

// The id of the shape with these kinds: its hash's bucket, then the shape's own 64 kinds compared (shape 0's are zero,
// which no piece's are).
static inline __attribute__((always_inline)) uint32_t shape_find(const Bucket* table, uint32_t mask, const uint8_t* shape_kinds, __m512i v, uint64_t hash)
{
    const uint32_t id = bucket_find(table, mask, hash);
    const __mmask64 differs = _mm512_cmpneq_epi8_mask(v, _mm512_loadu_si512(shape_kinds + (uint64_t)id * 64u));
    return differs == 0 ? id : 0;
}

static __attribute__((noinline)) void pass_keys(const uint8_t* kinds, const uint32_t* ends, uint32_t pieces, const Bucket* table, uint32_t mask, const uint8_t* shape_kinds, uint32_t* ids)
{
    uint32_t start = 0;
    for (uint32_t j = 0; j < pieces; j += 1)
    {
        const uint32_t end = ends[j];
        const uint32_t length = end + 1u - start;
        const __mmask64 keep = _bzhi_u64(~UINT64_C(0), length);
        const __m512i v = _mm512_maskz_loadu_epi8(keep, kinds + start);
        const uint64_t hash = hash_kinds(v, length);
        const uint32_t id = shape_find(table, mask, shape_kinds, v, hash);
        ids[j] = length <= 64u ? id : 0;
        start = end + 1u;
    }
}

// ---------------------------------------------------------------------------------------------------------------------
// words: what a semantic key needs of each token beyond its kind.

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
            const uint32_t payload = binding->kind == V_IMM ? (uint32_t)binding->disp * 0x9e3779b1u : (uint32_t)(binding->disp >= -128) & (uint32_t)(binding->kind == V_LOCAL || binding->kind == V_ADDR_LOCAL);
            word = (binding->type * 0x85ebca6bu) ^ ((uint32_t)binding->kind << 27) ^ payload ^ (binding->kind == 0 ? data : 0);
        }
    }
    return word;
}

// Four tokens a step: a binding is 16 bytes, so four fill a vector; the fields are picked by dword and the cases by
// masks, without a branch.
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
        const __m128i k = _mm_cvtepu8_epi32(_mm_cvtsi32_si128((int)*(const uint32_t*)(const void*)(kinds + i)));
        const __m128i previous = _mm_cvtepu8_epi32(_mm_cvtsi32_si128((int)*(const uint32_t*)(const void*)(kinds + i - 1)));
        const __m128i d = _mm_loadu_si128((const __m128i*)(const void*)(data + i));
        const __mmask8 is_ident = _mm_cmpeq_epi32_mask(k, k_ident);
        const __mmask8 is_constant = _mm_cmpeq_epi32_mask(k, k_int) | _mm_cmpeq_epi32_mask(k, k_number);
        const __mmask8 is_member = is_ident & (_mm_cmpeq_epi32_mask(previous, k_dot) | _mm_cmpeq_epi32_mask(previous, k_arrow));
        const __mmask8 is_imm = _mm_cmpeq_epi32_mask(value_kind, _mm_set1_epi32(V_IMM));
        const __mmask8 is_local = _mm_cmpeq_epi32_mask(value_kind, _mm_set1_epi32(V_LOCAL)) | _mm_cmpeq_epi32_mask(value_kind, _mm_set1_epi32(V_ADDR_LOCAL));
        const __mmask8 is_none = _mm_cmpeq_epi32_mask(value_kind, _mm_setzero_si128());
        const __mmask8 near = _mm_cmpgt_epi32_mask(disp, _mm_set1_epi32(-129));
        __m128i payload = _mm_maskz_set1_epi32(is_local & near, 1);
        payload = _mm_mask_mullo_epi32(payload, is_imm, disp, _mm_set1_epi32((int)0x9e3779b1u));
        __m128i word = _mm_xor_si128(_mm_xor_si128(_mm_mullo_epi32(type, _mm_set1_epi32((int)0x85ebca6bu)), _mm_slli_epi32(value_kind, 27)), payload);
        word = _mm_mask_xor_epi32(word, is_none, word, d);
        word = _mm_maskz_mov_epi32(is_ident, word);
        word = _mm_mask_xor_epi32(word, is_member, d, _mm_set1_epi32((int)0x80000000u));
        word = _mm_mask_mov_epi32(word, is_constant, d);
        _mm_storeu_si128((__m128i*)(void*)(words + i), word);
    }
}

// ---------------------------------------------------------------------------------------------------------------------
// keys1: a piece's semantic key, the hash of its kinds and its words.

static inline __attribute__((always_inline)) uint64_t hash_words(const uint32_t* words, uint32_t length, uint64_t seed)
{
    const __m512i round1 = _mm512_set_epi64(0x6a09e667f3bcc908, 0x3b67ae8584caa73b, 0x3c6ef372fe94f82b, 0x254ff53a5f1d36f1, 0x510e527fade682d1, 0x1b05688c2b3e6c1f, 0x1f83d9abfb41bd6b, 0x5be0cd19137e2179);
    const uint64_t keep = _bzhi_u64(~UINT64_C(0), length);
    __m512i h = _mm512_aesenc_epi128(_mm512_maskz_loadu_epi32((__mmask16)keep, words), round1);
    h = _mm512_aesenc_epi128(_mm512_xor_si512(h, _mm512_maskz_loadu_epi32((__mmask16)(keep >> 16), words + 16)), round1);
    h = _mm512_aesenc_epi128(_mm512_xor_si512(h, _mm512_maskz_loadu_epi32((__mmask16)(keep >> 32), words + 32)), round1);
    h = _mm512_aesenc_epi128(_mm512_xor_si512(h, _mm512_maskz_loadu_epi32((__mmask16)(keep >> 48), words + 48)), round1);
    __m128i x = _mm_xor_si128(_mm_xor_si128(_mm512_castsi512_si128(h), _mm512_extracti32x4_epi32(h, 1)), _mm_xor_si128(_mm512_extracti32x4_epi32(h, 2), _mm512_extracti32x4_epi32(h, 3)));
    x = _mm_aesenc_si128(x, _mm_set_epi64x(0x3f84d5b5b5470917, (long long)seed));
    x = _mm_aesenc_si128(x, _mm_set_epi64x(0x1f83d9abfb41bd6b, 0x5be0cd19137e2179));
    return (uint64_t)_mm_cvtsi128_si64(x) | 1u;
}

static inline __attribute__((always_inline)) uint64_t key1_of(const uint8_t* kinds, const uint32_t* words, uint32_t start, uint32_t length)
{
    const __mmask64 keep = _bzhi_u64(~UINT64_C(0), length);
    const __m512i v = _mm512_maskz_loadu_epi8(keep, kinds + start);
    return hash_words(words + start, length, hash_kinds(v, length));
}

static __attribute__((noinline)) void pass_keys1(const uint8_t* kinds, const uint32_t* words, const uint32_t* ends, uint32_t pieces, const Bucket* table, uint32_t mask, uint32_t* ids)
{
    uint32_t start = 0;
    for (uint32_t j = 0; j < pieces; j += 1)
    {
        const uint32_t end = ends[j];
        const uint32_t length = end + 1u - start;
        const uint64_t hash = key1_of(kinds, words, start, length);
        const uint32_t id = bucket_find(table, mask, hash);
        ids[j] = length <= 64u ? id : 0;
        start = end + 1u;
    }
}

// ---------------------------------------------------------------------------------------------------------------------
// group: the pieces' indices, shape by shape.

static __attribute__((noinline)) void pass_group(const uint32_t* ids, uint32_t pieces, uint32_t shapes, uint32_t* starts, uint32_t* order)
{
    memset(starts, 0, ((uint64_t)shapes + 2u) * sizeof(uint32_t));
    for (uint32_t j = 0; j < pieces; j += 1)
    {
        starts[ids[j] + 1u] += 1;
    }
    uint32_t sum = 0;
    for (uint32_t s = 0; s <= shapes + 1u; s += 1)
    {
        const uint32_t c = starts[s];
        starts[s] = sum;
        sum += c;
    }
    for (uint32_t j = 0; j < pieces; j += 1)
    {
        const uint32_t at = starts[ids[j] + 1u];
        starts[ids[j] + 1u] = at + 1u;
        order[at] = j;
    }
}

// ---------------------------------------------------------------------------------------------------------------------
// sort: the pieces in the order of their first eight kinds (a piece shorter than eight: zeros after it), pieces with
// the same eight in source order. A key is the eight kinds as one big-endian word; the sort is by bytes from the
// last, a byte no two keys differ in passed over. Returns where the sorted items are (items or spare).

typedef struct Item Item;
struct Item
{
    uint64_t key;
    uint32_t index;
    uint32_t length;
};

static __attribute__((noinline)) Item* pass_sort(const uint8_t* kinds, const uint32_t* ends, uint32_t pieces, Item* items, Item* spare)
{
    static uint32_t counts[8][256];
    memset(counts, 0, sizeof(counts));
    uint32_t start = 0;
    for (uint32_t j = 0; j < pieces; j += 1)
    {
        const uint32_t end = ends[j];
        const uint32_t length = end + 1u - start;
        uint64_t raw;
        memcpy(&raw, kinds + start, 8);
        const uint64_t key = __builtin_bswap64(_bzhi_u64(raw, (length < 8u ? length : 8u) * 8u));
        items[j] = (Item){ .key = key, .index = j, .length = length };
        for (uint32_t d = 0; d < 8u; d += 1)
        {
            counts[d][(key >> (d * 8u)) & 255u] += 1;
        }
        start = end + 1u;
    }
    Item* from = items;
    Item* to = spare;
    for (uint32_t d = 0; d < 8u; d += 1)
    {
        uint32_t* const count = counts[d];
        if (count[(from[0].key >> (d * 8u)) & 255u] == pieces)
        {
            continue;
        }
        uint32_t sum = 0;
        for (uint32_t v = 0; v < 256u; v += 1)
        {
            const uint32_t c = count[v];
            count[v] = sum;
            sum += c;
        }
        for (uint32_t j = 0; j < pieces; j += 1)
        {
            const uint32_t v = (uint32_t)(from[j].key >> (d * 8u)) & 255u;
            to[count[v]] = from[j];
            count[v] += 1;
        }
        Item* const swap = from;
        from = to;
        to = swap;
    }
    return from;
}

// ---------------------------------------------------------------------------------------------------------------------

static int compare_u64(const void* a, const void* b)
{
    const uint64_t x = *(const uint64_t*)a;
    const uint64_t y = *(const uint64_t*)b;
    return x < y ? -1 : x > y;
}

typedef struct Count Count;
struct Count
{
    uint64_t hash;
    uint32_t count;
    uint32_t first;        // the first piece with it
    uint32_t tokens;
    uint32_t id;
};

static int compare_tokens(const void* a, const void* b)
{
    const Count* const x = (const Count*)a;
    const Count* const y = (const Count*)b;
    return x->tokens > y->tokens ? -1 : x->tokens < y->tokens;
}

// The distinct hashes of the pieces (open addressing), each with its count; `repeats_only` keeps those seen twice or
// more; ids from 1 by tokens, the `top` largest. Returns how many got an id.
static uint32_t census(const uint64_t* hashes, const uint32_t* ends, uint32_t pieces, uint32_t top, Count** out, uint32_t* out_count)
{
    uint32_t capacity = 1;
    while (capacity < pieces * 2u) { capacity <<= 1; }
    Count* const slots = (Count*)calloc(capacity, sizeof(Count));
    uint32_t distinct = 0;
    uint32_t start = 0;
    for (uint32_t j = 0; j < pieces; j += 1)
    {
        const uint32_t length = ends[j] + 1u - start;
        start = ends[j] + 1u;
        if (length > 64u) { continue; }
        uint32_t at = (uint32_t)(hashes[j] * 0x9e3779b97f4a7c15u >> 40) & (capacity - 1u);
        while (slots[at].count != 0 && slots[at].hash != hashes[j]) { at = (at + 1u) & (capacity - 1u); }
        if (slots[at].count == 0) { slots[at].hash = hashes[j]; slots[at].first = j; distinct += 1; }
        slots[at].count += 1;
        slots[at].tokens += length;
    }
    Count* const list = (Count*)calloc(distinct + 1u, sizeof(Count));
    uint32_t n = 0;
    for (uint32_t i = 0; i < capacity; i += 1) { if (slots[i].count != 0) { list[n++] = slots[i]; } }
    qsort(list, n, sizeof(Count), compare_tokens);
    uint32_t given = 0;
    for (uint32_t i = 0; i < n; i += 1)
    {
        if (given < top && list[i].count >= 2u) { given += 1; list[i].id = given; }
    }
    free(slots);
    *out = list;
    *out_count = n;
    return given;
}

int main(int argc, char** argv)
{
    const char* dir = NULL;
    uint32_t repeat = 31;
    uint32_t top = UINT32_MAX;
    for (int i = 1; i < argc; i += 1)
    {
        if (strcmp(argv[i], "--repeat") == 0) { repeat = (uint32_t)atoi(argv[++i]); }
        else if (strcmp(argv[i], "--top") == 0) { top = (uint32_t)atoi(argv[++i]); }
        else { dir = argv[i]; }
    }
    if (dir == NULL) { fprintf(stderr, "usage: classify DIR [--repeat N] [--top K]\n"); return 2; }
    if (repeat > 1024u) { repeat = 1024; }
    uint64_t size;
    // The kinds with a zero before them (a token's previous kind is read) and 64 after.
    uint8_t* const kinds_raw = (uint8_t*)slurp(dir, "kinds.bin", &size, 192);
    const uint32_t count = (uint32_t)size;
    uint8_t* const kinds_block = (uint8_t*)aligned_alloc(64, ((uint64_t)count + 256u) & ~UINT64_C(63));
    memset(kinds_block, 0, ((uint64_t)count + 256u) & ~UINT64_C(63));
    memcpy(kinds_block + 64, kinds_raw, count);
    const uint8_t* const kinds = kinds_block + 64;
    const uint32_t* const data = (const uint32_t*)slurp(dir, "data.bin", &size, 256);
    const Binding* const bindings = (const Binding*)slurp(dir, "bindings.bin", &size, 256);

    uint32_t* const ends = (uint32_t*)aligned_alloc(64, ((uint64_t)count + 128u) * 4u);
    uint32_t* const ends_ref = (uint32_t*)aligned_alloc(64, ((uint64_t)count + 128u) * 4u);
    uint32_t* const words = (uint32_t*)aligned_alloc(64, ((uint64_t)count + 128u) * 4u);
    memset(words, 0, ((uint64_t)count + 128u) * 4u);
    const uint32_t pieces_ref = reference_ends(kinds, count, ends_ref);
    const uint32_t pieces = pass_ends(kinds, count, ends);
    if (pieces != pieces_ref || memcmp(ends, ends_ref, (uint64_t)pieces * 4u) != 0) { fprintf(stderr, "ends: %u pieces by vectors, %u by the reference, or their places differ\n", pieces, pieces_ref); return 1; }

    // The tables, from the stream itself: every shape (and every semantic key) seen twice or more, the `top` largest.
    uint64_t* const hashes = (uint64_t*)malloc((uint64_t)pieces * 8u);
    uint64_t* const hashes1 = (uint64_t*)malloc((uint64_t)pieces * 8u);
    pass_words(kinds, data, bindings, count, words);
    for (uint32_t i = 0; i < count; i += 1)
    {
        const uint32_t reference = word_of(kinds[i], kinds[i - 1], data[i], bindings + i);
        if (reference != words[i]) { fprintf(stderr, "words: token %u is %08x by vectors, %08x by the reference\n", i, words[i], reference); return 1; }
    }
    uint32_t start = 0;
    uint32_t long_pieces = 0;
    uint32_t long_tokens = 0;
    for (uint32_t j = 0; j < pieces; j += 1)
    {
        const uint32_t length = ends[j] + 1u - start;
        const __m512i v = _mm512_maskz_loadu_epi8(_bzhi_u64(~UINT64_C(0), length), kinds + start);
        hashes[j] = hash_kinds(v, length);
        hashes1[j] = key1_of(kinds, words, start, length);
        if (length > 64u) { long_pieces += 1; long_tokens += length; }
        start = ends[j] + 1u;
    }
    Count* shapes_list;
    Count* keys_list;
    uint32_t shapes_distinct;
    uint32_t keys_distinct;
    const uint32_t shapes = census(hashes, ends, pieces, top, &shapes_list, &shapes_distinct);
    const uint32_t keys = census(hashes1, ends, pieces, top, &keys_list, &keys_distinct);
    // A bucket a shape on average; a shape whose bucket is full gets no id (counted).
    uint32_t shape_mask = 1;
    while (shape_mask < shapes) { shape_mask <<= 1; }
    shape_mask -= 1;
    Bucket* const shape_table = (Bucket*)aligned_alloc(64, ((uint64_t)shape_mask + 1u) * sizeof(Bucket));
    memset(shape_table, 0, ((uint64_t)shape_mask + 1u) * sizeof(Bucket));
    uint8_t* const shape_kinds = (uint8_t*)aligned_alloc(64, ((uint64_t)shapes + 2u) * 64u);
    memset(shape_kinds, 0, ((uint64_t)shapes + 2u) * 64u);
    uint32_t shapes_dropped = 0;
    for (uint32_t i = 0; i < shapes_distinct; i += 1)
    {
        if (shapes_list[i].id == 0) { continue; }
        const uint32_t j = shapes_list[i].first;
        const uint32_t s = j != 0 ? ends[j - 1u] + 1u : 0;
        const uint32_t length = ends[j] + 1u - s;
        Bucket* const bucket = shape_table + ((shapes_list[i].hash >> 24) & shape_mask);
        uint32_t slot = 0;
        while (slot < 4u && bucket->id[slot] != 0) { slot += 1; }
        if (slot == 4u) { shapes_dropped += 1; shapes_list[i].id = 0; }
        else { bucket->hash[slot] = shapes_list[i].hash; bucket->id[slot] = shapes_list[i].id; memcpy(shape_kinds + (uint64_t)shapes_list[i].id * 64u, kinds + s, length); }
    }
    uint32_t key_mask = 1;
    while (key_mask < keys) { key_mask <<= 1; }
    key_mask -= 1;
    Bucket* const key_table = (Bucket*)aligned_alloc(64, ((uint64_t)key_mask + 1u) * sizeof(Bucket));
    memset(key_table, 0, ((uint64_t)key_mask + 1u) * sizeof(Bucket));
    uint32_t keys_dropped = 0;
    for (uint32_t i = 0; i < keys_distinct; i += 1)
    {
        if (keys_list[i].id == 0) { continue; }
        Bucket* const bucket = key_table + ((keys_list[i].hash >> 24) & key_mask);
        uint32_t slot = 0;
        while (slot < 4u && bucket->id[slot] != 0) { slot += 1; }
        if (slot == 4u) { keys_dropped += 1; keys_list[i].id = 0; }
        else { bucket->hash[slot] = keys_list[i].hash; bucket->id[slot] = keys_list[i].id; }
    }
    uint32_t* const ids = (uint32_t*)aligned_alloc(64, ((uint64_t)pieces + 64u) * 4u);
    uint32_t* const ids1 = (uint32_t*)aligned_alloc(64, ((uint64_t)pieces + 64u) * 4u);
    uint32_t* const order = (uint32_t*)aligned_alloc(64, ((uint64_t)pieces + 64u) * 4u);
    uint32_t* const starts = (uint32_t*)aligned_alloc(64, ((uint64_t)(shapes > keys ? shapes : keys) + 64u) * 4u);
    pass_keys(kinds, ends, pieces, shape_table, shape_mask, shape_kinds, ids);
    pass_keys1(kinds, words, ends, pieces, key_table, key_mask, ids1);
    // The ids against the census's own.
    uint32_t hit_pieces = 0;
    uint64_t hit_tokens = 0;
    uint32_t hit1_pieces = 0;
    uint64_t hit1_tokens = 0;
    {
        uint32_t capacity = 1;
        while (capacity < shapes_distinct * 2u + 2u) { capacity <<= 1; }
        Count* const map = (Count*)calloc(capacity, sizeof(Count));
        for (uint32_t i = 0; i < shapes_distinct; i += 1)
        {
            uint32_t at = (uint32_t)(shapes_list[i].hash * 0x9e3779b97f4a7c15u >> 40) & (capacity - 1u);
            while (map[at].count != 0) { at = (at + 1u) & (capacity - 1u); }
            map[at] = shapes_list[i];
        }
        uint32_t s = 0;
        for (uint32_t j = 0; j < pieces; j += 1)
        {
            const uint32_t length = ends[j] + 1u - s;
            s = ends[j] + 1u;
            uint32_t expected = 0;
            if (length <= 64u)
            {
                uint32_t at = (uint32_t)(hashes[j] * 0x9e3779b97f4a7c15u >> 40) & (capacity - 1u);
                while (map[at].hash != hashes[j]) { at = (at + 1u) & (capacity - 1u); }
                expected = map[at].id;
            }
            if (ids[j] != expected) { fprintf(stderr, "keys: piece %u has shape %u by the pass, %u by the census\n", j, ids[j], expected); return 1; }
            if (ids[j] != 0) { hit_pieces += 1; hit_tokens += length; }
            if (ids1[j] != 0) { hit1_pieces += 1; hit1_tokens += length; }
        }
        free(map);
    }
    Item* const items = (Item*)aligned_alloc(64, ((uint64_t)pieces + 4u) * sizeof(Item));
    Item* const spare = (Item*)aligned_alloc(64, ((uint64_t)pieces + 4u) * sizeof(Item));
    {
        const Item* const sorted = pass_sort(kinds, ends, pieces, items, spare);
        for (uint32_t j = 1; j < pieces; j += 1)
        {
            if (sorted[j - 1u].key > sorted[j].key || (sorted[j - 1u].key == sorted[j].key && sorted[j - 1u].index > sorted[j].index)) { fprintf(stderr, "sort: out of order at %u\n", j); return 1; }
        }
    }
    pass_group(ids, pieces, shapes, starts, order);
    for (uint32_t j = 1; j < pieces; j += 1)
    {
        if (ids[order[j - 1u]] > ids[order[j]] || (ids[order[j - 1u]] == ids[order[j]] && order[j - 1u] > order[j])) { fprintf(stderr, "group: out of order at %u\n", j); return 1; }
    }
    printf("%u tokens, %u pieces (%u longer than 64 tokens, with %u tokens)\n", count, pieces, long_pieces, long_tokens);
    printf("shapes by kinds: %u distinct, %u seen twice or more, %u of them left out by a full bucket (%u buckets, %lu KB, and %lu KB of kinds): %u pieces and %llu tokens have one\n", shapes_distinct, shapes,
           shapes_dropped, shape_mask + 1u, (unsigned long)(((uint64_t)shape_mask + 1u) * sizeof(Bucket) / 1024u), (unsigned long)(((uint64_t)shapes + 1u) * 64u / 1024u), hit_pieces, (unsigned long long)hit_tokens);
    printf("semantic keys: %u distinct, %u seen twice or more, %u of them left out (%u buckets, %lu KB): %u pieces and %llu tokens have one\n", keys_distinct, keys, keys_dropped, key_mask + 1u,
           (unsigned long)(((uint64_t)key_mask + 1u) * sizeof(Bucket) / 1024u), hit1_pieces, (unsigned long long)hit1_tokens);

    counters_open();
    enum { PASSES = 7 };
    static const char* const pass_names[PASSES] = { "ends", "keys", "words", "keys1", "group", "sort", "all" };
    static uint64_t samples[PASSES][COUNTERS][1024];
    for (uint32_t r = 0; r < repeat; r += 1)
    {
        uint64_t c[PASSES + 1][COUNTERS];
        counters_read(c[0]);
        const uint32_t n = pass_ends(kinds, count, ends);
        counters_read(c[1]);
        pass_keys(kinds, ends, n, shape_table, shape_mask, shape_kinds, ids);
        counters_read(c[2]);
        pass_words(kinds, data, bindings, count, words);
        counters_read(c[3]);
        pass_keys1(kinds, words, ends, n, key_table, key_mask, ids1);
        counters_read(c[4]);
        pass_group(ids, n, shapes, starts, order);
        counters_read(c[5]);
        (void)pass_sort(kinds, ends, n, items, spare);
        counters_read(c[6]);
        for (uint32_t p = 0; p + 1u < PASSES; p += 1) { for (uint32_t k = 0; k < COUNTERS; k += 1) { samples[p][k][r] = c[p + 1u][k] - c[p][k]; } }
        for (uint32_t k = 0; k < COUNTERS; k += 1) { samples[PASSES - 1][k][r] = c[6][k] - c[0][k]; }
    }
    for (uint32_t p = 0; p < PASSES; p += 1)
    {
        printf("%-6s", pass_names[p]);
        for (uint32_t k = 0; k < COUNTERS; k += 1)
        {
            qsort(samples[p][k], repeat, sizeof(uint64_t), compare_u64);
            const uint64_t median = samples[p][k][repeat / 2u];
            printf("  %s %9llu (%.3f a token, %.2f a piece)", counter_names[k], (unsigned long long)median, (double)median / (double)count, (double)median / (double)pieces);
        }
        printf("\n");
    }
    return 0;
}
