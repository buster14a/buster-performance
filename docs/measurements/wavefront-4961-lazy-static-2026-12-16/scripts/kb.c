// Kernel-cost micro-benchmark for loading a list of header files in a fresh process.
// usage: kb MODE LIST   (LIST: one absolute path per line)
// MODE: 0 none (baseline), 1 open+fstat+read+close, 2 open+fstat+read (no close), 3 open+read+close (no fstat),
//       4 mode 1 into a MAP_POPULATE arena, 5 open+fstat+mmap(file)+close, 6 open+read (no fstat, no close),
//       7 mode 1 with dirfd-relative openat, 8 mode 6 + populated arena, 9 mode 1 with read via pread? (unused)
#define _GNU_SOURCE
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

int main(int argc, char** argv)
{
    int mode = argc > 1 ? atoi(argv[1]) : 0;
    static char paths[512][256];
    int n = 0;
    {
        int lf = open(argv[2], O_RDONLY);
        static char buf[1 << 17];
        ssize_t got = read(lf, buf, sizeof buf - 1);
        close(lf);
        buf[got > 0 ? got : 0] = 0;
        char* p = buf;
        while (*p && n < 512)
        {
            char* e = strchr(p, '\n');
            if (!e) break;
            *e = 0;
            strncpy(paths[n++], p, 255);
            p = e + 1;
        }
    }
    size_t cap = (size_t)64 << 20;
    int flags = MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE;
    unsigned char* arena = mmap(NULL, cap, PROT_READ | PROT_WRITE, flags, -1, 0);
    int amode = argc > 3 ? atoi(argv[3]) : 0; // 0 default, 1 NOHUGEPAGE, 2 NOHUGEPAGE+populate 512K, 3 HUGEPAGE, 4 NOHUGEPAGE+populate 640K
    if (amode == 1 || amode == 2 || amode == 4) madvise(arena, cap, 15 /* MADV_NOHUGEPAGE */);
    if (amode == 3) madvise(arena, cap, 14 /* MADV_HUGEPAGE */);
    if (amode == 2) madvise(arena, 512 << 10, 23);
    if (amode == 4) madvise(arena, 640 << 10, 23);
    if (mode == 4 || mode == 8)
    {
        // populate the first 1 MB in one call
        madvise(arena, 1 << 20, 23 /* MADV_POPULATE_WRITE */);
    }
    size_t used = 0;
    unsigned long sum = 0;
    int dfd = -1;
    if (mode == 7) dfd = open("/usr/include", O_RDONLY | O_DIRECTORY);
    if (mode != 0)
    {
        for (int i = 0; i < n; i += 1)
        {
            int fd;
            if (mode == 7 && strncmp(paths[i], "/usr/include/", 13) == 0) fd = openat(dfd, paths[i] + 13, O_RDONLY);
            else fd = open(paths[i], O_RDONLY);
            if (fd < 0) continue;
            size_t fsz = 0;
            if (mode == 3 || mode == 6 || mode == 8)
            {
                ssize_t r = read(fd, arena + used, 1 << 20);
                fsz = r > 0 ? (size_t)r : 0;
            }
            else
            {
                struct stat st;
                fstat(fd, &st);
                fsz = (size_t)st.st_size;
                if (mode == 5)
                {
                    unsigned char* m = mmap(NULL, fsz, PROT_READ, MAP_PRIVATE | MAP_POPULATE, fd, 0);
                    sum += m[0] + m[fsz - 1];
                }
                else
                {
                    size_t g = 0;
                    while (g < fsz)
                    {
                        ssize_t r = read(fd, arena + used + g, fsz - g);
                        if (r <= 0) break;
                        g += (size_t)r;
                    }
                }
            }
            if (mode != 2 && mode != 6 && mode != 8) close(fd);
            if (mode != 5) { sum += arena[used] + arena[used + fsz - 1]; used += (fsz + 127) & ~(size_t)63; }
        }
    }
    return (int)(sum & 1);
}
