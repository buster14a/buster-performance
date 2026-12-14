// Prototype (#4273 item 2): what merging .debug_str costs. For each object given, its .debug_str is tokenized (a bit
// a byte for the strings' starts, a rank a word), hashed, deduplicated in a shared table whose slot keeps the first
// occurrence (object, offset), and given output offsets in first-occurrence order; T threads share the objects.
// usage: strmerge THREADS ROUNDS OBJECT...
#define _GNU_SOURCE
#include <elf.h>
#include <fcntl.h>
#include <immintrin.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

typedef struct { const uint8_t* bytes; uint64_t size; uint64_t* bits; uint32_t* ranks; uint64_t* hashes; uint32_t* offsets; uint32_t strings; uint64_t kept_bytes; uint64_t base; uint32_t* candidates; uint32_t candidate_count; } Object;
static Object* objects; static uint32_t object_count;
static int threads, mode_prefetch = 1;
static pthread_barrier_t barrier;
static _Atomic uint64_t* table; static uint64_t table_mask; static uint32_t* slot_out; static uint8_t* merged;
static uint8_t hll[64][4096];
static double now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec * 1e3 + t.tv_nsec * 1e-6; }
static double marks[16]; 

static inline uint64_t hash_string(const uint8_t* p, uint64_t length)
{
    const __m512i secret = _mm512_set_epi64(0x9e3779b97f4a7c15ll, 0x3c6ef372fe94f82bll, 0x1f83d9abfb41bd6bll, 0x5be0cd19137e2179ll, 0x243f6a8885a308d3ll, 0x13198a2e03707344ll, 0x452821e638d01377ll, 0x082efa98ec4e6c89ll);
    __m128i state = _mm_cvtsi64_si128((long long)length);
    for (uint64_t at = 0; at < length || at == 0; at += 64)
    {
        const uint64_t left = length - at;
        const __m512i chunk = _mm512_maskz_loadu_epi8(_bzhi_u64(~0ull, (uint32_t)(left < 64 ? left : 64)), p + at);
        const __m512i lanes = _mm512_aesenc_epi128(_mm512_aesenc_epi128(_mm512_xor_si512(chunk, secret), _mm512_setzero_si512()), secret);
        const __m256i half = _mm256_xor_si256(_mm512_castsi512_si256(lanes), _mm512_extracti64x4_epi64(lanes, 1));
        const __m128i folded = _mm_xor_si128(_mm256_castsi256_si128(half), _mm256_extracti128_si256(half, 1));
        state = _mm_aesenc_si128(_mm_xor_si128(state, folded), _mm512_castsi512_si128(secret));
        if (left <= 64) break;
    }
    state = _mm_aesenc_si128(state, _mm_setzero_si128());
    return (uint64_t)_mm_cvtsi128_si64(state) ^ (uint64_t)_mm_extract_epi64(state, 1);
}

static void range_of(int t, uint32_t* begin, uint32_t* end)
{
    uint64_t total = 0; for (uint32_t o = 0; o < object_count; o++) total += objects[o].size;
    uint64_t lo = total * t / threads, hi = total * (t + 1) / threads, at = 0; *begin = object_count; *end = object_count;
    for (uint32_t o = 0; o < object_count; o++) { uint64_t mid = at + objects[o].size / 2; if (mid >= lo && mid < hi) { if (*begin == object_count) *begin = o; *end = o + 1; } at += objects[o].size; }
    if (*begin == object_count) *end = object_count;
}

// Pass 1: starts' bits, ranks, hashes.
static void tokenize(Object* object, uint8_t* registers)
{
    const uint8_t* bytes = object->bytes; const uint64_t size = object->size; const uint64_t words = (size + 63) / 64;
    uint64_t carry = 1; uint32_t count = 0;
    for (uint64_t w = 0; w < words; w++)
    {
        const uint64_t left = size - w * 64;
        const __mmask64 loaded = left >= 64 ? ~0ull : _bzhi_u64(~0ull, (uint32_t)left);
        const __m512i block = _mm512_maskz_loadu_epi8(loaded, bytes + w * 64);
        const uint64_t nul = _mm512_mask_testn_epi8_mask(loaded, block, block);
        const uint64_t starts = ((nul << 1) | carry) & loaded;
        carry = nul >> 63;
        object->bits[w] = starts; object->ranks[w] = count; count += (uint32_t)__builtin_popcountll(starts);
    }
    object->strings = count;
    // hashes: each string from its start to the next start
    uint32_t i = 0; uint64_t previous = 0; int have = 0;
    for (uint64_t w = 0; w < words; w++)
    {
        for (uint64_t bits = object->bits[w]; bits != 0; bits &= bits - 1)
        {
            const uint64_t start = w * 64 + (uint64_t)__builtin_ctzll(bits);
            if (have) { const uint64_t h = hash_string(bytes + previous, start - previous - 1); object->hashes[i++] = h; const uint32_t r = (uint32_t)(h >> 52); const uint8_t z = (uint8_t)(__builtin_clzll((h << 12) | 1) + 1); registers[r] = z > registers[r] ? z : registers[r]; }
            previous = start; have = 1;
        }
    }
    if (have) { const uint64_t h = hash_string(bytes + previous, size - previous - 1); object->hashes[i++] = h; const uint32_t r = (uint32_t)(h >> 52); const uint8_t z = (uint8_t)(__builtin_clzll((h << 12) | 1) + 1); registers[r] = z > registers[r] ? z : registers[r]; }
}

static inline int same_string(const uint8_t* mine, uint64_t length, uint64_t word)
{
    const Object* other = &objects[(word >> 32) & 0xfffff]; const uint64_t offset = word & 0xffffffffull;
    if (other->size - offset < length + 1) return 0;
    const uint8_t* theirs = other->bytes + offset;
    for (uint64_t at = 0; at <= length; at += 64)
    {
        const uint64_t left = length + 1 - at; const __mmask64 loaded = left >= 64 ? ~0ull : _bzhi_u64(~0ull, (uint32_t)left);
        if (_mm512_mask_cmpneq_epi8_mask(loaded, _mm512_maskz_loadu_epi8(loaded, mine + at), _mm512_maskz_loadu_epi8(loaded, theirs + at)) != 0) return 0;
    }
    return 1;
}

#define BATCH 16
// Pass 2: each string into the table; its slot kept; a candidate where it became the slot's value.
static void insert(Object* object, uint32_t index)
{
    const uint8_t* bytes = object->bytes; const uint64_t size = object->size; const uint64_t words = (size + 63) / 64;
    uint32_t starts[BATCH + 1]; uint32_t n = 0; uint32_t i = 0; object->candidate_count = 0;
    uint64_t w = 0; uint64_t bits = words ? object->bits[0] : 0; int done = words == 0;
    uint32_t pending = UINT32_MAX;
    while (!done || n != 0)
    {
        // fill a batch of starts (with one more for the last one's end)
        n = 0;
        if (pending != UINT32_MAX) { starts[n++] = pending; pending = UINT32_MAX; }
        while (n < BATCH + 1 && !done)
        {
            while (bits == 0 && ++w < words) bits = object->bits[w];
            if (w >= words) { done = 1; break; }
            starts[n++] = (uint32_t)(w * 64 + (uint64_t)__builtin_ctzll(bits)); bits &= bits - 1;
        }
        uint32_t count = n;
        if (!done || n == BATCH + 1) { count = n - 1; pending = starts[n - 1]; } else if (n != 0) { starts[n] = (uint32_t)size; }
        if (count == 0) { n = 0; if (done) break; continue; }
        uint64_t slots[BATCH];
        for (uint32_t k = 0; k < count; k++) { slots[k] = object->hashes[i + k] & table_mask; if (mode_prefetch) __builtin_prefetch(&table[slots[k]]); }
        for (uint32_t k = 0; k < count; k++)
        {
            const uint64_t hash = object->hashes[i + k]; const uint64_t length = starts[k + 1] - starts[k] - 1;
            const uint64_t tag = ((hash >> 52) | 1) << 52; const uint64_t me = tag | (uint64_t)index << 32 | starts[k];
            uint64_t slot = slots[k]; int won = 0;
            for (;;)
            {
                uint64_t word = atomic_load_explicit(&table[slot], memory_order_relaxed);
                if (word == 0) { if (atomic_compare_exchange_strong_explicit(&table[slot], &word, me, memory_order_relaxed, memory_order_relaxed)) { won = 1; break; } }
                if ((word >> 52) == (me >> 52) && same_string(bytes + starts[k], length, word))
                {
                    while (me < word) { if (atomic_compare_exchange_weak_explicit(&table[slot], &word, me, memory_order_relaxed, memory_order_relaxed)) { won = 1; break; } }
                    break;
                }
                slot = (slot + 1) & table_mask;
            }
            object->offsets[i + k] = (uint32_t)slot;
            if (won) object->candidates[object->candidate_count++] = i + k;
        }
        i += count; n = pending != UINT32_MAX ? 1 : 0;
        if (done && pending == UINT32_MAX) break;
    }
}

static uint32_t string_start(const Object* object, uint32_t ordinal)
{
    // the word whose rank range holds the ordinal (binary search over ranks), then the bit
    uint64_t lo = 0, hi = (object->size + 63) / 64;
    while (hi - lo > 1) { const uint64_t mid = (lo + hi) / 2; if (object->ranks[mid] <= ordinal) lo = mid; else hi = mid; }
    uint64_t bits = object->bits[lo]; for (uint32_t k = object->ranks[lo]; k < ordinal; k++) bits &= bits - 1;
    return (uint32_t)(lo * 64 + (uint64_t)__builtin_ctzll(bits));
}

static void* worker(void* argument)
{
    const int t = (int)(intptr_t)argument; uint32_t begin, end; range_of(t, &begin, &end);
    cpu_set_t set; CPU_ZERO(&set); const char* pin = getenv("PIN"); if (pin) { CPU_SET(atoi(pin) + t, &set); pthread_setaffinity_np(pthread_self(), sizeof(set), &set); }
    pthread_barrier_wait(&barrier); if (t == 0) marks[0] = now();
    for (uint32_t o = begin; o < end; o++) tokenize(&objects[o], hll[t]);
    pthread_barrier_wait(&barrier);
    if (t == 0)
    {
        marks[1] = now();
        uint64_t total = 0; for (uint32_t o = 0; o < object_count; o++) total += objects[o].strings;
        double sum = 0; uint32_t zeros = 0;
        for (uint32_t r = 0; r < 4096; r++) { uint8_t m = 0; for (int k = 0; k < threads; k++) m = hll[k][r] > m ? hll[k][r] : m; sum += 1.0 / (double)(1ull << m); zeros += m == 0; }
        double estimate = 0.7213 / (1 + 1.079 / 4096) * 4096.0 * 4096.0 / sum; if (estimate < 2.5 * 4096 && zeros) estimate = 4096.0 * __builtin_log(4096.0 / zeros);
        uint64_t want = (uint64_t)(estimate * 2.5) + 1024; if (getenv("WORST")) want = total * 2; uint64_t capacity = 1024; while (capacity < want) capacity *= 2;
        table = aligned_alloc(4096, capacity * 8); memset(table, 0, capacity * 8); slot_out = aligned_alloc(4096, capacity * 4); table_mask = capacity - 1;
        fprintf(stderr, "strings %lu estimate %.0f capacity %lu\n", total, estimate, capacity);
        marks[2] = now();
    }
    pthread_barrier_wait(&barrier);
    for (uint32_t o = begin; o < end; o++) insert(&objects[o], o);
    pthread_barrier_wait(&barrier); if (t == 0) marks[3] = now();
    // Pass 3: the candidates that are the final winners; their bytes.
    for (uint32_t o = begin; o < end; o++)
    {
        Object* object = &objects[o]; uint64_t kept = 0; uint32_t keep = 0;
        for (uint32_t c = 0; c < object->candidate_count; c++)
        {
            const uint32_t i = object->candidates[c]; const uint64_t word = atomic_load_explicit(&table[object->offsets[i]], memory_order_relaxed);
            if (((word >> 32) & 0xfffff) == o) { const uint32_t start = (uint32_t)word; if (string_start(object, i) == start) { object->candidates[keep++] = i; kept += strlen((const char*)object->bytes + start) + 1; } }
        }
        object->candidate_count = keep; object->kept_bytes = kept;
    }
    pthread_barrier_wait(&barrier);
    if (t == 0) { uint64_t at = 0; for (uint32_t o = 0; o < object_count; o++) { objects[o].base = at; at += objects[o].kept_bytes; } merged = malloc(at + 64); marks[4] = now(); fprintf(stderr, "merged bytes %lu\n", at); }
    pthread_barrier_wait(&barrier);
    for (uint32_t o = begin; o < end; o++)
    {
        Object* object = &objects[o]; uint64_t at = object->base;
        for (uint32_t c = 0; c < object->candidate_count; c++)
        {
            const uint32_t i = object->candidates[c]; const uint32_t start = string_start(object, i); const uint64_t length = strlen((const char*)object->bytes + start) + 1;
            memcpy(merged + at, object->bytes + start, length); slot_out[object->offsets[i]] = (uint32_t)at; at += length;
        }
    }
    pthread_barrier_wait(&barrier); if (t == 0) marks[5] = now();
    for (uint32_t o = begin; o < end; o++)
    {
        Object* object = &objects[o];
        for (uint32_t i = 0; i < object->strings; i += 16)
        {
            const __mmask16 k = (__mmask16)_bzhi_u32(0xffff, object->strings - i < 16 ? object->strings - i : 16);
            _mm512_mask_storeu_epi32(object->offsets + i, k, _mm512_mask_i32gather_epi32(_mm512_setzero_si512(), k, _mm512_maskz_loadu_epi32(k, object->offsets + i), slot_out, 4));
        }
    }
    pthread_barrier_wait(&barrier); if (t == 0) marks[6] = now();
    return 0;
}

int main(int argc, char** argv)
{
    threads = atoi(argv[1]); const int rounds = atoi(argv[2]); object_count = (uint32_t)(argc - 3); objects = calloc(object_count, sizeof(Object));
    if (getenv("NOPF")) mode_prefetch = 0;
    uint64_t total = 0;
    for (uint32_t o = 0; o < object_count; o++)
    {
        const int fd = open(argv[3 + o], O_RDONLY); struct stat st; fstat(fd, &st);
        const uint8_t* file = mmap(0, (size_t)st.st_size, PROT_READ, MAP_PRIVATE, fd, 0); close(fd);
        const Elf64_Ehdr* header = (const Elf64_Ehdr*)file; const Elf64_Shdr* sections = (const Elf64_Shdr*)(file + header->e_shoff);
        uint32_t names = header->e_shstrndx; if (names == SHN_XINDEX) names = sections[0].sh_link; uint64_t count = header->e_shnum; if (count == 0) count = sections[0].sh_size;
        for (uint64_t s = 1; s < count; s++) if (strcmp((const char*)file + sections[names].sh_offset + sections[s].sh_name, ".debug_str") == 0 && !(sections[s].sh_flags & SHF_COMPRESSED)) { objects[o].bytes = file + sections[s].sh_offset; objects[o].size = sections[s].sh_size; }
        total += objects[o].size;
    }
    fprintf(stderr, "objects %u bytes %lu\n", object_count, total);
    for (int round = 0; round < rounds; round++)
    {
        for (uint32_t o = 0; o < object_count; o++)
        {
            Object* object = &objects[o]; const uint64_t words = (object->size + 63) / 64;
            free(object->bits); free(object->ranks); free(object->hashes); free(object->offsets); free(object->candidates);
            object->bits = malloc(words * 8 + 8); object->ranks = malloc(words * 4 + 4); object->hashes = malloc(object->size / 2 * 8 + 8); object->offsets = malloc(object->size / 2 * 4 + 64); object->candidates = malloc(object->size / 2 * 4 + 4);
        }
        free(table); free(slot_out); free(merged); table = 0; slot_out = 0; merged = 0; memset(hll, 0, sizeof(hll));
        pthread_barrier_init(&barrier, 0, (unsigned)threads); pthread_t ids[64];
        for (int t = 1; t < threads; t++) pthread_create(&ids[t], 0, worker, (void*)(intptr_t)t);
        worker(0); for (int t = 1; t < threads; t++) pthread_join(ids[t], 0);
        uint64_t unique = 0; for (uint32_t o = 0; o < object_count; o++) unique += objects[o].candidate_count;
        printf("threads %d total %.2f ms: tokenize+hash %.2f table %.2f insert %.2f winners %.2f copy %.2f offsets %.2f unique %lu\n", threads, marks[6] - marks[0], marks[1] - marks[0], marks[2] - marks[1], marks[3] - marks[2], marks[4] - marks[3], marks[5] - marks[4], marks[6] - marks[5], unique);
    }
    return 0;
}
