#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/uio.h>
#include <unistd.h>

static const void* map_file(const char* path, size_t* length)
{
    const int fd = open(path, O_RDONLY);
    struct stat st;
    if (fd < 0 || fstat(fd, &st) != 0 || st.st_size <= 0) exit(2);
    *length = (size_t)st.st_size;
    const void* const mapped = mmap(NULL, *length, PROT_READ, MAP_PRIVATE, fd, 0);
    if (mapped == MAP_FAILED || close(fd) != 0) exit(2);
    return mapped;
}

int main(int argc, char** argv)
{
    if (argc != 4) return 2;
    size_t size = 0;
    const unsigned char* const data = map_file(argv[2], &size);
    const int fd = open(argv[3], O_WRONLY | O_CREAT, 0600);
    struct stat st;
    if (fd < 0 || fstat(fd, &st) != 0) return 2;
    const int mode = atoi(argv[1]);
    const int shrink = (uint64_t)st.st_size > (uint64_t)size;
    const size_t floor = size - (size % (size_t)sysconf(_SC_PAGESIZE));
    if (shrink && mode == 1 && ftruncate(fd, (off_t)size) != 0) return 1;
    if (shrink && mode == 2 && ftruncate(fd, (off_t)floor) != 0) return 1;
    const size_t prefix = shrink && mode == 3 ? floor : size;
    struct iovec iov[4];
    for (size_t i = 0; i < 4; i += 1)
    {
        iov[i].iov_base = (void*)(data + (prefix * i / 4));
        iov[i].iov_len = (prefix * (i + 1) / 4) - (prefix * i / 4);
    }
    if (writev(fd, iov, 4) != (ssize_t)prefix) return 1;
    if (shrink && mode == 0 && ftruncate(fd, (off_t)size) != 0) return 1;
    if (shrink && mode == 3)
    {
        if (ftruncate(fd, (off_t)floor) != 0) return 1;
        if (write(fd, data + floor, size - floor) != (ssize_t)(size - floor)) return 1;
    }
    if (close(fd) != 0) return 1;
    return 0;
}
