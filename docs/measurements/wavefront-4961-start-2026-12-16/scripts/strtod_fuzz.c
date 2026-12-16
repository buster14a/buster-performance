#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static uint64_t fast_miss;
static double wf_parse_double(const char* text, char** end)
{
    static const double powers[23] = {1e0, 1e1, 1e2, 1e3, 1e4, 1e5, 1e6, 1e7, 1e8, 1e9, 1e10, 1e11,
                                      1e12, 1e13, 1e14, 1e15, 1e16, 1e17, 1e18, 1e19, 1e20, 1e21, 1e22};
    const uint8_t* p = (const uint8_t*)text;
    uint64_t digits = 0u;
    uint32_t digit_count = 0u;
    uint32_t seen = 0u;
    int32_t scale = 0;
    bool exact = !(p[0] == '0' && (p[1] | 0x20u) == 'x');
    while ((uint32_t)(*p - '0') <= 9u)
    {
        seen += 1u;
        if (digits != 0u || *p != '0')
        {
            exact = exact && digit_count < 18u;
            digits = digits * 10u + (uint64_t)(*p - '0');
            digit_count += 1u;
        }
        p += 1;
    }
    if (*p == '.')
    {
        p += 1;
        while ((uint32_t)(*p - '0') <= 9u)
        {
            seen += 1u;
            scale -= 1;
            if (digits != 0u || *p != '0')
            {
                exact = exact && digit_count < 18u;
                digits = digits * 10u + (uint64_t)(*p - '0');
                digit_count += 1u;
            }
            p += 1;
        }
    }
    if ((*p | 0x20u) == 'e')
    {
        const uint8_t* q = p + 1;
        const bool negative = *q == '-';
        q += (*q == '-' || *q == '+') ? 1 : 0;
        if ((uint32_t)(*q - '0') <= 9u)
        {
            int32_t exponent = 0;
            while ((uint32_t)(*q - '0') <= 9u)
            {
                exponent = exponent < 100000 ? exponent * 10 + (int32_t)(*q - '0') : exponent;
                q += 1;
            }
            scale += negative ? -exponent : exponent;
            p = q;
        }
    }
    double result;
    if (exact && seen != 0u && digits == 0u)
    {
        result = 0.0;
        *end = (char*)(uintptr_t)p;
    }
    else if (exact && seen != 0u && digits < (UINT64_C(1) << 53) && scale >= -22 && scale <= 22)
    {
        result = scale < 0 ? (double)digits / powers[-scale] : (double)digits * powers[scale];
        *end = (char*)(uintptr_t)p;
    }
    else
    {
        fast_miss += 1; result = strtod(text, end);
    }
    return result;
}


static uint64_t rng = 0x9E3779B97F4A7C15ull;
static uint32_t rnd(void) { rng ^= rng << 13; rng ^= rng >> 7; rng ^= rng << 17; return (uint32_t)(rng >> 32); }
int main(int argc, char** argv)
{
    const uint64_t iters = argc > 1 ? strtoull(argv[1], NULL, 10) : 1000000u;
    uint64_t bad = 0u;
    char buf[128];
    for (uint64_t it = 0u; it < iters; it += 1u)
    {
        uint32_t n = 0u;
        const uint32_t shape = rnd() % 16u;
        const uint32_t ni = shape == 0u ? 0u : rnd() % (shape < 8u ? 6u : 20u);
        for (uint32_t i = 0u; i < ni; i += 1u) buf[n++] = (char)('0' + (rnd() % 4u == 0u ? 0u : rnd() % 10u));
        if (rnd() % 4u != 0u)
        {
            buf[n++] = '.';
            const uint32_t nf = rnd() % (shape < 8u ? 8u : 22u);
            for (uint32_t i = 0u; i < nf; i += 1u) buf[n++] = (char)('0' + (rnd() % 3u == 0u ? 0u : rnd() % 10u));
        }
        if (rnd() % 2u == 0u)
        {
            buf[n++] = rnd() % 2u ? 'e' : 'E';
            const uint32_t sg = rnd() % 3u;
            if (sg == 1u) buf[n++] = '-';
            if (sg == 2u) buf[n++] = '+';
            const uint32_t ne = rnd() % 4u;
            for (uint32_t i = 0u; i < ne; i += 1u) buf[n++] = (char)('0' + rnd() % 10u);
        }
        static const char* const tails[] = {"", "f", "F", "l", "L", "x", "p3", "e", ".", "1"};
        const char* const t = tails[rnd() % 10u];
        memcpy(buf + n, t, strlen(t) + 1u);
        if (rnd() % 64u == 0u) { memmove(buf + 2, buf, strlen(buf) + 1u); buf[0] = '0'; buf[1] = rnd() % 2u ? 'x' : 'X'; }
        char* e0 = NULL; char* e1 = NULL;
        const double a = strtod(buf, &e0);
        const double b = wf_parse_double(buf, &e1);
        if (memcmp(&a, &b, 8u) != 0 || e0 != e1)
        {
            if (bad < 10u) printf("MISMATCH '%s': %a end %ld vs %a end %ld\n", buf, a, (long)(e0 - buf), b, (long)(e1 - buf));
            bad += 1u;
        }
    }
    printf("iters=%llu mismatches=%llu fast=%llu (%.1f%%)\n", (unsigned long long)iters, (unsigned long long)bad, (unsigned long long)(iters - fast_miss), 100.0 * (double)(iters - fast_miss) / (double)iters);
    return bad != 0u;
}
