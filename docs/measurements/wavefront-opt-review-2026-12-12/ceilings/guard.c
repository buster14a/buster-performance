// Two legal C calls on which forms that buster#4964 describes fault or write where the plain loop does not.
//
//   1. "Bounded loops emit 4x64B unrolled scans ... + bzhi-masked tail": whole blocks are read up to the bound.
//      The plain loop `for (i = 0; i < n && p[i] != c; i += 1)` stops at the first hit, so a caller may pass a
//      bound past the end of the mapped bytes when it knows the byte is there (memchr-style callers do).
//   2. Compaction with a "vector/masked store": a whole-vector store writes up to 15 elements past the last kept
//      one. The plain loop writes kept elements only, so `out` may be exactly as long as the count kept.
//
//   clang -O3 -march=znver5 -c naive.c best.c && clang -O2 -march=znver5 guard.c naive.o best.o -o guard && ./guard
#define _GNU_SOURCE
#include <immintrin.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>

size_t naive_find(const uint8_t* p, size_t n, uint8_t c);
size_t best_find(const uint8_t* p, size_t n, uint8_t c);
size_t best_find_x4(const uint8_t* p, size_t n, uint8_t c);
size_t naive_compact(uint32_t* restrict out, const uint32_t* restrict in, size_t n, uint32_t t);
size_t best_compact_masked(uint32_t* restrict out, const uint32_t* restrict in, size_t n, uint32_t t);
size_t best_compact_fullstore(uint32_t* restrict out, const uint32_t* restrict in, size_t n, uint32_t t);

// The issue's bounded form: four unaligned 64-byte blocks a branch while 256 bytes remain below the bound, then a
// masked tail.
__attribute__((noinline)) static size_t issue_bounded_find(const uint8_t* p, size_t n, uint8_t c)
{
    const __m512i vc = _mm512_set1_epi8((char)c);
    size_t result = n;
    size_t i = 0;
    __mmask64 m = 0;
    while (i + 256 <= n)
    {
        const __mmask64 m0 = _mm512_cmpeq_epi8_mask(_mm512_loadu_si512(p + i), vc);
        const __mmask64 m1 = _mm512_cmpeq_epi8_mask(_mm512_loadu_si512(p + i + 64), vc);
        const __mmask64 m2 = _mm512_cmpeq_epi8_mask(_mm512_loadu_si512(p + i + 128), vc);
        const __mmask64 m3 = _mm512_cmpeq_epi8_mask(_mm512_loadu_si512(p + i + 192), vc);
        if (_kortestz_mask64_u8(_kor_mask64(m0, m1), _kor_mask64(m2, m3)) == 0)
        {
            m = m0 != 0 ? m0 : m1 != 0 ? m1 : m2 != 0 ? m2 : m3;
            i += m0 != 0 ? 0 : m1 != 0 ? 64 : m2 != 0 ? 128 : 192;
            break;
        }
        i += 256;
    }
    while (m == 0 && i < n)
    {
        const size_t left = n - i < 64 ? n - i : 64;
        const __mmask64 lanes = _bzhi_u64(~UINT64_C(0), (unsigned)left);
        m = _mm512_mask_cmpeq_epi8_mask(lanes, _mm512_maskz_loadu_epi8(lanes, p + i), vc);
        if (m == 0)
        {
            i += left;
        }
    }
    if (m != 0)
    {
        result = i + (size_t)_tzcnt_u64(m);
    }
    return result;
}

typedef size_t (*FindFunction)(const uint8_t*, size_t, uint8_t);
typedef size_t (*CompactFunction)(uint32_t* restrict, const uint32_t* restrict, size_t, uint32_t);

static void report(const char* name, int status, int pipe_read)
{
    size_t value = 0;
    if (WIFEXITED(status) && WEXITSTATUS(status) == 0 && read(pipe_read, &value, sizeof(value)) == (ssize_t)sizeof(value))
    {
        printf("  %-46s returns %zu\n", name, value);
    }
    else if (WIFSIGNALED(status))
    {
        printf("  %-46s killed by signal %d (%s)\n", name, WTERMSIG(status), strsignal(WTERMSIG(status)));
    }
    else
    {
        printf("  %-46s failed\n", name);
    }
}

int main(void)
{
    const size_t page = 4096;
    // Two pages; the second is unmapped for every access.
    uint8_t* map = mmap(NULL, 2 * page, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (map == MAP_FAILED || mprotect(map + page, page, PROT_NONE) != 0)
    {
        perror("mmap");
        return 1;
    }
    memset(map, 'a', page);

    // 1. Sixteen bytes end the first page; the byte looked for is the fourth of them; the bound is 4,096.
    uint8_t* bytes = map + page - 16;
    bytes[3] = 'z';
    static const struct { const char* name; FindFunction function; } finds[] = {
        { "plain loop (clang -O3)", naive_find },
        { "aligned 64-byte blocks (best.c)", best_find },
        { "aligned, four blocks a branch (best.c)", best_find_x4 },
        { "the issue's bounded form: blocks up to the bound", issue_bounded_find },
    };
    printf("find(p, 4096, 'z'), where p points at the last 16 bytes of a page and p[3] is 'z':\n");
    for (size_t f = 0; f < sizeof(finds) / sizeof(finds[0]); f += 1)
    {
        int fds[2];
        if (pipe(fds) != 0)
        {
            return 1;
        }
        const pid_t child = fork();
        if (child == 0)
        {
            const size_t value = finds[f].function(bytes, 4096, 'z');
            _exit(write(fds[1], &value, sizeof(value)) == (ssize_t)sizeof(value) ? 0 : 2);
        }
        int status = 0;
        waitpid(child, &status, 0);
        report(finds[f].name, status, fds[0]);
        close(fds[0]);
        close(fds[1]);
    }

    // 2. Sixteen inputs of which three are kept; `out` is three elements that end the first page.
    uint32_t in[16];
    for (unsigned i = 0; i < 16; i += 1)
    {
        in[i] = i % 5 == 0 ? i : 1000 + i;
    }
    in[15] = 2000;
    uint32_t* out = (uint32_t*)(map + page - 3 * sizeof(uint32_t));
    static const struct { const char* name; CompactFunction function; } compacts[] = {
        { "plain loop (clang -O3)", naive_compact },
        { "vpcompressd and a masked store (best.c)", best_compact_masked },
        { "vpcompressd and a whole-vector store (best.c)", best_compact_fullstore },
    };
    printf("compact(out, in, 16, 100), which keeps 3 of 16, where out is 3 elements that end a page:\n");
    for (size_t f = 0; f < sizeof(compacts) / sizeof(compacts[0]); f += 1)
    {
        int fds[2];
        if (pipe(fds) != 0)
        {
            return 1;
        }
        const pid_t child = fork();
        if (child == 0)
        {
            const size_t value = compacts[f].function(out, in, 16, 100);
            _exit(write(fds[1], &value, sizeof(value)) == (ssize_t)sizeof(value) ? 0 : 2);
        }
        int status = 0;
        waitpid(child, &status, 0);
        report(compacts[f].name, status, fds[0]);
        close(fds[0]);
        close(fds[1]);
    }
    return 0;
}
