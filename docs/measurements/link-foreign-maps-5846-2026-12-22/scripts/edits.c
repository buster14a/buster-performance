// edits: times relinks through a buster-ld daemon after one object changes at an equal size (buster#5846).
//
// usage: edits LINKER OBJECT VARIANT_A VARIANT_B ROUNDS ARGUMENT...
//
// BUSTER_LD_SOCKET names the daemon's socket. Each round writes the other variant's bytes into OBJECT in place, waits
// 5 ms, and times LINKER ARGUMENT..., from just before posix_spawn to waitpid's return. The first two rounds, the seed
// and the first edit, are not reported. Prints the median, minimum and maximum in milliseconds.
#include <fcntl.h>
#include <spawn.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

extern char** environ;

static char* load(const char* path, size_t* size)
{
    FILE* file = fopen(path, "rb");
    char* bytes = malloc(1 << 24);
    *size = file != 0 ? fread(bytes, 1, 1 << 24, file) : 0;
    if (file == 0 || *size == 0)
    {
        perror(path);
        exit(2);
    }
    fclose(file);
    return bytes;
}

static int compare(const void* a, const void* b)
{
    const double x = *(const double*)a;
    const double y = *(const double*)b;
    return x < y ? -1 : x > y;
}

int main(int argc, char** argv)
{
    if (argc < 7)
    {
        fprintf(stderr, "usage: edits LINKER OBJECT VARIANT_A VARIANT_B ROUNDS ARGUMENT...\n");
        return 2;
    }
    size_t sizes[2];
    char* bytes[2] = { load(argv[3], &sizes[0]), load(argv[4], &sizes[1]) };
    const int rounds = atoi(argv[5]);
    double times[256];
    int count = 0;
    char** arguments = argv + 5;
    arguments[0] = argv[1];
    for (int round = -2; round < rounds && round < 256; round += 1)
    {
        const int v = round & 1;
        const int file = open(argv[2], O_WRONLY | O_CREAT, 0644);
        if (file < 0 || ftruncate(file, (off_t)sizes[v]) != 0 || pwrite(file, bytes[v], sizes[v], 0) != (ssize_t)sizes[v])
        {
            perror(argv[2]);
            return 2;
        }
        close(file);
        usleep(5000);
        struct timespec begin;
        struct timespec end;
        pid_t pid = 0;
        int status = -1;
        clock_gettime(CLOCK_MONOTONIC, &begin);
        if (posix_spawn(&pid, argv[1], 0, 0, arguments, environ) == 0)
        {
            waitpid(pid, &status, 0);
        }
        clock_gettime(CLOCK_MONOTONIC, &end);
        if (status != 0)
        {
            fprintf(stderr, "edits: round %d failed (%d)\n", round, status);
            return 1;
        }
        if (round >= 0)
        {
            times[count] = (double)(end.tv_sec - begin.tv_sec) * 1e3 + (double)(end.tv_nsec - begin.tv_nsec) / 1e6;
            count += 1;
        }
    }
    qsort(times, (size_t)count, sizeof(double), compare);
    printf("median %.3f min %.3f max %.3f runs %d\n", times[count / 2], times[0], times[count - 1], count);
    return 0;
}
