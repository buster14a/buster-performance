// childtime.c: an LD_PRELOAD library for wf_gen (PROTOCOL.md, B5). It writes one line for each program that wf_gen starts and waits for, and one for
// each of wf_gen's own processes: KIND TAB microseconds of CPU time. KIND is clang-compile, clang-link, gcc-compile, gcc-link, ours, run or self.
// Programs that wf_gen starts don't get the library themselves, so what clang starts is part of clang's time.
//
//   clang -O2 -shared -fPIC childtime.c -o childtime.so -ldl
//   CHILDTIME=out.tsv CHILDTIME_OURS=/path/to/driver LD_PRELOAD=./childtime.so wf_gen run ...
#define _GNU_SOURCE
#include <dlfcn.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/resource.h>
#include <sys/wait.h>
#include <unistd.h>

#define SLOTS 65536u

// Kinds by process ID, shared by a process and its children from before the first fork.
static unsigned char* kinds;

enum
{
    NONE,
    CLANG_COMPILE,
    CLANG_LINK,
    GCC_COMPILE,
    GCC_LINK,
    OURS,
    RUN,
    COUNT,
};

static const char* const names[COUNT] = { "self", "clang-compile", "clang-link", "gcc-compile", "gcc-link", "ours", "run" };

static void put(const char* kind, const struct rusage* use)
{
    const char* const path = getenv("CHILDTIME");
    const int fd = path != NULL ? open(path, O_WRONLY | O_CREAT | O_APPEND, 0644) : -1;
    if (fd >= 0)
    {
        char line[96];
        const long us = (use->ru_utime.tv_sec + use->ru_stime.tv_sec) * 1000000L + use->ru_utime.tv_usec + use->ru_stime.tv_usec;
        const int n = snprintf(line, sizeof(line), "%s\t%ld\n", kind, us);
        (void)!write(fd, line, (size_t)n);
        close(fd);
    }
}

static void at_end(void)
{
    struct rusage use;
    getrusage(RUSAGE_SELF, &use);
    put("self", &use);
}

__attribute__((constructor)) static void start(void)
{
    kinds = mmap(NULL, SLOTS * 64u, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    atexit(at_end);
}

int execvp(const char* file, char* const argv[])
{
    int (*real)(const char*, char* const[]) = (int (*)(const char*, char* const[]))dlsym(RTLD_NEXT, "execvp");
    const char* const ours = getenv("CHILDTIME_OURS");
    const char* const slash = strrchr(file, '/');
    const char* const base = slash != NULL ? slash + 1 : file;
    int compiles = 0;
    for (char* const* a = argv; *a != NULL; a += 1)
    {
        compiles |= strcmp(*a, "-c") == 0;
    }
    const int kind = ours != NULL && strcmp(file, ours) == 0 ? OURS : strncmp(base, "clang", 5) == 0 ? (compiles ? CLANG_COMPILE : CLANG_LINK) : strncmp(base, "gcc", 3) == 0 ? (compiles ? GCC_COMPILE : GCC_LINK) : RUN;
    kinds[(unsigned)getpid() % (SLOTS * 64u)] = (unsigned char)kind;
    unsetenv("LD_PRELOAD");
    return real(file, argv);
}

pid_t waitpid(pid_t pid, int* status, int options)
{
    struct rusage use;
    const pid_t got = wait4(pid, status, options, &use);
    if (got > 0)
    {
        const int kind = kinds[(unsigned)got % (SLOTS * 64u)];
        if (kind != NONE)
        {
            put(names[kind], &use);
        }
    }
    return got;
}

// wf_gen's jobs end with _exit, which runs no atexit function.
void _exit(int status)
{
    void (*real)(int) = (void (*)(int))dlsym(RTLD_NEXT, "_exit");
    if (kinds[(unsigned)getpid() % (SLOTS * 64u)] == NONE)
    {
        at_end();
    }
    real(status);
    __builtin_unreachable();
}
