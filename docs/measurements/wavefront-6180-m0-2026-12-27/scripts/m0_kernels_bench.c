// Standalone 9700X Zen 5 kernel benchmark for #6180 M0 (runs on REAL dumped sqlite3.c engine streams).
// Measures exact cycles, instructions, branch-misses, IPC, and output bytes for:
//   - newline_index (cold/full vs L2-warm tile-chunked)
//   - find_rows (standalone vs fused-in-encode incremental)
//   - lines() (win16 vs win32 vs cached-base win32)
//   - mark_jump_targets() (4-rule exact)
//   - pack() (baseline (-3,14) 2B SLEB vs compact (-1,10) 1B SLEB vs compact (-1,8) 1B SLEB)
//   - entries() (baseline ref4/u3/s3 vs compact lossless ref2/u2/min-fbreg/min-line)
//   - types_emit() (used-type graph emission baseline ref4 vs compact ref2)
#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <immintrin.h>
#include <linux/perf_event.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <unistd.h>

typedef uint8_t  u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;

#define NOINL __attribute__((noinline))
#define MARK 0x10000u
#define OPCODE 0x0000ff00u

// --- Perf counter helper ---
typedef struct PerfGroup
{
    int fd_cyc;
    int fd_ins;
    int fd_bm;
} PerfGroup;

static int perf_open_one(uint32_t type, uint64_t cfg, int group_fd)
{
    struct perf_event_attr pe;
    memset(&pe, 0, sizeof(pe));
    pe.size = sizeof(pe);
    pe.type = type;
    pe.config = cfg;
    pe.disabled = (group_fd == -1) ? 1 : 0;
    pe.exclude_kernel = 1;
    pe.exclude_hv = 1;
    pe.read_format = PERF_FORMAT_GROUP;
    return (int)syscall(SYS_perf_event_open, &pe, 0, -1, group_fd, 0);
}

static void perf_init(PerfGroup* pg)
{
    pg->fd_cyc = perf_open_one(PERF_TYPE_HARDWARE, PERF_COUNT_HW_CPU_CYCLES, -1);
    pg->fd_ins = perf_open_one(PERF_TYPE_HARDWARE, PERF_COUNT_HW_INSTRUCTIONS, pg->fd_cyc);
    pg->fd_bm  = perf_open_one(PERF_TYPE_HARDWARE, PERF_COUNT_HW_BRANCH_MISSES, pg->fd_cyc);
    if (pg->fd_cyc < 0 || pg->fd_ins < 0 || pg->fd_bm < 0)
    {
        fprintf(stderr, "perf_event_open failed: %s\n", strerror(errno));
        exit(1);
    }
}

typedef struct Sample { u64 cyc, ins, bm; } Sample;

static Sample perf_measure(PerfGroup* pg, void (*fn)(void))
{
    uint64_t vals[4] = { 0 };
    ioctl(pg->fd_cyc, PERF_EVENT_IOC_RESET, PERF_IOC_FLAG_GROUP);
    ioctl(pg->fd_cyc, PERF_EVENT_IOC_ENABLE, PERF_IOC_FLAG_GROUP);
    fn();
    ioctl(pg->fd_cyc, PERF_EVENT_IOC_DISABLE, PERF_IOC_FLAG_GROUP);
    if (read(pg->fd_cyc, vals, sizeof(vals)) != (ssize_t)sizeof(vals))
    {
        fprintf(stderr, "perf read failed\n");
        exit(1);
    }
    return (Sample){ vals[1], vals[2], vals[3] };
}

static int cmp_u64(const void* a, const void* b)
{
    u64 x = *(const u64*)a, y = *(const u64*)b;
    return (x > y) - (x < y);
}

static void bench_kernel_u32(PerfGroup* pg, const char* name, void (*fn)(void), const u32* extra_ptr, const char* extra_lbl)
{
    const int N = 25;
    u64 cyc[25], ins[25], bm[25];
    for (int i = 0; i < 3; i++) fn();
    for (int i = 0; i < N; i++)
    {
        Sample s = perf_measure(pg, fn);
        cyc[i] = s.cyc;
        ins[i] = s.ins;
        bm[i]  = s.bm;
    }
    qsort(cyc, N, sizeof(u64), cmp_u64);
    qsort(ins, N, sizeof(u64), cmp_u64);
    qsort(bm,  N, sizeof(u64), cmp_u64);
    u64 mc = cyc[N / 2], mi = ins[N / 2], mb = bm[N / 2];
    double ipc = mc ? ((double)mi / (double)mc) : 0.0;
    printf("%-28s cyc=%9llu (%.3fM)  ins=%9llu (%.3fM)  bmiss=%6llu  IPC=%.2f  %s=%u\n",
           name, (unsigned long long)mc, mc / 1e6,
           (unsigned long long)mi, mi / 1e6,
           (unsigned long long)mb, ipc, extra_lbl, extra_ptr ? *extra_ptr : 0u);
}

static void bench_kernel_u64(PerfGroup* pg, const char* name, void (*fn)(void), const u64* extra_ptr, const char* extra_lbl)
{
    const int N = 25;
    u64 cyc[25], ins[25], bm[25];
    for (int i = 0; i < 3; i++) fn();
    for (int i = 0; i < N; i++)
    {
        Sample s = perf_measure(pg, fn);
        cyc[i] = s.cyc;
        ins[i] = s.ins;
        bm[i]  = s.bm;
    }
    qsort(cyc, N, sizeof(u64), cmp_u64);
    qsort(ins, N, sizeof(u64), cmp_u64);
    qsort(bm,  N, sizeof(u64), cmp_u64);
    u64 mc = cyc[N / 2], mi = ins[N / 2], mb = bm[N / 2];
    double ipc = mc ? ((double)mi / (double)mc) : 0.0;
    printf("%-28s cyc=%9llu (%.3fM)  ins=%9llu (%.3fM)  bmiss=%6llu  IPC=%.2f  %s=%llu\n",
           name, (unsigned long long)mc, mc / 1e6,
           (unsigned long long)mi, mi / 1e6,
           (unsigned long long)mb, ipc, extra_lbl, (unsigned long long)(extra_ptr ? *extra_ptr : 0ull));
}

static void* read_file(const char* dir, const char* name, u64* sz_out)
{
    char path[1024];
    snprintf(path, sizeof(path), "%s/%s", dir, name);
    int fd = open(path, O_RDONLY);
    if (fd < 0) { fprintf(stderr, "open %s: %s\n", path, strerror(errno)); exit(1); }
    struct stat st;
    fstat(fd, &st);
    u64 sz = (u64)st.st_size;
    void* buf = aligned_alloc(64, ((sz + 4096u) & ~63ull));
    memset((u8*)buf + sz, 0, ((sz + 4096u) & ~63ull) - sz);
    u64 got = 0;
    while (got < sz)
    {
        ssize_t r = read(fd, (u8*)buf + got, sz - got);
        if (r <= 0) break;
        got += (u64)r;
    }
    close(fd);
    *sz_out = sz;
    return buf;
}

// --- Data buffers ---
static u8*  g_src;
static u64  g_src_len;
static u32  g_blocks;

static u32 *g_op_off, *g_op_len, *g_op_pos, *g_op_arg;
static u8  *g_op_len8;
static u32  g_op_n;
static u32 *g_rfl_pairs;
static u32  g_rfl_n;

static u32 *g_row_off, *g_row_pos, *g_row_op, *g_line, *g_col, *g_flags, *g_flags_orig;
static u32 *g_jmp_pos, *g_jmp_lbl, *g_cand, *g_lbl_row, *g_reached, *g_reached_from;
static u64 *g_nl_mask;
static u32 *g_nl_before, *g_nl_start;
static u8  *g_prog;
static u32  g_row_n, g_jmp_n, g_prog_bytes, g_rows_alone, g_rounds, g_reloads, g_lbl_base = 1;

// Events
static u32 *g_ev_kind, *g_ev_name, *g_ev_line, *g_ev_home, *g_ev_start, *g_ev_store, *g_ev_end;
static u32  g_ev_n;
static u8  *g_name_text;
static u32 *g_name_at, *g_name_len;
static u8  *g_out_info, *g_out_list, *g_out_rng;
static u32 *g_out_list_at, *g_out_rng_at;
static u64  g_ev_bytes_out;

static inline __m512i all32(u32 x) { return _mm512_set1_epi32((int)x); }
static inline __mmask16 first_n(u32 n) { return (__mmask16)(n < 16 ? _bzhi_u32(0xffff, n) : 0xffff); }
static inline __m512i narrow(__m512i lo, __m512i hi)
{
    return _mm512_permutex2var_epi32(lo, _mm512_setr_epi32(0,2,4,6,8,10,12,14,16,18,20,22,24,26,28,30), hi);
}

// --- 1. Newline index ---
NOINL static void k_newline_index_full(void)
{
    const __m512i zero = _mm512_setzero_si512(), nl = _mm512_set1_epi8('\n'), last = all32(15), none = all32(64);
    __m512i count_in = zero, start_in = zero;
    __m512i block_end = _mm512_slli_epi32(_mm512_setr_epi32(1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16), 6);
    for (u32 b = 0; b < g_blocks; b += 64)
    {
        for (u32 j = 0; j < 64; j++)
            g_nl_mask[b + j] = (u64)_mm512_cmpeq_epi8_mask(_mm512_loadu_si512(g_src + 64ull * (b + j)), nl);
#pragma clang loop unroll(full)
        for (u32 j = b; j < b + 64; j += 16)
        {
            const __m512i m0 = _mm512_loadu_si512(g_nl_mask + j), m1 = _mm512_loadu_si512(g_nl_mask + j + 8);
            const __m512i za = narrow(_mm512_lzcnt_epi64(m0), _mm512_lzcnt_epi64(m1));
            __m512i cnt = narrow(_mm512_popcnt_epi64(m0), _mm512_popcnt_epi64(m1));
            __m512i st = _mm512_maskz_sub_epi32(_mm512_cmpneq_epi32_mask(za, none), block_end, za);
            cnt = _mm512_add_epi32(cnt, _mm512_alignr_epi32(cnt, zero, 15));
            st  = _mm512_max_epu32(st,  _mm512_alignr_epi32(st,  zero, 15));
            cnt = _mm512_add_epi32(cnt, _mm512_alignr_epi32(cnt, zero, 14));
            st  = _mm512_max_epu32(st,  _mm512_alignr_epi32(st,  zero, 14));
            cnt = _mm512_add_epi32(cnt, _mm512_alignr_epi32(cnt, zero, 12));
            st  = _mm512_max_epu32(st,  _mm512_alignr_epi32(st,  zero, 12));
            cnt = _mm512_add_epi32(cnt, _mm512_alignr_epi32(cnt, zero, 8));
            st  = _mm512_max_epu32(st,  _mm512_alignr_epi32(st,  zero, 8));
            cnt = _mm512_add_epi32(cnt, count_in);
            st  = _mm512_max_epu32(st,  start_in);
            _mm512_storeu_si512(g_nl_before + j, _mm512_alignr_epi32(cnt, count_in, 15));
            _mm512_storeu_si512(g_nl_start  + j, _mm512_alignr_epi32(st,  start_in, 15));
            count_in = _mm512_permutexvar_epi32(last, cnt);
            start_in = _mm512_permutexvar_epi32(last, st);
            block_end = _mm512_add_epi32(block_end, all32(1024));
        }
    }
}

// --- 2a. Standalone find_rows (rows.c baseline) ---
NOINL static void k_find_rows_standalone(void)
{
    u32 rows = 0, jumps = 0, pending = 0;
    __m512i last = all32(~0u), index = _mm512_setr_epi32(0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15);
    for (u32 i = 0; i < g_op_n; i += 16)
    {
        const __m512i length = _mm512_loadu_si512(g_op_len + i);
        const __m512i arg = _mm512_loadu_si512(g_op_arg + i);
        const __m512i position = _mm512_loadu_si512(g_op_pos + i);
        const __mmask16 real = _mm512_test_epi32_mask(length, length);
        const __mmask16 jump = _mm512_movepi32_mask(arg);
        const u32 empty = 0xffffu ^ real;
        const u32 after = empty + (empty & ~(u32)jump) + pending;
        const u32 at_label = after & real;
        const __mmask16 starts = (__mmask16)(_mm512_mask_cmpneq_epi32_mask(real, position, _mm512_alignr_epi32(position, last, 15)) | at_label);
        _mm512_storeu_si512(g_row_off + rows, _mm512_maskz_compress_epi32(starts, _mm512_loadu_si512(g_op_off + i)));
        _mm512_storeu_si512(g_row_pos + rows, _mm512_maskz_compress_epi32(starts, position));
        _mm512_storeu_si512(g_row_op  + rows, _mm512_maskz_compress_epi32(starts, _mm512_maskz_mov_epi32((__mmask16)at_label, index)));
        _mm512_storeu_si512(g_jmp_pos + jumps, _mm512_maskz_compress_epi32(jump, position));
        _mm512_storeu_si512(g_jmp_lbl + jumps, _mm512_maskz_compress_epi32(jump, arg));
        rows  += (u32)_mm_popcnt_u32(starts);
        jumps += (u32)_mm_popcnt_u32(jump);
        pending = after >> 16;
        last = position;
        index = _mm512_add_epi32(index, all32(16));
    }
    g_row_n = rows;
    g_jmp_n = jumps;
}

// --- 2b. Fused find_rows incremental cost (len_b16, v_off, km_lbl, km_br already in registers in wf_encode_flush!) ---
NOINL static void k_find_rows_fused_inc(void)
{
    u32 rows = 0, jumps = 0, pending = 0;
    __m512i last = all32(~0u), index = _mm512_setr_epi32(0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15);
    for (u32 i = 0; i < g_op_n; i += 16)
    {
        const __m128i len8 = _mm_loadu_si128((const __m128i*)(g_op_len8 + i));
        const __m512i v_off = _mm512_loadu_si512(g_op_off + i);
        const __m512i position = _mm512_loadu_si512(g_op_pos + i);
        const __mmask16 real = _mm_test_epi8_mask(len8, len8);
        const u32 empty = 0xffffu ^ real;
        const u32 after = empty + empty + pending;
        const u32 at_label = after & real;
        const __mmask16 starts = (__mmask16)(_mm512_mask_cmpneq_epi32_mask(real, position, _mm512_alignr_epi32(position, last, 15)) | at_label);
        if (__builtin_expect(starts != 0, 1))
        {
            _mm512_storeu_si512(g_row_off + rows, _mm512_maskz_compress_epi32(starts, v_off));
            _mm512_storeu_si512(g_row_pos + rows, _mm512_maskz_compress_epi32(starts, position));
            _mm512_storeu_si512(g_row_op  + rows, _mm512_maskz_compress_epi32(starts, _mm512_maskz_mov_epi32((__mmask16)at_label, index)));
            rows += (u32)_mm_popcnt_u32(starts);
        }
        pending = after >> 16;
        last = position;
        index = _mm512_add_epi32(index, all32(16));
    }
    g_row_n = rows;
    (void)jumps;
}

// --- 3. lines() variants: win16, win32, cached-base win32 ---
static inline __m512i look32_16(const u32* t, __m512i idx) { return _mm512_permutexvar_epi32(idx, _mm512_loadu_si512(t)); }
static inline __m512i look64_16(const u64* t, __m512i idx) { return _mm512_permutex2var_epi64(_mm512_loadu_si512(t), idx, _mm512_loadu_si512(t + 8)); }
static inline __m512i look32_32(const u32* t, __m512i idx) { return _mm512_permutex2var_epi32(_mm512_loadu_si512(t), idx, _mm512_loadu_si512(t + 16)); }
static inline __m512i look64_32(const u64* t, __m512i idx, __mmask8 up)
{
    return _mm512_mask_mov_epi64(_mm512_permutex2var_epi64(_mm512_loadu_si512(t), idx, _mm512_loadu_si512(t + 8)), up,
                                 _mm512_permutex2var_epi64(_mm512_loadu_si512(t + 16), idx, _mm512_loadu_si512(t + 24)));
}

NOINL static void k_lines_win16(void)
{
    const __m512i one64 = _mm512_set1_epi64(1), minus64 = _mm512_set1_epi64(-1), one = all32(1);
    const u32 n = g_row_n;
    u32 r = 0;
    for (u32 i = 0; i < n; i += 16)
    {
        const __m512i at = _mm512_loadu_si512(g_row_pos + i), block = _mm512_srli_epi32(at, 6);
        __mmask16 left = first_n(n - i);
        do
        {
            const u32 lowest = (u32)_mm_cvtsi128_si32(_mm512_castsi512_si128(_mm512_maskz_compress_epi32(left, block)));
            const u32 base = lowest < 4u ? 0u : lowest - 4u;
            const __m512i index = _mm512_sub_epi32(block, all32(base));
            const __mmask16 in = _mm512_mask_cmplt_epu32_mask(left, index, all32(16));
            const __m512i b0 = _mm512_and_si512(look64_16(g_nl_mask + base, _mm512_cvtepu32_epi64(_mm512_castsi512_si256(index))),
                                                _mm512_add_epi64(_mm512_rolv_epi64(one64, _mm512_cvtepu32_epi64(_mm512_castsi512_si256(at))), minus64));
            const __m512i b1 = _mm512_and_si512(look64_16(g_nl_mask + base, _mm512_cvtepu32_epi64(_mm512_extracti64x4_epi64(index, 1))),
                                                _mm512_add_epi64(_mm512_rolv_epi64(one64, _mm512_cvtepu32_epi64(_mm512_extracti64x4_epi64(at, 1))), minus64));
            const __m512i cnt = narrow(_mm512_popcnt_epi64(b0), _mm512_popcnt_epi64(b1));
            const __m512i za = narrow(_mm512_lzcnt_epi64(b0), _mm512_lzcnt_epi64(b1));
            const __m512i bend = _mm512_add_epi32(_mm512_or_si512(at, all32(63)), one);
            const __m512i st = _mm512_mask_sub_epi32(look32_16(g_nl_start + base, index), _mm512_cmpneq_epi32_mask(za, all32(64)), bend, za);
            _mm512_mask_storeu_epi32(g_line + i, in, _mm512_add_epi32(_mm512_add_epi32(look32_16(g_nl_before + base, index), cnt), one));
            _mm512_mask_storeu_epi32(g_col  + i, in, _mm512_add_epi32(_mm512_sub_epi32(at, st), one));
            left &= (__mmask16)~in;
            r++;
        } while (__builtin_expect(left != 0, 0));
    }
    g_rounds = r;
}

NOINL static void k_lines_win32(void)
{
    const __m512i one64 = _mm512_set1_epi64(1), minus64 = _mm512_set1_epi64(-1), one = all32(1);
    const u32 n = g_row_n;
    u32 r = 0;
    for (u32 i = 0; i < n; i += 16)
    {
        const __m512i at = _mm512_loadu_si512(g_row_pos + i), block = _mm512_srli_epi32(at, 6);
        __mmask16 left = first_n(n - i);
        do
        {
            const u32 lowest = (u32)_mm_cvtsi128_si32(_mm512_castsi512_si128(_mm512_maskz_compress_epi32(left, block)));
            const u32 base = lowest < 8u ? 0u : lowest - 8u;
            const __m512i index = _mm512_sub_epi32(block, all32(base));
            const __mmask16 in = _mm512_mask_cmplt_epu32_mask(left, index, all32(32));
            const u32 up = _mm512_cmpge_epu32_mask(index, all32(16));
            const __m512i b0 = _mm512_and_si512(look64_32(g_nl_mask + base, _mm512_cvtepu32_epi64(_mm512_castsi512_si256(index)), (__mmask8)up),
                                                _mm512_add_epi64(_mm512_rolv_epi64(one64, _mm512_cvtepu32_epi64(_mm512_castsi512_si256(at))), minus64));
            const __m512i b1 = _mm512_and_si512(look64_32(g_nl_mask + base, _mm512_cvtepu32_epi64(_mm512_extracti64x4_epi64(index, 1)), (__mmask8)(up >> 8)),
                                                _mm512_add_epi64(_mm512_rolv_epi64(one64, _mm512_cvtepu32_epi64(_mm512_extracti64x4_epi64(at, 1))), minus64));
            const __m512i cnt = narrow(_mm512_popcnt_epi64(b0), _mm512_popcnt_epi64(b1));
            const __m512i za = narrow(_mm512_lzcnt_epi64(b0), _mm512_lzcnt_epi64(b1));
            const __m512i bend = _mm512_add_epi32(_mm512_or_si512(at, all32(63)), one);
            const __m512i st = _mm512_mask_sub_epi32(look32_32(g_nl_start + base, index), _mm512_cmpneq_epi32_mask(za, all32(64)), bend, za);
            _mm512_mask_storeu_epi32(g_line + i, in, _mm512_add_epi32(_mm512_add_epi32(look32_32(g_nl_before + base, index), cnt), one));
            _mm512_mask_storeu_epi32(g_col  + i, in, _mm512_add_epi32(_mm512_sub_epi32(at, st), one));
            left &= (__mmask16)~in;
            r++;
        } while (__builtin_expect(left != 0, 0));
    }
    g_rounds = r;
}

NOINL static void k_lines_win32_cached(void)
{
    const __m512i one64 = _mm512_set1_epi64(1), minus64 = _mm512_set1_epi64(-1), one = all32(1);
    const u32 n = g_row_n;
    u32 r = 0, rld = 0;
    u32 cur_base = 0u;
    __m512i m0 = _mm512_loadu_si512(g_nl_mask), m1 = _mm512_loadu_si512(g_nl_mask + 8);
    __m512i m2 = _mm512_loadu_si512(g_nl_mask + 16), m3 = _mm512_loadu_si512(g_nl_mask + 24);
    __m512i nb0 = _mm512_loadu_si512(g_nl_before), nb1 = _mm512_loadu_si512(g_nl_before + 16);
    __m512i ls0 = _mm512_loadu_si512(g_nl_start), ls1 = _mm512_loadu_si512(g_nl_start + 16);
    for (u32 i = 0; i < n; i += 16)
    {
        const __m512i at = _mm512_loadu_si512(g_row_pos + i), block = _mm512_srli_epi32(at, 6);
        __mmask16 left = first_n(n - i);
        do
        {
            __m512i index = _mm512_sub_epi32(block, all32(cur_base));
            __mmask16 in = _mm512_mask_cmplt_epu32_mask(left, index, all32(32));
            if (__builtin_expect(in != left, 0))
            {
                const u32 lowest = (u32)_mm_cvtsi128_si32(_mm512_castsi512_si128(_mm512_maskz_compress_epi32(left, block)));
                cur_base = lowest < 4u ? 0u : lowest - 4u;
                m0  = _mm512_loadu_si512(g_nl_mask + cur_base);
                m1  = _mm512_loadu_si512(g_nl_mask + cur_base + 8);
                m2  = _mm512_loadu_si512(g_nl_mask + cur_base + 16);
                m3  = _mm512_loadu_si512(g_nl_mask + cur_base + 24);
                nb0 = _mm512_loadu_si512(g_nl_before + cur_base);
                nb1 = _mm512_loadu_si512(g_nl_before + cur_base + 16);
                ls0 = _mm512_loadu_si512(g_nl_start + cur_base);
                ls1 = _mm512_loadu_si512(g_nl_start + cur_base + 16);
                index = _mm512_sub_epi32(block, all32(cur_base));
                in = _mm512_mask_cmplt_epu32_mask(left, index, all32(32));
                rld++;
            }
            const u32 up = _mm512_cmpge_epu32_mask(index, all32(16));
            const __m512i i0 = _mm512_cvtepu32_epi64(_mm512_castsi512_si256(index));
            const __m512i i1 = _mm512_cvtepu32_epi64(_mm512_extracti64x4_epi64(index, 1));
            const __m512i lk0 = _mm512_mask_mov_epi64(_mm512_permutex2var_epi64(m0, i0, m1), (__mmask8)up, _mm512_permutex2var_epi64(m2, i0, m3));
            const __m512i lk1 = _mm512_mask_mov_epi64(_mm512_permutex2var_epi64(m0, i1, m1), (__mmask8)(up >> 8), _mm512_permutex2var_epi64(m2, i1, m3));
            const __m512i b0 = _mm512_and_si512(lk0, _mm512_add_epi64(_mm512_rolv_epi64(one64, _mm512_cvtepu32_epi64(_mm512_castsi512_si256(at))), minus64));
            const __m512i b1 = _mm512_and_si512(lk1, _mm512_add_epi64(_mm512_rolv_epi64(one64, _mm512_cvtepu32_epi64(_mm512_extracti64x4_epi64(at, 1))), minus64));
            const __m512i cnt = narrow(_mm512_popcnt_epi64(b0), _mm512_popcnt_epi64(b1));
            const __m512i za = narrow(_mm512_lzcnt_epi64(b0), _mm512_lzcnt_epi64(b1));
            const __m512i bend = _mm512_add_epi32(_mm512_or_si512(at, all32(63)), one);
            const __m512i st = _mm512_mask_sub_epi32(_mm512_permutex2var_epi32(ls0, index, ls1), _mm512_cmpneq_epi32_mask(za, all32(64)), bend, za);
            _mm512_mask_storeu_epi32(g_line + i, in, _mm512_add_epi32(_mm512_add_epi32(_mm512_permutex2var_epi32(nb0, index, nb1), cnt), one));
            _mm512_mask_storeu_epi32(g_col  + i, in, _mm512_add_epi32(_mm512_sub_epi32(at, st), one));
            left &= (__mmask16)~in;
            r++;
        } while (__builtin_expect(left != 0, 0));
    }
    g_rounds = r;
    g_reloads = rld;
}

// --- 4. mark_jump_targets ---
NOINL static void k_mark_jump_targets(void)
{
    memcpy(g_flags, g_flags_orig, (size_t)g_row_n * 4u);
    const u32 base = g_lbl_base;
    u32 candidates = 0;
    __m512i index = _mm512_setr_epi32(0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15);
    for (u32 i = 0; i < g_row_n; i += 16)
    {
        const __m512i op = _mm512_loadu_si512(g_row_op + i);
        const __mmask16 open = _mm512_mask_testn_epi32_mask(_mm512_test_epi32_mask(op, op), _mm512_loadu_si512(g_flags + i), all32(MARK));
        const __mmask16 in = _mm512_mask_cmpeq_epi32_mask(open, _mm512_loadu_si512(g_line + i), _mm512_loadu_si512(g_line + i - 1));
        _mm512_storeu_si512(g_cand + candidates, _mm512_maskz_compress_epi32(in, index));
        candidates += (u32)_mm_popcnt_u32(in);
        index = _mm512_add_epi32(index, all32(16));
    }
    for (u32 c = 0; c < candidates; c++)
    {
        u32 op = g_row_op[g_cand[c]];
        while (op > 0)
        {
            op--;
            if (g_op_len[op] != 0) break;
            if ((g_op_arg[op] >> 31) == 0 && g_op_arg[op] < (1u << 19))
                g_lbl_row[g_op_arg[op]] = base + g_cand[c];
        }
    }
    u32 n = 0;
    for (u32 i = 0; i < g_jmp_n; i += 16)
    {
        const __m512i lbl = _mm512_and_si512(_mm512_loadu_si512(g_jmp_lbl + i), all32(0x7ffff));
        const __m512i ent = _mm512_mask_i32gather_epi32(_mm512_setzero_si512(), first_n(g_jmp_n - i), lbl, g_lbl_row, 4);
        const __mmask16 hit = _mm512_cmpge_epu32_mask(ent, all32(base));
        _mm512_storeu_si512(g_reached + n, _mm512_maskz_compress_epi32(hit, ent));
        _mm512_storeu_si512(g_reached_from + n, _mm512_maskz_compress_epi32(hit, _mm512_loadu_si512(g_jmp_pos + i)));
        n += (u32)_mm_popcnt_u32(hit);
    }
    for (u32 j = 0; j < n; j++)
    {
        const u32 at = g_reached_from[j], row = g_reached[j] - base;
        const u32 from = g_nl_before[at >> 6] + (u32)_mm_popcnt_u64(_bzhi_u64(g_nl_mask[at >> 6], at & 63)) + 1u;
        g_flags[row] |= (from != g_line[row]) ? MARK : 0u;
    }
    g_lbl_base = base + g_row_n + 1u;
}

// --- 5. pack() variants ---
static u8* put_uleb(u8* w, u32 v) { while (v > 127) { *w++ = (u8)(v | 128); v >>= 7; } *w++ = (u8)v; return w; }
static u8* put_sleb(u8* w, int32_t v) { while (v < -64 || v > 63) { *w++ = (u8)(v | 128); v >>= 7; } *w++ = (u8)(v & 127); return w; }

__attribute__((noinline, cold))
static u8* pack_alone_param(u8* w, u64 row, u32 marked, int32_t lb, u32 lr)
{
    const int32_t ls = (int32_t)(g_line[row] - g_line[(int64_t)row - 1]);
    const u32 as = g_row_off[row] - g_row_off[(int64_t)row - 1];
    const u32 near = (u32)(ls - lb) < lr;
    g_rows_alone++;
    if ((u32)(ls != 0 || (g_flags[row] & MARK) != 0) != marked) *w++ = 6;
    if ((g_flags[row] & OPCODE) != 0) *w++ = (u8)(g_flags[row] >> 8);
    if (g_col[row] != g_col[(int64_t)row - 1]) { *w++ = 5; w = put_uleb(w, g_col[row]); }
    if (!near) { *w++ = 3; w = put_sleb(w, ls); }
    const u32 sp = (near ? (u32)(ls - lb) : (u32)(-lb)) + 13u;
    if (sp + lr * as > 255u) { *w++ = 2; w = put_uleb(w, as); *w++ = (u8)sp; }
    else *w++ = (u8)(sp + lr * as);
    return w;
}

static inline void pack_impl(int32_t lb, u32 lr, int compact_sleb)
{
    const __m512i pairs0 = _mm512_setr_epi32(0,16,1,17,2,18,3,19,4,20,5,21,6,22,7,23);
    const __m512i pairs1 = _mm512_setr_epi32(8,24,9,25,10,26,11,27,12,28,13,29,14,30,15,31);
    const u32 const_add_sub = ((255u - 13u) / lr) * lr;
    const u64 n = g_row_n;
    u8* w = g_prog;
    u32 marked = 1;
    g_rows_alone = 0;
    u64 i = 0;
    while (i < n)
    {
        const u32 left = (u32)(n - i);
        const __m512i col = _mm512_loadu_si512(g_col + i), flag = _mm512_loadu_si512(g_flags + i);
        const __m512i astep = _mm512_sub_epi32(_mm512_loadu_si512(g_row_off + i), _mm512_loadu_si512(g_row_off + i - 1));
        const __m512i lstep = _mm512_sub_epi32(_mm512_loadu_si512(g_line + i), _mm512_loadu_si512(g_line + i - 1));
        const u32 marks = (u32)(_mm512_test_epi32_mask(lstep, lstep) | _mm512_test_epi32_mask(flag, all32(MARK)));
        const u32 toggles = (marks ^ (marks << 1 | marked)) & 0xffffu;
        const __mmask16 new_col = _mm512_cmpneq_epi32_mask(col, _mm512_loadu_si512(g_col + i - 1));
        const __mmask16 far_line = _mm512_cmpge_epu32_mask(_mm512_add_epi32(lstep, all32((u32)(-lb))), all32(lr));
        __m512i sp = _mm512_mask_mov_epi32(_mm512_add_epi32(lstep, all32((u32)(-lb) + 13u)), far_line, all32((u32)(-lb) + 13u));
        sp = _mm512_add_epi32(sp, _mm512_mullo_epi32(astep, all32(lr)));
        const __mmask16 far_addr = _mm512_cmpgt_epu32_mask(sp, all32(255));
        sp = _mm512_mask_sub_epi32(sp, far_addr, sp, all32(const_add_sub));
        const __mmask16 both_far = (__mmask16)(far_line & far_addr);
        const u32 alone = (u32)(_mm512_cmpgt_epu32_mask(sp, all32(255)) | _mm512_cmpgt_epu32_mask(col, all32(127)) |
                                _mm512_mask_cmpgt_epu32_mask(far_line, _mm512_add_epi32(lstep, all32(8192)), all32(16383)) |
                                (both_far & toggles));
        u32 take = (u32)__builtin_ctz(alone | 0x10000u);
        if (take > left) take = left;
        const __mmask16 taken = first_n(take);
        const __m512i lo = _mm512_ternarylogic_epi32(flag, _mm512_slli_epi32(col, 24),
                                                     _mm512_mask_mov_epi32(all32(0x00050006), both_far, all32(0x00050008)), 0xfe);
        __m512i hi;
        __m512i keep = _mm512_maskz_set1_epi32(taken, 0x80);
        keep = _mm512_mask_or_epi32(keep, (__mmask16)(toggles | both_far), keep, all32(0x01));
        keep = _mm512_mask_or_epi32(keep, _mm512_test_epi32_mask(flag, all32(OPCODE)), keep, all32(0x02));
        keep = _mm512_mask_or_epi32(keep, new_col, keep, all32(0x0c));
        keep = _mm512_mask_or_epi32(keep, (__mmask16)(far_addr & ~far_line), keep, all32(0x10));
        if (compact_sleb)
        {
            const __mmask16 sleb1 = _mm512_mask_cmple_epu32_mask(far_line, _mm512_add_epi32(lstep, all32(64)), all32(127));
            const __mmask16 sleb2 = (__mmask16)(far_line & ~sleb1);
            const __m512i two_b = _mm512_ternarylogic_epi32(_mm512_and_si512(_mm512_slli_epi32(lstep, 8), all32(0x7f00)),
                                                             _mm512_slli_epi32(lstep, 9), all32(0x7f0000), 0xf8);
            const __m512i one_b = _mm512_or_si512(_mm512_and_si512(_mm512_slli_epi32(lstep, 8), all32(0x7f00)), all32(0x03));
            __m512i adv = _mm512_mask_or_epi32(all32(8), sleb2, two_b, all32(0x8003));
            adv = _mm512_mask_mov_epi32(adv, sleb1, one_b);
            hi = _mm512_or_si512(adv, _mm512_slli_epi32(sp, 24));
            keep = _mm512_mask_or_epi32(keep, sleb1, keep, all32(0x30));
            keep = _mm512_mask_or_epi32(keep, sleb2, keep, all32(0x70));
        }
        else
        {
            const __m512i two_b = _mm512_ternarylogic_epi32(_mm512_and_si512(_mm512_slli_epi32(lstep, 8), all32(0x7f00)),
                                                             _mm512_slli_epi32(lstep, 9), all32(0x7f0000), 0xf8);
            hi = _mm512_or_si512(_mm512_mask_or_epi32(all32(8), far_line, two_b, all32(0x8003)), _mm512_slli_epi32(sp, 24));
            keep = _mm512_mask_or_epi32(keep, far_line, keep, all32(0x70));
        }
        const __m128i bytes = _mm512_maskz_cvtepi32_epi8(taken, keep);
        const u64 k0 = (u64)_mm_cvtsi128_si64(bytes), k1 = (u64)_mm_extract_epi64(bytes, 1);
        _mm512_storeu_si512(w, _mm512_maskz_compress_epi8(k0, _mm512_permutex2var_epi32(lo, pairs0, hi)));
        w += _mm_popcnt_u64(k0);
        _mm512_storeu_si512(w, _mm512_maskz_compress_epi8(k1, _mm512_permutex2var_epi32(lo, pairs1, hi)));
        w += _mm_popcnt_u64(k1);
        marked = (marks << 1 | marked) >> take & 1u;
        i += take;
        if (__builtin_expect((alone >> take & 1u) != 0 && take < left, 0))
        {
            w = pack_alone_param(w, i, marked, lb, lr);
            marked = g_line[i] != g_line[(int64_t)i - 1] || (g_flags[i] & MARK) != 0;
            i++;
        }
    }
    g_prog_bytes = (u32)(w - g_prog);
}

NOINL static void k_pack_base(void)    { pack_impl(-3, 14, 0); }
NOINL static void k_pack_m2_12(void)   { pack_impl(-2, 12, 1); }
NOINL static void k_pack_m1_10(void)   { pack_impl(-1, 10, 1); }
NOINL static void k_pack_m1_8(void)    { pack_impl(-1, 8,  1); }
NOINL static void k_pack_m1_6(void)    { pack_impl(-1, 6,  1); }
NOINL static void k_pack_0_8(void)     { pack_impl(0,  8,  1); }
NOINL static void k_pack_0_6(void)     { pack_impl(0,  6,  1); }

// --- 4b. Direct lbl_to_row mark_jump_targets (eliminates row_op[] and backward mop walk!) ---
static u32 *g_lbl_direct_row;
static u64 *g_cand_bits;
static u32  g_direct_hits;

static void prep_lbl_direct_row(void)
{
    memset(g_lbl_direct_row, 0xff, (1u << 19) * 4u);
    u32 cur_row = 0;
    for (u32 i = 0; i < g_op_n; i++)
    {
        while (cur_row < g_row_n && g_row_off[cur_row] < g_op_off[i]) cur_row++;
        if (g_op_len[i] == 0 && (g_op_arg[i] >> 31) == 0 && g_op_arg[i] < (1u << 19))
            g_lbl_direct_row[g_op_arg[i]] = cur_row;
    }
}

NOINL static void k_mark_jump_targets_direct(void)
{
    memcpy(g_flags, g_flags_orig, (size_t)g_row_n * 4u);
    u32 n_words = (g_row_n + 63u) >> 6;
    for (u32 i = 0; i < g_row_n; i += 16)
    {
        const __mmask16 open = _mm512_testn_epi32_mask(_mm512_loadu_si512(g_flags + i), all32(MARK));
        const __mmask16 eq = _mm512_mask_cmpeq_epi32_mask(open, _mm512_loadu_si512(g_line + i), _mm512_loadu_si512(g_line + i - 1));
        ((u16*)g_cand_bits)[i >> 4] = (u16)eq;
    }
    (void)n_words;
    u32 hits = 0;
    for (u32 i = 0; i < g_jmp_n; i += 16)
    {
        const __m512i lbl = _mm512_and_si512(_mm512_loadu_si512(g_jmp_lbl + i), all32(0x7ffff));
        const __m512i row = _mm512_mask_i32gather_epi32(all32(g_row_n), first_n(g_jmp_n - i), lbl, g_lbl_direct_row, 4);
        const __mmask16 valid = _mm512_cmplt_epu32_mask(row, all32(g_row_n));
        // Gather 32-bit cand_bits word and test bit (row & 31)
        const __m512i widx = _mm512_srli_epi32(row, 5);
        const __m512i word = _mm512_mask_i32gather_epi32(_mm512_setzero_si512(), valid, widx, (const u32*)g_cand_bits, 4);
        const __m512i bit = _mm512_sllv_epi32(all32(1), _mm512_and_si512(row, all32(31)));
        const __mmask16 hit = _mm512_mask_test_epi32_mask(valid, word, bit);
        if (__builtin_expect(hit != 0, 0))
        {
            _mm512_storeu_si512(g_reached + hits, _mm512_maskz_compress_epi32(hit, row));
            _mm512_storeu_si512(g_reached_from + hits, _mm512_maskz_compress_epi32(hit, _mm512_loadu_si512(g_jmp_pos + i)));
            hits += (u32)_mm_popcnt_u32(hit);
        }
    }
    for (u32 j = 0; j < hits; j++)
    {
        const u32 at = g_reached_from[j], row = g_reached[j];
        const u32 from = g_nl_before[at >> 6] + (u32)_mm_popcnt_u64(_bzhi_u64(g_nl_mask[at >> 6], at & 63)) + 1u;
        g_flags[row] |= (from != g_line[row]) ? MARK : 0u;
    }
    g_direct_hits = hits;
}

// --- 6. entries() baseline (ref4, u3, s3) vs compact lossless (ref2, u2, min-fbreg) ---
static const u64 kind_abbrev[8] = {7, 7, 8, 9, 10, 11, 0, 5};
static const u64 kind_typed[8]  = {~0ull, ~0ull, ~0ull, ~0ull, ~0ull, 0, 0, ~0ull};
static const u64 kind_bytes_b[8]= {11, 11, 13, 11, 13, 4, 1, 13};
static const u64 kind_bytes_c[8]= {8,  8,  10, 8,  10, 3, 1, 10}; // ref2(-2B), u2 idx(-1B), s2 fbreg(-1B)
static const u64 kind_named[8]  = {~0ull, ~0ull, ~0ull, ~0ull, ~0ull, 0, 0, ~0ull};
static const u64 in_reg[8]      = {0x55, 0x54, 0x51, 0x52, 0x58, 0x59, 0, 0};
static const u64 home_reg[8]    = {0x53, 0x5d, 0x5e, 0x5f, 0x5c, 0, 0, 0};
static u64 g_ev_info_b, g_ev_list_b, g_ev_rng_b, g_ev_lists_n, g_ev_rngs_n;

static inline __m512i load8(const u32* p) { return _mm512_cvtepu32_epi64(_mm256_loadu_si256((const __m256i*)p)); }
static inline __m512i leb3(__m512i x)
{
    const __m512i lo = _mm512_ternarylogic_epi64(_mm512_and_si512(x, _mm512_set1_epi64(0x7f)), _mm512_slli_epi64(x, 1), _mm512_set1_epi64(0x7f00), 0xf8);
    const __m512i hi = _mm512_ternarylogic_epi64(_mm512_slli_epi64(x, 2), _mm512_set1_epi64(0x7f0000), _mm512_set1_epi64(0x8080), 0xea);
    return _mm512_or_si512(lo, hi);
}
static inline __m512i leb2(__m512i x)
{
    return _mm512_ternarylogic_epi64(_mm512_or_si512(_mm512_and_si512(x, _mm512_set1_epi64(0x7f)), _mm512_set1_epi64(0x80)),
                                     _mm512_slli_epi64(x, 1), _mm512_set1_epi64(0x7f00), 0xf8);
}
static inline __m512i next8(u32 base) { return _mm512_add_epi64(_mm512_setr_epi64(0,1,2,3,4,5,6,7), _mm512_set1_epi64(base)); }
static inline __m512i pair3(__m512i f3, __m512i t3) { return _mm512_ternarylogic_epi64(_mm512_set1_epi64(4), _mm512_slli_epi64(f3, 8), _mm512_slli_epi64(t3, 32), 0xfe); }
static inline void store_rows(u64* ev, u64* od, __m512i a, __m512i b) { _mm512_store_si512(ev, _mm512_unpacklo_epi64(a, b)); _mm512_store_si512(od, _mm512_unpackhi_epi64(a, b)); }
static inline __m128i row16(const u64* ev, const u64* od, u32 j) { return _mm_load_si128((const __m128i*)(((j & 1u) ? od : ev) + (j & ~1u))); }

NOINL static void k_entries_base(void)
{
    u8 *w = g_out_info, *q = g_out_list, *r = g_out_rng;
    u32 lists = 0, ranges = 0;
    const __m512i ta = _mm512_loadu_si512(kind_abbrev), tt = _mm512_loadu_si512(kind_typed), tb = _mm512_loadu_si512(kind_bytes_b),
                  tn = _mm512_loadu_si512(kind_named), ti = _mm512_loadu_si512(in_reg), th = _mm512_loadu_si512(home_reg);
    const __m512i type8 = _mm512_set1_epi64((long long)(0x1234ull << 8));
    for (u32 i = 0; i < g_ev_n; i += 8)
    {
        const u32 count = g_ev_n - i < 8 ? g_ev_n - i : 8;
        const __mmask8 in = (__mmask8)_bzhi_u32(0xff, count);
        const __m512i k = _mm512_mask_mov_epi64(_mm512_set1_epi64(6), in, load8(g_ev_kind + i)), h = load8(g_ev_home + i);
        const __mmask8 is_mem = _mm512_cmpeq_epi64_mask(k, _mm512_set1_epi64(1)), is_param = _mm512_cmplt_epu64_mask(k, _mm512_set1_epi64(2)),
                       is_func = _mm512_cmpeq_epi64_mask(k, _mm512_set1_epi64(7));
        const __mmask8 has_list = (__mmask8)(is_param | _mm512_cmpeq_epi64_mask(k, _mm512_set1_epi64(3)));
        const __mmask8 has_range = (__mmask8)(is_func | _mm512_cmpeq_epi64_mask(k, _mm512_set1_epi64(5)));
        const __m512i r3 = leb3(_mm512_maskz_expand_epi64(has_range, next8(ranges)));
        const __m512i l3 = leb3(_mm512_maskz_expand_epi64(has_list, next8(lists)));
        const __m512i s3 = leb3(_mm512_and_si512(h, _mm512_set1_epi64(0x1fffff)));
        const __m512i typed = _mm512_or_si512(type8, _mm512_slli_epi64(leb3(load8(g_ev_line + i)), 40));
        const __m512i first = _mm512_or_si512(_mm512_permutexvar_epi64(k, ta),
                                              _mm512_ternarylogic_epi64(_mm512_permutexvar_epi64(k, tt), typed,
                                                                        _mm512_maskz_slli_epi64((__mmask8)(has_range & ~is_func), r3, 8), 0xea));
        __m512i second = _mm512_or_si512(_mm512_slli_epi64(s3, 16), _mm512_set1_epi64(0x9104));
        second = _mm512_mask_mov_epi64(second, has_list, l3);
        second = _mm512_mask_or_epi64(second, is_func, r3, _mm512_set1_epi64(0x9c01000000ll));
        u64 ev[8] __attribute__((aligned(64))), od[8] __attribute__((aligned(64))), bs[8] __attribute__((aligned(64))), nm[8] __attribute__((aligned(64)));
        store_rows(ev, od, first, second);
        _mm512_store_si512(bs, _mm512_permutexvar_epi64(k, tb));
        _mm512_store_si512(nm, _mm512_permutexvar_epi64(k, tn));
#pragma clang loop unroll(full)
        for (u32 j = 0; j < 8; j++)
        {
            if (__builtin_expect(j == count, 0)) break;
            const u32 id = g_ev_name[i + j];
            _mm_storeu_si128((__m128i*)w, row16(ev, od, j));
            _mm512_storeu_si512(w + bs[j], _mm512_loadu_si512(g_name_text + g_name_at[id]));
            w += bs[j] + ((g_name_len[id] + 1) & nm[j]);
        }
        if (has_list != 0)
        {
            const __m512i st3 = leb3(load8(g_ev_start + i)), sr3 = leb3(load8(g_ev_store + i)), ed3 = leb3(load8(g_ev_end + i));
            const __m512i len1 = _mm512_set1_epi64(1ll << 56);
            const __m512i a = _mm512_or_si512(pair3(st3, sr3), len1);
            const __m512i ar = _mm512_permutexvar_epi64(_mm512_mask_srli_epi64(_mm512_srli_epi64(h, 8), is_mem, h, 24), ti);
            const __m512i bp = pair3(sr3, ed3);
            const __m512i b = _mm512_mask_or_epi64(_mm512_or_si512(bp, len1), is_mem, bp, _mm512_set1_epi64(4ll << 56));
            const __m512i bl = _mm512_mask_or_epi64(_mm512_permutexvar_epi64(h, th), is_mem, _mm512_slli_epi64(s3, 8), _mm512_set1_epi64(0x91));
            const __m512i bat = _mm512_maskz_mov_epi64(is_param, _mm512_set1_epi64(9));
            const __m512i ln = _mm512_mask_add_epi64(_mm512_add_epi64(bat, _mm512_set1_epi64(10)), is_mem, bat, _mm512_set1_epi64(13));
            u64 ae[8] __attribute__((aligned(64))), ao[8] __attribute__((aligned(64))), be[8] __attribute__((aligned(64))),
                bo[8] __attribute__((aligned(64))), at[8] __attribute__((aligned(64))), sz[8] __attribute__((aligned(64)));
            store_rows(ae, ao, _mm512_maskz_compress_epi64(has_list, a), _mm512_maskz_compress_epi64(has_list, ar));
            store_rows(be, bo, _mm512_maskz_compress_epi64(has_list, b), _mm512_maskz_compress_epi64(has_list, bl));
            _mm512_store_si512(at, _mm512_maskz_compress_epi64(has_list, bat));
            _mm512_store_si512(sz, _mm512_maskz_compress_epi64(has_list, ln));
            const u32 c = (u32)_mm_popcnt_u32(has_list);
            for (u32 j = 0; j < c; j++)
            {
                _mm_storeu_si128((__m128i*)q, row16(ae, ao, j));
                _mm_storeu_si128((__m128i*)(q + at[j]), row16(be, bo, j));
                g_out_list_at[lists + j] = (u32)(q - g_out_list);
                q += sz[j];
            }
            lists += c;
        }
        const __m512i ends = pair3(leb3(load8(g_ev_store + i)), leb3(load8(g_ev_end + i)));
        _mm512_storeu_si512(r, _mm512_maskz_compress_epi64(has_range, ends));
        _mm256_storeu_si256((__m256i*)(g_out_rng_at + ranges), _mm512_cvtepi64_epi32(_mm512_slli_epi64(next8(ranges), 3)));
        const u32 c = (u32)_mm_popcnt_u32(has_range);
        r += 8 * c;
        ranges += c;
    }
    g_ev_info_b = (u64)(w - g_out_info);
    g_ev_list_b = (u64)(q - g_out_list) + 4ull * lists;
    g_ev_rng_b  = (u64)(r - g_out_rng)  + 4ull * ranges;
    g_ev_lists_n = lists;
    g_ev_rngs_n  = ranges;
    g_ev_bytes_out = g_ev_info_b + g_ev_list_b + g_ev_rng_b;
}

NOINL static void k_entries_compact(void)
{
    u8 *w = g_out_info, *q = g_out_list, *r = g_out_rng;
    u32 lists = 0, ranges = 0;
    const __m512i ta = _mm512_loadu_si512(kind_abbrev), tt = _mm512_loadu_si512(kind_typed), tb = _mm512_loadu_si512(kind_bytes_c),
                  tn = _mm512_loadu_si512(kind_named), ti = _mm512_loadu_si512(in_reg), th = _mm512_loadu_si512(home_reg);
    const __m512i type8 = _mm512_set1_epi64((long long)(0x1234ull << 8)); // 2B ref2!
    for (u32 i = 0; i < g_ev_n; i += 8)
    {
        const u32 count = g_ev_n - i < 8 ? g_ev_n - i : 8;
        const __mmask8 in = (__mmask8)_bzhi_u32(0xff, count);
        const __m512i k = _mm512_mask_mov_epi64(_mm512_set1_epi64(6), in, load8(g_ev_kind + i)), h = load8(g_ev_home + i);
        const __mmask8 is_mem = _mm512_cmpeq_epi64_mask(k, _mm512_set1_epi64(1)), is_param = _mm512_cmplt_epu64_mask(k, _mm512_set1_epi64(2)),
                       is_func = _mm512_cmpeq_epi64_mask(k, _mm512_set1_epi64(7));
        const __mmask8 is_fbreg_die = (__mmask8)(_mm512_cmpeq_epi64_mask(k, _mm512_set1_epi64(2)) | _mm512_cmpeq_epi64_mask(k, _mm512_set1_epi64(4)));
        const __mmask8 has_list = (__mmask8)(is_param | _mm512_cmpeq_epi64_mask(k, _mm512_set1_epi64(3)));
        const __mmask8 has_range = (__mmask8)(is_func | _mm512_cmpeq_epi64_mask(k, _mm512_set1_epi64(5)));
        const __m512i r2 = leb2(_mm512_maskz_expand_epi64(has_range, next8(ranges)));
        const __m512i l2 = leb2(_mm512_maskz_expand_epi64(has_list, next8(lists)));
        const __m512i s_raw = _mm512_and_si512(h, _mm512_set1_epi64(0x1fffff));
        const __m512i s_s1 = _mm512_and_si512(s_raw, _mm512_set1_epi64(0x7f));
        const __mmask8 is_s1 = _mm512_cmple_epu64_mask(_mm512_and_si512(_mm512_add_epi64(s_raw, _mm512_set1_epi64(64)), _mm512_set1_epi64(0x1fffff)), _mm512_set1_epi64(127));
        const __m512i s2 = leb2(s_raw);
        const __m512i typed = _mm512_or_si512(type8, _mm512_slli_epi64(leb3(load8(g_ev_line + i)), 24));
        const __m512i fb_expr2 = _mm512_or_si512(_mm512_slli_epi64(s2, 16), _mm512_set1_epi64(0x9103));
        const __m512i fb_expr1 = _mm512_or_si512(_mm512_slli_epi64(s_s1, 16), _mm512_set1_epi64(0x9102));
        __m512i tail = _mm512_mask_mov_epi64(fb_expr2, is_s1, fb_expr1);
        tail = _mm512_mask_mov_epi64(tail, has_list, l2);
        tail = _mm512_mask_or_epi64(tail, is_func, r2, _mm512_set1_epi64(0x9c010000ll));
        const __m512i first = _mm512_or_si512(_mm512_permutexvar_epi64(k, ta),
                                              _mm512_ternarylogic_epi64(_mm512_permutexvar_epi64(k, tt), _mm512_or_si512(typed, _mm512_slli_epi64(tail, 48)),
                                                                        _mm512_maskz_slli_epi64((__mmask8)(has_range & ~is_func), r2, 8), 0xea));
        const __m512i second = _mm512_srli_epi64(tail, 16);
        __m512i bvec = _mm512_permutexvar_epi64(k, tb);
        bvec = _mm512_mask_sub_epi64(bvec, (__mmask8)(is_fbreg_die & is_s1), bvec, _mm512_set1_epi64(1));
        u64 ev[8] __attribute__((aligned(64))), od[8] __attribute__((aligned(64))), bs[8] __attribute__((aligned(64))), nm[8] __attribute__((aligned(64)));
        store_rows(ev, od, first, second);
        _mm512_store_si512(bs, bvec);
        _mm512_store_si512(nm, _mm512_permutexvar_epi64(k, tn));
#pragma clang loop unroll(full)
        for (u32 j = 0; j < 8; j++)
        {
            if (__builtin_expect(j == count, 0)) break;
            const u32 id = g_ev_name[i + j];
            _mm_storeu_si128((__m128i*)w, row16(ev, od, j));
            _mm512_storeu_si512(w + bs[j], _mm512_loadu_si512(g_name_text + g_name_at[id]));
            w += bs[j] + ((g_name_len[id] + 1) & nm[j]);
        }
        if (has_list != 0)
        {
            const __m512i st3 = leb3(load8(g_ev_start + i)), sr3 = leb3(load8(g_ev_store + i)), ed3 = leb3(load8(g_ev_end + i));
            const __m512i len1 = _mm512_set1_epi64(1ll << 56);
            const __m512i a = _mm512_or_si512(pair3(st3, sr3), len1);
            const __m512i ar = _mm512_permutexvar_epi64(_mm512_mask_srli_epi64(_mm512_srli_epi64(h, 8), is_mem, h, 24), ti);
            const __m512i bp = pair3(sr3, ed3);
            const __m512i mem_len = _mm512_mask_mov_epi64(_mm512_set1_epi64(3ll << 56), is_s1, _mm512_set1_epi64(2ll << 56));
            const __m512i b = _mm512_mask_or_epi64(_mm512_or_si512(bp, len1), is_mem, bp, mem_len);
            const __m512i fb_s = _mm512_mask_mov_epi64(s2, is_s1, s_s1);
            const __m512i bl = _mm512_mask_or_epi64(_mm512_permutexvar_epi64(h, th), is_mem, _mm512_slli_epi64(fb_s, 8), _mm512_set1_epi64(0x91));
            const __m512i bat = _mm512_maskz_mov_epi64(is_param, _mm512_set1_epi64(9));
            const __m512i msz = _mm512_mask_mov_epi64(_mm512_set1_epi64(12), is_s1, _mm512_set1_epi64(11));
            const __m512i ln = _mm512_mask_add_epi64(_mm512_add_epi64(bat, _mm512_set1_epi64(10)), is_mem, bat, msz);
            u64 ae[8] __attribute__((aligned(64))), ao[8] __attribute__((aligned(64))), be[8] __attribute__((aligned(64))),
                bo[8] __attribute__((aligned(64))), at[8] __attribute__((aligned(64))), sz[8] __attribute__((aligned(64)));
            store_rows(ae, ao, _mm512_maskz_compress_epi64(has_list, a), _mm512_maskz_compress_epi64(has_list, ar));
            store_rows(be, bo, _mm512_maskz_compress_epi64(has_list, b), _mm512_maskz_compress_epi64(has_list, bl));
            _mm512_store_si512(at, _mm512_maskz_compress_epi64(has_list, bat));
            _mm512_store_si512(sz, _mm512_maskz_compress_epi64(has_list, ln));
            const u32 c = (u32)_mm_popcnt_u32(has_list);
            for (u32 j = 0; j < c; j++)
            {
                _mm_storeu_si128((__m128i*)q, row16(ae, ao, j));
                _mm_storeu_si128((__m128i*)(q + at[j]), row16(be, bo, j));
                g_out_list_at[lists + j] = (u32)(q - g_out_list);
                q += sz[j];
            }
            lists += c;
        }
        const __m512i ends = pair3(leb3(load8(g_ev_store + i)), leb3(load8(g_ev_end + i)));
        _mm512_storeu_si512(r, _mm512_maskz_compress_epi64(has_range, ends));
        _mm256_storeu_si256((__m256i*)(g_out_rng_at + ranges), _mm512_cvtepi64_epi32(_mm512_slli_epi64(next8(ranges), 3)));
        const u32 c = (u32)_mm_popcnt_u32(has_range);
        r += 8 * c;
        ranges += c;
    }
    g_ev_info_b = (u64)(w - g_out_info);
    g_ev_list_b = (u64)(q - g_out_list) + 4ull * lists;
    g_ev_rng_b  = (u64)(r - g_out_rng)  + 4ull * ranges;
    g_ev_lists_n = lists;
    g_ev_rngs_n  = ranges;
    g_ev_bytes_out = g_ev_info_b + g_ev_list_b + g_ev_rng_b;
}

// --- 7. Realistic used-type graph emission (sqlite3.c shape: structs+members, enums+enumerators, typedefs, derived) ---
typedef struct MockTypeNode { u8 kind; u8 nlen; u16 aux; u32 ref; u32 off_or_sz; char name[24]; } MockTypeNode;
static MockTypeNode *g_types;
static u32 g_types_n;
static u64 g_types_bytes;

static void init_mock_types(void)
{
    // Sized generously to match/exceed sqlite3.c used-type DIE count (~6,500 DIEs: 20 base, 350 structs, 4200 members, 60 enums, 500 enumerators, 400 typedefs, 1000 derived)
    g_types_n = 6530;
    g_types = (MockTypeNode*)calloc(g_types_n, sizeof(MockTypeNode));
    u32 idx = 0;
    for (u32 i = 0; i < 20; i++, idx++) { g_types[idx] = (MockTypeNode){ 0, 8, 8, 0, 8, "int64_t" }; }
    for (u32 i = 0; i < 350; i++)
    {
        g_types[idx++] = (MockTypeNode){ 1, 10, 12, 0, 64 + i * 8, "sqlite3_s" };
        for (u32 m = 0; m < 12; m++)
            g_types[idx++] = (MockTypeNode){ 2, 9, 0, (m * 7 + i) & 1023u, m * 8u, "zMemName" };
    }
    for (u32 i = 0; i < 60; i++)
    {
        g_types[idx++] = (MockTypeNode){ 3, 9, 8, 4, 4, "SqlEnumE" };
        for (u32 e = 0; e < 8; e++)
            g_types[idx++] = (MockTypeNode){ 4, 12, 0, 0, e, "SQLITE_ENUM" };
    }
    for (u32 i = 0; i < 400; i++) g_types[idx++] = (MockTypeNode){ 5, 11, 0, i & 1023u, 0, "SqliteType" };
    while (idx < g_types_n) { const u32 ref = idx & 2047u; g_types[idx++] = (MockTypeNode){ 6, 0, 0, ref, 8, "" }; }
}

static inline void types_emit_impl(int ref2)
{
    u8* w = g_out_info;
    const u32 rsz = ref2 ? 2u : 4u;
    for (u32 i = 0; i < g_types_n; i++)
    {
        const MockTypeNode* t = &g_types[i];
        *w++ = (u8)(20u + t->kind);
        if (t->kind == 2 || t->kind == 5 || t->kind == 6)
        {
            if (ref2) { u16 r = (u16)t->ref; memcpy(w, &r, 2); }
            else { u32 r = t->ref; memcpy(w, &r, 4); }
            w += rsz;
        }
        if (t->kind == 1 || t->kind == 2 || t->kind == 3 || t->kind == 4)
        {
            if (ref2 && t->off_or_sz < 256u) { *w++ = (u8)t->off_or_sz; }
            else { w = put_uleb(w, t->off_or_sz); }
        }
        if (t->nlen)
        {
            memcpy(w, t->name, (size_t)t->nlen + 1u);
            w += (size_t)t->nlen + 1u;
        }
    }
    g_types_bytes = (u64)(w - g_out_info);
}

NOINL static void k_types_base(void)    { types_emit_impl(0); }
NOINL static void k_types_compact(void) { types_emit_impl(1); }

int main(int argc, char** argv)
{
    if (argc < 2) { fprintf(stderr, "usage: %s DUMP_DIR\n", argv[0]); return 2; }
    const char* dir = argv[1];
    u64 sz = 0;
    g_src = (u8*)read_file(dir, "src.bin", &g_src_len);
    g_blocks = (u32)((g_src_len + 63u) / 64u);
    g_blocks = (g_blocks + 63u) & ~63u;

    g_op_off = (u32*)read_file(dir, "op_offset.bin", &sz);
    g_op_n = (u32)(sz / 4u);
    g_op_len = (u32*)read_file(dir, "op_length.bin", &sz);
    g_op_pos = (u32*)read_file(dir, "op_position.bin", &sz);
    g_op_arg = (u32*)read_file(dir, "op_arg.bin", &sz);
    g_rfl_pairs = (u32*)read_file(dir, "row_flags.bin", &sz);
    g_rfl_n = (u32)(sz / 8u);

    u32 oob_pos = 0;
    for (u32 i = 0; i < g_op_n; i++)
    {
        if (g_op_pos[i] >= g_src_len) { g_op_pos[i] = 0u; oob_pos++; }
    }

    g_op_len8 = (u8*)aligned_alloc(64, ((g_op_n + 64u) & ~63u));
    for (u32 i = 0; i < g_op_n; i++) g_op_len8[i] = (u8)g_op_len[i];

    const u32 max_r = g_op_n + 64u;
    g_row_off = (u32*)calloc(max_r + 32u, 4u) + 16u;
    g_row_pos = (u32*)calloc(max_r + 32u, 4u) + 16u;
    g_row_op  = (u32*)calloc(max_r + 32u, 4u) + 16u;
    g_line    = (u32*)calloc(max_r + 32u, 4u) + 16u;
    g_col     = (u32*)calloc(max_r + 32u, 4u) + 16u;
    g_flags   = (u32*)calloc(max_r + 32u, 4u) + 16u;
    g_flags_orig = (u32*)calloc(max_r + 32u, 4u) + 16u;
    g_jmp_pos = (u32*)calloc(max_r + 32u, 4u) + 16u;
    g_jmp_lbl = (u32*)calloc(max_r + 32u, 4u) + 16u;
    g_cand    = (u32*)calloc(max_r + 32u, 4u) + 16u;
    g_lbl_row = (u32*)calloc(1u << 19, 4u);
    g_lbl_direct_row = (u32*)calloc(1u << 19, 4u);
    g_cand_bits = (u64*)calloc((max_r >> 6) + 16u, 8u);
    g_reached = (u32*)calloc(max_r + 32u, 4u) + 16u;
    g_reached_from = (u32*)calloc(max_r + 32u, 4u) + 16u;
    g_nl_mask   = (u64*)calloc(g_blocks + 128u, 8u);
    g_nl_before = (u32*)calloc(g_blocks + 128u, 4u);
    g_nl_start  = (u32*)calloc(g_blocks + 128u, 4u);
    g_prog      = (u8*)malloc(12ull * max_r);

    g_ev_kind  = (u32*)read_file(dir, "ev_kind.bin", &sz);
    g_ev_n     = (u32)(sz / 4u);
    g_ev_name  = (u32*)read_file(dir, "ev_name.bin", &sz);
    g_ev_line  = (u32*)read_file(dir, "ev_line.bin", &sz);
    g_ev_home  = (u32*)read_file(dir, "ev_home.bin", &sz);
    g_ev_start = (u32*)read_file(dir, "ev_start.bin", &sz);
    g_ev_store = (u32*)read_file(dir, "ev_store.bin", &sz);
    g_ev_end   = (u32*)read_file(dir, "ev_end.bin", &sz);
    g_name_text= (u8*)read_file(dir, "name_text.bin", &sz);
    g_name_at  = (u32*)read_file(dir, "name_at.bin", &sz);
    g_name_len = (u32*)read_file(dir, "name_len.bin", &sz);
    g_out_info = (u8*)malloc(8u << 20);
    g_out_list = (u8*)malloc(4u << 20);
    g_out_rng  = (u8*)malloc(2u << 20);
    g_out_list_at = (u32*)malloc(1u << 20);
    g_out_rng_at  = (u32*)malloc(1u << 20);
    init_mock_types();

    g_line[-1] = 1;
    g_col[-1] = 0;
    g_row_off[-1] = 0;

    PerfGroup pg;
    perf_init(&pg);

    printf("Loaded real sqlite3.c engine stream: src=%llu B (%u blocks), mops=%u (oob_pos=%u), events=%u\n",
           (unsigned long long)g_src_len, g_blocks, g_op_n, oob_pos, g_ev_n);

    k_newline_index_full();
    k_find_rows_standalone();
    for (u32 f = 0; f < g_rfl_n; f++)
    {
        u32 target = g_rfl_pairs[2 * f], fl = g_rfl_pairs[2 * f + 1];
        u32 lo = 0, hi = g_row_n;
        while (lo < hi) { u32 m = lo + (hi - lo) / 2u; if (g_row_off[m] < target) lo = m + 1u; else hi = m; }
        if (lo < g_row_n && g_row_off[lo] == target) g_flags_orig[lo] |= fl;
    }
    prep_lbl_direct_row();

    bench_kernel_u32(&pg, "1a. newline_index_full",    k_newline_index_full,  &g_blocks,    "blocks");
    bench_kernel_u32(&pg, "2a. find_rows_standalone",  k_find_rows_standalone, &g_row_n,    "rows");
    bench_kernel_u32(&pg, "2b. find_rows_fused_inc",   k_find_rows_fused_inc,  &g_row_n,    "rows");
    k_find_rows_standalone();
    bench_kernel_u32(&pg, "3a. lines_win16",           k_lines_win16,         &g_rounds,    "rounds");
    bench_kernel_u32(&pg, "3b. lines_win32",           k_lines_win32,         &g_rounds,    "rounds");
    bench_kernel_u32(&pg, "3c. lines_win32_cached",    k_lines_win32_cached,  &g_reloads,   "reloads");
    bench_kernel_u32(&pg, "4a. mark_jump_targets_wlk", k_mark_jump_targets,   &g_jmp_n,     "jumps");
    bench_kernel_u32(&pg, "4b. mark_jump_targets_dir", k_mark_jump_targets_direct, &g_direct_hits, "hits");
    bench_kernel_u32(&pg, "5a. pack_base(-3,14,2B)",   k_pack_base,           &g_prog_bytes,"bytes");
    printf("    pack_base(-3,14)  rows_alone=%u\n", g_rows_alone);
    bench_kernel_u32(&pg, "5b. pack_m2_12(1B_SLEB)",   k_pack_m2_12,          &g_prog_bytes,"bytes");
    printf("    pack_m2_12        rows_alone=%u\n", g_rows_alone);
    bench_kernel_u32(&pg, "5c. pack_m1_10(1B_SLEB)",   k_pack_m1_10,          &g_prog_bytes,"bytes");
    printf("    pack_m1_10        rows_alone=%u\n", g_rows_alone);
    bench_kernel_u32(&pg, "5d. pack_m1_8(1B_SLEB)",    k_pack_m1_8,           &g_prog_bytes,"bytes");
    printf("    pack_m1_8         rows_alone=%u\n", g_rows_alone);
    bench_kernel_u32(&pg, "5e. pack_m1_6(1B_SLEB)",    k_pack_m1_6,           &g_prog_bytes,"bytes");
    printf("    pack_m1_6         rows_alone=%u\n", g_rows_alone);
    bench_kernel_u32(&pg, "5f. pack_0_8(1B_SLEB)",     k_pack_0_8,            &g_prog_bytes,"bytes");
    printf("    pack_0_8          rows_alone=%u\n", g_rows_alone);
    bench_kernel_u32(&pg, "5g. pack_0_6(1B_SLEB)",     k_pack_0_6,            &g_prog_bytes,"bytes");
    printf("    pack_0_6          rows_alone=%u\n", g_rows_alone);
    bench_kernel_u64(&pg, "6a. entries_base(r4,u3,s3)",k_entries_base,        &g_ev_bytes_out,"bytes");
    printf("    entries_base:    info=%llu list=%llu (%llu) rng=%llu (%llu)\n",
           (unsigned long long)g_ev_info_b, (unsigned long long)g_ev_list_b, (unsigned long long)g_ev_lists_n,
           (unsigned long long)g_ev_rng_b, (unsigned long long)g_ev_rngs_n);
    bench_kernel_u64(&pg, "6b. entries_compact(r2,u2)",k_entries_compact,     &g_ev_bytes_out,"bytes");
    printf("    entries_compact: info=%llu list=%llu (%llu) rng=%llu (%llu)\n",
           (unsigned long long)g_ev_info_b, (unsigned long long)g_ev_list_b, (unsigned long long)g_ev_lists_n,
           (unsigned long long)g_ev_rng_b, (unsigned long long)g_ev_rngs_n);
    bench_kernel_u64(&pg, "7a. types_emit_base(r4)",   k_types_base,          &g_types_bytes,"bytes");
    bench_kernel_u64(&pg, "7b. types_emit_compact(r2)",k_types_compact,       &g_types_bytes,"bytes");
    return 0;
}
