// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#include <stdio.h>
#include <unistd.h>
int __real_listen(int fd, int backlog);
int __wrap_listen(int fd, int backlog)
{
    if (access("unread-version", F_OK) == 0 && access("version-kept", F_OK) != 0)
    {
        for (int i = 0; i < 250 && access("version-kept", F_OK) != 0; i += 1) usleep(1000);
        fprintf(stderr, "While bound but before listen, version-kept exists = %d\n", access("version-kept", F_OK) == 0);
    }
    return __real_listen(fd, backlog);
}
