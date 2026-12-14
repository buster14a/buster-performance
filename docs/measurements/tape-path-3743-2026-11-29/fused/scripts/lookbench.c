// lookbench.c NAMES [SOURCE]: what a name's lookup in the tape path's identifier table costs (#3743). NAMES has the
// names of sqlite3.c's token stream in order, one a line. The names are laid out in a text as a lexer would meet them
// (a space between), interned once, and then looked up in order by the front's pair lookup: a masked 16-byte load, a
// CRC32 hash, the pair of slots of one cache line, two compares.
//   a  the lookups alone, their results summed
//   b  the lookups with their kind and word stored to arrays, as the lexer stores them
//   c  as b, and a 64-byte block of SOURCE (9.5 MB) is read every four names, as the lexer reads the file
//   d  as c, with the lookup's branch on a name longer than 16 bytes and on a miss of the pair (the product's form)
//   e  as c, with those two cases appended to a list without a branch and looked up after the loop
// Cycles are the thread's, user mode (perf_event_open); each variant runs 9 times, the median is printed.
#define _GNU_SOURCE
#include "buster/compiler/c_tape_base.c"

#include <fcntl.h>
#include <linux/perf_event.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <unistd.h>

static int counter_fd = -1;
static int misses_fd = -1;

static int counter_open(uint32_t type, uint64_t config)
{
    struct perf_event_attr attr;
    memset(&attr, 0, sizeof(attr));
    attr.type = type;
    attr.size = sizeof(attr);
    attr.config = config;
    attr.exclude_kernel = 1;
    attr.exclude_hv = 1;
    return (int)syscall(SYS_perf_event_open, &attr, 0, -1, -1, 0);
}

static uint64_t counter_read(int fd)
{
    uint64_t value = 0;
    if (fd < 0 || read(fd, &value, 8) != 8)
    {
        value = __rdtsc();
    }
    return value;
}

static uint8_t* file_bytes(const char* path, uint64_t* size)
{
    const int fd = open(path, O_RDONLY);
    struct stat status;
    uint8_t* bytes = NULL;
    if (fd >= 0 && fstat(fd, &status) == 0)
    {
        bytes = malloc((size_t)status.st_size + 128);
        if (read(fd, bytes, (size_t)status.st_size) != status.st_size)
        {
            bytes = NULL;
        }
        memset(bytes + status.st_size, 0, 128);
        *size = (uint64_t)status.st_size;
        close(fd);
    }
    return bytes;
}

static int compare_u64(const void* a, const void* b)
{
    const uint64_t x = *(const uint64_t*)a;
    const uint64_t y = *(const uint64_t*)b;
    return x < y ? -1 : x > y ? 1 : 0;
}

typedef struct Run Run;
struct Run
{
    const uint8_t* text;
    const uint32_t* places;    // a start and an end for each name
    uint32_t count;
    const TapeSlot* slots;
    uint32_t mask;
    const uint8_t* name_bytes;
    uint8_t* kinds;
    uint32_t* data;
    const uint8_t* source;
    uint64_t source_size;
    uint32_t* rare;
};

static __attribute__((noinline)) uint64_t run_variant(const Run* run, int variant)
{
    uint64_t sum = 0;
    const TapeSlot* const slots = run->slots;
    const uint32_t mask = run->mask;
    const uint8_t* const text = run->text;
    const __m512i zero = _mm512_setzero_si512();
    uint64_t source_at = 0;
    uint64_t source_sum = 0;
    uint32_t rare_count = 0;
    for (uint32_t k = 0; k < run->count; k += 1)
    {
        const uint8_t* const q = text + run->places[k * 2u];
        const uint32_t length = run->places[k * 2u + 1u] - run->places[k * 2u];
        const __m128i key = _mm_maskz_loadu_epi8((__mmask16)_bzhi_u32(0xffffu, length), q);
        const uint32_t hash = tape_ident_hash((uint64_t)_mm_cvtsi128_si64(key), (uint64_t)_mm_extract_epi64(key, 1), length);
        const TapeSlot* const pair = slots + (hash & mask & ~1u);
        const uint32_t differs_first = (uint32_t)_mm_cmpneq_epi8_mask(key, _mm_loadu_si128((const __m128i*)pair[0].name)) | (pair[0].length ^ length);
        const uint32_t differs_second = (uint32_t)_mm_cmpneq_epi8_mask(key, _mm_loadu_si128((const __m128i*)pair[1].name)) | (pair[1].length ^ length);
        const TapeSlot* slot = pair + (differs_first != 0);
        if (variant == 4)
        {
            // The rare cases to a list, without a branch; they are looked up again after the loop.
            const uint32_t rare = (uint32_t)(length > 16u) | (uint32_t)((differs_first != 0) & (differs_second != 0));
            run->rare[rare_count] = k;
            rare_count += rare;
        }
        else if (variant == 3)
        {
            bool found = (differs_first == 0) | (differs_second == 0);
            if (__builtin_expect(length > 16u, 0))
            {
                const __mmask16 rest = (__mmask16)_bzhi_u32(0xffffu, length - 16u);
                found = found && length <= 32u && _mm_mask_cmpneq_epi8_mask(rest, _mm_loadu_si128((const __m128i*)(q + 16)), _mm_loadu_si128((const __m128i*)(run->name_bytes + slot->text + 16u))) == 0;
            }
            if (__builtin_expect(!found, 0))
            {
                // The pair missed: the probe from the pair on, as the table's own lookup has it.
                uint32_t at = (hash & mask & ~1u);
                bool searching = true;
                while (searching)
                {
                    const TapeSlot* const candidate = slots + at;
                    if (candidate->id == 0 || (candidate->length == length && memcmp(run->name_bytes + candidate->text, q, length) == 0))
                    {
                        slot = candidate;
                        searching = false;
                    }
                    at = (at + 1u) & mask;
                }
            }
        }
        if (variant >= 1)
        {
            run->kinds[k] = slot->kind;
            run->data[k] = slot->data;
        }
        else
        {
            sum += slot->data;
        }
        if (variant >= 2 && (k & 3u) == 0)
        {
            const __m512i block = _mm512_loadu_si512(run->source + source_at);
            source_sum += (uint64_t)_mm_popcnt_u64(_mm512_cmpeq_epi8_mask(block, zero));
            source_at += 64;
            source_at = source_at + 64 > run->source_size ? 0 : source_at;
        }
    }
    for (uint32_t r = 0; r < rare_count; r += 1)
    {
        const uint32_t k = run->rare[r];
        const uint8_t* const q = text + run->places[k * 2u];
        const uint32_t length = run->places[k * 2u + 1u] - run->places[k * 2u];
        const __m128i key = tape_ident_key(q, length);
        uint32_t at = tape_ident_hash((uint64_t)_mm_cvtsi128_si64(key), (uint64_t)_mm_extract_epi64(key, 1), length) & mask & ~1u;
        const TapeSlot* slot = NULL;
        while (slot == NULL)
        {
            const TapeSlot* const candidate = slots + at;
            if (candidate->id == 0 || (candidate->length == length && memcmp(run->name_bytes + candidate->text, q, length) == 0))
            {
                slot = candidate;
            }
            at = (at + 1u) & mask;
        }
        run->kinds[k] = slot->kind;
        run->data[k] = slot->data;
    }
    return sum + source_sum + rare_count;
}

int main(int argc, char** argv)
{
    uint64_t names_size = 0;
    uint8_t* const names = argc > 1 ? file_bytes(argv[1], &names_size) : NULL;
    uint64_t source_size = 0;
    uint8_t* source = argc > 2 ? file_bytes(argv[2], &source_size) : NULL;
    if (names == NULL)
    {
        fprintf(stderr, "usage: lookbench NAMES [SOURCE]\n");
        return 2;
    }
    if (source == NULL)
    {
        source_size = 9507037;
        source = calloc(1, source_size + 128);
    }
    TapeArena arena = { 0 };
    tape_arena_init(&arena, UINT64_C(1) << 32);
    arena.huge = true;
    TapeIdents idents;
    uint32_t slots = 8192;
    while ((uint64_t)slots * 320u < source_size)
    {
        slots *= 2u;
    }
    tape_idents_init(&idents, &arena, slots);
    tape_idents_keywords(&idents, true, false);
    // The text: the names with a space between, 32 bytes of padding at the end.
    uint8_t* const text = malloc((size_t)names_size + 64);
    uint32_t* const places = malloc(sizeof(uint32_t) * 2u * 400000u);
    uint32_t count = 0;
    uint32_t over = 0;
    uint64_t at = 0;
    while (at < names_size && count < 400000u)
    {
        uint64_t end = at;
        while (end < names_size && names[end] != '\n')
        {
            end += 1;
        }
        memcpy(text + at, names + at, end - at);
        text[end] = ' ';
        if (end > at)
        {
            places[count * 2u] = (uint32_t)at;
            places[count * 2u + 1u] = (uint32_t)end;
            count += 1;
            over += end - at > 16u;
        }
        at = end + 1;
    }
    memset(text + names_size, 0, 64);
    for (uint32_t k = 0; k < count; k += 1)
    {
        const TapeSlot* const slot = tape_intern_slot(&idents, text + places[k * 2u], places[k * 2u + 1u] - places[k * 2u]);
        if (slot == NULL)
        {
            fprintf(stderr, "the table refused a name\n");
            return 1;
        }
    }
    // How many lookups leave the pair.
    uint32_t outside = 0;
    for (uint32_t k = 0; k < count; k += 1)
    {
        const uint32_t length = places[k * 2u + 1u] - places[k * 2u];
        const __m128i key = tape_ident_key(text + places[k * 2u], length);
        const uint32_t hash = tape_ident_hash((uint64_t)_mm_cvtsi128_si64(key), (uint64_t)_mm_extract_epi64(key, 1), length);
        const TapeSlot* const pair = idents.slots + (hash & idents.mask & ~1u);
        const TapeSlot* const slot = tape_intern_slot(&idents, text + places[k * 2u], length);
        outside += slot != pair && slot != pair + 1;
    }
    printf("%u names, %u distinct with the keywords, %u slots, %u longer than 16 bytes, %u lookups outside their pair\n", count, idents.count, idents.capacity, over, outside);
    counter_fd = counter_open(PERF_TYPE_HARDWARE, PERF_COUNT_HW_CPU_CYCLES);
    misses_fd = counter_open(PERF_TYPE_HARDWARE, PERF_COUNT_HW_BRANCH_MISSES);
    Run run = {
        .text = text,
        .places = places,
        .count = count,
        .slots = idents.slots,
        .mask = idents.mask,
        .name_bytes = idents.bytes,
        .kinds = malloc(count + 64),
        .data = malloc(sizeof(uint32_t) * (count + 64)),
        .source = source,
        .source_size = source_size,
        .rare = malloc(sizeof(uint32_t) * (count + 64)),
    };
    static const char* const variant_names[5] = { "a: lookups alone", "b: with the stores", "c: with the source's blocks", "d: with the product's branches", "e: the rare cases to a list" };
    uint64_t check = 0;
    for (int variant = 0; variant < 5; variant += 1)
    {
        uint64_t cycles[9];
        uint64_t misses[9];
        for (uint32_t r = 0; r < 9; r += 1)
        {
            const uint64_t c0 = counter_read(counter_fd);
            const uint64_t m0 = counter_read(misses_fd);
            check += run_variant(&run, variant);
            cycles[r] = counter_read(counter_fd) - c0;
            misses[r] = counter_read(misses_fd) - m0;
        }
        qsort(cycles, 9, sizeof(uint64_t), compare_u64);
        qsort(misses, 9, sizeof(uint64_t), compare_u64);
        printf("%-34s %9llu cycles, %5.2f a name, %7llu mispredicted\n", variant_names[variant], (unsigned long long)cycles[4], (double)cycles[4] / count, (unsigned long long)misses[4]);
    }
    printf("check %llu\n", (unsigned long long)check);
    return 0;
}
