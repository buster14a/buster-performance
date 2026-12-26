// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Underwork for the 220-input directory case only. Not a compiler.
// Run exclusively in an expendable output directory with regular input
// files, as in the measurement commands. The outputs are deliberately bad.
// Kind 0 opens only. 1/2 transfer one byte in each direction. 3/4 issue
// one large read and write one byte. 2/4 leave closing to process exit.
// 5 creates a new file, with just the one byte. No asynchronous operations.
#define _GNU_SOURCE
#include <sys/syscall.h>
#include <fcntl.h>
#include <stdint.h>
#include <stddef.h>

static inline long call(long which, long x, long y, long z)
{
    long r;
    __asm__ volatile ("syscall" : "=a"(r) : "a"(which), "D"(x), "S"(y), "d"(z)
                      : "rcx", "r11", "memory", "cc");
    return r;
}

static __attribute__((noreturn)) void stop(long code)
{
    (void)call(SYS_exit, code, 0, 0);
    __builtin_unreachable();
}

static inline void done(long fd)
{
#if BUSTER_MINIO != 2 && BUSTER_MINIO != 4
    if (call(SYS_close, fd, 0, 0))
    {
        stop(11);
    }
#else
    (void)fd;
#endif
}

__attribute__((noreturn, used)) static void measure(uintptr_t argc, char** argv)
{
    const char* previous = NULL;
    unsigned split = 0u;
    unsigned files = 0u;
    long dir = AT_FDCWD;
    for (uintptr_t i = 1u; i < argc; ++i)
    {
        char* path = argv[i];
        if (path[0] != '-')
        {
            unsigned n = 0u;
            while (path[n])
            {
                ++n;
            }
            if (n >= 3u && path[n - 1u] == 'c' && path[n - 2u] == '.')
            {
                unsigned start = n;
                while (start && path[start - 1u] != '/')
                {
                    --start;
                }
                if (!start || ++files > 220u)
                {
                    stop(12);
                }
                if (split == 0u && i + 1u < argc)
                {
                    split = start;
                    const char c = path[split];
                    path[split] = 0;
                    dir = call(SYS_open, (long)path, O_PATH | O_DIRECTORY, 0);
                    path[split] = c;
                    previous = path;
                    if (dir < 0)
                    {
                        stop(13);
                    }
                }
                else if (split)
                {
                    unsigned j = 0u;
                    while (j < split && path[j] == previous[j])
                    {
                        ++j;
                    }
                    if (j != split || start != split)
                    {
                        stop(14);
                    }
                }

                const long in = call(SYS_openat, dir, (long)(path + split), O_RDONLY);
                if (in < 0)
                {
                    stop(15);
                }
#if BUSTER_MINIO > 0
                unsigned char buffer[BUSTER_MINIO <= 2 ? 1u : 32768u];
                const long got = call(SYS_read, in, (long)buffer, sizeof(buffer));
                if (got <= 0 || (sizeof(buffer) != 1 && got == (long)sizeof(buffer)))
                {
                    stop(16);
                }
#endif
                done(in);
                path[n - 1u] = 'o';
                int flags = O_WRONLY | O_NOFOLLOW;
#if BUSTER_MINIO == 5
                flags |= O_CREAT | O_EXCL;
#endif
                const long out = call(SYS_open, (long)(path + start), flags, 0600);
                if (out < 0)
                {
                    stop(17);
                }
#if BUSTER_MINIO != 0
                if (call(SYS_write, out, (long)buffer, 1) != 1)
                {
                    stop(18);
                }
#endif
                done(out);
            }
        }
    }
    stop(files == 1u || files == 220u ? 0 : 19);
}

__attribute__((naked, noreturn)) void _start(void)
{
    __asm__("mov (%rsp), %rdi\n"
            "lea 8(%rsp), %rsi\n"
            "and $-16, %rsp\n"
            "call measure");
}
