// The writer of functions, scopes, parameters and locals, as a prototype: from recorded events to .debug_info entries,
// location lists and range lists, 8 events at a time.
//   entries KINDS NAMES LINES HOMES STARTS STORES ENDS NAME_TEXT NAME_OFFSETS NAME_LENGTHS OUT TYPE [--count]
// The first seven are u32 arrays with one entry an event. HOMES: the home register's number and, from bit 8, the
// argument register's for P_REG; the frame offset in 24 bits and the argument register above for P_MEM; the frame offset
// for P_STK and L_MEM; the register's number for L_REG. STARTS, STORES and ENDS are text offsets: a parameter is in its
// argument register from its start to its store, then in its home to its end; a register local is valid from its store.
// TYPE is the offset of the one type every entry names. The abbreviations are entries.py's.
#include "harness.h"

typedef struct
{
    u8 *info, *list, *range;
    u32 *list_at, *range_at;
    u32 lists, ranges;
} Out;

enum
{
    P_REG,
    P_MEM,
    P_STK,
    L_REG,
    L_MEM,
    OPEN,
    CLOSE,
    FUNC
};

// By kind: the abbreviation, whether it has a type and a line, the bytes before the name, and whether it has a name.
static const u64 kind_abbrev[8] = {7, 7, 8, 9, 10, 11, 0, 5};
static const u64 kind_typed[8] = {~0ull, ~0ull, ~0ull, ~0ull, ~0ull, 0, 0, ~0ull};
static const u64 kind_bytes[8] = {11, 11, 13, 11, 13, 4, 1, 13};
static const u64 kind_named[8] = {~0ull, ~0ull, ~0ull, ~0ull, ~0ull, 0, 0, ~0ull};
static const u64 in_reg[8] = {0x55, 0x54, 0x51, 0x52, 0x58, 0x59, 0, 0}; // DW_OP_reg of rdi, rsi, rdx, rcx, r8, r9
static const u64 home_reg[8] = {0x53, 0x5d, 0x5e, 0x5f, 0x5c, 0, 0, 0};  // of rbx, r13, r14, r15, r12

static inline __m512i load8(const u32* p)
{
    return _mm512_cvtepu32_epi64(_mm256_loadu_si256((const __m256i*)p));
}

// Eight values below 2^21 (or, negative, their low 21 bits) as LEB128 numbers of three bytes.
static inline __m512i leb3(__m512i x)
{
    const __m512i low =
        _mm512_ternarylogic_epi64(_mm512_and_si512(x, _mm512_set1_epi64(0x7f)), _mm512_slli_epi64(x, 1), _mm512_set1_epi64(0x7f00), 0xf8);
    const __m512i high = _mm512_ternarylogic_epi64(_mm512_slli_epi64(x, 2), _mm512_set1_epi64(0x7f0000), _mm512_set1_epi64(0x8080), 0xea);
    return _mm512_or_si512(low, high);
}

static inline __m512i next8(u32 base)
{
    return _mm512_add_epi64(_mm512_setr_epi64(0, 1, 2, 3, 4, 5, 6, 7), _mm512_set1_epi64(base));
}

// DW_LLE_offset_pair or DW_RLE_offset_pair (both 4), from and to.
static inline __m512i pair(__m512i from3, __m512i to3)
{
    return _mm512_ternarylogic_epi64(_mm512_set1_epi64(4), _mm512_slli_epi64(from3, 8), _mm512_slli_epi64(to3, 32), 0xfe);
}

// Stores two columns of eight as eight 16-byte rows: rows 0, 2, 4, 6 in even, 1, 3, 5, 7 in odd.
static inline void store_rows(u64* even, u64* odd, __m512i first, __m512i second)
{
    _mm512_store_si512(even, _mm512_unpacklo_epi64(first, second));
    _mm512_store_si512(odd, _mm512_unpackhi_epi64(first, second));
}

static inline __m128i row(const u64* even, const u64* odd, u32 j)
{
    return _mm_load_si128((const __m128i*)(((j & 1u) != 0 ? odd : even) + (j & ~1u)));
}

NOINL void entries(Out* o, u32 n, const u32* kind, const u32* name, const u32* line, const u32* home, const u32* start, const u32* store,
                   const u32* end, const u8* text, const u32* text_at, const u32* text_len, u32 type)
{
    u8 *w = o->info, *q = o->list, *r = o->range;
    u32 lists = o->lists, ranges = o->ranges;
    const __m512i t_abbrev = _mm512_loadu_si512(kind_abbrev), t_typed = _mm512_loadu_si512(kind_typed), t_bytes = _mm512_loadu_si512(kind_bytes),
                  t_named = _mm512_loadu_si512(kind_named), t_in = _mm512_loadu_si512(in_reg), t_home = _mm512_loadu_si512(home_reg);
    const __m512i type8 = _mm512_set1_epi64((long long)((u64)type << 8));
    for (u32 i = 0; i < n; i += 8)
    {
        const u32 count = n - i < 8 ? n - i : 8;
        const __mmask8 in = (__mmask8)_bzhi_u32(0xff, count);
        const __m512i k = _mm512_mask_mov_epi64(_mm512_set1_epi64(CLOSE), in, load8(kind + i)), h = load8(home + i);
        const __mmask8 is_mem = _mm512_cmpeq_epi64_mask(k, _mm512_set1_epi64(P_MEM)), is_param = _mm512_cmplt_epu64_mask(k, _mm512_set1_epi64(P_STK)),
                       is_func = _mm512_cmpeq_epi64_mask(k, _mm512_set1_epi64(FUNC));
        const __mmask8 has_list = (__mmask8)(is_param | _mm512_cmpeq_epi64_mask(k, _mm512_set1_epi64(L_REG)));
        const __mmask8 has_range = (__mmask8)(is_func | _mm512_cmpeq_epi64_mask(k, _mm512_set1_epi64(OPEN)));
        const __m512i range3 = leb3(_mm512_maskz_expand_epi64(has_range, next8(ranges))),
                      list3 = leb3(_mm512_maskz_expand_epi64(has_list, next8(lists)));
        const __m512i slot3 = leb3(_mm512_and_si512(h, _mm512_set1_epi64(0x1fffff)));

        // The fixed part: abbreviation, type and line, or a scope's range; then a list's number, a frame offset, or a
        // function's range and frame base.
        const __m512i typed = _mm512_or_si512(type8, _mm512_slli_epi64(leb3(load8(line + i)), 40));
        const __m512i first = _mm512_or_si512(_mm512_permutexvar_epi64(k, t_abbrev),
                                              _mm512_ternarylogic_epi64(_mm512_permutexvar_epi64(k, t_typed), typed,
                                                                        _mm512_maskz_slli_epi64((__mmask8)(has_range & ~is_func), range3, 8), 0xea));
        __m512i second = _mm512_or_si512(_mm512_slli_epi64(slot3, 16), _mm512_set1_epi64(0x9104)); // a block of 4: DW_OP_fbreg slot
        second = _mm512_mask_mov_epi64(second, has_list, list3);
        second = _mm512_mask_or_epi64(second, is_func, range3, _mm512_set1_epi64(0x9c01000000ll)); // a block of 1: DW_OP_call_frame_cfa
        u64 even[8] __attribute__((aligned(64))), odd[8] __attribute__((aligned(64))), bytes[8] __attribute__((aligned(64))),
            named[8] __attribute__((aligned(64)));
        store_rows(even, odd, first, second);
        _mm512_store_si512(bytes, _mm512_permutexvar_epi64(k, t_bytes));
        _mm512_store_si512(named, _mm512_permutexvar_epi64(k, t_named));
#pragma clang loop unroll(full)
        for (u32 j = 0; j < 8; j += 1)
        {
            if (__builtin_expect(j == count, 0))
            {
                break;
            }
            const u32 id = name[i + j];
            _mm_storeu_si128((__m128i*)w, row(even, odd, j));
            _mm512_storeu_si512(w + bytes[j], _mm512_loadu_si512(text + text_at[id])); // names of 64 bytes and more need a loop
            w += bytes[j] + ((text_len[id] + 1) & named[j]);
        }

        // The lists: the argument register until the store, then the home. A register local has only the second entry.
        if (has_list != 0)
        {
            const __m512i start3 = leb3(load8(start + i)), store3 = leb3(load8(store + i)), end3 = leb3(load8(end + i));
            const __m512i len1 = _mm512_set1_epi64(1ll << 56);
            const __m512i a = _mm512_or_si512(pair(start3, store3), len1);
            const __m512i a_reg = _mm512_permutexvar_epi64(_mm512_mask_srli_epi64(_mm512_srli_epi64(h, 8), is_mem, h, 24), t_in);
            const __m512i b_pair = pair(store3, end3);
            const __m512i b = _mm512_mask_or_epi64(_mm512_or_si512(b_pair, len1), is_mem, b_pair, _mm512_set1_epi64(4ll << 56));
            const __m512i b_loc =
                _mm512_mask_or_epi64(_mm512_permutexvar_epi64(h, t_home), is_mem, _mm512_slli_epi64(slot3, 8), _mm512_set1_epi64(0x91));
            const __m512i b_at = _mm512_maskz_mov_epi64(is_param, _mm512_set1_epi64(9));
            const __m512i len = _mm512_mask_add_epi64(_mm512_add_epi64(b_at, _mm512_set1_epi64(10)), is_mem, b_at, _mm512_set1_epi64(13));
            u64 ae[8] __attribute__((aligned(64))), ao[8] __attribute__((aligned(64))), be[8] __attribute__((aligned(64))),
                bo[8] __attribute__((aligned(64))), at[8] __attribute__((aligned(64))), size[8] __attribute__((aligned(64)));
            store_rows(ae, ao, _mm512_maskz_compress_epi64(has_list, a), _mm512_maskz_compress_epi64(has_list, a_reg));
            store_rows(be, bo, _mm512_maskz_compress_epi64(has_list, b), _mm512_maskz_compress_epi64(has_list, b_loc));
            _mm512_store_si512(at, _mm512_maskz_compress_epi64(has_list, b_at));
            _mm512_store_si512(size, _mm512_maskz_compress_epi64(has_list, len));
            const u32 c = (u32)_mm_popcnt_u32(has_list);
            for (u32 j = 0; j < c; j += 1)
            {
                _mm_storeu_si128((__m128i*)q, row(ae, ao, j));
                _mm_storeu_si128((__m128i*)(q + at[j]), row(be, bo, j));
                o->list_at[lists + j] = (u32)(q - o->list);
                q += size[j];
            }
            lists += c;
        }

        // The ranges of functions and scopes, 8 bytes each.
        const __m512i ends = pair(leb3(load8(store + i)), leb3(load8(end + i)));
        _mm512_storeu_si512(r, _mm512_maskz_compress_epi64(has_range, ends));
        _mm256_storeu_si256((__m256i*)(o->range_at + ranges), _mm512_cvtepi64_epi32(_mm512_slli_epi64(next8(ranges), 3)));
        const u32 c = (u32)_mm_popcnt_u32(has_range);
        r += 8 * c;
        ranges += c;
    }
    o->info = w;
    o->list = q;
    o->range = r;
    o->lists = lists;
    o->ranges = ranges;
}

static u32* column[7];
static u32 events, type_at;
static u8* text;
static u32 *text_at, *text_len;
static Out begin, done;

static void do_entries(void)
{
    done = begin;
    entries(&done, events, column[0], column[1], column[2], column[3], column[4], column[5], column[6], text, text_at, text_len, type_at);
}

int main(int argc, char** argv)
{
    if (argc < 13)
    {
        fprintf(stderr, "usage: entries KINDS NAMES LINES HOMES STARTS STORES ENDS NAME_TEXT NAME_OFFSETS NAME_LENGTHS OUT TYPE [--count]\n");
        return 2;
    }
    u64 size = 0, ignored;
    for (int c = 0; c < 7; c += 1)
    {
        column[c] = read_file(argv[1 + c], &size);
    }
    events = (u32)(size / 4);
    text = read_file(argv[8], &ignored);
    text_at = read_file(argv[9], &ignored);
    text_len = read_file(argv[10], &ignored);
    type_at = (u32)strtoul(argv[12], NULL, 0);
    begin = (Out){zeros(4u << 20), zeros(4u << 20), zeros(1u << 20), zeros(1u << 20), zeros(1u << 20), 0, 0};
    do_entries();
    if (argc > 13)
    {
        const u64 c = count_steps(do_entries);
        printf("%llu instructions for %u events, %.1f an event\n", (unsigned long long)c, events, (double)c / events);
    }
    const u32 head[5] = {(u32)(done.info - begin.info), (u32)(done.list - begin.list), (u32)(done.range - begin.range), done.lists, done.ranges};
    printf("bytes: entries %u, location lists %u and %u of offsets, ranges %u and %u of offsets\n", head[0], head[1], 4 * head[3], head[2],
           4 * head[4]);
    const int fd = open(argv[11], O_WRONLY | O_CREAT | O_TRUNC, 0644);
    put_all(fd, head, sizeof(head));
    put_all(fd, begin.info, head[0]);
    put_all(fd, begin.list, head[1]);
    put_all(fd, begin.range, head[2]);
    put_all(fd, begin.list_at, 4ull * head[3]);
    put_all(fd, begin.range_at, 4ull * head[4]);
    return close(fd);
}
