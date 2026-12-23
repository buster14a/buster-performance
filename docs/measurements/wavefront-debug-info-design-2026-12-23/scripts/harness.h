// Inputs, buffers and the instruction count of the two prototypes (rows.c, entries.c). Not part of any product.
#pragma once
#include <fcntl.h>
#include <immintrin.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/ptrace.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>
#include <x86intrin.h>

typedef uint8_t u8;
typedef uint32_t u32;
typedef uint64_t u64;
#define NOINL __attribute__((noinline))

// A whole file, followed by at least 1 MiB of zeros, which the vector loops may read.
static void* read_file(const char* path, u64* size)
{
    const int fd = open(path, O_RDONLY);
    struct stat st;
    if (fd < 0 || fstat(fd, &st) != 0)
    {
        perror(path);
        exit(1);
    }
    *size = (u64)st.st_size;
    u8* const p = mmap(NULL, *size + (1u << 20), PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    u64 got = 0;
    while (got < *size)
    {
        const ssize_t r = pread(fd, p + got, *size - got, (off_t)got);
        if (r <= 0)
        {
            break;
        }
        got += (u64)r;
    }
    close(fd);
    return p;
}

__attribute__((unused)) static void* zeros(u64 size)
{
    return mmap(NULL, size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_POPULATE, -1, 0);
}

// The instructions `work` executes: a child runs it one step at a time between two signals.
static u64 count_steps(void (*work)(void))
{
    u64 count = 0;
    const pid_t pid = fork();
    if (pid == 0)
    {
        ptrace(PTRACE_TRACEME, 0, 0, 0);
        raise(SIGSTOP);
        work();
        raise(SIGUSR1);
        _exit(0);
    }
    int st = 0;
    waitpid(pid, &st, 0);
    while (ptrace(PTRACE_SINGLESTEP, pid, 0, 0) == 0)
    {
        waitpid(pid, &st, 0);
        if (WIFEXITED(st) || WIFSIGNALED(st) || (WIFSTOPPED(st) && WSTOPSIG(st) == SIGUSR1))
        {
            break;
        }
        count += 1;
    }
    kill(pid, SIGKILL);
    waitpid(pid, &st, 0);
    return count;
}

static void put_all(int fd, const void* data, u64 size)
{
    const u8* p = data;
    while (size != 0)
    {
        const ssize_t w = write(fd, p, size);
        if (w <= 0)
        {
            perror("write");
            exit(1);
        }
        p += w;
        size -= (u64)w;
    }
}
