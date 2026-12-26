// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Only the three diagnostic fixtures that use system headers need this adapter here.
#include <stdio.h>
#include <string.h>
#include <unistd.h>
int main(int argc, char **argv)
{
    char *args[1024] = { DRIVER, "-isystem", RESOURCE };
    if (argc < 1020)
    {
        memcpy(args + 3, argv + 1, argc * sizeof(*argv));
        execv(DRIVER, args);
    }
    perror(DRIVER);
    return 127;
}
