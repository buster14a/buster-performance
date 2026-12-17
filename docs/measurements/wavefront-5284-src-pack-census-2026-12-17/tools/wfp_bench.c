// wfp_bench.c: Cold fresh-process VFS floor microbenchmark (#5284 vs stock vs #5247)
// Compares:
//   noop           : startup + events.bin load floor
//   loose_naive    : N x (openat + fstat + read into anon arena + 256B zero + close + touch)
//   loose_stock    : faithful stock buster-wf-cc input VFS (dirfd/fullpath, >=64K mmap on single-TU,
//                    deferred close on single-TU, repeats, failed probes, getdents64)
//   loose_5247     : #5247 zero-relaxation POSIX cuts (fstat-free <64K .c reads, 0-syscall repeat
//                    headers, dirfd openat on quoted includes)
//   wfp_all_priv   : 1x open + 1x mmap(MAP_PRIVATE) + hash lookup + touch for ALL .c & .h
//   wfp_all_pop    : 1x open + 1x mmap(MAP_PRIVATE | MAP_POPULATE) + hash lookup + touch for ALL .c & .h
//   wfp_hdr_priv   : loose_5247 for .c TUs + .wfp(MAP_PRIVATE) for all #include headers
//   wfp_sdk_priv   : loose_5247 for project .c/.h + .wfp(MAP_PRIVATE) for system/SDK headers only
//
// Build on benchpress:
//   clang -O3 -march=znver5 -Wall -Wextra -Werror -static wfp_bench.c -o wfp_bench
#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <immintrin.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <time.h>
#include <unistd.h>

#define WFP_MAGIC "WFP1PACK"
#define WFP_SRC_PAD 256u
#define EVB_MAGIC "EVB15284"

#define EVT_MAIN_C        1u
#define EVT_HDR_SYS_FIRST 2u
#define EVT_HDR_PROJ_FIRST 3u
#define EVT_HDR_REPEAT    4u
#define EVT_PROBE_FAIL    5u
#define EVT_DIR_READ      6u

#define EVF_FULL_PATH     1u
#define EVF_STOCK_MMAP    2u
#define EVF_SKIP_5247_PRB 4u

typedef struct WfpHeader
{
    char magic[8];
    uint32_t version;
    uint32_t entry_count;
    uint32_t ht_cap;
    uint32_t ht_mask;
    uint64_t ht_off;
    uint64_t strtab_off;
    uint64_t strtab_len;
    uint64_t payload_off;
    uint64_t total_bytes;
} WfpHeader;

typedef struct WfpSlot
{
    uint64_t hash;
    uint32_t name_off;
    uint32_t name_len;
    uint64_t data_off;
    uint32_t data_len;
    uint32_t flags;
    uint64_t dev;
    uint64_t ino;
} WfpSlot;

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

typedef struct DirCache
{
    int fds[128];
    uint32_t offs[128];
    uint32_t lens[128];
    uint32_t count;
    const char* strtab;
} DirCache;

static uint64_t now_ns(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * UINT64_C(1000000000) + (uint64_t)ts.tv_nsec;
}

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

// Touch every byte using 64-byte AVX-512 unaligned loads (matching wf_lex_tile_core's
// padded-tail read contract), returning a deterministic checksum that prevents DCE.
static uint64_t touch_bytes_avx512(const uint8_t* ptr, uint32_t len)
{
    __m512i acc = _mm512_setzero_si512();
    const uint32_t full = len & ~63u;
    for (uint32_t i = 0u; i < full; i += 64u)
    {
        const __m512i v = _mm512_loadu_si512((const void*)(ptr + i));
        acc = _mm512_add_epi64(acc, _mm512_sad_epu8(v, _mm512_setzero_si512()));
    }
    uint64_t tail_sum = 0u;
    if (full < len)
    {
        // Load across the file end into the 256B zero pad (verifies pad safety!)
        const uint32_t rem = len - full;
        const __mmask64 m = rem >= 64u ? ~UINT64_C(0) : ((UINT64_C(1) << rem) - 1u);
        const __m512i v = _mm512_maskz_loadu_epi8(m, (const void*)(ptr + full));
        acc = _mm512_add_epi64(acc, _mm512_sad_epu8(v, _mm512_setzero_si512()));
    }
    else
    {
        // Still exercise 64B load into the 256B zero tail (must be all zeros!)
        const __m512i z = _mm512_loadu_si512((const void*)(ptr + len));
        tail_sum += (uint64_t)_mm512_test_epi64_mask(z, z);
    }
    uint64_t lanes[8];
    _mm512_storeu_si512((void*)lanes, acc);
    uint64_t s = tail_sum;
    for (int k = 0; k < 8; k += 1)
    {
        s += lanes[k];
    }
    return s;
}

static int dir_cache_get(DirCache* dc, uint32_t dir_off, uint32_t dir_len)
{
    for (uint32_t i = 0u; i < dc->count; i += 1u)
    {
        if (dc->lens[i] == dir_len && memcmp(dc->strtab + dc->offs[i], dc->strtab + dir_off, dir_len) == 0)
        {
            return dc->fds[i];
        }
    }
    const char* const dpath = dc->strtab + dir_off;
    const int fd = open(dpath, O_RDONLY | O_DIRECTORY | O_CLOEXEC);
    if (dc->count < 128u)
    {
        dc->fds[dc->count] = fd;
        dc->offs[dc->count] = dir_off;
        dc->lens[dc->count] = dir_len;
        dc->count += 1u;
    }
    return fd;
}

typedef struct Arena
{
    uint8_t* base;
    size_t cap;
    size_t used;
    size_t pop_end;
    size_t map_limit;
} Arena;

static void arena_init(Arena* a, size_t cap, int use_thp_first2m)
{
    a->base = (uint8_t*)mmap(NULL, cap, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
    if (a->base == MAP_FAILED)
    {
        perror("mmap arena");
        exit(1);
    }
    madvise(a->base, cap, MADV_NOHUGEPAGE);
    if (use_thp_first2m && cap >= (2u << 20))
    {
        madvise(a->base, 2u << 20, MADV_HUGEPAGE);
    }
    a->cap = cap;
    a->used = 0u;
    a->pop_end = use_thp_first2m ? (2u << 20) : 0u;
    a->map_limit = cap;
}

static uint8_t* arena_alloc(Arena* a, size_t bytes, int pre_populate)
{
    const size_t start = (a->used + 63u) & ~((size_t)63u);
    const size_t end = start + bytes;
    if (end > a->map_limit)
    {
        fprintf(stderr, "arena overflow\n");
        exit(1);
    }
    if (pre_populate && end > a->pop_end)
    {
        const size_t p0 = a->pop_end & ~((size_t)4095u);
        size_t p1 = (end + 65535u) & ~((size_t)65535u);
        if (p1 > a->map_limit)
        {
            p1 = a->map_limit & ~((size_t)4095u);
        }
        if (p1 > p0)
        {
            (void)madvise(a->base + p0, p1 - p0, MADV_POPULATE_WRITE);
            a->pop_end = p1;
        }
    }
    a->used = end;
    return a->base + start;
}

typedef struct WfpView
{
    const uint8_t* base;
    size_t size;
    const WfpSlot* slots;
    const char* strtab;
    uint32_t ht_mask;
    int fd;
} WfpView;

static void wfp_open(WfpView* w, const char* path, int use_populate)
{
    const int fd = open(path, O_RDONLY);
    if (fd < 0)
    {
        fprintf(stderr, "open wfp %s failed: %s\n", path, strerror(errno));
        exit(1);
    }
    struct stat st;
    if (fstat(fd, &st) != 0 || st.st_size < (off_t)sizeof(WfpHeader))
    {
        fprintf(stderr, "fstat wfp %s failed\n", path);
        exit(1);
    }
    const int mflags = MAP_PRIVATE | (use_populate ? MAP_POPULATE : 0);
    void* const m = mmap(NULL, (size_t)st.st_size, PROT_READ, mflags, fd, 0);
    if (m == MAP_FAILED)
    {
        perror("mmap wfp");
        exit(1);
    }
    const WfpHeader* const h = (const WfpHeader*)m;
    if (memcmp(h->magic, WFP_MAGIC, 8u) != 0)
    {
        fprintf(stderr, "bad wfp magic in %s\n", path);
        exit(1);
    }
    w->base = (const uint8_t*)m;
    w->size = (size_t)st.st_size;
    w->slots = (const WfpSlot*)((const uint8_t*)m + h->ht_off);
    w->strtab = (const char*)((const uint8_t*)m + h->strtab_off);
    w->ht_mask = h->ht_mask;
    w->fd = fd;
}

static inline const WfpSlot* wfp_lookup(const WfpView* w, const char* rel, uint32_t rlen)
{
    const uint64_t h = fnv1a_64(rel, rlen);
    uint32_t s = (uint32_t)(h & w->ht_mask);
    for (;;)
    {
        const WfpSlot* const sl = &w->slots[s];
        if (sl->hash == 0u)
        {
            return NULL;
        }
        if (sl->hash == h && sl->name_len == rlen && memcmp(w->strtab + sl->name_off, rel, rlen) == 0)
        {
            return sl;
        }
        s = (s + 1u) & w->ht_mask;
    }
}

static uint32_t hdr_fd_keep_limit(void)
{
    static uint32_t cached = UINT32_MAX;
    if (cached == UINT32_MAX)
    {
        struct rlimit rl;
        if (getrlimit(RLIMIT_NOFILE, &rl) == 0 && rl.rlim_cur >= 512u)
        {
            const rlim_t half = rl.rlim_cur / 2u;
            cached = half < 2048u ? (uint32_t)half : 2048u;
        }
        else
        {
            cached = 0u;
        }
    }
    return cached;
}

static uint64_t read_loose_file(int fd, uint32_t hint_sz, int do_fstat, int allow_mmap, int defer_close,
                                int reuse_src_buf, uint32_t* kept_fds, Arena* arena, uint8_t* src_buf, size_t src_cap,
                                int pre_populate)
{
    uint64_t sum = 0u;
    uint32_t fsz = hint_sz;
    const uint32_t keep_lim = hdr_fd_keep_limit();
    if (do_fstat)
    {
        struct stat st;
        if (fstat(fd, &st) != 0 || st.st_size < 0)
        {
            close(fd);
            fprintf(stderr, "fstat failed\n");
            exit(1);
        }
        fsz = (uint32_t)st.st_size;
    }
    if (allow_mmap && fsz >= 65536u)
    {
        const size_t map_len = ((size_t)fsz + 4095u) & ~((size_t)4095u);
        const size_t reserve = map_len + 4096u;
        const size_t at = (arena->map_limit - reserve) & ~((size_t)4095u);
        void* const m = mmap(arena->base + at, (size_t)fsz, PROT_READ, MAP_PRIVATE | MAP_FIXED, fd, 0);
        if (m == MAP_FAILED)
        {
            perror("mmap fixed");
            exit(1);
        }
        arena->map_limit = at;
        if (defer_close && *kept_fds < keep_lim)
        {
            *kept_fds += 1u;
        }
        else
        {
            close(fd);
        }
        sum = touch_bytes_avx512((const uint8_t*)m, fsz);
    }
    else if (!do_fstat && hint_sz < 65536u)
    {
        // #5247 Part 1: fstat-free single read up to 64 KiB into reusable src_buf (or arena)
        uint8_t* const dst = reuse_src_buf ? src_buf : arena_alloc(arena, 65536u + WFP_SRC_PAD, pre_populate);
        const ssize_t r = read(fd, dst, 65536u);
        if (r < 0)
        {
            perror("read 5247");
            exit(1);
        }
        const uint32_t got = (uint32_t)r;
        if (!reuse_src_buf)
        {
            arena->used = (size_t)(dst - arena->base) + (size_t)got + WFP_SRC_PAD;
        }
        memset(dst + got, 0, WFP_SRC_PAD);
        if (defer_close && *kept_fds < keep_lim)
        {
            *kept_fds += 1u;
        }
        else
        {
            close(fd);
        }
        sum = touch_bytes_avx512(dst, got);
    }
    else
    {
        uint8_t* const dst = (reuse_src_buf && (size_t)fsz + WFP_SRC_PAD <= src_cap)
                                 ? src_buf
                                 : arena_alloc(arena, (size_t)fsz + WFP_SRC_PAD, pre_populate);
        uint32_t got = 0u;
        while (got < fsz)
        {
            const ssize_t r = read(fd, dst + got, (size_t)(fsz - got));
            if (r <= 0)
            {
                break;
            }
            got += (uint32_t)r;
        }
        memset(dst + got, 0, WFP_SRC_PAD);
        if (defer_close && *kept_fds < keep_lim)
        {
            *kept_fds += 1u;
        }
        else
        {
            close(fd);
        }
        sum = touch_bytes_avx512(dst, got);
    }
    return sum;
}

int main(int argc, char** argv)
{
    if (argc < 3)
    {
        fprintf(stderr, "usage: %s <mode> <events.bin> [pack.wfp] [--print]\n", argv[0]);
        return 2;
    }
    const char* const mode = argv[1];
    const char* const evb_path = argv[2];
    const char* wfp_path = NULL;
    int print_out = 0;
    for (int i = 3; i < argc; i += 1)
    {
        if (strcmp(argv[i], "--print") == 0)
        {
            print_out = 1;
        }
        else
        {
            wfp_path = argv[i];
        }
    }

    const int efd = open(evb_path, O_RDONLY);
    if (efd < 0)
    {
        fprintf(stderr, "open %s failed: %s\n", evb_path, strerror(errno));
        return 1;
    }
    struct stat est;
    if (fstat(efd, &est) != 0)
    {
        close(efd);
        return 1;
    }
    const uint8_t* const emap = (const uint8_t*)mmap(NULL, (size_t)est.st_size, PROT_READ, MAP_PRIVATE | MAP_POPULATE, efd, 0);
    close(efd);
    if (emap == MAP_FAILED)
    {
        perror("mmap evb");
        return 1;
    }
    const EvbHeader* const eh = (const EvbHeader*)emap;
    if (memcmp(eh->magic, EVB_MAGIC, 8u) != 0)
    {
        fprintf(stderr, "bad evb magic\n");
        return 1;
    }
    const EvbEvent* const evs = (const EvbEvent*)(emap + eh->events_off);
    const char* const strtab = (const char*)(emap + eh->strtab_off);
    const uint32_t nev = eh->event_count;
    const int batch_mode = (int)eh->batch_mode;

    if (strcmp(mode, "noop") == 0)
    {
        if (print_out)
        {
            printf("mode=noop us=0.0 checksum=0\n");
        }
        return 0;
    }

    const uint64_t t0 = now_ns();
    uint64_t checksum = 0u;
    uint32_t files_touched = 0u;

    if (strcmp(mode, "wfp_all_priv") == 0 || strcmp(mode, "wfp_all_pop") == 0)
    {
        if (wfp_path == NULL)
        {
            fprintf(stderr, "mode %s requires pack.wfp\n", mode);
            return 2;
        }
        WfpView w;
        wfp_open(&w, wfp_path, strcmp(mode, "wfp_all_pop") == 0);
        for (uint32_t i = 0u; i < nev; i += 1u)
        {
            const EvbEvent* const e = &evs[i];
            if (e->kind != EVT_MAIN_C && e->kind != EVT_HDR_SYS_FIRST && e->kind != EVT_HDR_PROJ_FIRST)
            {
                continue;
            }
            const WfpSlot* const sl = wfp_lookup(&w, strtab + e->rel_off, e->rel_len);
            if (sl == NULL)
            {
                fprintf(stderr, "wfp miss: %s\n", strtab + e->rel_off);
                return 1;
            }
            checksum += touch_bytes_avx512(w.base + sl->data_off, sl->data_len);
            files_touched += 1u;
        }
    }
    else if (strcmp(mode, "loose_naive") == 0)
    {
        Arena arena;
        arena_init(&arena, 128u << 20, 0);
        const size_t src_cap = 2u << 20;
        uint8_t* const src_buf = (uint8_t*)mmap(NULL, src_cap, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
        DirCache dc;
        memset(&dc, 0, sizeof(dc));
        dc.strtab = strtab;
        uint32_t kept = 0u;
        for (uint32_t i = 0u; i < nev; i += 1u)
        {
            const EvbEvent* const e = &evs[i];
            if (e->kind != EVT_MAIN_C && e->kind != EVT_HDR_SYS_FIRST && e->kind != EVT_HDR_PROJ_FIRST)
            {
                continue;
            }
            const int dfd = dir_cache_get(&dc, e->dir_off, e->dir_len);
            const int fd = dfd >= 0 ? openat(dfd, strtab + e->base_off, O_RDONLY) : open(strtab + e->abs_off, O_RDONLY);
            if (fd < 0)
            {
                fprintf(stderr, "open fail %s\n", strtab + e->abs_off);
                return 1;
            }
            checksum += read_loose_file(fd, e->size, 1, 0, 0, e->kind == EVT_MAIN_C, &kept, &arena, src_buf, src_cap, 0);
            files_touched += 1u;
        }
    }
    else if (strcmp(mode, "loose_stock") == 0)
    {
        Arena arena;
        arena_init(&arena, 128u << 20, 1);
        const size_t src_cap = 2u << 20;
        uint8_t* const src_buf = (uint8_t*)mmap(NULL, src_cap, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
        DirCache dc;
        memset(&dc, 0, sizeof(dc));
        dc.strtab = strtab;
        uint32_t kept = 0u;
        uint8_t dent_buf[32768];
        for (uint32_t i = 0u; i < nev; i += 1u)
        {
            const EvbEvent* const e = &evs[i];
            if (e->kind == EVT_MAIN_C || e->kind == EVT_HDR_SYS_FIRST || e->kind == EVT_HDR_PROJ_FIRST)
            {
                int fd;
                if ((e->flags & EVF_FULL_PATH) != 0u)
                {
                    fd = open(strtab + e->abs_off, O_RDONLY);
                }
                else
                {
                    const int dfd = dir_cache_get(&dc, e->dir_off, e->dir_len);
                    fd = dfd >= 0 ? openat(dfd, strtab + e->base_off, O_RDONLY) : open(strtab + e->abs_off, O_RDONLY);
                }
                if (fd < 0)
                {
                    fprintf(stderr, "stock open fail %s\n", strtab + e->abs_off);
                    return 1;
                }
                const int allow_mm = (!batch_mode && (e->flags & EVF_STOCK_MMAP) != 0u);
                const int defer_cl = (!batch_mode && e->kind != EVT_MAIN_C);
                checksum += read_loose_file(fd, e->size, 1, allow_mm, defer_cl, e->kind == EVT_MAIN_C, &kept, &arena, src_buf, src_cap, 1);
                files_touched += 1u;
            }
            else if (e->kind == EVT_HDR_REPEAT)
            {
                int fd;
                if ((e->flags & EVF_FULL_PATH) != 0u)
                {
                    fd = open(strtab + e->abs_off, O_RDONLY);
                }
                else
                {
                    const int dfd = dir_cache_get(&dc, e->dir_off, e->dir_len);
                    fd = dfd >= 0 ? openat(dfd, strtab + e->base_off, O_RDONLY) : open(strtab + e->abs_off, O_RDONLY);
                }
                if (fd >= 0)
                {
                    struct stat st;
                    (void)fstat(fd, &st);
                    if (!batch_mode && kept < hdr_fd_keep_limit())
                    {
                        kept += 1u;
                    }
                    else
                    {
                        close(fd);
                    }
                }
            }
            else if (e->kind == EVT_PROBE_FAIL)
            {
                const int dfd = dir_cache_get(&dc, e->dir_off, e->dir_len);
                const int fd = dfd >= 0 ? openat(dfd, strtab + e->base_off, O_RDONLY) : open(strtab + e->abs_off, O_RDONLY);
                if (fd >= 0)
                {
                    close(fd);
                }
            }
            else if (e->kind == EVT_DIR_READ)
            {
                const int dfd = open(strtab + e->abs_off, O_RDONLY | O_DIRECTORY | O_CLOEXEC);
                if (dfd >= 0)
                {
                    while (syscall(SYS_getdents64, dfd, dent_buf, sizeof(dent_buf)) > 0)
                    {
                    }
                    close(dfd);
                }
            }
        }
    }
    else if (strcmp(mode, "loose_5247") == 0 || strcmp(mode, "wfp_hdr_priv") == 0 ||
             strcmp(mode, "wfp_sdk_priv") == 0 || strcmp(mode, "wfp_sdk_pop") == 0)
    {
        const int is_hdr = (strcmp(mode, "wfp_hdr_priv") == 0);
        const int is_sdk = (strcmp(mode, "wfp_sdk_priv") == 0 || strcmp(mode, "wfp_sdk_pop") == 0);
        const int is_sdk_pop = (strcmp(mode, "wfp_sdk_pop") == 0);
        WfpView w;
        if (is_hdr || is_sdk)
        {
            if (wfp_path == NULL)
            {
                fprintf(stderr, "mode %s requires pack.wfp\n", mode);
                return 2;
            }
            wfp_open(&w, wfp_path, is_sdk_pop);
        }
        Arena arena;
        arena_init(&arena, 128u << 20, 1);
        const size_t src_cap = 2u << 20;
        uint8_t* const src_buf = (uint8_t*)mmap(NULL, src_cap, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
        DirCache dc;
        memset(&dc, 0, sizeof(dc));
        dc.strtab = strtab;
        uint32_t kept = 0u;
        uint8_t dent_buf[32768];
        for (uint32_t i = 0u; i < nev; i += 1u)
        {
            const EvbEvent* const e = &evs[i];
            if (e->kind == EVT_MAIN_C)
            {
                const int dfd = dir_cache_get(&dc, e->dir_off, e->dir_len);
                const int fd = dfd >= 0 ? openat(dfd, strtab + e->base_off, O_RDONLY) : open(strtab + e->abs_off, O_RDONLY);
                if (fd < 0)
                {
                    fprintf(stderr, "5247 open fail %s\n", strtab + e->abs_off);
                    return 1;
                }
                // #5247 Part 1: skip fstat on <64K .c reads
                const int do_fs = (e->size >= 65536u);
                checksum += read_loose_file(fd, e->size, do_fs, 0, 0, 1, &kept, &arena, src_buf, src_cap, 1);
                files_touched += 1u;
            }
            else if (e->kind == EVT_HDR_SYS_FIRST)
            {
                if (is_hdr || is_sdk)
                {
                    const WfpSlot* const sl = wfp_lookup(&w, strtab + e->rel_off, e->rel_len);
                    if (sl == NULL)
                    {
                        fprintf(stderr, "wfp sys miss: %s\n", strtab + e->rel_off);
                        return 1;
                    }
                    checksum += touch_bytes_avx512(w.base + sl->data_off, sl->data_len);
                    files_touched += 1u;
                }
                else
                {
                    const int dfd = dir_cache_get(&dc, e->dir_off, e->dir_len);
                    const int fd = dfd >= 0 ? openat(dfd, strtab + e->base_off, O_RDONLY) : open(strtab + e->abs_off, O_RDONLY);
                    if (fd < 0)
                    {
                        fprintf(stderr, "5247 sys open fail %s\n", strtab + e->abs_off);
                        return 1;
                    }
                    const int allow_mm = (!batch_mode && (e->flags & EVF_STOCK_MMAP) != 0u);
                    checksum += read_loose_file(fd, e->size, 1, allow_mm, !batch_mode, 0, &kept, &arena, src_buf, src_cap, 1);
                    files_touched += 1u;
                }
            }
            else if (e->kind == EVT_HDR_PROJ_FIRST)
            {
                if (is_hdr)
                {
                    const WfpSlot* const sl = wfp_lookup(&w, strtab + e->rel_off, e->rel_len);
                    if (sl == NULL)
                    {
                        fprintf(stderr, "wfp proj miss: %s\n", strtab + e->rel_off);
                        return 1;
                    }
                    checksum += touch_bytes_avx512(w.base + sl->data_off, sl->data_len);
                    files_touched += 1u;
                }
                else
                {
                    // #5247: dirfd openat even on quoted includes
                    const int dfd = dir_cache_get(&dc, e->dir_off, e->dir_len);
                    const int fd = dfd >= 0 ? openat(dfd, strtab + e->base_off, O_RDONLY) : open(strtab + e->abs_off, O_RDONLY);
                    if (fd < 0)
                    {
                        fprintf(stderr, "5247 proj open fail %s\n", strtab + e->abs_off);
                        return 1;
                    }
                    const int allow_mm = (!batch_mode && (e->flags & EVF_STOCK_MMAP) != 0u);
                    checksum += read_loose_file(fd, e->size, 1, allow_mm, !batch_mode, 0, &kept, &arena, src_buf, src_cap, 1);
                    files_touched += 1u;
                }
            }
            else if (e->kind == EVT_HDR_REPEAT)
            {
                // #5247 Part 3: 0 syscalls on repeated relative/canonical includes!
                continue;
            }
            else if (e->kind == EVT_PROBE_FAIL)
            {
                if (is_hdr)
                {
                    continue;
                }
                if ((e->flags & EVF_SKIP_5247_PRB) != 0u)
                {
                    continue;
                }
                const int dfd = dir_cache_get(&dc, e->dir_off, e->dir_len);
                const int fd = dfd >= 0 ? openat(dfd, strtab + e->base_off, O_RDONLY) : open(strtab + e->abs_off, O_RDONLY);
                if (fd >= 0)
                {
                    close(fd);
                }
            }
            else if (e->kind == EVT_DIR_READ)
            {
                if (is_hdr)
                {
                    continue;
                }
                // In wfp_sdk_priv, skip /usr/include & clang/23/include getdents64 (marked EVF_SKIP_5247_PRB)
                if (is_sdk && (e->flags & EVF_SKIP_5247_PRB) != 0u)
                {
                    continue;
                }
                const int dfd = open(strtab + e->abs_off, O_RDONLY | O_DIRECTORY | O_CLOEXEC);
                if (dfd >= 0)
                {
                    while (syscall(SYS_getdents64, dfd, dent_buf, sizeof(dent_buf)) > 0)
                    {
                    }
                    close(dfd);
                }
            }
        }
    }
    else
    {
        fprintf(stderr, "unknown mode %s\n", mode);
        return 2;
    }

    const uint64_t t1 = now_ns();
    if (eh->expected_checksum != 0u && checksum != eh->expected_checksum)
    {
        fprintf(stderr, "CHECKSUM MISMATCH mode=%s got=%llu exp=%llu\n",
                mode, (unsigned long long)checksum, (unsigned long long)eh->expected_checksum);
        return 3;
    }
    if (print_out)
    {
        printf("mode=%s files=%u us=%.1f checksum=%llu\n",
               mode, files_touched, (double)(t1 - t0) / 1000.0, (unsigned long long)checksum);
    }
    return 0;
}
