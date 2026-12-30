#include <immintrin.h>
#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>
static void bz_note(const char* f, int l, unsigned long long n)
{
    static unsigned char seen[65536];
    if (!seen[l & 65535]) { seen[l & 65535] = 1; char b[400]; int k = snprintf(b, sizeof b, "BZHI %s:%d index %llu\n", strrchr(f, '/') ? strrchr(f, '/') + 1 : f, l, n); int fd = open("/dev/shm/bz/log", O_WRONLY | O_CREAT | O_APPEND, 0644); if (fd >= 0) { if (write(fd, b, (size_t)k) < 0) {} close(fd); } }
}
static inline unsigned bz32(unsigned x, unsigned long long n, const char* f, int l) { if (__builtin_expect(n > 255u, 0)) bz_note(f, l, n); return __builtin_ia32_bzhi_si(x, (unsigned)n); }
static inline unsigned long long bz64(unsigned long long x, unsigned long long n, const char* f, int l) { if (__builtin_expect(n > 255u, 0)) bz_note(f, l, n); return __builtin_ia32_bzhi_di(x, n); }
#undef _bzhi_u32
#undef _bzhi_u64
#define _bzhi_u32(x, n) bz32((x), (n), __FILE__, __LINE__)
#define _bzhi_u64(x, n) bz64((x), (n), __FILE__, __LINE__)
