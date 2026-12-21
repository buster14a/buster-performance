// More unit prices (buster#5673): validating a file without opening it, change notification, and reading a big file in
// chunks into one reused buffer. Uses kprice.c's counters.
// usage: taskset -c 2 kprice2 DEEP_FILE(page cache, small) BIG_FILE(page cache, >= 8 MiB)
// build: clang -O2 -Wall -Wextra -Werror kprice2.c -o kprice2
#define main kprice_main
#include "kprice.c"
#undef main
#include <libgen.h>
#include <sys/eventfd.h>
#include <sys/inotify.h>

int main(int argc, char** argv)
{
    if (argc != 3)
    {
        fprintf(stderr, "usage: kprice2 DEEP_FILE BIG_FILE\n");
        return 2;
    }
    char directory[4096];
    char name[256];
    {
        char copy1[4096];
        char copy2[4096];
        snprintf(copy1, sizeof(copy1), "%s", argv[1]);
        snprintf(copy2, sizeof(copy2), "%s", argv[1]);
        snprintf(directory, sizeof(directory), "%s", dirname(copy1));
        snprintf(name, sizeof(name), "%s", basename(copy2));
    }
    const char* const big_file = argv[2];
    counter_user = counter_open(false, -1);
    counter_kernel = counter_open(true, counter_user);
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
    }
    printf("%-58s\t%10s\t%-12s\t%10s\t%10s\t%10s\n", "# operation", "count", "unit", "user", "kernel", "cycles");
    const int dirfd = open(directory, O_RDONLY | O_DIRECTORY);
    if (dirfd < 0)
    {
        die(directory);
    }
    static uint8_t buffer[1 << 18];
    const uint64_t n = 100000;
    {
        struct stat st;
        begin();
        for (uint64_t i = 0; i < n; i += 1)
        {
            (void)fstatat(dirfd, name, &st, 0);
        }
        end("fstatat(dirfd, name)", n, "call");
        struct statx sx;
        begin();
        for (uint64_t i = 0; i < n; i += 1)
        {
            (void)statx(dirfd, name, AT_STATX_DONT_SYNC, STATX_MTIME | STATX_SIZE | STATX_INO, &sx);
        }
        end("statx(dirfd, name, mtime size ino)", n, "call");
        begin();
        for (uint64_t i = 0; i < n; i += 1)
        {
            (void)statx(dirfd, "", AT_EMPTY_PATH | AT_STATX_DONT_SYNC, STATX_MTIME, &sx);
        }
        end("statx of an open directory (mtime)", n, "call");
        begin();
        for (uint64_t i = 0; i < n; i += 1)
        {
            (void)faccessat(dirfd, name, R_OK, 0);
        }
        end("faccessat(dirfd, name)", n, "call");
        begin();
        for (uint64_t i = 0; i < n; i += 1)
        {
            (void)faccessat(dirfd, "no-such-header.h", R_OK, 0);
        }
        end("faccessat(dirfd, missing name)", n, "call");
    }
    {
        begin();
        for (uint64_t i = 0; i < n; i += 1)
        {
            const int fd = openat(dirfd, name, O_RDONLY);
            (void)!read(fd, buffer, sizeof(buffer));
            close(fd);
        }
        end("openat(dirfd) + read + close, small header", n, "file");
        struct stat st;
        begin();
        for (uint64_t i = 0; i < n; i += 1)
        {
            const int fd = openat(dirfd, name, O_RDONLY);
            (void)fstat(fd, &st);
            (void)!read(fd, buffer, sizeof(buffer));
            close(fd);
        }
        end("openat(dirfd) + fstat + read + close, small header", n, "file");
        // What the compiler does today: the descriptor stays open until the process exits.
        enum { KEEP = 512 };
        static int kept[KEEP];
        begin();
        for (uint64_t round = 0; round < 100; round += 1)
        {
            for (int i = 0; i < KEEP; i += 1)
            {
                kept[i] = openat(dirfd, name, O_RDONLY);
                (void)fstat(kept[i], &st);
                (void)!read(kept[i], buffer, sizeof(buffer));
            }
            for (int i = 0; i < KEEP; i += 1)
            {
                close(kept[i]);
            }
        }
        end("openat(dirfd) + fstat + read, closed later in a batch", 100 * KEEP, "file");
        const int fd = openat(dirfd, name, O_RDONLY);
        begin();
        for (uint64_t i = 0; i < n; i += 1)
        {
            (void)!pread(fd, buffer, sizeof(buffer), 0);
        }
        end("pread of the small header, descriptor kept", n, "call");
        close(fd);
    }
    {
        const int in = inotify_init1(IN_NONBLOCK | IN_CLOEXEC);
        if (in < 0)
        {
            die("inotify_init1");
        }
        char path[4352];
        snprintf(path, sizeof(path), "%s/%s", directory, name);
        begin();
        for (uint64_t i = 0; i < n; i += 1)
        {
            const int wd = inotify_add_watch(in, path, IN_MODIFY | IN_ATTRIB | IN_MOVE_SELF | IN_DELETE_SELF);
            (void)inotify_rm_watch(in, wd);
        }
        end("inotify_add_watch + rm_watch of one file", n, "file");
        (void)inotify_add_watch(in, directory, IN_MODIFY | IN_ATTRIB | IN_CREATE | IN_DELETE | IN_MOVE);
        begin();
        for (uint64_t i = 0; i < n; i += 1)
        {
            (void)!read(in, buffer, sizeof(buffer));
        }
        end("read of an inotify descriptor with no events", n, "call");
        close(in);
        const int ev = eventfd(0, EFD_CLOEXEC);
        uint64_t one = 1;
        begin();
        for (uint64_t i = 0; i < n; i += 1)
        {
            (void)!write(ev, &one, sizeof(one));
            (void)!read(ev, &one, sizeof(one));
        }
        end("eventfd write + read", n, "pair");
        close(ev);
    }
    {
        const int fd = open(big_file, O_RDONLY);
        if (fd < 0)
        {
            die(big_file);
        }
        struct stat st;
        (void)fstat(fd, &st);
        const uint64_t pages = ((uint64_t)st.st_size + PAGE - 1) / PAGE;
        uint64_t sum = 0;
        for (int chunk_shift = 15; chunk_shift <= 18; chunk_shift += 1)
        {
            const size_t chunk = (size_t)1 << chunk_shift;
            begin();
            for (int round = 0; round < 20; round += 1)
            {
                for (off_t at = 0; at < st.st_size; at += (off_t)chunk)
                {
                    const ssize_t got = pread(fd, buffer, chunk, at);
                    sum += buffer[0] + (uint64_t)got;
                }
            }
            char label[96];
            snprintf(label, sizeof(label), "big file by pread of %zu KiB into one reused buffer", chunk >> 10);
            end(label, 20 * pages, "4 KiB page");
        }
        // The same bytes through a mapping: fault-around, MAP_POPULATE, and populate by madvise, one byte read a page.
        for (int mode = 0; mode < 3; mode += 1)
        {
            begin();
            for (int round = 0; round < 20; round += 1)
            {
                uint8_t* const map = mmap(NULL, (size_t)st.st_size, PROT_READ, MAP_PRIVATE | (mode == 1 ? MAP_POPULATE : 0), fd, 0);
                if (mode == 2)
                {
                    (void)madvise(map, (size_t)st.st_size, MADV_POPULATE_READ);
                }
                for (uint64_t p = 0; p < pages; p += 1)
                {
                    sum += map[p * PAGE];
                }
                munmap(map, (size_t)st.st_size);
            }
            end(mode == 0 ? "big file mapped, fault-around, one byte a page, unmapped" : mode == 1 ? "big file mapped with MAP_POPULATE, one byte a page, unmapped" : "big file mapped, MADV_POPULATE_READ, one byte a page, unmapped", 20 * pages, "4 KiB page");
        }
        // Reading every byte, to count the user side too: through the mapping and through the reused buffer.
        for (int mode = 0; mode < 2; mode += 1)
        {
            begin();
            for (int round = 0; round < 20; round += 1)
            {
                if (mode == 0)
                {
                    uint8_t* const map = mmap(NULL, (size_t)st.st_size, PROT_READ, MAP_PRIVATE | MAP_POPULATE, fd, 0);
                    for (off_t at = 0; at + 8 <= st.st_size; at += 8)
                    {
                        uint64_t word;
                        memcpy(&word, map + at, 8);
                        sum += word;
                    }
                    munmap(map, (size_t)st.st_size);
                }
                else
                {
                    for (off_t at = 0; at < st.st_size; at += (off_t)sizeof(buffer))
                    {
                        const ssize_t got = pread(fd, buffer, sizeof(buffer), at);
                        for (ssize_t i = 0; i + 8 <= got; i += 8)
                        {
                            uint64_t word;
                            memcpy(&word, buffer + i, 8);
                            sum += word;
                        }
                    }
                }
            }
            end(mode == 0 ? "big file: MAP_POPULATE, every word summed, unmapped" : "big file: pread 256 KiB reused buffer, every word summed", 20 * pages, "4 KiB page");
        }
        printf("# checksum %llu, big file %lld bytes\n", (unsigned long long)sum, (long long)st.st_size);
        close(fd);
    }
    return 0;
}
