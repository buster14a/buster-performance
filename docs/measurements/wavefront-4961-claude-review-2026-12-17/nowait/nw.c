#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <linux/openat2.h>
#include <stdio.h>
#include <string.h>
#include <sys/syscall.h>
#include <sys/uio.h>
#include <unistd.h>

int main(int argc, char** argv)
{
    const char* path = argc > 1 ? argv[1] : "/usr/include/stdio.h";
    struct open_how how;
    memset(&how, 0, sizeof(how));
    how.flags = O_RDONLY;
    how.resolve = RESOLVE_CACHED;
    long fd2 = syscall(SYS_openat2, AT_FDCWD, path, &how, sizeof(how));
    printf("openat2 RESOLVE_CACHED %s -> %ld (%s)\n", path, fd2, fd2 < 0 ? strerror(errno) : "ok");
    int fd = open(path, O_RDONLY);
    char buf[4096];
    struct iovec iov = { buf, sizeof(buf) };
    ssize_t r = preadv2(fd, &iov, 1, 0, RWF_NOWAIT);
    printf("warm preadv2 RWF_NOWAIT -> %zd (%s)\n", r, r < 0 ? strerror(errno) : "ok");
    int a = posix_fadvise(fd, 0, 0, POSIX_FADV_DONTNEED);
    r = preadv2(fd, &iov, 1, 0, RWF_NOWAIT);
    printf("after DONTNEED (%d) preadv2 RWF_NOWAIT -> %zd (%s)\n", a, r, r < 0 ? strerror(errno) : "ok");
    r = pread(fd, buf, sizeof(buf), 0);
    printf("blocking pread -> %zd\n", r);
    r = preadv2(fd, &iov, 1, 0, RWF_NOWAIT);
    printf("again preadv2 RWF_NOWAIT -> %zd (%s)\n", r, r < 0 ? strerror(errno) : "ok");
    return 0;
}
