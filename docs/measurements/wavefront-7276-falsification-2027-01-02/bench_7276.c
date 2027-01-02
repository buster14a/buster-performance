// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Standalone <200-line 9700X falsification microbenchmark for buster#7276.
#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <immintrin.h>
#include <linux/perf_event.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/inotify.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <time.h>
#include <unistd.h>

typedef struct { size_t lo, hi_old, hi_new; int64_t delta_l; } WfDiffSpan;
typedef struct { uint64_t cyc, ucyc, insn, bmiss, mflt, ns; } Sample;

static inline uint64_t count_nl_avx512(const uint8_t* p, size_t n) {
    const __m512i nl = _mm512_set1_epi8('\n');
    uint64_t c = 0; size_t i = 0;
    for (; i + 64 <= n; i += 64)
        c += (uint64_t)__builtin_popcountll(_mm512_cmpeq_epi8_mask(_mm512_loadu_si512(p + i), nl));
    if (i < n) {
        __mmask64 km = (__mmask64)((1ULL << (n - i)) - 1ULL);
        c += (uint64_t)__builtin_popcountll(_mm512_mask_cmpeq_epi8_mask(km, _mm512_maskz_loadu_epi8(km, p + i), nl));
    }
    return c;
}

__attribute__((noinline, section(".text.wf_daemon_diff")))
static WfDiffSpan wf_diff_scan_avx512(const uint8_t* a, size_t an, const uint8_t* b, size_t bn) {
    size_t min_n = an < bn ? an : bn, lo = 0, suf = 0;
    for (; lo + 128 <= min_n; lo += 128) {
        uint64_t m0 = (uint64_t)_mm512_cmpeq_epi8_mask(_mm512_loadu_si512(a + lo), _mm512_loadu_si512(b + lo));
        uint64_t m1 = (uint64_t)_mm512_cmpeq_epi8_mask(_mm512_loadu_si512(a + lo + 64), _mm512_loadu_si512(b + lo + 64));
        if ((m0 & m1) != ~0ULL) { lo += (m0 != ~0ULL) ? (size_t)__builtin_ctzll(~m0) : 64 + (size_t)__builtin_ctzll(~m1); goto rev; }
    }
    while (lo < min_n && a[lo] == b[lo]) lo++;
rev: ;
    size_t max_s = min_n - lo;
    for (; suf + 128 <= max_s; suf += 128) {
        uint64_t m0 = (uint64_t)_mm512_cmpeq_epi8_mask(_mm512_loadu_si512(a + an - suf - 64), _mm512_loadu_si512(b + bn - suf - 64));
        uint64_t m1 = (uint64_t)_mm512_cmpeq_epi8_mask(_mm512_loadu_si512(a + an - suf - 128), _mm512_loadu_si512(b + bn - suf - 128));
        if ((m0 & m1) != ~0ULL) { suf += (m0 != ~0ULL) ? (size_t)__builtin_clzll(~m0) : 64 + (size_t)__builtin_clzll(~m1); goto done; }
    }
    while (suf < max_s && a[an - 1 - suf] == b[bn - 1 - suf]) suf++;
done: ;
    size_t ho = an - suf, hn = bn - suf;
    int64_t dl = (int64_t)count_nl_avx512(b + lo, hn - lo) - (int64_t)count_nl_avx512(a + lo, ho - lo);
    return (WfDiffSpan){ lo, ho, hn, dl };
}

static int open_ev(uint32_t type, uint64_t cfg, int grp, int excl_k) {
    struct perf_event_attr pe; memset(&pe, 0, sizeof(pe));
    pe.type = type; pe.size = sizeof(pe); pe.config = cfg;
    pe.disabled = (grp < 0); pe.exclude_kernel = (unsigned)excl_k; pe.exclude_hv = 1;
    if (grp < 0) pe.read_format = PERF_FORMAT_GROUP | PERF_FORMAT_TOTAL_TIME_ENABLED | PERF_FORMAT_TOTAL_TIME_RUNNING;
    int fd = (int)syscall(__NR_perf_event_open, &pe, 0, -1, grp, 0);
    if (fd < 0) { perror("perf_event_open"); exit(2); }
    return fd;
}
static int cmp_u64(const void* a, const void* b) { uint64_t x = *(const uint64_t*)a, y = *(const uint64_t*)b; return (x > y) - (x < y); }
static uint64_t now_ns(void) { struct timespec ts; clock_gettime(CLOCK_MONOTONIC_RAW, &ts); return (uint64_t)ts.tv_sec * 1000000000ULL + (uint64_t)ts.tv_nsec; }
static uint8_t* alloc_thp(size_t sz) {
    size_t cap = (sz + (2u << 20)) & ~((size_t)(2u << 20) - 1);
    uint8_t* p = mmap(NULL, cap, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (p == MAP_FAILED) { perror("mmap"); exit(2); }
    (void)madvise(p, cap, MADV_HUGEPAGE); (void)madvise(p, cap, MADV_POPULATE_WRITE);
    return p;
}
static void read_all(int fd, uint8_t* b, size_t n) {
    for (size_t o = 0; o < n; ) { ssize_t r = pread(fd, b + o, n - o, (off_t)o); if (r <= 0) { perror("pread"); exit(2); } o += (size_t)r; }
}
static void write_all(int fd, const uint8_t* b, size_t n, off_t pos) {
    for (size_t o = 0; o < n; ) { ssize_t w = pwrite(fd, b + o, n - o, pos + (off_t)o); if (w <= 0) { perror("pwrite"); exit(2); } o += (size_t)w; }
}
static size_t fill_variant(uint8_t* dst, const uint8_t* orig, size_t n, size_t mid, int edited, int shift) {
    memcpy(dst, orig, mid);
    if (!edited) { memcpy(dst + mid, orig + mid, n - mid); return n; }
    dst[mid] = '\n'; dst[mid + 1] = (uint8_t)(orig[mid] ^ 0x20);
    if (shift) { memcpy(dst + mid + 2, orig + mid + 1, n - mid - 1); return n + 1; }
    memcpy(dst + mid + 2, orig + mid + 2, n - mid - 2); return n;
}

int main(int argc, char** argv) {
    if (argc < 8) { fprintf(stderr, "usage: %s src obj obj_sz dirty_sz mode evict iters\n", argv[0]); return 1; }
    const char *src_path = argv[1], *obj_path = argv[2];
    size_t obj_sz = strtoull(argv[3], NULL, 0), dirty_sz = strtoull(argv[4], NULL, 0);
    int mode = atoi(argv[5]), evict = atoi(argv[6]), iters = atoi(argv[7]), shift = (strncmp(src_path, "/dev/shm", 8) == 0);
    struct stat st; if (stat(src_path, &st) != 0) { perror("stat"); return 2; }
    size_t base_len = (size_t)st.st_size, mid = base_len / 2;
    uint8_t *orig = alloc_thp(base_len + 4096), *old_b = alloc_thp(base_len + 4096), *new_b = alloc_thp(base_len + 4096);
    uint8_t *obj_src = alloc_thp(obj_sz + 4096), *ev_buf = evict ? alloc_thp(64u << 20) : NULL;
    int sfd0 = open(src_path, O_RDONLY); read_all(sfd0, orig, base_len); close(sfd0);
    while (mid < base_len - 4 && !(orig[mid] >= 'a' && orig[mid] <= 'z' && orig[mid + 1] >= 'a' && orig[mid + 1] <= 'z')) mid++;
    for (size_t i = 0; i < obj_sz; i += 64) obj_src[i] = (uint8_t)(i >> 6);
    int ofd = open(obj_path, O_RDWR | O_CREAT | O_TRUNC, 0644);
    if (ofd < 0 || ftruncate(ofd, (off_t)obj_sz) != 0) { perror("obj"); return 2; }
    uint8_t* omap = mmap(NULL, obj_sz, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_POPULATE, ofd, 0);
    if (omap == MAP_FAILED) { perror("mmap obj"); return 2; }
    memcpy(omap, obj_src, obj_sz);

    char dir_path[512]; strncpy(dir_path, src_path, sizeof(dir_path) - 1); dir_path[sizeof(dir_path) - 1] = 0;
    char* sl = strrchr(dir_path, '/'); if (sl) *sl = 0; else strcpy(dir_path, ".");
    int infd = inotify_init1(IN_NONBLOCK | IN_CLOEXEC);
    uint32_t imask = IN_CLOSE_WRITE | IN_MODIFY | IN_ATTRIB | IN_CREATE | IN_DELETE | IN_MOVED_FROM | IN_MOVED_TO | IN_DELETE_SELF | IN_MOVE_SELF;
    if (infd < 0 || inotify_add_watch(infd, dir_path, imask) < 0) { perror("inotify"); return 2; }
    int gfd = open_ev(PERF_TYPE_HARDWARE, PERF_COUNT_HW_CPU_CYCLES, -1, 0);
    (void)open_ev(PERF_TYPE_HARDWARE, PERF_COUNT_HW_CPU_CYCLES, gfd, 1);
    (void)open_ev(PERF_TYPE_HARDWARE, PERF_COUNT_HW_INSTRUCTIONS, gfd, 0);
    (void)open_ev(PERF_TYPE_HARDWARE, PERF_COUNT_HW_BRANCH_MISSES, gfd, 0);
    (void)open_ev(PERF_TYPE_SOFTWARE, PERF_COUNT_SW_PAGE_FAULTS_MIN, gfd, 0);

    size_t slot_sz = dirty_sz < 4096 ? dirty_sz : 4096, tail_sz = dirty_sz - slot_sz, tail_off = obj_sz - tail_sz, slot_off = 4096;
    Sample* smp = calloc((size_t)iters, sizeof(Sample));
    uint64_t ev_sink = 0, run_bad = 0; char ibuf[4096] __attribute__((aligned(8)));
    for (int it = -5; it < iters; it++) {
        int odd = (it & 1) != 0;
        size_t old_len = base_len, cur_len = base_len;
        if (mode <= 4) {
            old_len = fill_variant(old_b, orig, base_len, mid, (!odd && it > -5), shift);
            cur_len = fill_variant(new_b, orig, base_len, mid, odd, shift);
            if (mode <= 3) {
                int wfd = open(src_path, shift ? (O_WRONLY | O_TRUNC) : O_WRONLY);
                if (wfd < 0) { perror("edit open"); return 2; }
                if (shift) write_all(wfd, new_b, cur_len, 0);
                else write_all(wfd, new_b + mid, 2, (off_t)mid);
                close(wfd);
            }
        }
        obj_src[slot_off] = (uint8_t)it; obj_src[tail_off] = (uint8_t)(it + 1);
        if (ev_buf) for (size_t k = 0; k < (64u << 20); k += 64) { ev_buf[k] ^= (uint8_t)it; ev_sink += ev_buf[k]; }

        ioctl(gfd, PERF_EVENT_IOC_RESET, PERF_IOC_FLAG_GROUP);
        uint64_t t0 = now_ns();
        ioctl(gfd, PERF_EVENT_IOC_ENABLE, PERF_IOC_FLAG_GROUP);
        WfDiffSpan sp = { 0, 0, 0, 0 };
        if (mode <= 3) {
            ssize_t ir; while ((ir = read(infd, ibuf, sizeof(ibuf))) > 0) ev_sink += (uint64_t)ir;
            int rfd = open(src_path, O_RDONLY); struct stat rst; fstat(rfd, &rst); size_t rlen = (size_t)rst.st_size;
            if (mode == 2) { uint8_t* sm = mmap(NULL, rlen, PROT_READ, MAP_PRIVATE, rfd, 0); sp = wf_diff_scan_avx512(old_b, old_len, sm, rlen); munmap(sm, rlen); }
            else { read_all(rfd, new_b, rlen); if (mode != 3) sp = wf_diff_scan_avx512(old_b, old_len, new_b, rlen); }
            close(rfd);
        } else if (mode == 4) {
            sp = wf_diff_scan_avx512(old_b, old_len, new_b, cur_len);
        }
        if (mode == 0 || mode == 2 || mode == 5) {
            struct stat ost, pst; fstat(ofd, &ost); stat(obj_path, &pst);
            if (ost.st_ino != pst.st_ino || (size_t)ost.st_size < obj_sz) return 4;
            if (dirty_sz >= obj_sz) memcpy(omap, obj_src, obj_sz);
            else { memcpy(omap + slot_off, obj_src + slot_off, slot_sz); if (tail_sz) memcpy(omap + tail_off, obj_src + tail_off, tail_sz); }
            (void)syscall(__NR_utimensat, ofd, NULL, NULL, 0);
        } else if (mode == 1 || mode == 6) {
            if (dirty_sz >= obj_sz) write_all(ofd, obj_src, obj_sz, 0);
            else { write_all(ofd, obj_src + slot_off, slot_sz, (off_t)slot_off); if (tail_sz) write_all(ofd, obj_src + tail_off, tail_sz, (off_t)tail_off); }
        } else if (mode == 7) {
            unlink(obj_path); int ffd = open(obj_path, O_RDWR | O_CREAT | O_EXCL, 0644);
            write_all(ffd, obj_src, obj_sz, 0); close(ffd);
        }
        ioctl(gfd, PERF_EVENT_IOC_DISABLE, PERF_IOC_FLAG_GROUP);
        uint64_t t1 = now_ns();
        if ((mode <= 2 || mode == 4) && it >= 0 && (sp.lo != mid || sp.delta_l != (odd ? 1 : -1))) {
            fprintf(stderr, "DIFF MISMATCH it=%d lo=%zu(exp %zu) dl=%lld\n", it, sp.lo, mid, (long long)sp.delta_l); return 3;
        }
        uint64_t vals[8]; if (read(gfd, vals, sizeof(vals)) != (ssize_t)sizeof(vals)) return 2;
        if (vals[1] != vals[2]) run_bad++;
        if (it >= 0) smp[it] = (Sample){ vals[3], vals[4], vals[5], vals[6], vals[7], t1 - t0 };
    }
    int rfd = open(src_path, O_WRONLY | O_TRUNC); if (rfd >= 0) { write_all(rfd, orig, base_len, 0); close(rfd); }
    uint64_t *a[7]; for (int k = 0; k < 7; k++) a[k] = malloc((size_t)iters * 8);
    for (int i = 0; i < iters; i++) {
        a[0][i] = smp[i].cyc; a[1][i] = smp[i].ucyc; a[2][i] = smp[i].cyc > smp[i].ucyc ? smp[i].cyc - smp[i].ucyc : 0;
        a[3][i] = smp[i].insn; a[4][i] = smp[i].bmiss; a[5][i] = smp[i].mflt; a[6][i] = smp[i].ns;
    }
    for (int k = 0; k < 7; k++) qsort(a[k], (size_t)iters, 8, cmp_u64);
    int m = iters / 2, p9 = (iters * 9) / 10;
    printf("mode=%d evict=%d src=%zu obj=%zu dirty=%zu | med_cyc=%.3fM (p90=%.3fM u=%.3fM k=%.3fM) insn=%.3fM bmiss=%.2fK mflt=%llu wall=%.1fus bad_run=%llu sink=%llu\n",
           mode, evict, base_len, obj_sz, dirty_sz, a[0][m]/1e6, a[0][p9]/1e6, a[1][m]/1e6, a[2][m]/1e6, a[3][m]/1e6, a[4][m]/1e3, (unsigned long long)a[5][m], a[6][m]/1e3, (unsigned long long)run_bad, (unsigned long long)(ev_sink & 1));
    return 0;
}
