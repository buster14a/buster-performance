// readbench: what reading input files' bytes into a 256 KB buffer costs, by the way they are reached (#4273):
//   map: mmap(MAP_PRIVATE, PROT_READ | PROT_WRITE) of each file, as link-foreign maps its inputs, then memcpy of each
//        256 KB of it into the buffer, then munmap (the teardown timed apart);
//   read: pread of each 256 KB into the buffer from a descriptor.
// usage: readbench ROUNDS FILE...   One line a round and way: way round total_ms teardown_ms bytes
#define _GNU_SOURCE
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

static double now(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC_RAW, &t);
    return t.tv_sec * 1e3 + t.tv_nsec / 1e6;
}

int main(int argc, char** argv)
{
    const int rounds = atoi(argv[1]);
    const size_t window = 256 << 10;
    unsigned char* buffer = aligned_alloc(64, window);
    memset(buffer, 1, window);
    void** maps = calloc((size_t)argc, sizeof(void*));
    size_t* sizes = calloc((size_t)argc, sizeof(size_t));
    volatile unsigned long sink = 0;
    for (int round = 0; round < rounds; round += 1)
    {
        for (int way = 0; way < 2; way += 1)
        {
            const int which = (round + way) % 2;
            uint64_t bytes = 0;
            const double start = now();
            double teardown = 0;
            if (which == 0)
            {
                for (int f = 2; f < argc; f += 1)
                {
                    const int fd = open(argv[f], O_RDONLY | O_CLOEXEC);
                    struct stat status;
                    fstat(fd, &status);
                    sizes[f] = (size_t)status.st_size;
                    maps[f] = mmap(0, sizes[f], PROT_READ | PROT_WRITE, MAP_PRIVATE, fd, 0);
                    close(fd);
                }
                for (int f = 2; f < argc; f += 1)
                {
                    for (size_t at = 0; at < sizes[f]; at += window)
                    {
                        const size_t n = sizes[f] - at < window ? sizes[f] - at : window;
                        memcpy(buffer, (unsigned char*)maps[f] + at, n);
                        sink += buffer[n / 2];
                        bytes += n;
                    }
                }
                const double before = now();
                for (int f = 2; f < argc; f += 1)
                {
                    munmap(maps[f], sizes[f]);
                }
                teardown = now() - before;
            }
            else
            {
                for (int f = 2; f < argc; f += 1)
                {
                    const int fd = open(argv[f], O_RDONLY | O_CLOEXEC);
                    struct stat status;
                    fstat(fd, &status);
                    for (size_t at = 0; at < (size_t)status.st_size; at += window)
                    {
                        const ssize_t n = pread(fd, buffer, window, (off_t)at);
                        sink += buffer[n / 2];
                        bytes += (uint64_t)n;
                    }
                    close(fd);
                }
            }
            printf("%s %d %.2f %.2f %llu\n", which == 0 ? "map" : "read", round, now() - start, teardown, (unsigned long long)bytes);
        }
    }
    return 0;
}
