#define _GNU_SOURCE
#include <immintrin.h>
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/mman.h>
// reference implementations (byte loops), kept apart from the names under test
static void* r_memmove(void* d, const void* s, size_t n) { unsigned char* dd = d; const unsigned char* ss = s; if (dd < ss) { for (size_t i = 0; i < n; i++) dd[i] = ss[i]; } else { for (size_t i = n; i > 0; i--) dd[i-1] = ss[i-1]; } return d; }
static int r_memcmp(const void* a, const void* b, size_t n) { const unsigned char* x = a; const unsigned char* y = b; for (size_t i = 0; i < n; i++) if (x[i] != y[i]) return (int)x[i] - (int)y[i]; return 0; }
static size_t r_strlen(const char* s) { size_t n = 0; while (s[n]) n++; return n; }
static void* r_memchr(const void* m, int c, size_t n) { const unsigned char* p = m; for (size_t i = 0; i < n; i++) if (p[i] == (unsigned char)c) return (void*)(p + i); return NULL; }
static char* r_strchr(const char* s, int c) { for (;; s++) { if (*s == (char)c) return (char*)s; if (!*s) return NULL; } }
static char* r_strrchr(const char* s, int c) { const char* last = NULL; for (;; s++) { if (*s == (char)c) last = s; if (!*s) return (char*)last; } }
static int r_strcmp(const char* a, const char* b) { while (*a && *a == *b) { a++; b++; } return (int)(unsigned char)*a - (int)(unsigned char)*b; }
static int r_strncmp(const char* a, const char* b, size_t n) { for (size_t i = 0; i < n; i++) { if (a[i] != b[i] || !a[i]) return (int)(unsigned char)a[i] - (int)(unsigned char)b[i]; } return 0; }
static char* r_strstr(const char* h, const char* n) { size_t ln = r_strlen(n); if (!ln) return (char*)h; for (; *h; h++) { size_t i = 0; while (i < ln && h[i] == n[i]) i++; if (i == ln) return (char*)h; } return NULL; }
#define memmove t_memmove
#define memcpy t_memcpy
#define memset t_memset
#define memcmp t_memcmp
#define bcmp t_bcmp
#define strlen t_strlen
#define memchr t_memchr
#define strchr t_strchr
#define strrchr t_strrchr
#define strcmp t_strcmp
#define strncmp t_strncmp
#define strstr t_strstr
void* t_memmove(void*, const void*, size_t); void* t_memset(void*, int, size_t); int t_memcmp(const void*, const void*, size_t);
size_t t_strlen(const char*); void* t_memchr(const void*, int, size_t); char* t_strchr(const char*, int); char* t_strrchr(const char*, int);
int t_strcmp(const char*, const char*); int t_strncmp(const char*, const char*, size_t); char* t_strstr(const char*, const char*);
#include "mem_under_test.inc"
#undef memmove
#undef memcpy
#undef memset
#undef memcmp
#undef bcmp
#undef strlen
#undef memchr
#undef strchr
#undef strrchr
#undef strcmp
#undef strncmp
#undef strstr
static uint64_t rng = 0x243F6A8885A308D3ull;
static uint32_t rnd(void) { rng ^= rng << 13; rng ^= rng >> 7; rng ^= rng << 17; return (uint32_t)(rng >> 32); }
static int sgn(int v) { return (v > 0) - (v < 0); }
int main(int argc, char** argv)
{
    const uint64_t iters = argc > 1 ? strtoull(argv[1], NULL, 10) : 200000u;
    // two arenas, each ending at an inaccessible page, so a read or write past the end faults
    const size_t span = 1u << 16;
    unsigned char* a = mmap(NULL, span + 4096, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    unsigned char* b = mmap(NULL, span + 4096, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    unsigned char* ra = malloc(span);
    mprotect(a + span, 4096, PROT_NONE); mprotect(b + span, 4096, PROT_NONE);
    uint64_t bad = 0;
    for (uint64_t it = 0; it < iters && bad < 10; it++)
    {
        const uint32_t cls = rnd() % 8u;
        const size_t n = cls < 3u ? rnd() % 70u : cls < 6u ? rnd() % 600u : rnd() % 9000u;
        // memmove within one arena with random overlap, ending at the arena's end half the time
        {
            const size_t win = n + 300u;
            const size_t base = (rnd() & 1u) ? span - win : (size_t)(rnd() % (span - win));
            for (size_t i = 0; i < win; i++) { a[base + i] = (unsigned char)rnd(); ra[i] = a[base + i]; }
            const size_t so = rnd() % 300u, dof = rnd() % 300u;
            t_memmove(a + base + dof, a + base + so, n);
            r_memmove(ra + dof, ra + so, n);
            if (r_memcmp(a + base, ra, win) != 0) { printf("memmove bad n=%zu so=%zu do=%zu\n", n, so, dof); bad++; }
        }
        // memset at the arena's end
        {
            const size_t off = span - n - (rnd() % 64u);
            for (size_t i = 1; i <= 64 && off >= i; i++) b[off - i] = 0x5a;
            const int c = (int)(rnd() & 255u);
            t_memset(b + off, c, n);
            int ok = 1;
            for (size_t i = 0; i < n; i++) ok &= b[off + i] == (unsigned char)c;
            for (size_t i = 1; i <= 64 && off >= i; i++) ok &= (b[off - i] == 0x5a);
            if (!ok) { printf("memset bad n=%zu off=%zu\n", n, off); bad++; }
        }
        // memcmp / memchr / strings, placed to end exactly at the inaccessible page
        {
            const size_t m = n % 2000u;
            unsigned char* x = a + span - m; unsigned char* y = b + span - m;
            for (size_t i = 0; i < m; i++) { x[i] = (unsigned char)('a' + rnd() % 3u); y[i] = x[i]; }
            if (m != 0 && (rnd() & 1u)) y[rnd() % m] ^= (unsigned char)(1u + rnd() % 3u);
            if (sgn(t_memcmp(x, y, m)) != sgn(r_memcmp(x, y, m))) { printf("memcmp bad m=%zu\n", m); bad++; }
            const int c = 'a' + (int)(rnd() % 4u);
            const size_t lim = (rnd() & 1u) ? m : (m ? rnd() % m : 0);
            if (t_memchr(x, c, lim) != r_memchr(x, c, lim)) { printf("memchr bad m=%zu lim=%zu\n", m, lim); bad++; }
            if (m >= 2)
            {
                x[m - 1] = 0; y[m - 1] = 0;
                if (rnd() % 3u == 0) x[rnd() % (m - 1)] = 0;
                if (t_strlen((char*)x) != r_strlen((char*)x)) { printf("strlen bad m=%zu\n", m); bad++; }
                if (t_strchr((char*)x, c) != r_strchr((char*)x, c) || t_strchr((char*)x, 0) != r_strchr((char*)x, 0)) { printf("strchr bad m=%zu\n", m); bad++; }
                if (t_strrchr((char*)x, c) != r_strrchr((char*)x, c) || t_strrchr((char*)x, 0) != r_strrchr((char*)x, 0)) { printf("strrchr bad m=%zu\n", m); bad++; }
                if (sgn(t_strcmp((char*)x, (char*)y)) != sgn(r_strcmp((char*)x, (char*)y))) { printf("strcmp bad m=%zu\n", m); bad++; }
                const size_t k = rnd() % (m + 3u);
                if (sgn(t_strncmp((char*)x, (char*)y, k)) != sgn(r_strncmp((char*)x, (char*)y, k))) { printf("strncmp bad m=%zu k=%zu\n", m, k); bad++; }
                const size_t pl = 1u + rnd() % 4u; const size_t ps = rnd() % m;
                char pat[8]; size_t q = 0; for (; q < pl && y[ps + q]; q++) pat[q] = (char)y[ps + q]; pat[q] = 0;
                if (t_strstr((char*)x, pat) != r_strstr((char*)x, pat)) { printf("strstr bad m=%zu pat=%s\n", m, pat); bad++; }
            }
        }
    }
    printf("iters=%llu bad=%llu\n", (unsigned long long)iters, (unsigned long long)bad);
    return bad != 0;
}
