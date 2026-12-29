// ran OUT PROGRAM ARGS...: the functions of PROGRAM that a run enters, one a line, by a breakpoint at each entry that is taken away when it is hit.
#define _GNU_SOURCE
#include <elf.h>
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/ptrace.h>
#include <sys/stat.h>
#include <sys/user.h>
#include <sys/wait.h>
#include <unistd.h>
typedef struct { uint64_t at; const char* name; uint8_t byte; int hit; } Function;
static Function* f; static size_t n; static uint64_t base; static int memory;
static int by(const void* a, const void* b) { const Function *x = a, *y = b; return x->at < y->at ? -1 : x->at > y->at; }
static Function* find(uint64_t at) { size_t lo = 0, hi = n; while (lo < hi) { size_t m = (lo + hi) / 2; if (f[m].at < at) lo = m + 1; else hi = m; } return lo < n && f[lo].at == at ? &f[lo] : NULL; }
int main(int argc, char** argv)
{
    int file = open(argv[2], O_RDONLY); struct stat s; if (argc < 3 || file < 0 || fstat(file, &s)) { perror(argv[2]); return 2; }
    const char* e = mmap(NULL, s.st_size, PROT_READ, MAP_PRIVATE, file, 0); const Elf64_Ehdr* h = (const void*)e; const Elf64_Shdr* sh = (const void*)(e + h->e_shoff);
    for (int i = 0; i < h->e_shnum; i++) if (sh[i].sh_type == SHT_SYMTAB)
    {
        const Elf64_Sym* y = (const void*)(e + sh[i].sh_offset); const char* names = e + sh[sh[i].sh_link].sh_offset; size_t c = sh[i].sh_size / sizeof(*y); f = calloc(c, sizeof(*f));
        for (size_t j = 0; j < c; j++) if (ELF64_ST_TYPE(y[j].st_info) == STT_FUNC && y[j].st_shndx != SHN_UNDEF && y[j].st_size) f[n++] = (Function){ y[j].st_value, names + y[j].st_name, 0, 0 };
    }
    qsort(f, n, sizeof(*f), by); size_t k = 0; for (size_t i = 0; i < n; i++) if (!k || f[k - 1].at != f[i].at) f[k++] = f[i]; n = k;
    pid_t child = fork(); if (!child) { ptrace(PTRACE_TRACEME, 0, 0, 0); execv(argv[2], argv + 2); _exit(127); }
    int st; waitpid(child, &st, 0); ptrace(PTRACE_SETOPTIONS, child, 0, PTRACE_O_TRACECLONE | PTRACE_O_EXITKILL);
    char path[64], line[512]; if (h->e_type == ET_DYN) { snprintf(path, 64, "/proc/%d/maps", child); FILE* m = fopen(path, "r"); char* real = realpath(argv[2], NULL); while (fgets(line, 512, m)) if (strstr(line, real)) { base = strtoull(line, NULL, 16); break; } fclose(m); }
    snprintf(path, 64, "/proc/%d/mem", child); memory = open(path, O_RDWR); const uint8_t trap = 0xcc;
    for (size_t i = 0; i < n; i++) { if (pread(memory, &f[i].byte, 1, base + f[i].at) != 1 || pwrite(memory, &trap, 1, base + f[i].at) != 1) f[i].hit = -1; }
    ptrace(PTRACE_CONT, child, 0, 0); int result = 0; pid_t p;
    while ((p = waitpid(-1, &st, __WALL)) > 0)
    {
        if (WIFEXITED(st) || WIFSIGNALED(st)) { if (p == child) result = WIFEXITED(st) ? WEXITSTATUS(st) : 128 + WTERMSIG(st); continue; }
        int sig = WSTOPSIG(st);
        if (sig == SIGTRAP && !(st >> 16))
        {
            struct user_regs_struct r; ptrace(PTRACE_GETREGS, p, 0, &r); Function* x = find(r.rip - 1 - base);
            if (x) { if (x->hit != 1) { x->hit = 1; pwrite(memory, &x->byte, 1, base + x->at); } r.rip--; ptrace(PTRACE_SETREGS, p, 0, &r); sig = 0; }
        }
        else if (sig == SIGTRAP || sig == SIGSTOP) sig = 0;
        ptrace(PTRACE_CONT, p, 0, sig);
    }
    FILE* o = fopen(argv[1], "w"); size_t hits = 0; for (size_t i = 0; i < n; i++) if (f[i].hit == 1) { fprintf(o, "%s\n", f[i].name); hits++; } fclose(o);
    fprintf(stderr, "ran: %zu of %zu functions, exit %d\n", hits, n, result); return result;
}
