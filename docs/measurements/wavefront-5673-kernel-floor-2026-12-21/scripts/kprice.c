// Unit prices of the kernel operations a compile uses, in cycles on this host and kernel (buster#5673).
// Each row is one operation repeated in one thread, measured with two counters of this thread (cycles:u, cycles:k)
// read around the loop; the cost of the two reads is measured first and taken off.
// usage: taskset -c 2 kprice SCRATCH_DIR(tmpfs) DEEP_FILE(page cache, small) BIG_FILE(page cache, >= 8 MiB) DIR
// build: clang -O2 -Wall -Wextra -Werror kprice.c -o kprice
#define _GNU_SOURCE
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <linux/perf_event.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <sys/uio.h>
#include <unistd.h>

#ifndef MADV_POPULATE_WRITE
#define MADV_POPULATE_WRITE 23
#endif
#ifndef MADV_POPULATE_READ
#define MADV_POPULATE_READ 22
#endif

enum { HUGE = 2 << 20, PAGE = 4096 };

static int counter_user = -1;
static int counter_kernel = -1;
static uint64_t begin_values[2];
static uint64_t bias[2];

static int counter_open(bool kernel, int group)
{
    struct perf_event_attr attr;
    memset(&attr, 0, sizeof(attr));
    attr.type = PERF_TYPE_HARDWARE;
    attr.size = sizeof(attr);
    attr.config = PERF_COUNT_HW_CPU_CYCLES;
    attr.exclude_kernel = kernel ? 0 : 1;
    attr.exclude_user = kernel ? 1 : 0;
    attr.exclude_hv = 1;
    attr.read_format = PERF_FORMAT_GROUP;
    const int fd = (int)syscall(SYS_perf_event_open, &attr, 0, -1, group, 0);
    if (fd < 0)
    {
        perror("perf_event_open");
        exit(1);
    }
    return fd;
}

static void counters_read(uint64_t* values)
{
    uint64_t buffer[3] = { 0 };
    if (read(counter_user, buffer, sizeof(buffer)) != (ssize_t)sizeof(buffer))
    {
        perror("read counters");
        exit(1);
    }
    values[0] = buffer[1];
    values[1] = buffer[2];
}

static void begin(void)
{
    counters_read(begin_values);
}

// Prints one row: cycles an operation, user and kernel.
static void end(const char* name, uint64_t operations, const char* unit)
{
    uint64_t now[2];
    counters_read(now);
    const double user = (double)(now[0] - begin_values[0]) - (double)bias[0];
    const double kernel = (double)(now[1] - begin_values[1]) - (double)bias[1];
    printf("%-58s\t%10llu\t%-12s\t%10.1f\t%10.1f\t%10.1f\n", name, (unsigned long long)operations, unit, user / (double)operations, kernel / (double)operations,
           (user + kernel) / (double)operations);
    fflush(stdout);
}

static void die(const char* what)
{
    perror(what);
    exit(1);
}

static void* map_anon(size_t bytes, bool huge)
{
    // Over-map by a huge page so the region can start on a 2 MiB boundary.
    uint8_t* const raw = mmap(NULL, bytes + HUGE, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
    if (raw == MAP_FAILED)
    {
        die("mmap");
    }
    uint8_t* const aligned = (uint8_t*)(((uintptr_t)raw + HUGE - 1) & ~(uintptr_t)(HUGE - 1));
    if (aligned != raw)
    {
        (void)munmap(raw, (size_t)(aligned - raw));
    }
    (void)munmap(aligned + bytes, (size_t)(raw + HUGE - aligned));
    if (madvise(aligned, bytes, huge ? MADV_HUGEPAGE : MADV_NOHUGEPAGE) != 0)
    {
        die("madvise");
    }
    return aligned;
}

static void fill_file(const char* path, size_t bytes)
{
    const int fd = open(path, O_CREAT | O_TRUNC | O_WRONLY, 0644);
    if (fd < 0)
    {
        die(path);
    }
    static uint8_t block[65536];
    memset(block, 0x5a, sizeof(block));
    for (size_t done = 0; done < bytes;)
    {
        const size_t part = bytes - done < sizeof(block) ? bytes - done : sizeof(block);
        if (write(fd, block, part) != (ssize_t)part)
        {
            die("write");
        }
        done += part;
    }
    close(fd);
}

int main(int argc, char** argv)
{
    if (argc != 5)
    {
        fprintf(stderr, "usage: kprice SCRATCH_DIR DEEP_FILE BIG_FILE DIR\n");
        return 2;
    }
    const char* const scratch = argv[1];
    const char* const deep_file = argv[2];
    const char* const big_file = argv[3];
    const char* const directory = argv[4];
    char path[4096];
    char path2[4096];

    counter_user = counter_open(false, -1);
    counter_kernel = counter_open(true, counter_user);
    (void)counter_kernel;
    // The cost of one begin/end pair with nothing between.
    {
        uint64_t sum[2] = { 0, 0 };
        for (int i = 0; i < 1000; i += 1)
        {
            uint64_t a[2];
            uint64_t b[2];
            counters_read(a);
            counters_read(b);
            sum[0] += b[0] - a[0];
            sum[1] += b[1] - a[1];
        }
        bias[0] = sum[0] / 1000;
        bias[1] = sum[1] / 1000;
        printf("# bias of one measurement: %llu user, %llu kernel cycles\n", (unsigned long long)bias[0], (unsigned long long)bias[1]);
    }
    printf("%-58s\t%10s\t%-12s\t%10s\t%10s\t%10s\n", "# operation", "count", "unit", "user", "kernel", "cycles");

    // ---- system-call entry and file metadata
    {
        const uint64_t n = 200000;
        begin();
        for (uint64_t i = 0; i < n; i += 1)
        {
            (void)syscall(SYS_getpid);
        }
        end("getpid (entry and return alone)", n, "call");
    }
    {
        const uint64_t n = 100000;
        const int fd = open(deep_file, O_RDONLY);
        if (fd < 0)
        {
            die(deep_file);
        }
        struct stat st;
        begin();
        for (uint64_t i = 0; i < n; i += 1)
        {
            (void)fstat(fd, &st);
        }
        end("fstat of an open file", n, "call");
        begin();
        for (uint64_t i = 0; i < n; i += 1)
        {
            (void)stat(deep_file, &st);
        }
        end("stat by path (deep path)", n, "call");
        close(fd);
    }
    {
        const uint64_t n = 50000;
        begin();
        for (uint64_t i = 0; i < n; i += 1)
        {
            const int fd = open(deep_file, O_RDONLY);
            close(fd);
        }
        end("open + close, deep path", n, "pair");
        // The same file through a descriptor of its directory.
        snprintf(path, sizeof(path), "%s", deep_file);
        char* const slash = strrchr(path, '/');
        *slash = '\0';
        const int dirfd = open(path, O_RDONLY | O_DIRECTORY);
        if (dirfd < 0)
        {
            die(path);
        }
        begin();
        for (uint64_t i = 0; i < n; i += 1)
        {
            const int fd = openat(dirfd, slash + 1, O_RDONLY);
            close(fd);
        }
        end("openat(dirfd, name) + close, one component", n, "pair");
        begin();
        for (uint64_t i = 0; i < n; i += 1)
        {
            (void)openat(dirfd, "no-such-header.h", O_RDONLY);
        }
        end("openat(dirfd, name) of a missing name", n, "call");
        snprintf(path2, sizeof(path2), "%s/no-such-header.h", path);
        begin();
        for (uint64_t i = 0; i < n; i += 1)
        {
            (void)open(path2, O_RDONLY);
        }
        end("open of a missing name, deep path", n, "call");
        close(dirfd);
    }
    // ---- reading small files that are in the page cache
    {
        static uint8_t buffer[1 << 20];
        memset(buffer, 1, sizeof(buffer));
        static const size_t sizes[] = { 1024, 4096, 16384, 65536, 1 << 20 };
        for (size_t s = 0; s < sizeof(sizes) / sizeof(sizes[0]); s += 1)
        {
            snprintf(path, sizeof(path), "%s/read-%zu", scratch, sizes[s]);
            fill_file(path, sizes[s]);
            const uint64_t n = sizes[s] >= 65536 ? 2000 : 20000;
            char name[96];
            begin();
            for (uint64_t i = 0; i < n; i += 1)
            {
                const int fd = open(path, O_RDONLY);
                if (read(fd, buffer, sizes[s]) != (ssize_t)sizes[s])
                {
                    die("read");
                }
                close(fd);
            }
            snprintf(name, sizeof(name), "open + read + close, %zu bytes (tmpfs), warm buffer", sizes[s]);
            end(name, n, "file");
            const int fd = open(path, O_RDONLY);
            begin();
            for (uint64_t i = 0; i < n; i += 1)
            {
                if (pread(fd, buffer, sizes[s], 0) != (ssize_t)sizes[s])
                {
                    die("pread");
                }
            }
            snprintf(name, sizeof(name), "pread alone, %zu bytes (tmpfs), warm buffer", sizes[s]);
            end(name, n, "call");
            close(fd);
        }
        // The deep file on its own filesystem.
        struct stat st;
        if (stat(deep_file, &st) != 0)
        {
            die(deep_file);
        }
        const uint64_t n = 20000;
        begin();
        for (uint64_t i = 0; i < n; i += 1)
        {
            const int fd = open(deep_file, O_RDONLY);
            if (read(fd, buffer, sizeof(buffer)) != st.st_size)
            {
                die("read deep");
            }
            close(fd);
        }
        char name[96];
        snprintf(name, sizeof(name), "open + read + close, deep file of %lld bytes", (long long)st.st_size);
        end(name, n, "file");
    }
    // ---- reading a directory
    {
        static char buffer[1 << 16];
        const uint64_t n = 200;
        uint64_t entries = 0;
        uint64_t calls = 0;
        begin();
        for (uint64_t i = 0; i < n; i += 1)
        {
            const int fd = open(directory, O_RDONLY | O_DIRECTORY);
            if (fd < 0)
            {
                die(directory);
            }
            while (true)
            {
                const long got = syscall(SYS_getdents64, fd, buffer, sizeof(buffer));
                calls += 1;
                if (got <= 0)
                {
                    break;
                }
                for (long at = 0; at < got;)
                {
                    const struct dirent64* const entry = (const struct dirent64*)(buffer + at);
                    at += entry->d_reclen;
                    entries += 1;
                }
            }
            close(fd);
        }
        printf("# directory %s: %llu entries, %llu getdents64 calls a pass\n", directory, (unsigned long long)(entries / n), (unsigned long long)(calls / n));
        end("open + getdents64 to the end + close", n, "directory");
    }
    // ---- address-space calls
    {
        const uint64_t n = 20000;
        begin();
        for (uint64_t i = 0; i < n; i += 1)
        {
            void* const p = mmap(NULL, 64u << 20, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
            (void)munmap(p, 64u << 20);
        }
        end("mmap + munmap, 64 MiB anonymous, untouched", n, "pair");
        void* const p = mmap(NULL, 64u << 20, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
        begin();
        for (uint64_t i = 0; i < n; i += 1)
        {
            (void)madvise(p, 64u << 20, (i & 1) ? MADV_HUGEPAGE : MADV_NOHUGEPAGE);
        }
        end("madvise(MADV_HUGEPAGE or NOHUGEPAGE), whole mapping", n, "call");
        (void)munmap(p, 64u << 20);
    }
    // ---- fresh anonymous memory
    for (int pass = 0; pass < 2; pass += 1)
    {
        static const size_t megabytes[] = { 2, 8, 32 };
        for (size_t m = 0; m < sizeof(megabytes) / sizeof(megabytes[0]); m += 1)
        {
            const size_t bytes = megabytes[m] << 20;
            const uint64_t pages = bytes / PAGE;
            char name[96];
            const int rounds = 8;
            // 4 KiB pages, a write each.
            {
                uint8_t* regions[8];
                for (int r = 0; r < rounds; r += 1)
                {
                    regions[r] = map_anon(bytes, false);
                }
                begin();
                for (int r = 0; r < rounds; r += 1)
                {
                    for (size_t at = 0; at < bytes; at += PAGE)
                    {
                        regions[r][at] = 1;
                    }
                    if (bytes > (8u << 20))
                    {
                        // keep one region's worth resident at a time, as a compile's arenas are
                    }
                }
                snprintf(name, sizeof(name), "4 KiB anonymous page, first write (%zu MB at once)", megabytes[m]);
                end(name, pages * rounds, "page");
                begin();
                for (int r = 0; r < rounds; r += 1)
                {
                    (void)munmap(regions[r], bytes);
                }
                snprintf(name, sizeof(name), "  munmap of them (%zu MB)", megabytes[m]);
                end(name, pages * rounds, "page");
            }
            // 4 KiB pages, one MADV_POPULATE_WRITE.
            {
                uint8_t* regions[8];
                for (int r = 0; r < rounds; r += 1)
                {
                    regions[r] = map_anon(bytes, false);
                }
                begin();
                for (int r = 0; r < rounds; r += 1)
                {
                    if (madvise(regions[r], bytes, MADV_POPULATE_WRITE) != 0)
                    {
                        die("populate");
                    }
                }
                snprintf(name, sizeof(name), "4 KiB anonymous page, MADV_POPULATE_WRITE (%zu MB)", megabytes[m]);
                end(name, pages * rounds, "page");
                begin();
                for (int r = 0; r < rounds; r += 1)
                {
                    for (size_t at = 0; at < bytes; at += PAGE)
                    {
                        regions[r][at] = 1;
                    }
                }
                snprintf(name, sizeof(name), "  first write to a populated page (%zu MB)", megabytes[m]);
                end(name, pages * rounds, "page");
                for (int r = 0; r < rounds; r += 1)
                {
                    (void)munmap(regions[r], bytes);
                }
            }
            // 2 MiB pages, a write each.
            {
                uint8_t* regions[8];
                for (int r = 0; r < rounds; r += 1)
                {
                    regions[r] = map_anon(bytes, true);
                }
                begin();
                for (int r = 0; r < rounds; r += 1)
                {
                    for (size_t at = 0; at < bytes; at += HUGE)
                    {
                        regions[r][at] = 1;
                    }
                }
                snprintf(name, sizeof(name), "2 MiB anonymous page, first write (%zu MB at once)", megabytes[m]);
                end(name, (bytes / HUGE) * rounds, "huge page");
                begin();
                for (int r = 0; r < rounds; r += 1)
                {
                    (void)munmap(regions[r], bytes);
                }
                snprintf(name, sizeof(name), "  munmap of them (%zu MB)", megabytes[m]);
                end(name, (bytes / HUGE) * rounds, "huge page");
            }
        }
    }
    // ---- the same pages handed back and taken again: what a process pays that starts right after one like it exits
    {
        static const size_t megabytes[] = { 2, 8, 32 };
        for (size_t m = 0; m < sizeof(megabytes) / sizeof(megabytes[0]); m += 1)
        {
            const size_t bytes = megabytes[m] << 20;
            char name[96];
            const int rounds = 16;
            uint64_t fu = 0;
            uint64_t fk = 0;
            uint64_t tu = 0;
            uint64_t tk = 0;
            for (int r = 0; r < rounds + 2; r += 1)
            {
                uint8_t* const region = map_anon(bytes, true);
                uint64_t a[2];
                uint64_t b[2];
                uint64_t c[2];
                counters_read(a);
                for (size_t at = 0; at < bytes; at += HUGE)
                {
                    region[at] = 1;
                }
                counters_read(b);
                (void)munmap(region, bytes);
                counters_read(c);
                if (r >= 2)
                {
                    fu += b[0] - a[0] - bias[0];
                    fk += b[1] - a[1] - bias[1];
                    tu += c[0] - b[0] - bias[0];
                    tk += c[1] - b[1] - bias[1];
                }
            }
            const double pages = (double)((bytes / HUGE) * (size_t)rounds);
            snprintf(name, sizeof(name), "2 MiB anonymous page, first write, recycled (%zu MB)", megabytes[m]);
            printf("%-58s\t%10.0f\t%-12s\t%10.1f\t%10.1f\t%10.1f\n", name, pages, "huge page", (double)fu / pages, (double)fk / pages, (double)(fu + fk) / pages);
            snprintf(name, sizeof(name), "  munmap of them, recycled (%zu MB)", megabytes[m]);
            printf("%-58s\t%10.0f\t%-12s\t%10.1f\t%10.1f\t%10.1f\n", name, pages, "huge page", (double)tu / pages, (double)tk / pages, (double)(tu + tk) / pages);
            fu = 0;
            fk = 0;
            tu = 0;
            tk = 0;
            for (int r = 0; r < rounds + 2; r += 1)
            {
                uint8_t* const region = map_anon(bytes, false);
                uint64_t a[2];
                uint64_t b[2];
                uint64_t c[2];
                counters_read(a);
                for (size_t at = 0; at < bytes; at += PAGE)
                {
                    region[at] = 1;
                }
                counters_read(b);
                (void)munmap(region, bytes);
                counters_read(c);
                if (r >= 2)
                {
                    fu += b[0] - a[0] - bias[0];
                    fk += b[1] - a[1] - bias[1];
                    tu += c[0] - b[0] - bias[0];
                    tk += c[1] - b[1] - bias[1];
                }
            }
            const double small = (double)((bytes / PAGE) * (size_t)rounds);
            snprintf(name, sizeof(name), "4 KiB anonymous page, first write, recycled (%zu MB)", megabytes[m]);
            printf("%-58s\t%10.0f\t%-12s\t%10.1f\t%10.1f\t%10.1f\n", name, small, "page", (double)fu / small, (double)fk / small, (double)(fu + fk) / small);
            snprintf(name, sizeof(name), "  munmap of them, recycled (%zu MB)", megabytes[m]);
            printf("%-58s\t%10.0f\t%-12s\t%10.1f\t%10.1f\t%10.1f\n", name, small, "page", (double)tu / small, (double)tk / small, (double)(tu + tk) / small);
        }
    }
    // ---- a read() whose destination pages are not there yet: the kernel faults inside its copy
    {
        const size_t bytes = 1u << 20;
        snprintf(path, sizeof(path), "%s/read-fresh", scratch);
        fill_file(path, bytes);
        const int fd = open(path, O_RDONLY);
        const int rounds = 64;
        uint8_t* regions[64];
        for (int r = 0; r < rounds; r += 1)
        {
            regions[r] = map_anon(bytes, false);
        }
        begin();
        for (int r = 0; r < rounds; r += 1)
        {
            if (pread(fd, regions[r], bytes, 0) != (ssize_t)bytes)
            {
                die("pread fresh");
            }
        }
        end("pread 1 MiB into fresh 4 KiB pages (fault in the copy)", (bytes / PAGE) * (size_t)rounds, "page");
        for (int r = 0; r < rounds; r += 1)
        {
            (void)munmap(regions[r], bytes);
            regions[r] = map_anon(bytes, false);
        }
        begin();
        for (int r = 0; r < rounds; r += 1)
        {
            (void)madvise(regions[r], bytes, MADV_POPULATE_WRITE);
            if (pread(fd, regions[r], bytes, 0) != (ssize_t)bytes)
            {
                die("pread populated");
            }
        }
        end("MADV_POPULATE_WRITE then pread 1 MiB into it", (bytes / PAGE) * (size_t)rounds, "page");
        for (int r = 0; r < rounds; r += 1)
        {
            (void)munmap(regions[r], bytes);
        }
        close(fd);
    }
    // ---- user-space clearing and copying, for comparison with the kernel's
    {
        const size_t bytes = 2u << 20;
        uint8_t* const a = map_anon(bytes, true);
        uint8_t* const b = map_anon(bytes, true);
        memset(a, 1, bytes);
        memset(b, 1, bytes);
        const uint64_t n = 200;
        begin();
        for (uint64_t i = 0; i < n; i += 1)
        {
            memset(a, 0, bytes);
            __asm__ volatile("" : : "r"(a) : "memory");
        }
        end("memset 2 MiB that is resident (glibc)", n, "2 MiB");
        begin();
        for (uint64_t i = 0; i < n; i += 1)
        {
            memcpy(b, a, bytes);
            __asm__ volatile("" : : "r"(b) : "memory");
        }
        end("memcpy 2 MiB resident to resident (glibc)", n, "2 MiB");
        static uint8_t small[32768];
        memset(small, 1, sizeof(small));
        const uint64_t n2 = 20000;
        begin();
        for (uint64_t i = 0; i < n2; i += 1)
        {
            memset(small, 0, sizeof(small));
            __asm__ volatile("" : : "r"(small) : "memory");
        }
        end("memset 32 KiB that is in L1", n2, "32 KiB");
        (void)munmap(a, bytes);
        (void)munmap(b, bytes);
    }
    // ---- mapping file pages that are in the page cache
    {
        struct stat st;
        if (stat(big_file, &st) != 0)
        {
            die(big_file);
        }
        const size_t bytes = (size_t)st.st_size & ~(size_t)(PAGE - 1);
        const uint64_t pages = bytes / PAGE;
        const int fd = open(big_file, O_RDONLY);
        const int rounds = 20;
        volatile uint8_t sink = 0;
        printf("# big file: %zu bytes mapped\n", bytes);
        begin();
        for (int r = 0; r < rounds; r += 1)
        {
            const uint8_t* const p = mmap(NULL, bytes, PROT_READ, MAP_PRIVATE, fd, 0);
            for (size_t at = 0; at < bytes; at += PAGE)
            {
                sink += p[at];
            }
            (void)munmap((void*)p, bytes);
        }
        end("file page: mmap, read each (fault-around), munmap", pages * rounds, "page");
        begin();
        for (int r = 0; r < rounds; r += 1)
        {
            const uint8_t* const p = mmap(NULL, bytes, PROT_READ, MAP_PRIVATE | MAP_POPULATE, fd, 0);
            for (size_t at = 0; at < bytes; at += PAGE)
            {
                sink += p[at];
            }
            (void)munmap((void*)p, bytes);
        }
        end("file page: mmap(MAP_POPULATE), read each, munmap", pages * rounds, "page");
        static uint8_t buffer[8 << 20];
        memset(buffer, 1, sizeof(buffer));
        const size_t part = bytes < sizeof(buffer) ? bytes : sizeof(buffer);
        begin();
        for (int r = 0; r < rounds; r += 1)
        {
            if (pread(fd, buffer, part, 0) != (ssize_t)part)
            {
                die("pread big");
            }
        }
        end("file page: pread into a resident buffer", (part / PAGE) * rounds, "page");
        // A private file page written: the kernel copies it.
        begin();
        for (int r = 0; r < rounds; r += 1)
        {
            uint8_t* const p = mmap(NULL, part, PROT_READ | PROT_WRITE, MAP_PRIVATE, fd, 0);
            (void)madvise(p, part, MADV_NOHUGEPAGE);
            for (size_t at = 0; at < part; at += PAGE)
            {
                p[at] = 1;
            }
            (void)munmap(p, part);
        }
        end("private file page: first write (copy), munmap", (part / PAGE) * rounds, "page");
        close(fd);
    }
    // ---- writing an object to tmpfs
    {
        static uint8_t object[4 << 20];
        memset(object, 0x33, sizeof(object));
        static const size_t sizes[] = { 1024, 65536, 1 << 20, 4 << 20 };
        for (size_t s = 0; s < sizeof(sizes) / sizeof(sizes[0]); s += 1)
        {
            const size_t bytes = sizes[s];
            const uint64_t n = bytes >= (1 << 20) ? 200 : 2000;
            char name[96];
            snprintf(path, sizeof(path), "%s/object.o", scratch);
            (void)unlink(path);
            // New file: create, write, close; the unlink is timed apart.
            uint64_t cu = 0;
            uint64_t ck = 0;
            uint64_t uu = 0;
            uint64_t uk = 0;
            for (uint64_t i = 0; i < n; i += 1)
            {
                uint64_t a[2];
                uint64_t b[2];
                uint64_t c[2];
                counters_read(a);
                const int fd = open(path, O_CREAT | O_EXCL | O_WRONLY, 0644);
                if (fd < 0 || write(fd, object, bytes) != (ssize_t)bytes)
                {
                    die("create");
                }
                close(fd);
                counters_read(b);
                (void)unlink(path);
                counters_read(c);
                cu += b[0] - a[0] - bias[0];
                ck += b[1] - a[1] - bias[1];
                uu += c[0] - b[0] - bias[0];
                uk += c[1] - b[1] - bias[1];
            }
            snprintf(name, sizeof(name), "new tmpfs file: open(O_EXCL) + write + close, %zu bytes", bytes);
            printf("%-58s\t%10llu\t%-12s\t%10.1f\t%10.1f\t%10.1f\n", name, (unsigned long long)n, "file", (double)cu / (double)n, (double)ck / (double)n, (double)(cu + ck) / (double)n);
            snprintf(name, sizeof(name), "  unlink of it (frees its pages), %zu bytes", bytes);
            printf("%-58s\t%10llu\t%-12s\t%10.1f\t%10.1f\t%10.1f\n", name, (unsigned long long)n, "file", (double)uu / (double)n, (double)uk / (double)n, (double)(uu + uk) / (double)n);
            // Existing file of the same size: open, write over it, close.
            fill_file(path, bytes);
            begin();
            for (uint64_t i = 0; i < n; i += 1)
            {
                const int fd = open(path, O_WRONLY);
                if (fd < 0 || write(fd, object, bytes) != (ssize_t)bytes)
                {
                    die("overwrite");
                }
                close(fd);
            }
            snprintf(name, sizeof(name), "existing tmpfs file: open + write over + close, %zu bytes", bytes);
            end(name, n, "file");
            // Existing file through a shared mapping: open, mmap(MAP_POPULATE), copy, munmap, utimensat, close.
            begin();
            for (uint64_t i = 0; i < n; i += 1)
            {
                const int fd = open(path, O_RDWR);
                uint8_t* const p = mmap(NULL, bytes, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_POPULATE, fd, 0);
                if (fd < 0 || p == MAP_FAILED)
                {
                    die("map existing");
                }
                memcpy(p, object, bytes);
                (void)munmap(p, bytes);
                (void)syscall(SYS_utimensat, fd, 0, 0, 0);
                close(fd);
            }
            snprintf(name, sizeof(name), "existing tmpfs file: mmap shared+populate, copy, munmap, %zu", bytes);
            end(name, n, "file");
            // The same with the mapping kept: copy and utimensat alone.
            {
                const int fd = open(path, O_RDWR);
                uint8_t* const p = mmap(NULL, bytes, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_POPULATE, fd, 0);
                memcpy(p, object, bytes);
                begin();
                for (uint64_t i = 0; i < n; i += 1)
                {
                    memcpy(p, object, bytes);
                    (void)syscall(SYS_utimensat, fd, 0, 0, 0);
                }
                snprintf(name, sizeof(name), "existing tmpfs file, mapping kept: copy + utimensat, %zu", bytes);
                end(name, n, "file");
                (void)munmap(p, bytes);
                close(fd);
            }
            // New file through a shared mapping.
            cu = 0;
            ck = 0;
            for (uint64_t i = 0; i < n; i += 1)
            {
                uint64_t a[2];
                uint64_t b[2];
                (void)unlink(path);
                counters_read(a);
                const int fd = open(path, O_CREAT | O_EXCL | O_RDWR, 0644);
                if (fd < 0 || ftruncate(fd, (off_t)bytes) != 0)
                {
                    die("create map");
                }
                uint8_t* const p = mmap(NULL, bytes, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
                (void)madvise(p, bytes, MADV_POPULATE_WRITE);
                memcpy(p, object, bytes);
                (void)munmap(p, bytes);
                close(fd);
                counters_read(b);
                cu += b[0] - a[0] - bias[0];
                ck += b[1] - a[1] - bias[1];
            }
            snprintf(name, sizeof(name), "new tmpfs file: ftruncate, mmap, populate, copy, munmap, %zu", bytes);
            printf("%-58s\t%10llu\t%-12s\t%10.1f\t%10.1f\t%10.1f\n", name, (unsigned long long)n, "file", (double)cu / (double)n, (double)ck / (double)n, (double)(cu + ck) / (double)n);
            (void)unlink(path);
        }
    }
    // ---- a message each way on a socket pair, in one thread (no context switch): the system calls of a request
    {
        int pair[2];
        if (socketpair(AF_UNIX, SOCK_SEQPACKET, 0, pair) != 0)
        {
            die("socketpair");
        }
        char message[256];
        memset(message, 7, sizeof(message));
        const uint64_t n = 100000;
        begin();
        for (uint64_t i = 0; i < n; i += 1)
        {
            if (write(pair[0], message, sizeof(message)) != (ssize_t)sizeof(message) || read(pair[1], message, sizeof(message)) != (ssize_t)sizeof(message))
            {
                die("socket");
            }
        }
        end("socket pair: write 256 bytes + read them, one thread", n, "message");
        close(pair[0]);
        close(pair[1]);
    }
    return 0;
}
