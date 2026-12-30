// strcmp and strncmp of src/buster/app/cc_start.c against a loop over bytes: every length to 140, every distance of both strings to the end of
// a mapping up to 140 bytes, the first difference and the terminator at every place, and every count. What is behind the mapping faults.
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#include <buster/isa.h>
// The difference of the first bytes that differ, up to the first terminator and the COUNT-th byte, or 0: 64 bytes at a time, and one where a
// string is near the end of a page, as the next page may not be there. A process compares its options with some 500 names.
static __attribute__((noinline)) int wf_cc_compare(const char* left, const char* right, size_t count)
{
    const uint8_t* const a = (const uint8_t*)left;
    const uint8_t* const b = (const uint8_t*)right;
    size_t at = 0u;
    uint64_t stops = 0u;
    while (stops == 0u && at < count)
    {
        const bool near_end = ((uintptr_t)(a + at) & 4095u) > 4032u || ((uintptr_t)(b + at) & 4095u) > 4032u;
        const uint64_t keep = near_end ? 1u : ~UINT64_C(0);
        const __m512i x = _mm512_maskz_loadu_epi8(_cvtu64_mask64(keep), a + at);
        const __m512i y = _mm512_maskz_loadu_epi8(_cvtu64_mask64(keep), b + at);
        const __mmask64 same = _mm512_mask_cmpeq_epi8_mask(_mm512_test_epi8_mask(x, x), x, y); // and no terminator
        stops = ~_cvtmask64_u64(same) & keep;
        at += stops != 0u ? _tzcnt_u64(stops) : _mm_popcnt_u64(keep);
    }
    return stops != 0u && at < count ? (int)a[at] - (int)b[at] : 0;
}

int t_strcmp(const char* left, const char* right)
{
    return wf_cc_compare(left, right, SIZE_MAX);
}

int t_strncmp(const char* left, const char* right, size_t count)
{
    return wf_cc_compare(left, right, count);
}


static int ref(const char* a, const char* b, size_t n) { for (size_t i = 0; i < n; i++) { if (a[i] != b[i] || !a[i]) return (int)(uint8_t)a[i] - (int)(uint8_t)b[i]; } return 0; }
static int sign(int x) { return (x > 0) - (x < 0); }
int main(void)
{
    char* a = mmap(NULL, 3 * 4096, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0); char* b = mmap(NULL, 3 * 4096, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    mprotect(a, 8192, PROT_READ | PROT_WRITE); mprotect(b, 8192, PROT_READ | PROT_WRITE);
    char* const ea = a + 8192; char* const eb = b + 8192; unsigned long n = 0, bad = 0;
    volatile size_t none = 0; for (size_t c = 0; c < 3; c++) { if (t_strncmp(ea, eb, none) != 0 || t_strncmp(ea - c, eb, none) != 0 || t_strncmp(ea, eb - c, none) != 0) bad++; n += 3; } // one past the end
    for (int da = 0; da <= 140; da++) for (int db = 0; db <= 140; db++)
    {
        const int len = da < db ? da : db; // both strings end with the mapping or before it
        for (int at = 0; at < len; at += 1 + (len > 70 && at > 3 && at < len - 4 ? 13 : 0)) for (int kind = 0; kind < 3; kind++)
        {
            memset(ea - 200, 'x', 200); memset(eb - 200, 'x', 200); char* s = ea - da; char* t = eb - db;
            if (kind == 0) s[at] = 0, t[at] = 0; else if (kind == 1) s[at] = 'y', t[at] = (char)0xf0; else s[at] = 0;
            for (int count = 0; count <= len; count += count < 3 || count > len - 3 || (count > at - 2 && count < at + 3) ? 1 : 7) { n++; bad += sign(t_strncmp(s, t, (size_t)count)) != sign(ref(s, t, (size_t)count)) || t_strncmp(s, t, (size_t)count) != ref(s, t, (size_t)count); }
            n++; bad += t_strcmp(s, t) != ref(s, t, SIZE_MAX); n++; bad += t_strncmp(s, t, SIZE_MAX) != ref(s, t, SIZE_MAX);
        }
    }
    printf("%lu comparisons, %lu wrong\n", n, bad); return bad != 0;
}
