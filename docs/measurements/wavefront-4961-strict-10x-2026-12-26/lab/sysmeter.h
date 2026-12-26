// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Timing of raw system calls only. No path, address or contents are saved.
// Each execution ends with a small text row. This is a separate instrumented
// driver whose output hashes are checked. Compiler timings never use this.
enum Category
{
    InOpen, OutOpen, Close, Read, Write, Stat, Dir, MapAnon, MapFile, Unmap,
    Populate, Hint, Size, Range, Other, Kinds
};
static uint64_t io_row[Kinds * 4u + 4u];

static inline uint64_t io_clock(void)
{
    uint32_t lo, hi;
    __asm__ volatile ("lfence\nrdtsc\nlfence" : "=a"(lo), "=d"(hi) : : "memory");
    return (uint64_t)hi << 32 | lo;
}

__attribute__((noinline)) static void io_charge(long nr, long a1, long a2, long a3, long raw, uint64_t ticks)
{
    enum Category g = Other;
    uint64_t bytes = 0u;
    const bool failed = (uint64_t)raw >= (uint64_t)-4095L;
    switch (nr)
    {
        case SYS_openat:
            g = (a2 & (O_CREAT | O_WRONLY | O_RDWR)) ? OutOpen : InOpen;
            break;
        case SYS_close:
            g = Close;
            break;
        case SYS_read:
        case SYS_pread64:
            g = Read;
            bytes = failed ? 0u : (uint64_t)raw;
            break;
        case SYS_write:
        case SYS_writev:
        case SYS_pwrite64:
            g = Write;
            bytes = failed ? 0u : (uint64_t)raw;
            break;
        case SYS_getdents64:
            g = Dir;
            bytes = failed ? 0u : (uint64_t)raw;
            break;
        case SYS_stat:
        case SYS_fstat:
        case SYS_newfstatat:
        case SYS_statx:
        case SYS_fstatfs:
            g = Stat;
            break;
        case SYS_mmap:
            g = (a3 & MAP_ANONYMOUS) ? MapAnon : MapFile;
            bytes = failed ? 0u : (uint64_t)a1;
            break;
        case SYS_munmap:
            g = Unmap;
            bytes = failed ? 0u : (uint64_t)a1;
            break;
        case SYS_madvise:
            g = (a2 == 22 || a2 == 23) ? Populate : Hint;
            bytes = failed ? 0u : (uint64_t)a1;
            break;
        case SYS_ftruncate:
            g = Size;
            bytes = failed ? 0u : (uint64_t)a1;
            break;
        case SYS_process_madvise:
            g = Range;
            bytes = failed ? 0u : (uint64_t)raw;
            break;
        default:
            break;
    }
    uint64_t* c = io_row + g * 4u;
    ++c[0];
    c[1] += failed;
    c[2] += bytes;
    c[3] += ticks;
}

static inline long wf_sys_call3(long number, long a0, long a1, long a2)
{
    const uint64_t start = io_clock();
    const long result = io_raw3(number, a0, a1, a2);
    const uint64_t end = io_clock();
    io_charge(number, a1, a2, 0, result, end - start);
    return result;
}

static inline long wf_sys_call6(long number, long a0, long a1, long a2, long a3, long a4, long a5)
{
    const uint64_t start = io_clock();
    const long result = io_raw6(number, a0, a1, a2, a3, a4, a5);
    const uint64_t end = io_clock();
    io_charge(number, a1, a2, a3, result, end - start);
    return result;
}

static void io_finish(void)
{
    uint64_t low = UINT64_MAX;
    uint64_t total = 0;
    for (unsigned i = 0; i < 32; ++i)
    {
        const uint64_t start = io_clock();
        const uint64_t elapsed = io_clock() - start;
        if (elapsed < low)
        {
            low = elapsed;
        }
        total += elapsed;
    }
    io_row[Kinds * 4u + 2u] = low;
    io_row[Kinds * 4u + 3u] = total;
    char text[2048] = "io";
    size_t n = 2u;
    for (size_t i = 0u; i < sizeof(io_row) / sizeof(io_row[0]); ++i)
    {
        char digits[24];
        size_t used = 0;
        uint64_t v = io_row[i];
        do
        {
            digits[used++] = (char)('0' + v % 10);
            v /= 10;
        }
        while (v != 0u);
        text[n++] = '\t';
        while (used)
        {
            text[n++] = digits[--used];
        }
    }
    text[n++] = '\n';
    if (io_raw3(SYS_write, 2, (long)text, (long)n) != (long)n)
    {
        io_raw3(SYS_exit_group, 81, 0, 0);
    }
}
