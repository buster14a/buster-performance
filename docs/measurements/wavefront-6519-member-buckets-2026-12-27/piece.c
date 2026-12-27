// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Adapted from the #6517 reproducer. One write, with a forced 4 KiB
// first fragment on a FIFO. A short write is allowed only on that path.
#define _GNU_SOURCE
#include <fcntl.h>
#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

int main(int argc, char** argv)
{
    static char text[65537];
    const char first[] = "int first(void){return 32;}\n";
    const char* const last = argc > 2 && !strcmp(argv[2], "error") ? "#error later_fragment\n" : "int last(void){return 73;}\n";
    const size_t size = argc == 4 ? strtoul(argv[1], NULL, 10) : sizeof(text) + 1u;
    int status = 2;
    if (size <= sizeof(text) && (size == 0u || size >= 4096u + strlen(last)))
    {
        memset(text, ' ', sizeof(text));
        memcpy(text, first, sizeof(first) - 1u);
        memcpy(text + (size == 65537u ? 65500u : 4096u), last, strlen(last));
        signal(SIGPIPE, SIG_IGN);
        if (!strcmp(argv[3], "file") || fcntl(1, F_SETPIPE_SZ, 4096) == 4096)
        {
            status = write(1, text, size) == (ssize_t)size ? 0 : 1;
        }
    }
    return status;
}
