// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Negative control for the unmodified host comparison. Run the real v3
// driver, perturb one byte of its own disposable output, keep its exit code.
#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

static void check(int ok)
{
    if (!ok)
    {
        _exit(125);
    }
}

int main(int argc, char** argv)
{
    const char* mode = getenv("BUSTER_FAULT");
    char* driver = getenv("BUSTER_V3_CC");
    check(mode && driver && driver[0] == '/' && argc > 1);
    check(!strcmp(mode, "object") || !strcmp(mode, "message"));
    char* output = NULL;
    for (int i = 1; i + 1 < argc; i += 1)
    {
        if (strcmp(argv[i], "-o") == 0)
        {
            output = argv[i + 1];
        }
    }
    const char* base = output ? strrchr(output, '/') : NULL;
    const int message = !strcmp(mode, "message") && base && !strcmp(base, "/diag_v3.o");
    const int object = !strcmp(mode, "object") && base && !strcmp(base, "/v3.o");
    argv[0] = driver;
    if (!message && !object)
    {
        execv(driver, argv);
        _exit(125);
    }
    FILE* errors = tmpfile();
    check(errors != NULL);
    const pid_t child = fork();
    check(child >= 0);
    if (!child)
    {
        check(dup2(fileno(errors), STDERR_FILENO) >= 0);
        execv(driver, argv);
        _exit(125);
    }
    int status;
    pid_t waited;
    do
    {
        waited = waitpid(child, &status, 0);
    }
    while (waited < 0 && errno == EINTR);
    check(waited == child && WIFEXITED(status));
    check(fseek(errors, 0, SEEK_SET) == 0);
    int first = 1;
    int byte;
    while ((byte = fgetc(errors)) != EOF)
    {
        check(fputc(byte ^ (message && first), stderr) != EOF);
        first = 0;
    }
    check(!ferror(errors) && !fclose(errors) && !fflush(stderr));
    if (message)
    {
        check(!first && WEXITSTATUS(status) != 0);
    }
    if (object)
    {
        check(WEXITSTATUS(status) == 0);
        const int file = open(output, O_RDWR | O_NOFOLLOW);
        unsigned char value = 0;
        check(file >= 0);
        check(pread(file, &value, 1, 0) == 1);
        value ^= 1;
        check(pwrite(file, &value, 1, 0) == 1 && !close(file));
    }
    return WEXITSTATUS(status);
}
