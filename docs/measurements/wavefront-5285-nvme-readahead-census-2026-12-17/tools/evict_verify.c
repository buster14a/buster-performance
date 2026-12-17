#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

typedef struct FileList FileList;
struct FileList
{
    char** paths;
    size_t count;
    size_t cap;
};

static int load_list(const char* list_path, FileList* out)
{
    int rc = 0;
    FILE* fp = fopen(list_path, "rb");
    if (fp == NULL)
    {
        fprintf(stderr, "evict_verify: cannot open list %s: %s\n", list_path, strerror(errno));
        rc = -1;
    }
    else
    {
        char line[8192];
        while (fgets(line, (int)sizeof(line), fp) != NULL)
        {
            size_t len = strlen(line);
            while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r'))
            {
                line[--len] = '\0';
            }
            if (len == 0)
            {
                continue;
            }
            if (out->count == out->cap)
            {
                size_t ncap = out->cap == 0 ? 1024 : out->cap * 2;
                char** np = (char**)realloc(out->paths, ncap * sizeof(char*));
                if (np == NULL)
                {
                    fprintf(stderr, "evict_verify: OOM\n");
                    rc = -1;
                    break;
                }
                out->paths = np;
                out->cap = ncap;
            }
            out->paths[out->count] = strdup(line);
            if (out->paths[out->count] == NULL)
            {
                fprintf(stderr, "evict_verify: OOM strdup\n");
                rc = -1;
                break;
            }
            out->count += 1;
        }
        fclose(fp);
    }
    return rc;
}

static int count_resident_pages(int fd, size_t fsz, size_t page_sz, size_t* out_pages, size_t* out_res)
{
    int rc = 0;
    *out_pages = 0;
    *out_res = 0;
    if (fsz > 0)
    {
        const size_t npages = (fsz + page_sz - 1) / page_sz;
        *out_pages = npages;
        void* map = mmap(NULL, fsz, PROT_READ, MAP_PRIVATE, fd, 0);
        if (map == MAP_FAILED)
        {
            rc = -1;
        }
        else
        {
            unsigned char* vec = (unsigned char*)malloc(npages);
            if (vec == NULL)
            {
                rc = -1;
            }
            else
            {
                if (mincore(map, fsz, vec) != 0)
                {
                    rc = -1;
                }
                else
                {
                    size_t res = 0;
                    for (size_t i = 0; i < npages; i += 1)
                    {
                        res += (size_t)(vec[i] & 1u);
                    }
                    *out_res = res;
                }
                free(vec);
            }
            munmap(map, fsz);
        }
    }
    return rc;
}

static int verify_all(const FileList* fl, size_t page_sz, uint64_t* out_bytes, uint64_t* out_pages, uint64_t* out_res, int log_resident)
{
    int rc = 0;
    uint64_t total_bytes = 0;
    uint64_t total_pages = 0;
    uint64_t total_res = 0;
    int shown = 0;

    for (size_t i = 0; i < fl->count; i += 1)
    {
        const char* p = fl->paths[i];
        int fd = open(p, O_RDONLY);
        if (fd < 0)
        {
            fprintf(stderr, "evict_verify: open failed on %s: %s\n", p, strerror(errno));
            rc = -1;
            break;
        }
        struct stat st;
        if (fstat(fd, &st) != 0 || !S_ISREG(st.st_mode))
        {
            fprintf(stderr, "evict_verify: stat/non-reg failed on %s\n", p);
            close(fd);
            rc = -1;
            break;
        }
        size_t np = 0, nr = 0;
        if (count_resident_pages(fd, (size_t)st.st_size, page_sz, &np, &nr) != 0)
        {
            fprintf(stderr, "evict_verify: mincore failed on %s: %s\n", p, strerror(errno));
            close(fd);
            rc = -1;
            break;
        }
        close(fd);
        total_bytes += (uint64_t)st.st_size;
        total_pages += (uint64_t)np;
        total_res += (uint64_t)nr;
        if (log_resident && nr > 0 && shown < 10)
        {
            fprintf(stderr, "evict_verify: STILL RESIDENT (%zu/%zu pages): %s\n", nr, np, p);
            shown += 1;
        }
    }
    *out_bytes = total_bytes;
    *out_pages = total_pages;
    *out_res = total_res;
    return rc;
}

int main(int argc, char** argv)
{
    int exit_code = 0;
    const char* list_path = NULL;
    const char* mode = NULL;

    for (int i = 1; i < argc; i += 1)
    {
        if (strcmp(argv[i], "--list") == 0 && i + 1 < argc)
        {
            list_path = argv[++i];
        }
        else if (strcmp(argv[i], "--evict") == 0)
        {
            mode = "evict";
        }
        else if (strcmp(argv[i], "--warm") == 0)
        {
            mode = "warm";
        }
        else if (strcmp(argv[i], "--check") == 0)
        {
            mode = "check";
        }
    }

    if (list_path == NULL || mode == NULL)
    {
        fprintf(stderr, "usage: evict_verify --list FILE (--evict | --warm | --check)\n");
        exit_code = 2;
    }
    else
    {
        FileList fl;
        memset(&fl, 0, sizeof(fl));
        const size_t page_sz = (size_t)sysconf(_SC_PAGESIZE);

        if (load_list(list_path, &fl) != 0 || fl.count == 0)
        {
            exit_code = 2;
        }
        else if (strcmp(mode, "evict") == 0)
        {
            int ok = 1;
            int retries_used = 0;
            for (size_t i = 0; i < fl.count; i += 1)
            {
                const char* p = fl.paths[i];
                int fd = open(p, O_RDONLY);
                if (fd < 0)
                {
                    fprintf(stderr, "evict_verify: open failed on %s: %s\n", p, strerror(errno));
                    ok = 0;
                    break;
                }
                struct stat st;
                if (fstat(fd, &st) != 0 || !S_ISREG(st.st_mode))
                {
                    fprintf(stderr, "evict_verify: stat failed on %s\n", p);
                    close(fd);
                    ok = 0;
                    break;
                }
                if (st.st_size > 0)
                {
                    if (posix_fadvise(fd, 0, 0, POSIX_FADV_DONTNEED) != 0)
                    {
                        fprintf(stderr, "evict_verify: fadvise failed on %s\n", p);
                        close(fd);
                        ok = 0;
                        break;
                    }
                    size_t np = 0, nr = 0;
                    if (count_resident_pages(fd, (size_t)st.st_size, page_sz, &np, &nr) != 0)
                    {
                        close(fd);
                        ok = 0;
                        break;
                    }
                    for (int try_i = 0; nr > 0 && try_i < 8; try_i += 1)
                    {
                        retries_used += 1;
                        (void)fdatasync(fd);
                        usleep(5000);
                        (void)posix_fadvise(fd, 0, 0, POSIX_FADV_DONTNEED);
                        if (count_resident_pages(fd, (size_t)st.st_size, page_sz, &np, &nr) != 0)
                        {
                            ok = 0;
                            break;
                        }
                    }
                }
                close(fd);
                if (!ok)
                {
                    break;
                }
            }
            if (!ok)
            {
                exit_code = 2;
            }
            else
            {
                uint64_t tb = 0, tp = 0, tr = 0;
                if (verify_all(&fl, page_sz, &tb, &tp, &tr, 1) != 0)
                {
                    exit_code = 2;
                }
                else
                {
                    printf("EVICT_VERIFY files=%zu bytes=%llu pages=%llu resident=%llu retries=%d status=%s\n",
                           fl.count, (unsigned long long)tb, (unsigned long long)tp,
                           (unsigned long long)tr, retries_used, tr == 0 ? "OK" : "FAIL");
                    if (tr != 0)
                    {
                        exit_code = 3;
                    }
                }
            }
        }
        else if (strcmp(mode, "warm") == 0)
        {
            uint8_t buf[65536];
            int ok = 1;
            volatile uint8_t sink = 0;
            for (size_t i = 0; i < fl.count; i += 1)
            {
                int fd = open(fl.paths[i], O_RDONLY);
                if (fd < 0)
                {
                    fprintf(stderr, "evict_verify: warm open failed on %s: %s\n", fl.paths[i], strerror(errno));
                    ok = 0;
                    break;
                }
                for (;;)
                {
                    ssize_t r = read(fd, buf, sizeof(buf));
                    if (r < 0)
                    {
                        if (errno == EINTR)
                        {
                            continue;
                        }
                        ok = 0;
                        break;
                    }
                    if (r == 0)
                    {
                        break;
                    }
                    sink ^= buf[0] ^ buf[r - 1];
                }
                close(fd);
                if (!ok)
                {
                    break;
                }
            }
            (void)sink;
            if (!ok)
            {
                exit_code = 2;
            }
            else
            {
                uint64_t tb = 0, tp = 0, tr = 0;
                if (verify_all(&fl, page_sz, &tb, &tp, &tr, 0) != 0)
                {
                    exit_code = 2;
                }
                else
                {
                    printf("WARM_VERIFY files=%zu bytes=%llu pages=%llu resident=%llu status=%s\n",
                           fl.count, (unsigned long long)tb, (unsigned long long)tp,
                           (unsigned long long)tr, tr == tp ? "OK" : "PARTIAL");
                    if (tr != tp)
                    {
                        exit_code = 3;
                    }
                }
            }
        }
        else
        {
            uint64_t tb = 0, tp = 0, tr = 0;
            if (verify_all(&fl, page_sz, &tb, &tp, &tr, 0) != 0)
            {
                exit_code = 2;
            }
            else
            {
                const double pct = tp > 0 ? (100.0 * (double)tr / (double)tp) : 100.0;
                printf("CHECK_VERIFY files=%zu bytes=%llu pages=%llu resident=%llu pct=%.2f\n",
                       fl.count, (unsigned long long)tb, (unsigned long long)tp,
                       (unsigned long long)tr, pct);
            }
        }

        for (size_t i = 0; i < fl.count; i += 1)
        {
            free(fl.paths[i]);
        }
        free(fl.paths);
    }
    return exit_code;
}
