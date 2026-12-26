// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Compare complete shared libraries for the 1,500 saved scripts of #6412.
// Run in a scratch directory with the two buster-ld paths and the TSV on stdin.
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

static int run(char* const args[])
{
    pid_t pid = fork();
    if (pid == 0)
    {
        execvp(args[0], args);
        _exit(127);
    }
    int status;
    return pid > 0 && waitpid(pid, &status, 0) == pid && WIFEXITED(status) && WEXITSTATUS(status) == 0;
}

int main(int argc, char** argv)
{
    FILE* source = fopen("names.c", "w");
    int ok = argc == 3 && source != NULL;
    if (ok)
    {
        const char* names[] = { "a_one", "a_two", "b_one", "b_two", "ab", "c" };
        for (size_t i = 0; i < sizeof(names) / sizeof(*names); i += 1)
        {
            fprintf(source, "int %s(void) { return 1; }\n", names[i]);
        }
        ok = fclose(source) == 0 && run((char*[]){ "clang", "-O1", "-fPIC", "-c", "names.c", "-o", "names.o", NULL });
    }
    char* line = NULL;
    size_t size = 0;
    unsigned count = 0;
    while (ok && getline(&line, &size, stdin) > 0)
    {
        char* start = strchr(line, '\t');
        start = start ? strchr(start + 1, '\t') : NULL;
        char* end = start ? strchr(start + 1, '\t') : NULL;
        if (!end)
        {
            ok = 0;
            break;
        }
        *end = 0;
        start += 1;
        for (char* at = start; *at != 0; at += 1)
        {
            if (*at == '|')
            {
                *at = '\n';
            }
        }
        FILE* file = fopen("version.map", "w");
        ok = file && fprintf(file, "%s\n", start) > 0 && fclose(file) == 0;
        for (int i = 1; ok && i <= 2; i += 1)
        {
            char* lanes = i == 1 || count % 2 == 0 ? "--lanes=1" : "--lanes=3";
            char* out = i == 1 ? "ref.so" : "head.so";
            ok = run((char*[]){ argv[i], lanes, "-shared", "-soname", "names.so", "--version-script", "version.map", "names.o", "-o", out, NULL });
        }
        ok = ok && run((char*[]){ "cmp", "ref.so", "head.so", NULL });
        if (!ok)
        {
            fprintf(stderr, "Difference in row %u\n%s\n", count + 1, start);
        }
        count += ok;
    }
    free(line);
    printf("%u byte-identical shared libraries\n", count);
    return ok && count == 1500 ? 0 : 1;
}
