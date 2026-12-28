// irstep OUT COMMAND...: runs COMMAND, which writes textual LLVM IR to standard output, and writes it to OUT with the places of inline assembly
// (`!N = !{i64 PLACE}` of each `!srcloc !N`) as 0, if that differs from what OUT has.
#define _GNU_SOURCE
#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <spawn.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>
extern char** environ;
int main(int argc, char** argv)
{
    int status = 1;
    char** const command = argv + 2;
    const int file = memfd_create("ir", MFD_CLOEXEC);
    posix_spawn_file_actions_t actions;
    posix_spawn_file_actions_init(&actions);
    posix_spawn_file_actions_adddup2(&actions, file, 1);
    pid_t child = 0;
    int ended = 0;
    if (argc > 2 && file >= 0 && posix_spawnp(&child, command[0], &actions, 0, command, environ) == 0 && waitpid(child, &ended, 0) == child && ended == 0)
    {
        struct stat info;
        fstat(file, &info);
        const size_t size = (size_t)info.st_size;
        char* const text = mmap(0, size + 1, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_POPULATE, file, 0);
        size_t places = 0, capacity = 1024;
        uint32_t* ids = malloc(capacity * sizeof(uint32_t));
        const char* at = text;
        const char* const end = text + size;
        while ((at = memmem(at, (size_t)(end - at), "!srcloc !", 9)) != 0)
        {
            at += 9;
            if (places == capacity) { capacity *= 2; ids = realloc(ids, capacity * sizeof(uint32_t)); }
            ids[places++] = (uint32_t)strtoul(at, 0, 10);
        }
        for (size_t i = 0; i < places; i += 1)
        {
            char line[32];
            const int length = snprintf(line, sizeof(line), "\n!%u = !{i64 ", ids[i]);
            char* found = memmem(text, size, line, (size_t)length);
            // From the end: the nodes stand behind the functions.
            for (char* digit = found != 0 ? found + length : 0; digit != 0 && *digit != '}'; digit += 1)
            {
                *digit = isdigit((unsigned char)*digit) && digit[-1] != 'i' && !(digit[-1] == '6' && digit[-2] == 'i') ? '0' : *digit;
            }
        }
        // The module's name has the path of the source alone.
        bool same = false;
        const int old = open(argv[1], O_RDONLY | O_CLOEXEC);
        struct stat before;
        if (old >= 0 && fstat(old, &before) == 0 && (size_t)before.st_size == size && size != 0)
        {
            const char* const bytes = mmap(0, size, PROT_READ, MAP_PRIVATE | MAP_POPULATE, old, 0);
            same = bytes != MAP_FAILED && memcmp(bytes, text, size) == 0;
        }
        status = 0;
        if (!same)
        {
            unlink(argv[1]);
            const int out = open(argv[1], O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0644);
            size_t done = 0;
            while (out >= 0 && done < size) { const ssize_t n = write(out, text + done, size - done); if (n <= 0) break; done += (size_t)n; }
            status = done == size ? 0 : 1;
        }
    }
    return status;
}
