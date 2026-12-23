// The line table's vector code, as a prototype: from micro-ops with source positions to a DWARF 5 line program.
//   rows SOURCE OFFSETS LENGTHS POSITIONS ARGS FLAGS OUT [--count]
// OFFSETS, LENGTHS, POSITIONS and ARGS are u32 arrays with one entry a micro-op. A micro-op of length 0 is a label, whose
// ARG is its number, or an entry of a switch's table; both repeat the position of the micro-op before them. An ARG with
// the top bit set names the label that a jump or such an entry goes to. FLAGS holds pairs of an address and its row's
// flags (OPCODE and MARK below). OUT gets the rows, their lines and columns, and the program. --count steps every kernel
// over the whole input and prints the instructions it executes. -DWIDE=1 looks lines up in windows of 32 blocks of source
// instead of 16.
#include "harness.h"

#define MARK 0x10000u      // in a row's flags: marked whatever its line. The template's set_column opcode has this bit set.
#define OPCODE 0x0000ff00u // in a row's flags: prologue_end or epilogue_begin

#ifndef WIDE
#define WIDE 0
#endif

// Arrays have fixed places, as in the engine. The line program's state before the first row is a row's entry -1.
#define MAX_OPS (1u << 19)
#define MAX_BLOCKS (1u << 18)
#define ARRAY(name)                                                                                                                                  \
    static u32 name##_room[MAX_OPS + 32];                                                                                                            \
    static u32* const name = name##_room + 16
ARRAY(op_offset);
ARRAY(op_length);
ARRAY(op_position);
ARRAY(op_arg);
ARRAY(row_offset);
ARRAY(row_position);
ARRAY(row_op); // of a row that starts at a label its first micro-op, else 0
ARRAY(line);
ARRAY(column);
ARRAY(flags);
ARRAY(flags_given); // before jump targets are marked
ARRAY(jump_position);
ARRAY(jump_label);
ARRAY(candidate); // rows that start at a label on the line of the row before
ARRAY(label_row); // of a candidate's labels: label_base plus its row. Smaller entries are left over from earlier batches.
ARRAY(reached);   // candidates that jumps go to, and the jumps' positions
ARRAY(reached_from);
static u64 mask[MAX_BLOCKS + 64];
static u32 newlines_before[MAX_BLOCKS + 64], line_start[MAX_BLOCKS + 64];
static u8 program[12 * MAX_OPS];
static u32 op_count, row_count, jump_count, candidate_count, reached_count, rows_alone, rounds, label_base = 1;

static inline __m512i all(u32 x)
{
    return _mm512_set1_epi32((int)x);
}

static inline __mmask16 first_n(u32 n)
{
    return (__mmask16)(n < 16 ? _bzhi_u32(0xffff, n) : 0xffff);
}

// A dword from each qword of two vectors.
static inline __m512i narrow(__m512i lo, __m512i hi)
{
    return _mm512_permutex2var_epi32(lo, _mm512_setr_epi32(0, 2, 4, 6, 8, 10, 12, 14, 16, 18, 20, 22, 24, 26, 28, 30), hi);
}

// For each 64-byte block of source: its newline mask, the newlines before it, and where the line open at its start begins.
NOINL void newline_index(const u8* source, u32 blocks)
{
    const __m512i zero = _mm512_setzero_si512(), newline = _mm512_set1_epi8('\n'), last = all(15), none = all(64);
    __m512i count_in = zero, start_in = zero,
            block_end = _mm512_slli_epi32(_mm512_setr_epi32(1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16), 6);
    for (u32 b = 0; b < blocks; b += 64)
    {
        for (u32 j = 0; j < 64; j += 1)
        {
            _store_mask64((__mmask64*)(mask + b + j), _mm512_cmpeq_epi8_mask(_mm512_loadu_si512(source + 64ull * (b + j)), newline));
        }
#pragma clang loop unroll(full)
        for (u32 j = b; j < b + 64; j += 16)
        {
            const __m512i m0 = _mm512_loadu_si512(mask + j), m1 = _mm512_loadu_si512(mask + j + 8);
            const __m512i zeros_after = narrow(_mm512_lzcnt_epi64(m0), _mm512_lzcnt_epi64(m1));
            __m512i count = narrow(_mm512_popcnt_epi64(m0), _mm512_popcnt_epi64(m1));
            __m512i start = _mm512_maskz_sub_epi32(_mm512_cmpneq_epi32_mask(zeros_after, none), block_end, zeros_after);
            count = _mm512_add_epi32(count, _mm512_alignr_epi32(count, zero, 15));
            start = _mm512_max_epu32(start, _mm512_alignr_epi32(start, zero, 15));
            count = _mm512_add_epi32(count, _mm512_alignr_epi32(count, zero, 14));
            start = _mm512_max_epu32(start, _mm512_alignr_epi32(start, zero, 14));
            count = _mm512_add_epi32(count, _mm512_alignr_epi32(count, zero, 12));
            start = _mm512_max_epu32(start, _mm512_alignr_epi32(start, zero, 12));
            count = _mm512_add_epi32(count, _mm512_alignr_epi32(count, zero, 8));
            start = _mm512_max_epu32(start, _mm512_alignr_epi32(start, zero, 8));
            count = _mm512_add_epi32(count, count_in);
            start = _mm512_max_epu32(start, start_in);
            _mm512_storeu_si512(newlines_before + j, _mm512_alignr_epi32(count, count_in, 15));
            _mm512_storeu_si512(line_start + j, _mm512_alignr_epi32(start, start_in, 15));
            count_in = _mm512_permutexvar_epi32(last, count);
            start_in = _mm512_permutexvar_epi32(last, start);
            block_end = _mm512_add_epi32(block_end, all(1024));
        }
    }
}

// The rows of the micro-ops: one starts where a non-empty micro-op's position differs from the one before, and after every
// label. Also lists the jumps.
NOINL void find_rows(void)
{
    u32 rows = 0, jumps = 0, pending = 0;
    __m512i last = all(~0u), index = _mm512_setr_epi32(0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15);
    for (u32 i = 0; i < op_count; i += 16)
    {
        const __m512i length = _mm512_loadu_si512(op_length + i), arg = _mm512_loadu_si512(op_arg + i),
                      position = _mm512_loadu_si512(op_position + i);
        const __mmask16 real = _mm512_test_epi32_mask(length, length), jump = _mm512_movepi32_mask(arg);
        const u32 empty = 0xffffu ^ real; // past the last micro-op too, where nothing follows
        // The first real micro-op after a label, past others of length 0: a label added to the run of ones it is in carries
        // out of it.
        const u32 after = empty + (empty & ~(u32)jump) + pending, at_label = after & real;
        const __mmask16 starts = (__mmask16)(_mm512_mask_cmpneq_epi32_mask(real, position, _mm512_alignr_epi32(position, last, 15)) | at_label);
        _mm512_storeu_si512(row_offset + rows, _mm512_maskz_compress_epi32(starts, _mm512_loadu_si512(op_offset + i)));
        _mm512_storeu_si512(row_position + rows, _mm512_maskz_compress_epi32(starts, position));
        _mm512_storeu_si512(row_op + rows, _mm512_maskz_compress_epi32(starts, _mm512_maskz_mov_epi32((__mmask16)at_label, index)));
        _mm512_storeu_si512(jump_position + jumps, _mm512_maskz_compress_epi32(jump, position));
        _mm512_storeu_si512(jump_label + jumps, _mm512_maskz_compress_epi32(jump, arg));
        rows += (u32)_mm_popcnt_u32(starts);
        jumps += (u32)_mm_popcnt_u32(jump);
        pending = after >> 16;
        last = position;
        index = _mm512_add_epi32(index, all(16));
    }
    row_count = rows;
    jump_count = jumps;
}

// The eight or sixteen table entries around a set of positions, by the index of a position's block from the window's base.
#if WIDE
#define SPAN 32u
#define BACK 8u
static inline __m512i look32(const u32* table, __m512i index)
{
    return _mm512_permutex2var_epi32(_mm512_loadu_si512(table), index, _mm512_loadu_si512(table + 16));
}
static inline __m512i look64(const u64* table, __m512i index, __mmask8 upper)
{
    return _mm512_mask_mov_epi64(_mm512_permutex2var_epi64(_mm512_loadu_si512(table), index, _mm512_loadu_si512(table + 8)), upper,
                                 _mm512_permutex2var_epi64(_mm512_loadu_si512(table + 16), index, _mm512_loadu_si512(table + 24)));
}
#else
#define SPAN 16u
#define BACK 4u
static inline __m512i look32(const u32* table, __m512i index)
{
    return _mm512_permutexvar_epi32(index, _mm512_loadu_si512(table));
}
static inline __m512i look64(const u64* table, __m512i index, __mmask8 upper)
{
    (void)upper;
    return _mm512_permutex2var_epi64(_mm512_loadu_si512(table), index, _mm512_loadu_si512(table + 8));
}
#endif

// Lines and columns of 16 positions at a time. A position whose block is outside the window waits for the next round.
NOINL void lines(void)
{
    const __m512i one64 = _mm512_set1_epi64(1), minus64 = _mm512_set1_epi64(-1), one = all(1);
    const u32 n = row_count;
    u32 r = 0;
    for (u32 i = 0; i < n; i += 16)
    {
        const __m512i at = _mm512_loadu_si512(row_position + i), block = _mm512_srli_epi32(at, 6);
        __mmask16 left = first_n(n - i);
        do
        {
            const u32 lowest = (u32)_mm_cvtsi128_si32(_mm512_castsi512_si128(_mm512_maskz_compress_epi32(left, block)));
            const u32 base = lowest < BACK ? 0 : lowest - BACK;
            const __m512i index = _mm512_sub_epi32(block, all(base));
            const __mmask16 in = _mm512_mask_cmplt_epu32_mask(left, index, all(SPAN));
            const u32 upper = WIDE ? _mm512_cmpge_epu32_mask(index, all(16)) : 0;
            // the newlines of its block before each position
            const __m512i below0 =
                _mm512_and_si512(look64(mask + base, _mm512_cvtepu32_epi64(_mm512_castsi512_si256(index)), (__mmask8)upper),
                                 _mm512_add_epi64(_mm512_rolv_epi64(one64, _mm512_cvtepu32_epi64(_mm512_castsi512_si256(at))), minus64));
            const __m512i below1 =
                _mm512_and_si512(look64(mask + base, _mm512_cvtepu32_epi64(_mm512_extracti64x4_epi64(index, 1)), (__mmask8)(upper >> 8)),
                                 _mm512_add_epi64(_mm512_rolv_epi64(one64, _mm512_cvtepu32_epi64(_mm512_extracti64x4_epi64(at, 1))), minus64));
            const __m512i count = narrow(_mm512_popcnt_epi64(below0), _mm512_popcnt_epi64(below1));
            const __m512i zeros_after = narrow(_mm512_lzcnt_epi64(below0), _mm512_lzcnt_epi64(below1));
            const __m512i block_end = _mm512_add_epi32(_mm512_or_si512(at, all(63)), one);
            const __m512i start =
                _mm512_mask_sub_epi32(look32(line_start + base, index), _mm512_cmpneq_epi32_mask(zeros_after, all(64)), block_end, zeros_after);
            _mm512_mask_storeu_epi32(line + i, in, _mm512_add_epi32(_mm512_add_epi32(look32(newlines_before + base, index), count), one));
            _mm512_mask_storeu_epi32(column + i, in, _mm512_add_epi32(_mm512_sub_epi32(at, start), one));
            left &= (__mmask16)~in;
            r += 1;
        } while (__builtin_expect(left != 0, 0));
    }
    rounds = r;
}

// Marks each row that a jump from another line reaches and that is on the line of the row before it.
NOINL void mark_jump_targets(void)
{
    const u32 base = label_base;
    // the rows that start at a label on an unchanged line, apart from those marked already
    u32 candidates = 0;
    __m512i index = _mm512_setr_epi32(0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15);
    for (u32 i = 0; i < row_count; i += 16)
    {
        const __m512i op = _mm512_loadu_si512(row_op + i);
        const __mmask16 open = _mm512_mask_testn_epi32_mask(_mm512_test_epi32_mask(op, op), _mm512_loadu_si512(flags + i), all(MARK));
        const __mmask16 in = _mm512_mask_cmpeq_epi32_mask(open, _mm512_loadu_si512(line + i), _mm512_loadu_si512(line + i - 1));
        _mm512_storeu_si512(candidate + candidates, _mm512_maskz_compress_epi32(in, index));
        candidates += (u32)_mm_popcnt_u32(in);
        index = _mm512_add_epi32(index, all(16));
    }
    // their labels
    for (u32 c = 0; c < candidates; c += 1)
    {
        u32 op = row_op[candidate[c]];
        do
        {
            op -= 1;
            if ((op_arg[op] >> 31) == 0)
            {
                label_row[op_arg[op]] = base + candidate[c];
            }
        } while (op_length[op - 1] == 0);
    }
    // the jumps to them
    u32 n = 0;
    for (u32 i = 0; i < jump_count; i += 16)
    {
        const __m512i label = _mm512_and_si512(_mm512_loadu_si512(jump_label + i), all(0x7fffffff));
        const __m512i entry = _mm512_mask_i32gather_epi32(_mm512_setzero_si512(), first_n(jump_count - i), label, label_row, 4);
        const __mmask16 hit = _mm512_cmpge_epu32_mask(entry, all(base));
        _mm512_storeu_si512(reached + n, _mm512_maskz_compress_epi32(hit, entry));
        _mm512_storeu_si512(reached_from + n, _mm512_maskz_compress_epi32(hit, _mm512_loadu_si512(jump_position + i)));
        n += (u32)_mm_popcnt_u32(hit);
    }
    for (u32 j = 0; j < n; j += 1)
    {
        const u32 at = reached_from[j], row = reached[j] - base;
        const u32 from = newlines_before[at >> 6] + (u32)_mm_popcnt_u64(_bzhi_u64(mask[at >> 6], at & 63)) + 1;
        flags[row] |= from != line[row] ? MARK : 0;
    }
    candidate_count = candidates;
    reached_count = n;
    label_base = base + row_count;
}

static u8* put_uleb(u8* w, u32 v)
{
    while (v > 127)
    {
        *w++ = (u8)(v | 128);
        v >>= 7;
    }
    *w++ = (u8)v;
    return w;
}

static u8* put_sleb(u8* w, int32_t v)
{
    while (v < -64 || v > 63)
    {
        *w++ = (u8)(v | 128);
        v >>= 7;
    }
    *w++ = (u8)(v & 127);
    return w;
}

// One row whose fields don't fit the template. marked: whether the row before it is.
__attribute__((noinline, cold)) static u8* pack_alone(u8* w, u64 row, u32 marked)
{
    const int32_t line_step = (int32_t)(line[row] - line[(int64_t)row - 1]);
    const u32 address_step = row_offset[row] - row_offset[(int64_t)row - 1], near = (u32)(line_step + 3) < 14;
    rows_alone += 1;
    if ((u32)(line_step != 0 || (flags[row] & MARK) != 0) != marked)
    {
        *w++ = 6; // DW_LNS_negate_stmt
    }
    if ((flags[row] & OPCODE) != 0)
    {
        *w++ = (u8)(flags[row] >> 8);
    }
    if (column[row] != column[(int64_t)row - 1])
    {
        *w++ = 5; // DW_LNS_set_column
        w = put_uleb(w, column[row]);
    }
    if (!near)
    {
        *w++ = 3; // DW_LNS_advance_line
        w = put_sleb(w, line_step);
    }
    const u32 special = (near ? (u32)(line_step + 3) : 3u) + 13;
    if (special + 14 * address_step > 255)
    {
        *w++ = 2; // DW_LNS_advance_pc
        w = put_uleb(w, address_step);
        *w++ = (u8)special;
    }
    else
    {
        *w++ = (u8)(special + 14 * address_step);
    }
    return w;
}

// The line program, 16 rows at a time. Each row has one template of 8 bytes, of which the ones it doesn't need are
// squeezed out: negate_stmt, prologue_end or epilogue_begin, set_column and its operand, then advance_line and its two
// bytes, or const_add_pc in the first of these three, and the special opcode. A row with a long step of both line and
// address has const_add_pc in negate_stmt's place, unless it needs both. A row is marked when its line differs from the
// one of the row before it, or when its flags say so. A row that doesn't fit ends its group and is written alone.
NOINL u8* pack(void)
{
    const __m512i pairs0 = _mm512_setr_epi32(0, 16, 1, 17, 2, 18, 3, 19, 4, 20, 5, 21, 6, 22, 7, 23),
                  pairs1 = _mm512_setr_epi32(8, 24, 9, 25, 10, 26, 11, 27, 12, 28, 13, 29, 14, 30, 15, 31);
    const u64 n = row_count;
    u8* w = program;
    u32 marked = 1; // whether the row before is marked
    u64 i = 0;
    while (i < n)
    {
        const u32 left = (u32)(n - i);
        const __m512i col = _mm512_loadu_si512(column + i), flag = _mm512_loadu_si512(flags + i);
        const __m512i address_step = _mm512_sub_epi32(_mm512_loadu_si512(row_offset + i), _mm512_loadu_si512(row_offset + i - 1));
        const __m512i line_step = _mm512_sub_epi32(_mm512_loadu_si512(line + i), _mm512_loadu_si512(line + i - 1));
        const u32 marks = (u32)(_mm512_test_epi32_mask(line_step, line_step) | _mm512_test_epi32_mask(flag, all(MARK)));
        const u32 toggles = (marks ^ (marks << 1 | marked)) & 0xffff;
        const __mmask16 new_column = _mm512_cmpneq_epi32_mask(col, _mm512_loadu_si512(column + i - 1));
        const __mmask16 far_line = _mm512_cmpge_epu32_mask(_mm512_add_epi32(line_step, all(3)), all(14));
        // the special opcode, and whether it needs const_add_pc, which advances by 17 bytes
        __m512i special = _mm512_mask_mov_epi32(_mm512_add_epi32(line_step, all(3 + 13)), far_line, all(3 + 13));
        special = _mm512_add_epi32(special, _mm512_mullo_epi32(address_step, all(14)));
        const __mmask16 far_address = _mm512_cmpgt_epu32_mask(special, all(255));
        special = _mm512_mask_sub_epi32(special, far_address, special, all(238));
        const __mmask16 both_far = (__mmask16)(far_line & far_address);
        const u32 alone = (u32)(_mm512_cmpgt_epu32_mask(special, all(255)) | _mm512_cmpgt_epu32_mask(col, all(127)) |
                                _mm512_mask_cmpgt_epu32_mask(far_line, _mm512_add_epi32(line_step, all(8192)), all(16383)) | (both_far & toggles));
        u32 take = (u32)__builtin_ctz(alone | 0x10000u);
        take = take < left ? take : left;
        const __mmask16 taken = first_n(take);

        const __m512i lo =
            _mm512_ternarylogic_epi32(flag, _mm512_slli_epi32(col, 24), _mm512_mask_mov_epi32(all(0x00050006), both_far, all(0x00050008)), 0xfe);
        const __m512i two_bytes = _mm512_ternarylogic_epi32(_mm512_and_si512(_mm512_slli_epi32(line_step, 8), all(0x7f00)),
                                                            _mm512_slli_epi32(line_step, 9), all(0x7f0000), 0xf8);
        const __m512i hi = _mm512_or_si512(_mm512_mask_or_epi32(all(8), far_line, two_bytes, all(0x8003)), _mm512_slli_epi32(special, 24));
        __m512i keep = _mm512_maskz_set1_epi32(taken, 0x80);
        keep = _mm512_mask_or_epi32(keep, (__mmask16)(toggles | both_far), keep, all(0x01));
        keep = _mm512_mask_or_epi32(keep, _mm512_test_epi32_mask(flag, all(OPCODE)), keep, all(0x02));
        keep = _mm512_mask_or_epi32(keep, new_column, keep, all(0x0c));
        keep = _mm512_mask_or_epi32(keep, (__mmask16)(far_address & ~far_line), keep, all(0x10));
        keep = _mm512_mask_or_epi32(keep, far_line, keep, all(0x70));
        const __m128i bytes = _mm512_maskz_cvtepi32_epi8(taken, keep);
        const u64 keep0 = (u64)_mm_cvtsi128_si64(bytes), keep1 = (u64)_mm_extract_epi64(bytes, 1);
        _mm512_storeu_si512(w, _mm512_maskz_compress_epi8(keep0, _mm512_permutex2var_epi32(lo, pairs0, hi)));
        w += _mm_popcnt_u64(keep0);
        _mm512_storeu_si512(w, _mm512_maskz_compress_epi8(keep1, _mm512_permutex2var_epi32(lo, pairs1, hi)));
        w += _mm_popcnt_u64(keep1);
        marked = (marks << 1 | marked) >> take & 1;
        i += take;
        if (__builtin_expect((alone >> take & 1) != 0 && take < left, 0))
        {
            w = pack_alone(w, i, marked);
            marked = line[i] != line[(int64_t)i - 1] || (flags[i] & MARK) != 0;
            i += 1;
        }
    }
    return w;
}

static const u8* source;
static u32 blocks;
static u8* program_end;

static void do_index(void)
{
    newline_index(source, blocks);
}

static void do_pack(void)
{
    rows_alone = 0;
    program_end = pack();
}

static void load(const char* path, u32* into, u32* count)
{
    u64 size;
    const u32* const data = read_file(path, &size);
    if (size / 4 > MAX_OPS)
    {
        fprintf(stderr, "%s: too many entries\n", path);
        exit(1);
    }
    memcpy(into, data, size);
    *count = (u32)(size / 4);
}

int main(int argc, char** argv)
{
    if (argc < 8)
    {
        fprintf(stderr, "usage: rows SOURCE OFFSETS LENGTHS POSITIONS ARGS FLAGS OUT [--count]\n");
        return 2;
    }
    u64 size, pairs;
    source = read_file(argv[1], &size);
    blocks = (u32)(((size + 63) / 64 + 63) & ~63ull);
    load(argv[2], op_offset, &op_count);
    load(argv[3], op_length, &op_count);
    load(argv[4], op_position, &op_count);
    load(argv[5], op_arg, &op_count);
    const u32* const pair = read_file(argv[6], &pairs);
    op_length[-1] = 1;
    line[-1] = 1;

    static void (*const kernels[])(void) = {do_index, find_rows, lines, mark_jump_targets, do_pack};
    static const char* const names[] = {"newline index", "find rows", "lines and columns", "mark jump targets", "pack"};
    const u32 stages = sizeof(kernels) / sizeof(kernels[0]);
    for (u32 k = 0; k < stages; k += 1)
    {
        kernels[k]();
        if (kernels[k] == find_rows)
        {
            u32 r = 0;
            for (u64 p = 0; p + 1 < pairs / 4; p += 2)
            {
                while (r < row_count && row_offset[r] < pair[p])
                {
                    r += 1;
                }
                if (r < row_count && row_offset[r] == pair[p])
                {
                    flags[r] = flags_given[r] = pair[p + 1];
                }
            }
        }
    }
    if (argc > 8)
    {
        u64 total = 0;
        for (u32 k = 0; k < stages; k += 1)
        {
            memcpy(flags, kernels[k] == mark_jump_targets ? flags_given : flags, 4ull * row_count);
            const u64 c = count_steps(kernels[k]);
            kernels[k](); // the child's marks are gone
            printf("%-18s %9llu instructions\n", names[k], (unsigned long long)c);
            total += c;
        }
        printf("%-18s %9llu instructions\n", "all", (unsigned long long)total);
    }
    const u32 head[2] = {row_count, (u32)(program_end - program)};
    printf("micro-ops %u, jumps %u, rows %u, lookup rounds %u for %u vectors, rows written alone %u, program bytes %u\n", op_count, jump_count,
           row_count, rounds, (row_count + 15) / 16, rows_alone, head[1]);
    printf("rows that start at a label on an unchanged line %u, jumps to them %u\n", candidate_count, reached_count);
    const int fd = open(argv[7], O_WRONLY | O_CREAT | O_TRUNC, 0644);
    put_all(fd, head, sizeof(head));
    put_all(fd, row_offset, 4ull * row_count);
    put_all(fd, row_position, 4ull * row_count);
    put_all(fd, line, 4ull * row_count);
    put_all(fd, column, 4ull * row_count);
    put_all(fd, program, head[1]);
    return close(fd);
}
