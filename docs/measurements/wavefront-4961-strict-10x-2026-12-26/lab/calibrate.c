// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Linux x86-64 calibration, never a compiler. 0 exits immediately. 1 reads
// top-level sources. 2 and 3 overwrite existing temporary objects with zeros
// of their previous lengths, respectively retaining and releasing the pages.
// 4 writes just the first 64 bytes (no stat). 5 uses lseek to measure
// the length without copying a stat and writes the full size with pwrite.
// Use only with sample.c's private disposable tmpfs directory and NO_FILES=1.
// Supported argv are the pinned corpus command lines, ending in .c file(s)
// followed optionally by -o PATH.o. Never follows output symlinks.
#include <stdint.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <fcntl.h>

#if BUSTER_IO_KIND == 0
__attribute__((naked, noreturn)) void _start(void)
{
    __asm__("xor %edi, %edi\n"
            "mov $231, %eax\n"
            "syscall");
}
#else
static inline long raw(long nr, long a, long b, long c)
{
    long result;
    __asm__ volatile ("syscall" : "=a"(result) : "a"(nr), "D"(a), "S"(b), "d"(c) : "rcx", "r11", "memory", "cc");
    return result;
}

static __attribute__((noreturn)) void stop(long code)
{
    raw(SYS_exit_group, code, 0, 0);
    __builtin_unreachable();
}

static unsigned size(const char* s)
{
    unsigned n = 0u;
    while (s[n])
    {
        ++n;
    }
    return n;
}

static unsigned char scratch[65536];

#if BUSTER_IO_KIND >= 2
static const unsigned char zeros[65536];

static void write_same_size(const char* path)
{
    const unsigned n = size(path);
    if (n < 3u || path[n - 1u] != 'o' || path[n - 2u] != '.')
    {
        stop(72);
    }
    const long out = raw(SYS_open, (long)path, O_WRONLY | O_NOFOLLOW, 0);
#if BUSTER_IO_KIND == 4
    long left = 64;
#elif BUSTER_IO_KIND == 5
    long left = raw(SYS_lseek, out, 0, 2);
    if (left < 64)
    {
        stop(73);
    }
#else
    struct stat s;
    if (out < 0 || raw(SYS_fstat, out, (long)&s, 0) != 0 || !S_ISREG(s.st_mode) || s.st_size < 64 || s.st_nlink != 1)
    {
        stop(73);
    }
#if BUSTER_IO_KIND == 3
    if (raw(SYS_ftruncate, out, 0, 0) < 0)
    {
        stop(74);
    }
#endif
    long left = s.st_size;
#endif
    while (left)
    {
        const long count = left < (long)sizeof(zeros) ? left : (long)sizeof(zeros);
#if BUSTER_IO_KIND == 5
        long bytes;
        // Write the chunks starting at the end so we can also use the loop
        // counter as the offset. Every chunk comes from the same zero page.
        register long offset __asm__("r10") = left - count;
        __asm__ volatile ("syscall" : "=a"(bytes)
                         : "a"((long)SYS_pwrite64), "D"(out), "S"((long)zeros), "d"(count), "r"(offset)
                         : "rcx", "r11", "memory", "cc");
        if (bytes != count)
        {
            stop(75);
        }
#else
        const long bytes = raw(SYS_write, out, (long)zeros, count);
#endif
        if (bytes <= 0)
        {
            stop(75);
        }
        left -= bytes;
    }
    if (raw(SYS_close, out, 0, 0))
    {
        stop(76);
    }
}
#endif

__attribute__((noreturn, used)) static void measure(uintptr_t argc, char** argv)
{
    unsigned files = 0u;
    const unsigned end = argv[argc - 2u][0] == '-' && argv[argc - 2u][1] == 'o' && argv[argc - 2u][2] == 0
                             ? argc - 2u
                             : argc;
    for (unsigned index = 1u; index < end; ++index)
    {
        const char* file = argv[index];
        const unsigned n = size(file);
        if (n >= 3u && file[0] != '-' && file[n - 1u] == 'c' && file[n - 2u] == '.')
        {
            ++files;
            const long in = raw(SYS_open, (long)file, O_RDONLY, 0);
            long got;
            do
            {
                got = raw(SYS_read, in, (long)scratch, sizeof(scratch));
            }
            while (got == sizeof(scratch));
            if (got < 0 || raw(SYS_close, in, 0, 0))
            {
                stop(71);
            }
#if BUSTER_IO_KIND >= 2
            char rel[512];
            unsigned first = n;
            while (first && file[first - 1u] != '/')
            {
                --first;
            }
            if (n - first >= sizeof(rel))
            {
                stop(77);
            }
            for (unsigned j = first; j < n - 1u; ++j)
            {
                rel[j - first] = file[j];
            }
            rel[n - first - 1u] = 'o';
            rel[n - first] = 0;
            write_same_size(end == argc ? rel : argv[argc - 1u]);
#endif
        }
    }
    stop(files != 0u && (end == argc || files == 1u) ? 0 : 78);
}

__attribute__((naked, noreturn)) void _start(void)
{
    __asm__("mov (%rsp), %rdi\n"
            "lea 8(%rsp), %rsi\n"
            "and $-16, %rsp\n"
            "call measure");
}
#endif
