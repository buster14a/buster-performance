// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// On Linux/x86 make the only available initial fragment shorter than 8 KiB.
#define _GNU_SOURCE 1
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

int main(void)
{
    char input[8192];
    const char first[] = "int first(void){return 32;}\n";
    const char last[] = "int last(void){return 73;}\n";
    memset(input, ' ', sizeof(input));
    memcpy(input, first, sizeof(first) - 1);
    memcpy(input + 4096, last, sizeof(last) - 1);
    signal(SIGPIPE, SIG_IGN);
    const int size = fcntl(STDOUT_FILENO, F_SETPIPE_SZ, 4096);
    int status = (size != 4096 && (size >= 0 || errno != EBADF)) ? 2 : 0;
    size_t total = 0;
    while (!status && total < sizeof(input))
    {
        const ssize_t sent = write(STDOUT_FILENO, input + total, sizeof(input) - total);
        if (sent > 0)
        {
            total += (size_t)sent;
        }
        else if (sent == 0 || errno != EINTR)
        {
            status = errno == EPIPE && total == 4096 ? 1 : 2;
        }
    }
    fprintf(stderr, "%d\t%zu\n", size, total);
    return status;
}
