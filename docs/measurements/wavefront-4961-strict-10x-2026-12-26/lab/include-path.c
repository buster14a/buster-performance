// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// For untimed wf_gates fixture runs in a container without /usr/lib/clang.
// Model a system Clang resource directory, preserving -nostdinc.
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <stdio.h>
int main(int argc, char** argv)
{
    char** args = calloc(argc + 3u, sizeof(*args));
    if (args && getenv("WF_CHECK_DRIVER") && getenv("WF_CHECK_HEADERS"))
    {
        int n = 1;
        args[0] = getenv("WF_CHECK_DRIVER");
        int standard = 1;
        for (int i = 1; i < argc; ++i)
        {
            if (!strcmp(argv[i], "-nostdinc"))
            {
                standard = 0;
            }
        }
        if (standard)
        {
            args[n++] = "-isystem";
            args[n++] = getenv("WF_CHECK_HEADERS");
        }
        for (int i = 1; i < argc; ++i)
        {
            args[n++] = argv[i];
        }
        execv(args[0], args);
        perror("compiler");
    }
    return 125;
}
