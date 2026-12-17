// strace_census.c: Parse strace -f -y logs from buster-wf-cc to classify every VFS syscall,
// emit exact accounting TSV, deduplicated .wfp manifests (all/hdr/sdk), and events.bin (#5284 census)
//
// Usage:
//   strace_census <strace_y.log> <main_c_list.txt> <out_prefix> <batch_mode:0|1> <out_dir_tag>
// Outputs:
//   <out_prefix>_summary.tsv
//   <out_prefix>_manifest_all.tsv
//   <out_prefix>_manifest_hdr.tsv
//   <out_prefix>_manifest_sdk.tsv
//   <out_prefix>_events.bin
#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define EVB_MAGIC "EVB15284"
#define EVT_MAIN_C         1u
#define EVT_HDR_SYS_FIRST  2u
#define EVT_HDR_PROJ_FIRST 3u
#define EVT_HDR_REPEAT     4u
#define EVT_PROBE_FAIL     5u
#define EVT_DIR_READ       6u

#define EVF_FULL_PATH      1u
#define EVF_STOCK_MMAP     2u
#define EVF_SKIP_5247_PRB  4u

typedef struct EvbHeader
{
    char magic[8];
    uint32_t version;
    uint32_t batch_mode;
    uint32_t event_count;
    uint32_t pad;
    uint64_t events_off;
    uint64_t strtab_off;
    uint64_t strtab_len;
    uint64_t expected_checksum;
} EvbHeader;

typedef struct EvbEvent
{
    uint32_t kind;
    uint32_t flags;
    uint32_t size;
    uint32_t rel_off;
    uint32_t rel_len;
    uint32_t abs_off;
    uint32_t dir_off;
    uint32_t dir_len;
    uint32_t base_off;
    uint32_t pad;
    uint64_t rel_hash;
} EvbEvent;

typedef enum FdCat
{
    FD_NONE = 0,
    FD_MAIN_C,
    FD_SYS_HDR_FIRST,
    FD_PROJ_HDR_FIRST,
    FD_HDR_REPEAT,
    FD_INPUT_DIR,
    FD_OUTPUT_O,
    FD_OTHER
} FdCat;

typedef struct FdState
{
    FdCat cat;
    int event_idx;
    int is_sys_dir;
    uint64_t dev;
    uint64_t ino;
    uint32_t size;
    char path[PATH_MAX];
} FdState;

typedef struct SeenIno
{
    uint64_t dev;
    uint64_t ino;
} SeenIno;

typedef struct StrBuf
{
    char* data;
    size_t len;
    size_t cap;
} StrBuf;

static uint64_t fnv1a_64(const char* s, uint32_t len)
{
    uint64_t h = UINT64_C(14695981039346656037);
    for (uint32_t i = 0u; i < len; i += 1u)
    {
        h ^= (uint8_t)s[i];
        h *= UINT64_C(1099511628211);
    }
    return h == 0u ? 1u : h;
}

static uint32_t strbuf_add(StrBuf* sb, const char* s, uint32_t slen)
{
    const size_t need = sb->len + (size_t)slen + 1u;
    if (need > sb->cap)
    {
        size_t ncap = sb->cap ? sb->cap * 2u : 65536u;
        while (ncap < need)
        {
            ncap *= 2u;
        }
        sb->data = (char*)realloc(sb->data, ncap);
        sb->cap = ncap;
    }
    const uint32_t off = (uint32_t)sb->len;
    memcpy(sb->data + off, s, slen);
    sb->data[off + slen] = '\0';
    sb->len += (size_t)slen + 1u;
    return off;
}

static int is_sys_path(const char* realp)
{
    if (strncmp(realp, "/usr/include/", 13u) == 0 || strcmp(realp, "/usr/include") == 0)
    {
        return 1;
    }
    if (strstr(realp, "/lib/clang/") != NULL)
    {
        return 1;
    }
    return 0;
}

static int is_other_sys_file(const char* p)
{
    if (is_sys_path(p))
    {
        return 0;
    }
    if (strncmp(p, "/proc/", 6u) == 0 || strncmp(p, "/etc/", 5u) == 0 ||
        strncmp(p, "/sys/", 5u) == 0 || strncmp(p, "/dev/", 5u) == 0 ||
        strncmp(p, "/usr/lib/", 9u) == 0 || strncmp(p, "/lib/", 5u) == 0)
    {
        return 1;
    }
    return 0;
}

static uint64_t compute_file_byte_sum(const char* path, uint32_t* out_sz)
{
    const int fd = open(path, O_RDONLY);
    if (fd < 0)
    {
        *out_sz = 0u;
        return 0u;
    }
    struct stat st;
    if (fstat(fd, &st) != 0 || st.st_size < 0)
    {
        close(fd);
        *out_sz = 0u;
        return 0u;
    }
    const uint32_t fsz = (uint32_t)st.st_size;
    *out_sz = fsz;
    uint8_t buf[65536];
    uint64_t sum = 0u;
    uint32_t got = 0u;
    while (got < fsz)
    {
        const ssize_t r = read(fd, buf, sizeof(buf));
        if (r <= 0)
        {
            break;
        }
        for (ssize_t i = 0; i < r; i += 1)
        {
            sum += buf[i];
        }
        got += (uint32_t)r;
    }
    close(fd);
    return sum;
}

// Make a clean unique relpath key from realpath for .wfp lookup
static void make_relpath(const char* realp, char* out, size_t cap)
{
    const char* p = realp;
    if (strncmp(p, "/usr/include/", 13u) == 0)
    {
        snprintf(out, cap, "sys/%s", p + 13u);
    }
    else if (strstr(p, "/lib/clang/") != NULL)
    {
        const char* inc = strstr(p, "/include/");
        if (inc != NULL)
        {
            snprintf(out, cap, "clang/%s", inc + 9u);
        }
        else
        {
            snprintf(out, cap, "clang/%s", p);
        }
    }
    else if (strstr(p, "/raddebugger/src/") != NULL)
    {
        snprintf(out, cap, "rad/%s", strstr(p, "/raddebugger/src/") + 17u);
    }
    else if (strstr(p, "/lua-5.4.8/src/") != NULL)
    {
        snprintf(out, cap, "lua/%s", strstr(p, "/lua-5.4.8/src/") + 15u);
    }
    else if (strstr(p, "/preprocessor-391e729af658/") != NULL)
    {
        snprintf(out, cap, "musl/%s", strstr(p, "/preprocessor-391e729af658/") + 27u);
    }
    else
    {
        while (*p == '/')
        {
            p += 1;
        }
        snprintf(out, cap, "misc/%s", p);
    }
}

typedef struct MainSet
{
    char** paths;
    uint64_t* devs;
    uint64_t* inos;
    size_t count;
} MainSet;

static int main_set_has(const MainSet* ms, uint64_t dev, uint64_t ino)
{
    for (size_t i = 0u; i < ms->count; i += 1u)
    {
        if (ms->devs[i] == dev && ms->inos[i] == ino)
        {
            return 1;
        }
    }
    return 0;
}

static int seen_has(const SeenIno* arr, size_t cnt, uint64_t dev, uint64_t ino)
{
    for (size_t i = 0u; i < cnt; i += 1u)
    {
        if (arr[i].dev == dev && arr[i].ino == ino)
        {
            return 1;
        }
    }
    return 0;
}

static int extract_fd_angle(const char* s, int* out_fd, char* out_path, size_t cap)
{
    // Parses e.g. "5</path/to/file>" or "AT_FDCWD</path>"
    const char* lt = strchr(s, '<');
    if (lt == NULL)
    {
        return 0;
    }
    const char* gt = strchr(lt + 1, '>');
    if (gt == NULL)
    {
        return 0;
    }
    if (strncmp(s, "AT_FDCWD", 8u) == 0)
    {
        *out_fd = AT_FDCWD;
    }
    else
    {
        *out_fd = atoi(s);
    }
    size_t len = (size_t)(gt - (lt + 1));
    if (len >= cap)
    {
        len = cap - 1u;
    }
    memcpy(out_path, lt + 1, len);
    out_path[len] = '\0';
    return 1;
}

static int extract_quoted(const char* s, char* out, size_t cap)
{
    const char* q1 = strchr(s, '"');
    if (q1 == NULL)
    {
        return 0;
    }
    q1 += 1;
    size_t k = 0u;
    while (*q1 != '\0' && *q1 != '"')
    {
        if (*q1 == '\\' && q1[1] != '\0')
        {
            q1 += 1;
        }
        if (k + 1u < cap)
        {
            out[k++] = *q1;
        }
        q1 += 1;
    }
    out[k] = '\0';
    return 1;
}

int main(int argc, char** argv)
{
    if (argc != 6)
    {
        fprintf(stderr, "usage: %s <strace_y.log> <main_c_list.txt> <out_prefix> <batch_mode:0|1> <out_dir_tag>\n", argv[0]);
        return 2;
    }
    const char* const log_path = argv[1];
    const char* const main_list_path = argv[2];
    const char* const out_prefix = argv[3];
    const uint32_t batch_mode = (uint32_t)atoi(argv[4]);
    const char* const out_dir_tag = argv[5];

    MainSet ms;
    memset(&ms, 0, sizeof(ms));
    {
        FILE* const mf = fopen(main_list_path, "r");
        if (mf == NULL)
        {
            perror("open main_list");
            return 1;
        }
        size_t cap = 2048u;
        ms.paths = (char**)calloc(cap, sizeof(char*));
        ms.devs = (uint64_t*)calloc(cap, sizeof(uint64_t));
        ms.inos = (uint64_t*)calloc(cap, sizeof(uint64_t));
        char line[PATH_MAX];
        while (fgets(line, (int)sizeof(line), mf) != NULL)
        {
            size_t l = strlen(line);
            while (l > 0u && (line[l - 1u] == '\n' || line[l - 1u] == '\r'))
            {
                line[--l] = '\0';
            }
            if (l == 0u)
            {
                continue;
            }
            struct stat st;
            if (stat(line, &st) == 0)
            {
                if (ms.count == cap)
                {
                    cap *= 2u;
                    ms.paths = (char**)realloc(ms.paths, cap * sizeof(char*));
                    ms.devs = (uint64_t*)realloc(ms.devs, cap * sizeof(uint64_t));
                    ms.inos = (uint64_t*)realloc(ms.inos, cap * sizeof(uint64_t));
                }
                ms.paths[ms.count] = strdup(line);
                ms.devs[ms.count] = (uint64_t)st.st_dev;
                ms.inos[ms.count] = (uint64_t)st.st_ino;
                ms.count += 1u;
            }
        }
        fclose(mf);
    }

    FILE* const lf = fopen(log_path, "r");
    if (lf == NULL)
    {
        perror("open strace log");
        return 1;
    }

    static FdState fds[8192];
    memset(fds, 0, sizeof(fds));

    SeenIno* seen_hdrs = (SeenIno*)calloc(8192u, sizeof(SeenIno));
    size_t seen_hdrs_cnt = 0u;
    SeenIno* seen_main = (SeenIno*)calloc(8192u, sizeof(SeenIno));
    size_t seen_main_cnt = 0u;

    size_t ev_cap = 8192u;
    size_t ev_cnt = 0u;
    EvbEvent* evs = (EvbEvent*)calloc(ev_cap, sizeof(EvbEvent));
    StrBuf sb;
    memset(&sb, 0, sizeof(sb));

    char path_all[PATH_MAX], path_hdr[PATH_MAX], path_sdk[PATH_MAX], path_sum[PATH_MAX], path_evb[PATH_MAX];
    snprintf(path_all, sizeof(path_all), "%s_manifest_all.tsv", out_prefix);
    snprintf(path_hdr, sizeof(path_hdr), "%s_manifest_hdr.tsv", out_prefix);
    snprintf(path_sdk, sizeof(path_sdk), "%s_manifest_sdk.tsv", out_prefix);
    snprintf(path_sum, sizeof(path_sum), "%s_summary.tsv", out_prefix);
    snprintf(path_evb, sizeof(path_evb), "%s_events.bin", out_prefix);

    FILE* const f_all = fopen(path_all, "w");
    FILE* const f_hdr = fopen(path_hdr, "w");
    FILE* const f_sdk = fopen(path_sdk, "w");

    // Detailed counters
    uint64_t c_main_open = 0, c_main_fstat = 0, c_main_read = 0, c_main_read_bytes = 0, c_main_close = 0, c_main_small = 0;
    uint64_t c_sys_open = 0, c_sys_fstat = 0, c_sys_read = 0, c_sys_read_bytes = 0, c_sys_mmap = 0, c_sys_mmap_bytes = 0, c_sys_close = 0, c_sys_fullpath = 0;
    uint64_t c_proj_open = 0, c_proj_fstat = 0, c_proj_read = 0, c_proj_read_bytes = 0, c_proj_mmap = 0, c_proj_mmap_bytes = 0, c_proj_close = 0, c_proj_fullpath = 0;
    uint64_t c_rep_open = 0, c_rep_sys_open = 0, c_rep_proj_open = 0, c_rep_fstat = 0, c_rep_close = 0, c_rep_fullpath = 0;
    uint64_t c_fail_open = 0, c_fail_sys_open = 0, c_fail_proj_open = 0;
    uint64_t c_dir_open = 0, c_dir_getdents = 0, c_dir_getdents_bytes = 0, c_dir_close = 0;
    uint64_t c_dir_sys_getdents = 0, c_dir_proj_getdents = 0;
    uint64_t c_out_stat = 0, c_out_open = 0, c_out_fstat = 0, c_out_write = 0, c_out_write_bytes = 0, c_out_mmap = 0, c_out_ftrunc = 0, c_out_close = 0;
    uint64_t c_anon_mmap = 0, c_madvise = 0, c_other_open = 0, c_other_fstat = 0, c_other_read = 0, c_other_close = 0;
    uint64_t expected_checksum = 0u;
    uint64_t total_unique_raw_bytes = 0u;
    uint64_t sys_unique_raw_bytes = 0u;
    uint64_t proj_unique_raw_bytes = 0u;
    uint64_t main_unique_raw_bytes = 0u;
    uint64_t unique_main_files = 0u, unique_sys_files = 0u, unique_proj_files = 0u;

    char line[16384];
    while (fgets(line, (int)sizeof(line), lf) != NULL)
    {
        // Format: "<pid> <syscall>(<args>) = <ret>"
        char* p = line;
        while (*p == ' ' || (*p >= '0' && *p <= '9'))
        {
            p += 1;
        }
        if (*p == '\0' || *p == '+' || *p == '-')
        {
            continue;
        }
        char* const paren = strchr(p, '(');
        if (paren == NULL)
        {
            continue;
        }
        char* const eq = strrchr(p, '=');
        if (eq == NULL)
        {
            continue;
        }
        const size_t nlen = (size_t)(paren - p);
        const char* const args = paren + 1;
        const char* ret_s = eq + 1;
        while (*ret_s == ' ')
        {
            ret_s += 1;
        }

        if (nlen == 6u && memcmp(p, "openat", 6u) == 0)
        {
            int dirfd = AT_FDCWD;
            char dir_path[PATH_MAX];
            dir_path[0] = '\0';
            (void)extract_fd_angle(args, &dirfd, dir_path, sizeof(dir_path));
            char arg_path[PATH_MAX];
            arg_path[0] = '\0';
            (void)extract_quoted(args, arg_path, sizeof(arg_path));
            const int is_dir_flag = (strstr(args, "O_DIRECTORY") != NULL);
            const int is_wr_flag = (strstr(args, "O_WRONLY") != NULL || strstr(args, "O_RDWR") != NULL || strstr(args, "O_CREAT") != NULL);

            if (ret_s[0] == '-')
            {
                // Failed openat
                char full_try[PATH_MAX];
                if (arg_path[0] == '/')
                {
                    snprintf(full_try, sizeof(full_try), "%s", arg_path);
                }
                else if (dir_path[0] != '\0')
                {
                    snprintf(full_try, sizeof(full_try), "%s/%s", dir_path, arg_path);
                }
                else
                {
                    snprintf(full_try, sizeof(full_try), "%s", arg_path);
                }
                if (is_other_sys_file(full_try) || strstr(full_try, out_dir_tag) != NULL)
                {
                    c_other_open += 1u;
                }
                else
                {
                    c_fail_open += 1u;
                    const int is_sys_try = is_sys_path(full_try) || strstr(full_try, "/headers/gui") != NULL ||
                                           strstr(full_try, "/headers/clang") != NULL || strstr(full_try, "/headers/system") != NULL;
                    if (is_sys_try)
                    {
                        c_fail_sys_open += 1u;
                    }
                    else
                    {
                        c_fail_proj_open += 1u;
                    }
                    // Record failed probe event for loose_stock / loose_5247
                    if (ev_cnt == ev_cap)
                    {
                        ev_cap *= 2u;
                        evs = (EvbEvent*)realloc(evs, ev_cap * sizeof(EvbEvent));
                    }
                    EvbEvent* const ev = &evs[ev_cnt++];
                    memset(ev, 0, sizeof(*ev));
                    ev->kind = EVT_PROBE_FAIL;
                    ev->flags = is_sys_try ? EVF_SKIP_5247_PRB : 0u;
                    ev->abs_off = strbuf_add(&sb, full_try, (uint32_t)strlen(full_try));
                    if (dirfd != AT_FDCWD && dir_path[0] != '\0')
                    {
                        ev->dir_off = strbuf_add(&sb, dir_path, (uint32_t)strlen(dir_path));
                        ev->dir_len = (uint32_t)strlen(dir_path);
                        ev->base_off = strbuf_add(&sb, arg_path, (uint32_t)strlen(arg_path));
                    }
                    else
                    {
                        const char* sl = strrchr(full_try, '/');
                        if (sl != NULL && sl != full_try)
                        {
                            ev->dir_off = strbuf_add(&sb, full_try, (uint32_t)(sl - full_try));
                            ev->dir_len = (uint32_t)(sl - full_try);
                            ev->base_off = strbuf_add(&sb, sl + 1, (uint32_t)strlen(sl + 1));
                        }
                        else
                        {
                            ev->dir_off = strbuf_add(&sb, ".", 1u);
                            ev->dir_len = 1u;
                            ev->base_off = ev->abs_off;
                        }
                    }
                }
                continue;
            }

            // Successful openat: ret_s is "<fd></resolved/path>"
            int rfd = -1;
            char res_path[PATH_MAX];
            res_path[0] = '\0';
            if (!extract_fd_angle(ret_s, &rfd, res_path, sizeof(res_path)))
            {
                rfd = atoi(ret_s);
                snprintf(res_path, sizeof(res_path), "%s", arg_path);
            }
            if (rfd < 0 || rfd >= 8192)
            {
                continue;
            }
            memset(&fds[rfd], 0, sizeof(fds[rfd]));
            fds[rfd].event_idx = -1;
            snprintf(fds[rfd].path, sizeof(fds[rfd].path), "%s", res_path);

            if (is_wr_flag || strstr(res_path, out_dir_tag) != NULL ||
                (strlen(res_path) > 2u && strcmp(res_path + strlen(res_path) - 2u, ".o") == 0))
            {
                fds[rfd].cat = FD_OUTPUT_O;
                c_out_open += 1u;
            }
            else if (is_dir_flag)
            {
                if (is_other_sys_file(res_path))
                {
                    fds[rfd].cat = FD_OTHER;
                    c_other_open += 1u;
                }
                else
                {
                    fds[rfd].cat = FD_INPUT_DIR;
                    char rp[PATH_MAX];
                    const char* const canon = realpath(res_path, rp) != NULL ? rp : res_path;
                    fds[rfd].is_sys_dir = is_sys_path(canon);
                    c_dir_open += 1u;
                }
            }
            else if (is_other_sys_file(res_path))
            {
                fds[rfd].cat = FD_OTHER;
                c_other_open += 1u;
            }
            else
            {
                char rp[PATH_MAX];
                const char* const canon = realpath(res_path, rp) != NULL ? rp : res_path;
                struct stat st;
                if (stat(canon, &st) != 0 || !S_ISREG(st.st_mode))
                {
                    fds[rfd].cat = FD_OTHER;
                    c_other_open += 1u;
                    continue;
                }
                const uint64_t dev = (uint64_t)st.st_dev;
                const uint64_t ino = (uint64_t)st.st_ino;
                const uint32_t fsz = (uint32_t)st.st_size;
                fds[rfd].dev = dev;
                fds[rfd].ino = ino;
                fds[rfd].size = fsz;
                const int full_path_open = (dirfd == AT_FDCWD && arg_path[0] == '/');

                if (main_set_has(&ms, dev, ino) && !seen_has(seen_main, seen_main_cnt, dev, ino))
                {
                    seen_main[seen_main_cnt++] = (SeenIno){ dev, ino };
                    fds[rfd].cat = FD_MAIN_C;
                    c_main_open += 1u;
                    if (fsz < 65536u)
                    {
                        c_main_small += 1u;
                    }
                    unique_main_files += 1u;
                    main_unique_raw_bytes += fsz;
                    total_unique_raw_bytes += fsz;

                    char rel[PATH_MAX];
                    make_relpath(canon, rel, sizeof(rel));
                    fprintf(f_all, "%s\t%s\tmain_c\t%u\n", rel, canon, fsz);
                    uint32_t chk_sz = 0u;
                    expected_checksum += compute_file_byte_sum(canon, &chk_sz);

                    if (ev_cnt == ev_cap)
                    {
                        ev_cap *= 2u;
                        evs = (EvbEvent*)realloc(evs, ev_cap * sizeof(EvbEvent));
                    }
                    fds[rfd].event_idx = (int)ev_cnt;
                    EvbEvent* const ev = &evs[ev_cnt++];
                    memset(ev, 0, sizeof(*ev));
                    ev->kind = EVT_MAIN_C;
                    ev->flags = full_path_open ? EVF_FULL_PATH : 0u;
                    ev->size = fsz;
                    ev->rel_off = strbuf_add(&sb, rel, (uint32_t)strlen(rel));
                    ev->rel_len = (uint32_t)strlen(rel);
                    ev->rel_hash = fnv1a_64(rel, ev->rel_len);
                    ev->abs_off = strbuf_add(&sb, canon, (uint32_t)strlen(canon));
                    const char* sl = strrchr(canon, '/');
                    ev->dir_off = strbuf_add(&sb, canon, (uint32_t)(sl - canon));
                    ev->dir_len = (uint32_t)(sl - canon);
                    ev->base_off = strbuf_add(&sb, sl + 1, (uint32_t)strlen(sl + 1));
                }
                else
                {
                    const int is_sys = is_sys_path(canon);
                    if (seen_has(seen_hdrs, seen_hdrs_cnt, dev, ino))
                    {
                        fds[rfd].cat = FD_HDR_REPEAT;
                        c_rep_open += 1u;
                        if (is_sys)
                        {
                            c_rep_sys_open += 1u;
                        }
                        else
                        {
                            c_rep_proj_open += 1u;
                        }
                        if (full_path_open)
                        {
                            c_rep_fullpath += 1u;
                        }
                        if (ev_cnt == ev_cap)
                        {
                            ev_cap *= 2u;
                            evs = (EvbEvent*)realloc(evs, ev_cap * sizeof(EvbEvent));
                        }
                        fds[rfd].event_idx = (int)ev_cnt;
                        EvbEvent* const ev = &evs[ev_cnt++];
                        memset(ev, 0, sizeof(*ev));
                        ev->kind = EVT_HDR_REPEAT;
                        ev->flags = full_path_open ? EVF_FULL_PATH : 0u;
                        ev->size = fsz;
                        ev->abs_off = strbuf_add(&sb, canon, (uint32_t)strlen(canon));
                        const char* sl = strrchr(canon, '/');
                        ev->dir_off = strbuf_add(&sb, canon, (uint32_t)(sl - canon));
                        ev->dir_len = (uint32_t)(sl - canon);
                        ev->base_off = strbuf_add(&sb, sl + 1, (uint32_t)strlen(sl + 1));
                    }
                    else
                    {
                        seen_hdrs[seen_hdrs_cnt++] = (SeenIno){ dev, ino };
                        fds[rfd].cat = is_sys ? FD_SYS_HDR_FIRST : FD_PROJ_HDR_FIRST;
                        if (is_sys)
                        {
                            c_sys_open += 1u;
                            if (full_path_open)
                            {
                                c_sys_fullpath += 1u;
                            }
                            unique_sys_files += 1u;
                            sys_unique_raw_bytes += fsz;
                        }
                        else
                        {
                            c_proj_open += 1u;
                            if (full_path_open)
                            {
                                c_proj_fullpath += 1u;
                            }
                            unique_proj_files += 1u;
                            proj_unique_raw_bytes += fsz;
                        }
                        total_unique_raw_bytes += fsz;

                        char rel[PATH_MAX];
                        make_relpath(canon, rel, sizeof(rel));
                        fprintf(f_all, "%s\t%s\t%s\t%u\n", rel, canon, is_sys ? "sys_hdr" : "proj_hdr", fsz);
                        fprintf(f_hdr, "%s\t%s\t%s\t%u\n", rel, canon, is_sys ? "sys_hdr" : "proj_hdr", fsz);
                        if (is_sys)
                        {
                            fprintf(f_sdk, "%s\t%s\tsys_hdr\t%u\n", rel, canon, fsz);
                        }
                        uint32_t chk_sz = 0u;
                        expected_checksum += compute_file_byte_sum(canon, &chk_sz);

                        if (ev_cnt == ev_cap)
                        {
                            ev_cap *= 2u;
                            evs = (EvbEvent*)realloc(evs, ev_cap * sizeof(EvbEvent));
                        }
                        fds[rfd].event_idx = (int)ev_cnt;
                        EvbEvent* const ev = &evs[ev_cnt++];
                        memset(ev, 0, sizeof(*ev));
                        ev->kind = is_sys ? EVT_HDR_SYS_FIRST : EVT_HDR_PROJ_FIRST;
                        ev->flags = full_path_open ? EVF_FULL_PATH : 0u;
                        ev->size = fsz;
                        ev->rel_off = strbuf_add(&sb, rel, (uint32_t)strlen(rel));
                        ev->rel_len = (uint32_t)strlen(rel);
                        ev->rel_hash = fnv1a_64(rel, ev->rel_len);
                        ev->abs_off = strbuf_add(&sb, canon, (uint32_t)strlen(canon));
                        const char* sl = strrchr(canon, '/');
                        ev->dir_off = strbuf_add(&sb, canon, (uint32_t)(sl - canon));
                        ev->dir_len = (uint32_t)(sl - canon);
                        ev->base_off = strbuf_add(&sb, sl + 1, (uint32_t)strlen(sl + 1));
                    }
                }
            }
        }
        else if (nlen == 5u && memcmp(p, "fstat", 5u) == 0)
        {
            const int fd = atoi(args);
            const FdCat c = (fd >= 0 && fd < 8192) ? fds[fd].cat : FD_OTHER;
            switch (c)
            {
            case FD_MAIN_C: c_main_fstat += 1u; break;
            case FD_SYS_HDR_FIRST: c_sys_fstat += 1u; break;
            case FD_PROJ_HDR_FIRST: c_proj_fstat += 1u; break;
            case FD_HDR_REPEAT: c_rep_fstat += 1u; break;
            case FD_OUTPUT_O: c_out_fstat += 1u; break;
            default: c_other_fstat += 1u; break;
            }
        }
        else if ((nlen == 4u && memcmp(p, "stat", 4u) == 0) || (nlen == 10u && memcmp(p, "newfstatat", 10u) == 0))
        {
            if (strstr(args, out_dir_tag) != NULL || strstr(args, ".o\"") != NULL)
            {
                c_out_stat += 1u;
            }
            else
            {
                c_other_fstat += 1u;
            }
        }
        else if (nlen == 4u && memcmp(p, "read", 4u) == 0)
        {
            const int fd = atoi(args);
            const long long bytes = atoll(ret_s);
            const uint64_t ub = bytes > 0 ? (uint64_t)bytes : 0u;
            const FdCat c = (fd >= 0 && fd < 8192) ? fds[fd].cat : FD_OTHER;
            switch (c)
            {
            case FD_MAIN_C: c_main_read += 1u; c_main_read_bytes += ub; break;
            case FD_SYS_HDR_FIRST: c_sys_read += 1u; c_sys_read_bytes += ub; break;
            case FD_PROJ_HDR_FIRST: c_proj_read += 1u; c_proj_read_bytes += ub; break;
            default: c_other_read += 1u; break;
            }
        }
        else if ((nlen == 5u && memcmp(p, "write", 5u) == 0) || (nlen == 6u && memcmp(p, "writev", 6u) == 0))
        {
            const int fd = atoi(args);
            const long long bytes = atoll(ret_s);
            const uint64_t ub = bytes > 0 ? (uint64_t)bytes : 0u;
            if (fd >= 0 && fd < 8192 && fds[fd].cat == FD_OUTPUT_O)
            {
                c_out_write += 1u;
                c_out_write_bytes += ub;
            }
        }
        else if (nlen == 9u && memcmp(p, "ftruncate", 9u) == 0)
        {
            c_out_ftrunc += 1u;
        }
        else if (nlen == 10u && memcmp(p, "getdents64", 10u) == 0)
        {
            const int fd = atoi(args);
            const long long bytes = atoll(ret_s);
            const uint64_t ub = bytes > 0 ? (uint64_t)bytes : 0u;
            c_dir_getdents += 1u;
            c_dir_getdents_bytes += ub;
            if (fd >= 0 && fd < 8192 && fds[fd].cat == FD_INPUT_DIR)
            {
                if (fds[fd].is_sys_dir)
                {
                    c_dir_sys_getdents += 1u;
                }
                else
                {
                    c_dir_proj_getdents += 1u;
                }
                if (fds[fd].event_idx < 0 && bytes > 0)
                {
                    // Record one EVT_DIR_READ per distinct directory read pass
                    if (ev_cnt == ev_cap)
                    {
                        ev_cap *= 2u;
                        evs = (EvbEvent*)realloc(evs, ev_cap * sizeof(EvbEvent));
                    }
                    fds[fd].event_idx = (int)ev_cnt;
                    EvbEvent* const ev = &evs[ev_cnt++];
                    memset(ev, 0, sizeof(*ev));
                    ev->kind = EVT_DIR_READ;
                    ev->flags = fds[fd].is_sys_dir ? EVF_SKIP_5247_PRB : 0u;
                    ev->abs_off = strbuf_add(&sb, fds[fd].path, (uint32_t)strlen(fds[fd].path));
                }
            }
        }
        else if (nlen == 4u && memcmp(p, "mmap", 4u) == 0)
        {
            if (strstr(args, "MAP_ANONYMOUS") != NULL)
            {
                c_anon_mmap += 1u;
            }
            else
            {
                // Find the fd argument (5th comma-separated field, has <path>)
                // Parse size (2nd field) and fd
                const char* c1 = strchr(args, ',');
                const uint64_t msz = c1 != NULL ? strtoull(c1 + 1, NULL, 10) : 0u;
                int mfd = -1;
                const char* lt = strchr(args, '<');
                if (lt != NULL)
                {
                    const char* q = lt;
                    while (q > args && q[-1] >= '0' && q[-1] <= '9')
                    {
                        q -= 1;
                    }
                    mfd = atoi(q);
                }
                if (mfd >= 0 && mfd < 8192)
                {
                    if (fds[mfd].cat == FD_OUTPUT_O)
                    {
                        c_out_mmap += 1u;
                    }
                    else if (fds[mfd].cat == FD_SYS_HDR_FIRST)
                    {
                        c_sys_mmap += 1u;
                        c_sys_mmap_bytes += msz;
                        if (fds[mfd].event_idx >= 0)
                        {
                            evs[fds[mfd].event_idx].flags |= EVF_STOCK_MMAP;
                        }
                    }
                    else if (fds[mfd].cat == FD_PROJ_HDR_FIRST)
                    {
                        c_proj_mmap += 1u;
                        c_proj_mmap_bytes += msz;
                        if (fds[mfd].event_idx >= 0)
                        {
                            evs[fds[mfd].event_idx].flags |= EVF_STOCK_MMAP;
                        }
                    }
                }
            }
        }
        else if (nlen == 7u && memcmp(p, "madvise", 7u) == 0)
        {
            c_madvise += 1u;
        }
        else if (nlen == 5u && memcmp(p, "close", 5u) == 0)
        {
            const int fd = atoi(args);
            const FdCat c = (fd >= 0 && fd < 8192) ? fds[fd].cat : FD_OTHER;
            switch (c)
            {
            case FD_MAIN_C: c_main_close += 1u; break;
            case FD_SYS_HDR_FIRST: c_sys_close += 1u; break;
            case FD_PROJ_HDR_FIRST: c_proj_close += 1u; break;
            case FD_HDR_REPEAT: c_rep_close += 1u; break;
            case FD_INPUT_DIR: c_dir_close += 1u; break;
            case FD_OUTPUT_O: c_out_close += 1u; break;
            default: c_other_close += 1u; break;
            }
            if (fd >= 0 && fd < 8192)
            {
                fds[fd].cat = FD_NONE;
            }
        }
    }
    fclose(lf);
    fclose(f_all);
    fclose(f_hdr);
    fclose(f_sdk);

    // Write events.bin
    {
        const uint64_t ev_off = (sizeof(EvbHeader) + 63u) & ~UINT64_C(63);
        const uint64_t st_off = (ev_off + (uint64_t)ev_cnt * sizeof(EvbEvent) + 63u) & ~UINT64_C(63);
        const uint64_t tot = st_off + (uint64_t)sb.len;
        uint8_t* const buf = (uint8_t*)calloc(1u, (size_t)tot);
        EvbHeader hdr;
        memset(&hdr, 0, sizeof(hdr));
        memcpy(hdr.magic, EVB_MAGIC, 8u);
        hdr.version = 1u;
        hdr.batch_mode = batch_mode;
        hdr.event_count = (uint32_t)ev_cnt;
        hdr.events_off = ev_off;
        hdr.strtab_off = st_off;
        hdr.strtab_len = (uint64_t)sb.len;
        hdr.expected_checksum = expected_checksum;
        memcpy(buf, &hdr, sizeof(hdr));
        memcpy(buf + ev_off, evs, ev_cnt * sizeof(EvbEvent));
        memcpy(buf + st_off, sb.data, sb.len);
        const int fd = open(path_evb, O_WRONLY | O_CREAT | O_TRUNC, 0644);
        if (fd >= 0)
        {
            (void)!write(fd, buf, (size_t)tot);
            close(fd);
        }
        free(buf);
    }

    // Write summary TSV
    FILE* const sf = fopen(path_sum, "w");
    fprintf(sf, "metric\tvalue\n");
    fprintf(sf, "unique_main_c_files\t%llu\n", (unsigned long long)unique_main_files);
    fprintf(sf, "unique_sys_hdr_files\t%llu\n", (unsigned long long)unique_sys_files);
    fprintf(sf, "unique_proj_hdr_files\t%llu\n", (unsigned long long)unique_proj_files);
    fprintf(sf, "unique_total_input_files\t%llu\n", (unsigned long long)(unique_main_files + unique_sys_files + unique_proj_files));
    fprintf(sf, "main_raw_bytes\t%llu\n", (unsigned long long)main_unique_raw_bytes);
    fprintf(sf, "sys_hdr_raw_bytes\t%llu\n", (unsigned long long)sys_unique_raw_bytes);
    fprintf(sf, "proj_hdr_raw_bytes\t%llu\n", (unsigned long long)proj_unique_raw_bytes);
    fprintf(sf, "total_input_raw_bytes\t%llu\n", (unsigned long long)total_unique_raw_bytes);
    fprintf(sf, "main_openat\t%llu\n", (unsigned long long)c_main_open);
    fprintf(sf, "main_fstat\t%llu\n", (unsigned long long)c_main_fstat);
    fprintf(sf, "main_small_lt64k\t%llu\n", (unsigned long long)c_main_small);
    fprintf(sf, "main_read\t%llu\n", (unsigned long long)c_main_read);
    fprintf(sf, "main_read_bytes\t%llu\n", (unsigned long long)c_main_read_bytes);
    fprintf(sf, "main_close\t%llu\n", (unsigned long long)c_main_close);
    fprintf(sf, "sys_hdr_openat\t%llu\n", (unsigned long long)c_sys_open);
    fprintf(sf, "sys_hdr_fullpath_open\t%llu\n", (unsigned long long)c_sys_fullpath);
    fprintf(sf, "sys_hdr_fstat\t%llu\n", (unsigned long long)c_sys_fstat);
    fprintf(sf, "sys_hdr_read\t%llu\n", (unsigned long long)c_sys_read);
    fprintf(sf, "sys_hdr_read_bytes\t%llu\n", (unsigned long long)c_sys_read_bytes);
    fprintf(sf, "sys_hdr_mmap\t%llu\n", (unsigned long long)c_sys_mmap);
    fprintf(sf, "sys_hdr_mmap_bytes\t%llu\n", (unsigned long long)c_sys_mmap_bytes);
    fprintf(sf, "sys_hdr_close\t%llu\n", (unsigned long long)c_sys_close);
    fprintf(sf, "proj_hdr_openat\t%llu\n", (unsigned long long)c_proj_open);
    fprintf(sf, "proj_hdr_fullpath_open\t%llu\n", (unsigned long long)c_proj_fullpath);
    fprintf(sf, "proj_hdr_fstat\t%llu\n", (unsigned long long)c_proj_fstat);
    fprintf(sf, "proj_hdr_read\t%llu\n", (unsigned long long)c_proj_read);
    fprintf(sf, "proj_hdr_read_bytes\t%llu\n", (unsigned long long)c_proj_read_bytes);
    fprintf(sf, "proj_hdr_mmap\t%llu\n", (unsigned long long)c_proj_mmap);
    fprintf(sf, "proj_hdr_mmap_bytes\t%llu\n", (unsigned long long)c_proj_mmap_bytes);
    fprintf(sf, "proj_hdr_close\t%llu\n", (unsigned long long)c_proj_close);
    fprintf(sf, "repeat_hdr_openat\t%llu\n", (unsigned long long)c_rep_open);
    fprintf(sf, "repeat_hdr_sys_openat\t%llu\n", (unsigned long long)c_rep_sys_open);
    fprintf(sf, "repeat_hdr_proj_openat\t%llu\n", (unsigned long long)c_rep_proj_open);
    fprintf(sf, "repeat_hdr_fullpath_open\t%llu\n", (unsigned long long)c_rep_fullpath);
    fprintf(sf, "repeat_hdr_fstat\t%llu\n", (unsigned long long)c_rep_fstat);
    fprintf(sf, "repeat_hdr_close\t%llu\n", (unsigned long long)c_rep_close);
    fprintf(sf, "probe_fail_openat\t%llu\n", (unsigned long long)c_fail_open);
    fprintf(sf, "probe_fail_sys_openat\t%llu\n", (unsigned long long)c_fail_sys_open);
    fprintf(sf, "probe_fail_proj_openat\t%llu\n", (unsigned long long)c_fail_proj_open);
    fprintf(sf, "dir_openat\t%llu\n", (unsigned long long)c_dir_open);
    fprintf(sf, "dir_getdents64\t%llu\n", (unsigned long long)c_dir_getdents);
    fprintf(sf, "dir_sys_getdents64\t%llu\n", (unsigned long long)c_dir_sys_getdents);
    fprintf(sf, "dir_proj_getdents64\t%llu\n", (unsigned long long)c_dir_proj_getdents);
    fprintf(sf, "dir_getdents64_bytes\t%llu\n", (unsigned long long)c_dir_getdents_bytes);
    fprintf(sf, "dir_close\t%llu\n", (unsigned long long)c_dir_close);
    fprintf(sf, "out_o_stat\t%llu\n", (unsigned long long)c_out_stat);
    fprintf(sf, "out_o_openat\t%llu\n", (unsigned long long)c_out_open);
    fprintf(sf, "out_o_fstat\t%llu\n", (unsigned long long)c_out_fstat);
    fprintf(sf, "out_o_write\t%llu\n", (unsigned long long)c_out_write);
    fprintf(sf, "out_o_write_bytes\t%llu\n", (unsigned long long)c_out_write_bytes);
    fprintf(sf, "out_o_mmap\t%llu\n", (unsigned long long)c_out_mmap);
    fprintf(sf, "out_o_ftruncate\t%llu\n", (unsigned long long)c_out_ftrunc);
    fprintf(sf, "out_o_close\t%llu\n", (unsigned long long)c_out_close);
    fprintf(sf, "anon_mmap\t%llu\n", (unsigned long long)c_anon_mmap);
    fprintf(sf, "madvise\t%llu\n", (unsigned long long)c_madvise);
    fprintf(sf, "other_openat\t%llu\n", (unsigned long long)c_other_open);
    fprintf(sf, "other_fstat\t%llu\n", (unsigned long long)c_other_fstat);
    fprintf(sf, "other_read\t%llu\n", (unsigned long long)c_other_read);
    fprintf(sf, "other_close\t%llu\n", (unsigned long long)c_other_close);
    fprintf(sf, "events_total\t%zu\n", ev_cnt);
    fprintf(sf, "expected_checksum\t%llu\n", (unsigned long long)expected_checksum);
    fclose(sf);

    printf("parsed %s: uniq_files=%llu (main=%llu sys=%llu proj=%llu) rep_opens=%llu fail_opens=%llu out_opens=%llu raw_bytes=%llu events=%zu\n",
           out_prefix,
           (unsigned long long)(unique_main_files + unique_sys_files + unique_proj_files),
           (unsigned long long)unique_main_files,
           (unsigned long long)unique_sys_files,
           (unsigned long long)unique_proj_files,
           (unsigned long long)c_rep_open,
           (unsigned long long)c_fail_open,
           (unsigned long long)c_out_open,
           (unsigned long long)total_unique_raw_bytes,
           ev_cnt);

    free(evs);
    free(sb.data);
    free(seen_hdrs);
    free(seen_main);
    return 0;
}
