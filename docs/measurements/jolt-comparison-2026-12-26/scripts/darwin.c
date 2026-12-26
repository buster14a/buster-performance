// What jolt's compiler takes from macOS, on Linux x86-64: the calls behind `jolt build`. The file watcher's are stubs.
#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <immintrin.h>
#include <limits.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>

typedef unsigned char u8;

// Status in selfhost/jolt.jt: the fields of Darwin's struct stat that it reads.
typedef struct
{
    int32_t device;
    int32_t mode;
    int64_t inode;
    int32_t owner;
    u8 unused[28];
    int64_t modified_seconds, modified_nanos;
    u8 other_times[32];
    int64_t size;
    u8 rest[40];
} DarwinStatus;

_Static_assert(sizeof(DarwinStatus) == 144, "Darwin arm64 struct stat has 144 bytes");

static int darwin_errno;

int* darwin___error(void)
{
    darwin_errno = errno == EAGAIN ? 35 : errno;
    return &darwin_errno;
}

long darwin_clock_gettime_nsec_np(int id)
{
    struct timespec t;
    clock_gettime(id == 4 ? CLOCK_MONOTONIC_RAW : CLOCK_MONOTONIC, &t);
    return t.tv_sec * 1000000000L + t.tv_nsec;
}

int darwin_open(const char* path, int flags, ...)
{
    va_list args;
    va_start(args, flags);
    int mode = flags & 0x200 ? va_arg(args, int) : 0;
    va_end(args);
    int own = flags & 3;
    own |= flags & 0x4 ? O_NONBLOCK : 0;
    own |= flags & 0x100 ? O_NOFOLLOW : 0;
    own |= flags & 0x200 ? O_CREAT : 0;
    own |= flags & 0x1000000 ? O_CLOEXEC : 0;
    return open(path, own, mode);
}

static int convert(int result, const struct stat* from, DarwinStatus* to)
{
    if (result == 0)
    {
        memset(to, 0, sizeof *to);
        to->device = (int32_t)from->st_dev;
        to->mode = (int32_t)(from->st_mode & 0xffff) | (int32_t)(from->st_nlink << 16);
        to->inode = (int64_t)from->st_ino;
        to->owner = (int32_t)from->st_uid;
        to->modified_seconds = from->st_mtim.tv_sec;
        to->modified_nanos = from->st_mtim.tv_nsec;
        to->size = from->st_size;
    }
    return result;
}

int darwin_fstat(int fd, DarwinStatus* to)
{
    struct stat from;
    return convert(fstat(fd, &from), &from, to);
}

int darwin_stat(const char* path, DarwinStatus* to)
{
    struct stat from;
    return convert(stat(path, &from), &from, to);
}

int darwin_lstat(const char* path, DarwinStatus* to)
{
    struct stat from;
    return convert(lstat(path, &from), &from, to);
}

void* darwin_realpath(const char* path, void* buffer)
{
    return realpath(path, buffer);
}

// SHA-256 with the CPU's instructions, as Apple's library does it with Arm's.
static const uint32_t round_constants[64] __attribute__((aligned(16))) = {
    0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
    0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
    0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
    0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
    0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
    0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
    0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
    0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2,
};

__attribute__((target("sha,sse4.1,ssse3"))) static void compress(__m128i* abef, __m128i* cdgh, const u8* p)
{
    const __m128i swap = _mm_set_epi64x(0x0c0d0e0f08090a0b, 0x0405060700010203);
    __m128i w[4];
    __m128i a = *abef;
    __m128i c = *cdgh;
    for (int i = 0; i < 4; i += 1)
    {
        w[i] = _mm_shuffle_epi8(_mm_loadu_si128((const __m128i*)(p + 16 * i)), swap);
    }
    for (int i = 0; i < 16; i += 1)
    {
        __m128i now = w[i & 3];
        __m128i sum = _mm_add_epi32(now, _mm_load_si128((const __m128i*)(round_constants + 4 * i)));
        c = _mm_sha256rnds2_epu32(c, a, sum);
        a = _mm_sha256rnds2_epu32(a, c, _mm_shuffle_epi32(sum, 0x0e));
        if (i < 12)
        {
            __m128i t = _mm_sha256msg1_epu32(now, w[(i + 1) & 3]);
            t = _mm_add_epi32(t, _mm_alignr_epi8(w[(i + 3) & 3], w[(i + 2) & 3], 4));
            w[i & 3] = _mm_sha256msg2_epu32(t, w[(i + 3) & 3]);
        }
    }
    *abef = _mm_add_epi32(*abef, a);
    *cdgh = _mm_add_epi32(*cdgh, c);
}

__attribute__((target("sha,sse4.1,ssse3"))) void* darwin_CC_SHA256(const void* data, int length, void* digest)
{
    uint32_t n = (uint32_t)length;
    const u8* p = data;
    __m128i abef = _mm_set_epi32(0x6a09e667, (int)0xbb67ae85, 0x510e527f, (int)0x9b05688c);
    __m128i cdgh = _mm_set_epi32(0x3c6ef372, (int)0xa54ff53a, 0x1f83d9ab, 0x5be0cd19);
    uint64_t bits = __builtin_bswap64((uint64_t)n * 8);
    for (; n >= 64; n -= 64, p += 64)
    {
        compress(&abef, &cdgh, p);
    }
    u8 tail[128] = {0};
    uint32_t end = n < 56 ? 64 : 128;
    memcpy(tail, p, n);
    tail[n] = 0x80;
    memcpy(tail + end - 8, &bits, 8);
    compress(&abef, &cdgh, tail);
    if (end == 128)
    {
        compress(&abef, &cdgh, tail + 64);
    }
    uint32_t s[8];
    _mm_storeu_si128((__m128i*)s, abef);        // f e b a
    _mm_storeu_si128((__m128i*)(s + 4), cdgh);  // h g d c
    uint32_t order[8] = {s[3], s[2], s[7], s[6], s[1], s[0], s[5], s[4]};
    for (int i = 0; i < 8; i += 1)
    {
        order[i] = __builtin_bswap32(order[i]);
    }
    memcpy(digest, order, 32);
    return digest;
}

int darwin_kqueue(void) { return -1; }
int darwin_kevent(int q, void* a, int n, void* b, int m, void* t) { (void)q; (void)a; (void)n; (void)b; (void)m; (void)t; return -1; }
int darwin_fcntl(int fd, int command, ...) { (void)fd; (void)command; return -1; }
void* darwin_signal(int number, void* handler) { (void)number; (void)handler; return (void*)-1; }
extern char** environ;
char*** darwin__NSGetEnviron(void) { return &environ; }
int darwin_posix_spawnattr_init(void* a) { (void)a; return EINVAL; }
int darwin_posix_spawnattr_destroy(void* a) { (void)a; return EINVAL; }
int darwin_posix_spawnattr_setsigdefault(void* a, void* s) { (void)a; (void)s; return EINVAL; }
int darwin_posix_spawnattr_setflags(void* a, int f) { (void)a; (void)f; return EINVAL; }
int darwin_posix_spawn(void* p, void* f, void* a, void* b, void* v, void* e) { (void)p; (void)f; (void)a; (void)b; (void)v; (void)e; return EINVAL; }
int darwin__NSGetExecutablePath(void* b, void* n) { (void)b; (void)n; return -1; }
