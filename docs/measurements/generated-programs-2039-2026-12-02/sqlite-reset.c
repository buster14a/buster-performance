// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#include <errno.h>
#include <stdio.h>
#include <unistd.h>

int __real_main(int argc, char **argv);

int __wrap_main(int argc, char **argv)
{
    int status = 1;
    if (argc > 1)
    {
        const char *suffixes[] = {"", "-wal", "-shm", "-journal"};
        int clean = 1;
        for (unsigned i = 0; clean && i < sizeof(suffixes) / sizeof(*suffixes); ++i)
        {
            char path[4096];
            int length = snprintf(path, sizeof(path), "%s%s", argv[argc - 1], suffixes[i]);
            clean = length >= 0 && (size_t)length < sizeof(path) && (unlink(path) == 0 || errno == ENOENT);
        }
        if (clean)
        {
            status = __real_main(argc, argv);
        }
    }
    return status;
}
