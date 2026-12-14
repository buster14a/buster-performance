// Exercise writev short completions inside the prefix, data and trailer.
#include <stdlib.h>
#include <sys/uio.h>
#include <unistd.h>

ssize_t __real_writev(int fd, const struct iovec* iov, int count);
ssize_t __wrap_writev(int fd, const struct iovec* iov, int count)
{
    const int part = atoi(getenv("SHORT_PART"));
    if (count != 3 || part < 0 || part > 2 || iov[part].iov_len < 2) _exit(92);
    struct iovec copy[3] = { iov[0], iov[1], iov[2] };
    copy[part].iov_len /= 2;
    (void)write(2, "short write injected\n", 21);
    return __real_writev(fd, copy, part + 1);
}
