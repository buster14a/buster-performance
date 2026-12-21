#!/usr/bin/env bash
# Build stock and 2 MiB text candidate compilers at the measured commit (5723).
set -euo pipefail
W=$HOME/buster-fast-bench/5723-opencode-deepseek
CLANG=$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang
cd "$W/src"
mkdir -p "$W/bin" "$W/obj" "$W/arms"
CF=(-O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -mllvm -enable-ipra -Isrc)
LD=(-static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start)
cat > "$W/obj/pad_ro.s" <<'ASM'
    .section .rodata.zzpad,"a",@progbits
    .skip 0x48000
    .section .note.GNU-stack,"",@progbits
ASM
cat > "$W/obj/pad_rx.s" <<'ASM'
    .section .text.zzpad,"ax",@progbits
    .skip 0x100000
    .section .note.GNU-stack,"",@progbits
ASM
# Production stock.
"$CLANG" "${CF[@]}" "${LD[@]}" tools/wavefront/wf_cc.c -o "$W/bin/buster-wf-cc"
# Issue #5723 / #5673 candidate: one RX segment for text+rodata, 2 MiB aligned, padded past 2 MiB.
"$CLANG" "${CF[@]}" "${LD[@]}" -Wl,-z,noseparate-code -Wl,-z,max-page-size=0x200000 tools/wavefront/wf_cc.c "$W/obj/pad_ro.s" -o "$W/bin/buster-wf-cc-thpA"
# Protection-preserving #5248-style candidate: separate-code, 2 MiB aligned .text with RX tail pad.
"$CLANG" "${CF[@]}" -c tools/wavefront/wf_cc.c -o "$W/obj/wf_cc.o"
"$CLANG" "${LD[@]}" -Wl,-z,separate-code -Wl,-z,max-page-size=0x200000 "$W/obj/wf_cc.o" "$W/obj/pad_rx.s" -o "$W/bin/buster-wf-cc-thpB"
# Helpers.
cat > "$W/obj/spawnn2.c" <<'SRC'
#define _GNU_SOURCE
#include <spawn.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>
extern char** environ;
int main(int argc, char** argv)
{
    int result = 0;
    bool substitute = false;
    const char* directory_prefix = NULL;
    int at = 1;
    while (at < argc && argv[at][0] == '-' && argv[at][1] != '\0' && argv[at][2] == '\0' && (argv[at][1] == 's' || argv[at][1] == 'd'))
    {
        if (argv[at][1] == 's') { substitute = true; at += 1; }
        else { directory_prefix = at + 1 < argc ? argv[at + 1] : NULL; at += 2; }
    }
    if (argc - at < 2)
    {
        fprintf(stderr, "usage: spawnn [-s] [-d PREFIX] N PROGRAM [ARGS...]\n");
        result = 2;
    }
    else
    {
        const long n = strtol(argv[at], NULL, 10);
        char** const program = argv + at + 1;
        const int count = argc - at - 1;
        char** const arguments = calloc((size_t)count + 1, sizeof(char*));
        char* const texts = malloc((size_t)count * 4096);
        for (long i = 0; i < n && result == 0; i += 1)
        {
            for (int a = 0; a < count; a += 1)
            {
                const char* const mark = substitute ? strstr(program[a], "@@") : NULL;
                if (mark != NULL)
                {
                    arguments[a] = texts + (size_t)a * 4096;
                    snprintf(arguments[a], 4096, "%.*s%ld%s", (int)(mark - program[a]), program[a], i, mark + 2);
                }
                else { arguments[a] = program[a]; }
            }
            if (directory_prefix != NULL)
            {
                char directory[4096];
                snprintf(directory, sizeof(directory), "%s%ld", directory_prefix, i);
                if (mkdir(directory, 0755) != 0 || chdir(directory) != 0) { perror(directory); result = 1; }
            }
            pid_t pid = 0;
            int status = 0;
            if (result == 0 && (posix_spawn(&pid, program[0], NULL, NULL, arguments, environ) != 0 || waitpid(pid, &status, 0) != pid || !WIFEXITED(status) || WEXITSTATUS(status) != 0))
            { fprintf(stderr, "spawnn: run %ld failed\n", i); result = 1; }
        }
    }
    return result;
}
SRC
"$CLANG" -O2 -Wall -Wextra -Werror "$W/obj/spawnn2.c" -o "$W/bin/spawnn2"
cat > "$W/obj/thpfile.c" <<'SRC'
// Map a file range at a 2 MiB-aligned address, optionally touch every page and/or ask the kernel to collapse it
// into one page-cache huge page (MADV_COLLAPSE, buster#5723).
// usage: thpfile [-o OFFSET] [-n LEN] [-t] [-a ASK_COUNT] [-q] PROGRAM
#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>
#ifndef MADV_COLLAPSE
#define MADV_COLLAPSE 25
#endif
enum { HUGE = 2 << 20 };
static int pmd_mapped(const void* address)
{
    char line[1024];
    char want[64];
    int inside = 0;
    int kb = 0;
    snprintf(want, sizeof(want), "%lx-", (unsigned long)(uintptr_t)address);
    FILE* f = fopen("/proc/self/smaps", "r");
    while (f != NULL && fgets(line, sizeof(line), f) != NULL)
    {
        if (strncmp(line, want, strlen(want)) == 0)
        {
            inside = 1;
        }
        else if (inside)
        {
            if (strncmp(line, "FilePmdMapped:", 14) == 0)
            {
                kb = atoi(line + 14);
                break;
            }
        }
    }
    if (f != NULL)
    {
        fclose(f);
    }
    return kb;
}
int main(int argc, char** argv)
{
    int result = 1;
    size_t offset = 0;
    size_t length = HUGE;
    int touch = 0;
    long asks = 1;
    int quiet = 0;
    int at = 1;
    for (; at < argc && argv[at][0] == '-'; at += 1)
    {
        if (strcmp(argv[at], "-t") == 0) touch = 1;
        else if (strcmp(argv[at], "-q") == 0) quiet = 1;
        else if (strcmp(argv[at], "-o") == 0 && at + 1 < argc) offset = strtoull(argv[++at], NULL, 0);
        else if (strcmp(argv[at], "-n") == 0 && at + 1 < argc) length = strtoull(argv[++at], NULL, 0);
        else if (strcmp(argv[at], "-a") == 0 && at + 1 < argc) asks = strtol(argv[++at], NULL, 10);
        else break;
    }
    const char* path = at < argc ? argv[at] : NULL;
    const int fd = path != NULL ? open(path, O_RDONLY) : -1;
    if (fd < 0)
    {
        fprintf(stderr, "usage: thpfile [-o OFF] [-n LEN] [-t] [-a N] [-q] PROGRAM\n");
    }
    else
    {
        const size_t reserve = length + HUGE;
        uint8_t* const raw = mmap(NULL, reserve, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
        if (raw == MAP_FAILED)
        {
            perror("reserve");
        }
        else
        {
            uint8_t* const atp = (uint8_t*)(((uintptr_t)raw + HUGE - 1) & ~(uintptr_t)(HUGE - 1));
            uint8_t* const map = mmap(atp, length, PROT_READ | PROT_EXEC, MAP_PRIVATE | MAP_FIXED, fd, (off_t)offset);
            if (map == MAP_FAILED)
            {
                perror("mmap");
            }
            else
            {
                if (touch)
                {
                    volatile uint8_t sum = 0;
                    for (size_t i = 0; i < length; i += 4096) sum ^= map[i];
                    (void)sum;
                }
                int last_rc = 0;
                int last_err = 0;
                for (long i = 0; i < asks; i += 1)
                {
                    errno = 0;
                    last_rc = madvise(map, length, MADV_COLLAPSE);
                    last_err = errno;
                }
                const int kb = pmd_mapped(map);
                if (!quiet)
                {
                    printf("%s off=0x%zx len=0x%zx rc=%d errno=%d FilePmdMapped=%d kB\n",
                           path, offset, length, last_rc, last_err, kb);
                }
                result = (last_rc == 0 && kb > 0) ? 0 : 1;
            }
        }
    }
    return result;
}
SRC
"$CLANG" -O2 -Wall -Wextra -Werror "$W/obj/thpfile.c" -o "$W/bin/thpfile"
ls -la "$W/bin"
sha256sum "$W/bin"/* > "$W/res/binaries.sha256"
cat "$W/res/binaries.sha256"
