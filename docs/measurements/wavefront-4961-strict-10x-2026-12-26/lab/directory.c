// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Calibration only. Read top files through one directory descriptor at
// a time. Batch outputs are in cwd. Use only after the actual build in
// the private, disposable tmpfs directory. Never follows output symlinks.
// KIND 0 calls exit(0). 1 reads only. 2 writes just 64 B per existing file.
// 3 rewrites the complete file with zeros. 4 creates/truncates and writes
// just 64 B. 5 also writes 64 B but closes all descriptors on process exit
// or when a 256-file budget is reached. All work is synchronous.
#define _GNU_SOURCE
#include <sys/syscall.h>
#include <fcntl.h>
#include <stdint.h>

#if BUSTER_IO_KIND == 0
__attribute__((naked, noreturn)) void _start(void)
{
    __asm__("xor %edi, %edi\n"
            "mov $60, %eax\n"
            "syscall");
}
#else
static inline long raw(long nr, long a, long b, long c)
{
    long result;
    __asm__ volatile ("syscall" : "=a"(result) : "a"(nr), "D"(a), "S"(b), "d"(c) : "rcx", "r11", "memory", "cc");
    return result;
}

static inline long four(long nr, long a, long b, long c, long d)
{
    long result;
    register long last __asm__("r10") = d;
    __asm__ volatile ("syscall" : "=a"(result) : "a"(nr), "D"(a), "S"(b), "d"(c), "r"(last)
                      : "rcx", "r11", "memory", "cc");
    return result;
}

static __attribute__((noreturn)) void stop(long code)
{
    raw(SYS_exit, code, 0, 0);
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

static inline void done(long fd)
{
#if BUSTER_IO_KIND != 5
    if (raw(SYS_close, fd, 0, 0))
    {
        stop(71);
    }
#else
    (void)fd;
#endif
}

#if BUSTER_IO_KIND >= 2
static void write_probe(const char* path)
{
    const unsigned n = size(path);
    if (n < 3u || path[n - 1u] != 'o' || path[n - 2u] != '.')
    {
        stop(72);
    }
#if BUSTER_IO_KIND == 4
    const long out = raw(SYS_open, (long)path, O_WRONLY | O_NOFOLLOW | O_TRUNC | O_CREAT, 0600);
#else
    const long out = raw(SYS_open, (long)path, O_WRONLY | O_NOFOLLOW, 0);
#endif
#if BUSTER_IO_KIND == 3
    static const unsigned char zeros[4096];
    long left = raw(SYS_lseek, out, 0, 2);
    if (left < 64)
    {
        stop(73);
    }
    while (left)
    {
        long count = left < (long)sizeof(zeros) ? left : (long)sizeof(zeros);
        left -= count;
        if (four(SYS_pwrite64, out, (long)zeros, count, left) != count)
        {
            stop(74);
        }
    }
#else
    const uint64_t zeros[8] = { 0 };
    if (raw(SYS_write, out, (long)zeros, 64) != 64)
    {
        stop(74);
    }
#endif
    done(out);
}
#endif

__attribute__((noreturn, used)) static void measure(uintptr_t argc, char** argv)
{
    unsigned files = 0u;
    const unsigned end = argv[argc - 2u][0] == '-' && argv[argc - 2u][1] == 'o' && argv[argc - 2u][2] == 0
                             ? argc - 2u
                             : argc;
    const char* previous = 0;
    unsigned split = 0u;
    long dir = AT_FDCWD;
    for (unsigned index = 1u; index < end; ++index)
    {
        char* file = argv[index];
        const unsigned n = size(file);
        if (n >= 3u && file[0] != '-' && file[n - 1u] == 'c' && file[n - 2u] == '.')
        {
            ++files;
            unsigned first = n;
            while (first && file[first - 1u] != '/')
            {
                --first;
            }
            if (!first)
            {
                stop(75);
            }
            const char* input = file;
            if (end == argc)
            {
                unsigned i = 0;
                if (split == first)
                {
                    while (i < first && previous[i] == file[i])
                    {
                        ++i;
                    }
                }
                if (i != first)
                {
                    if (dir >= 0)
                    {
                        done(dir);
                    }
                    char saved = file[first];
                    file[first] = 0;
                    dir = raw(SYS_open, (long)file, O_PATH | O_DIRECTORY, 0);
                    file[first] = saved;
                    if (dir < 0)
                    {
                        stop(76);
                    }
                    previous = file;
                    split = first;
                }
                input += first;
            }
            const long in = raw(SYS_openat, dir, (long)input, O_RDONLY);
            unsigned char scratch[2048];
            long got;
            do
            {
                got = raw(SYS_read, in, (long)scratch, sizeof(scratch));
            }
            while (got == sizeof(scratch));
            if (got < 0)
            {
                stop(77);
            }
            done(in);
#if BUSTER_IO_KIND >= 2
            char rel[256];
            if (n - first >= sizeof(rel))
            {
                stop(78);
            }
            for (unsigned j = first; j < n - 1u; ++j)
            {
                rel[j - first] = file[j];
            }
            rel[n - first - 1u] = 'o';
            rel[n - first] = 0;
            write_probe(end == argc ? rel : argv[argc - 1u]);
#endif
#if BUSTER_IO_KIND == 5
            if ((files & 255u) == 0u && index + 1u < end)
            {
                if (raw(SYS_close_range, 3, 0xffffffffu, 0))
                {
                    stop(79);
                }
                dir = AT_FDCWD;
                split = 0u;
            }
#endif
        }
    }
    stop(files != 0u && (end == argc || files == 1u) ? 0 : 80);
}

__attribute__((naked, noreturn)) void _start(void)
{
    __asm__("mov (%rsp), %rdi\n"
            "lea 8(%rsp), %rsi\n"
            "and $-16, %rsp\n"
            "call measure");
}
#endif
