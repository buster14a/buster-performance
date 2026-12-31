// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// One-off non-timed ELF64 ptrace symbol-hit & execve verifier for #7195 Trial A/B fault probes.
// Operates directly on unmodified static ET_EXEC binaries without altering a single byte on disk.
#define _GNU_SOURCE
#include <elf.h>
#include <errno.h>
#include <fcntl.h>
#include <stdbool.h>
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

static bool find_elf64_symbol(const char* path, const char* sym_name, uint64_t* out_addr)
{
    bool found = false;
    const int fd = open(path, O_RDONLY);
    struct stat st;
    if (fd >= 0 && fstat(fd, &st) == 0 && st.st_size >= (off_t)sizeof(Elf64_Ehdr))
    {
        void* const map = mmap(NULL, (size_t)st.st_size, PROT_READ, MAP_PRIVATE, fd, 0);
        if (map != MAP_FAILED)
        {
            const uint8_t* const base = (const uint8_t*)map;
            const Elf64_Ehdr* const eh = (const Elf64_Ehdr*)base;
            if (memcmp(eh->e_ident, ELFMAG, SELFMAG) == 0 && eh->e_ident[EI_CLASS] == ELFCLASS64 &&
                eh->e_type == ET_EXEC && eh->e_shoff != 0u &&
                eh->e_shoff + (uint64_t)eh->e_shnum * sizeof(Elf64_Shdr) <= (uint64_t)st.st_size)
            {
                const Elf64_Shdr* const sh = (const Elf64_Shdr*)(base + eh->e_shoff);
                for (uint32_t i = 0u; !found && i < eh->e_shnum; i += 1u)
                {
                    if (sh[i].sh_type == SHT_SYMTAB && sh[i].sh_link < eh->e_shnum &&
                        sh[i].sh_entsize == sizeof(Elf64_Sym))
                    {
                        const Elf64_Shdr* const strsh = &sh[sh[i].sh_link];
                        if (sh[i].sh_offset + sh[i].sh_size <= (uint64_t)st.st_size &&
                            strsh->sh_offset + strsh->sh_size <= (uint64_t)st.st_size)
                        {
                            const Elf64_Sym* const syms = (const Elf64_Sym*)(base + sh[i].sh_offset);
                            const uint64_t count = sh[i].sh_size / sizeof(Elf64_Sym);
                            const char* const strs = (const char*)(base + strsh->sh_offset);
                            for (uint64_t k = 0u; !found && k < count; k += 1u)
                            {
                                if (syms[k].st_name < strsh->sh_size && syms[k].st_value != 0u &&
                                    strcmp(strs + syms[k].st_name, sym_name) == 0)
                                {
                                    *out_addr = syms[k].st_value;
                                    found = true;
                                }
                            }
                        }
                    }
                }
            }
            munmap(map, (size_t)st.st_size);
        }
    }
    if (fd >= 0)
    {
        close(fd);
    }
    return found;
}

static bool plant_int3(pid_t pid, uint64_t addr, uint8_t* saved_byte)
{
    errno = 0;
    const long word = ptrace(PTRACE_PEEKTEXT, pid, (void*)addr, NULL);
    bool ok = (word != -1L || errno == 0);
    if (ok)
    {
        *saved_byte = (uint8_t)(word & 0xffL);
        const long patched = (word & ~0xffL) | 0xccL;
        ok = ptrace(PTRACE_POKETEXT, pid, (void*)addr, (void*)patched) == 0;
    }
    return ok;
}

static bool restore_byte(pid_t pid, uint64_t addr, uint8_t saved_byte)
{
    errno = 0;
    const long word = ptrace(PTRACE_PEEKTEXT, pid, (void*)addr, NULL);
    bool ok = (word != -1L || errno == 0);
    if (ok)
    {
        const long restored = (word & ~0xffL) | (long)saved_byte;
        ok = ptrace(PTRACE_POKETEXT, pid, (void*)addr, (void*)restored) == 0;
    }
    return ok;
}

int main(int argc, char** argv)
{
    int exit_code = 2;
    if (argc < 4 || strcmp(argv[2], "--") != 0)
    {
        fprintf(stderr, "usage: probe_sym_hits SYMBOL -- BINARY [ARGS...]\n");
    }
    else
    {
        const char* const sym = argv[1];
        const char* const bin = argv[3];
        uint64_t sym_addr = 0u;
        if (!find_elf64_symbol(bin, sym, &sym_addr))
        {
            fprintf(stderr, "probe_sym_hits: symbol '%s' not found in static ET_EXEC '%s'\n", sym, bin);
        }
        else
        {
            const pid_t child = fork();
            if (child == 0)
            {
                if (ptrace(PTRACE_TRACEME, 0, NULL, NULL) != 0)
                {
                    _exit(126);
                }
                execv(bin, argv + 3);
                _exit(127);
            }
            else if (child > 0)
            {
                int status = 0;
                uint64_t hits = 0u;
                uint64_t execs = 1u;
                uint8_t saved = 0u;
                bool bp_active = false;
                bool done = false;
                int child_rc = -1;
                int child_sig = 0;
                if (waitpid(child, &status, 0) == child && WIFSTOPPED(status))
                {
                    if (ptrace(PTRACE_SETOPTIONS, child, NULL, (void*)(uintptr_t)PTRACE_O_TRACEEXEC) != 0)
                    {
                        fprintf(stderr, "probe_sym_hits: PTRACE_SETOPTIONS failed: %s\n", strerror(errno));
                        done = true;
                    }
                    else if (!plant_int3(child, sym_addr, &saved))
                    {
                        fprintf(stderr, "probe_sym_hits: initial plant_int3 at 0x%llx failed: %s\n",
                                (unsigned long long)sym_addr, strerror(errno));
                        done = true;
                    }
                    else
                    {
                        bp_active = true;
                        (void)ptrace(PTRACE_CONT, child, NULL, NULL);
                    }
                }
                else
                {
                    done = true;
                }
                while (!done)
                {
                    if (waitpid(child, &status, 0) != child)
                    {
                        done = true;
                    }
                    else if (WIFEXITED(status))
                    {
                        child_rc = WEXITSTATUS(status);
                        done = true;
                    }
                    else if (WIFSIGNALED(status))
                    {
                        child_sig = WTERMSIG(status);
                        done = true;
                    }
                    else if (WIFSTOPPED(status))
                    {
                        const int sig = WSTOPSIG(status);
                        const unsigned int ev = (unsigned int)status >> 16;
                        if (sig == SIGTRAP && ev == PTRACE_EVENT_EXEC)
                        {
                            execs += 1u;
                            bp_active = false;
                            (void)ptrace(PTRACE_CONT, child, NULL, NULL);
                        }
                        else if (sig == SIGTRAP && bp_active)
                        {
                            struct user_regs_struct regs;
                            if (ptrace(PTRACE_GETREGS, child, NULL, &regs) == 0 && regs.rip == sym_addr + 1u)
                            {
                                hits += 1u;
                                regs.rip = sym_addr;
                                (void)restore_byte(child, sym_addr, saved);
                                (void)ptrace(PTRACE_SETREGS, child, NULL, &regs);
                                (void)ptrace(PTRACE_SINGLESTEP, child, NULL, NULL);
                                if (waitpid(child, &status, 0) == child && WIFSTOPPED(status))
                                {
                                    (void)plant_int3(child, sym_addr, &saved);
                                    (void)ptrace(PTRACE_CONT, child, NULL, NULL);
                                }
                                else if (WIFEXITED(status))
                                {
                                    child_rc = WEXITSTATUS(status);
                                    done = true;
                                }
                                else if (WIFSIGNALED(status))
                                {
                                    child_sig = WTERMSIG(status);
                                    done = true;
                                }
                            }
                            else
                            {
                                (void)ptrace(PTRACE_CONT, child, NULL, (void*)(uintptr_t)sig);
                            }
                        }
                        else
                        {
                            (void)ptrace(PTRACE_CONT, child, NULL, (void*)(uintptr_t)sig);
                        }
                    }
                }
                printf("sym=%s addr=0x%llx hits=%llu execs=%llu child_rc=%d child_sig=%d\n",
                       sym, (unsigned long long)sym_addr, (unsigned long long)hits,
                       (unsigned long long)execs, child_rc, child_sig);
                exit_code = (child_sig == 0 && child_rc >= 0) ? 0 : 1;
            }
        }
    }
    return exit_code;
}
