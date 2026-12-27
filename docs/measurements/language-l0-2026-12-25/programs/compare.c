// Check sanitized original bodies in child processes. A sanitizer report
// marks an input outside C's defined domain. An unexplained failure, timeout,
// or normal return with different bytes is a test failure.
#include <dlfcn.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <unistd.h>
#include "native.h"

// The clipping pass emits only prototypes for intrinsics from system headers.
unsigned _bzhi_u32(unsigned x, unsigned n)
{
    return __builtin_ia32_bzhi_si(x, n);
}
unsigned long long _bzhi_u64(unsigned long long x, unsigned n)
{
    return __builtin_ia32_bzhi_di(x, n);
}

typedef unsigned long long (*Body)(unsigned long long*, unsigned*, unsigned char*);
static unsigned char memory[1 << 20];

int main(void)
{
    Native example;
    int bad = 0;
    while (fread(&example, 1, sizeof(example), stdin) == sizeof(example))
    {
        char symbol[80];
        snprintf(symbol, sizeof(symbol), "original_%s", example.name);
        Body call = (Body)dlsym(NULL, symbol);
        if (!call || example.size > sizeof(memory) || fread(memory, 1, example.size, stdin) != example.size)
        {
            fprintf(stderr, "bad adapter or input %s\n", symbol);
            exit(2);
        }
        fflush(NULL);
        pid_t child = fork();
        if (child < 0)
        {
            perror("fork");
            exit(2);
        }
        if (!child)
        {
            alarm(2);
            unsigned long long out = call(example.args, example.length, memory), hash = 0;
            if (example.length[0] == ~0u)
            {
                _exit(77);
            }
            for (unsigned j = 0; j < example.size; ++j)
            {
                hash = hash * 131 + memory[j];
            }
            if (out != example.result || hash != example.hash)
            {
                fprintf(stderr, "%s %u: expected %016llx %016llx, got %016llx %016llx\n", example.name, example.seed, example.result, example.hash, out, hash);
                _exit(1);
            }
            _exit(0);
        }
        int status = 0;
        if (waitpid(child, &status, 0) != child)
        {
            perror("wait");
            exit(2);
        }
        int code = WIFEXITED(status) ? WEXITSTATUS(status) : 128 + WTERMSIG(status);
        const char* result = !code ? "ok" : code == 77 ? "domain" : code == 86 ? "undefined" : code == 1 ? "mismatch" : "error";
        printf("%s\t%u\t%s\t%d\n", example.name, example.seed, result, code);
        bad |= code != 0 && code != 86 && code != 77;
    }
    return bad || !feof(stdin);
}
