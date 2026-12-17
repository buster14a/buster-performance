#define _GNU_SOURCE
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <sys/stat.h>

/* Loose-object output cost: N files of B bytes each (new, overwritten) against one file of N*B bytes. */
static double now_ms(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec * 1e3 + t.tv_nsec / 1e6;
}

static int cmp(const void *a, const void *b)
{
    double x = *(const double *)a;
    double y = *(const double *)b;
    return (x > y) - (x < y);
}

int main(int argc, char **argv)
{
    const char *dir = argc > 1 ? argv[1] : "/dev/shm/arw";
    int n = 1336;
    size_t bytes = 2638;
    size_t total = 3638584;
    int rounds = 21;
    char *buf = malloc(total);
    memset(buf, 0x5a, total);
    mkdir(dir, 0755);
    double t_new[64], t_over[64], t_one[64], t_unlink[64];
    char path[512];
    for (int r = 0; r < rounds; r++)
    {
        /* new files */
        double a = now_ms();
        for (int i = 0; i < n; i++)
        {
            snprintf(path, sizeof path, "%s/o%04d.o", dir, i);
            int fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
            write(fd, buf, bytes);
            close(fd);
        }
        double b = now_ms();
        /* overwrite the same files */
        for (int i = 0; i < n; i++)
        {
            snprintf(path, sizeof path, "%s/o%04d.o", dir, i);
            int fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
            write(fd, buf, bytes);
            close(fd);
        }
        double c = now_ms();
        for (int i = 0; i < n; i++)
        {
            snprintf(path, sizeof path, "%s/o%04d.o", dir, i);
            unlink(path);
        }
        double d = now_ms();
        /* one archive-sized file, new */
        snprintf(path, sizeof path, "%s/lib.a", dir);
        int fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
        write(fd, buf, total);
        close(fd);
        double e = now_ms();
        unlink(path);
        t_new[r] = b - a;
        t_over[r] = c - b;
        t_unlink[r] = d - c;
        t_one[r] = e - d;
    }
    qsort(t_new, rounds, sizeof(double), cmp);
    qsort(t_over, rounds, sizeof(double), cmp);
    qsort(t_unlink, rounds, sizeof(double), cmp);
    qsort(t_one, rounds, sizeof(double), cmp);
    printf("median of %d rounds, ms: %d new files of %zu B %.3f; overwritten %.3f; unlink %.3f; one new file of %zu B %.3f\n",
           rounds, n, bytes, t_new[rounds / 2], t_over[rounds / 2], t_unlink[rounds / 2], total, t_one[rounds / 2]);
    return 0;
}
