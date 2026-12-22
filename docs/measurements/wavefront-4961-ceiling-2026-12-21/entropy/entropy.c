// One-pass predictability of an op stream: online longest-context (PPM-style, most recent successor / most frequent) next-op prediction.
// usage: entropy STREAM.ops [merge]
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#include <stdbool.h>

#define HB 22u
typedef struct Ent
{
    uint32_t tag;
    uint8_t last;
    uint8_t conf;
    uint8_t cand;
    uint8_t pad;
} Ent;

int main(int argc, char** argv)
{
    const int fd = open(argv[1], O_RDONLY);
    struct stat st;
    if (argc < 2 || fd < 0 || fstat(fd, &st) != 0)
    {
        return 2;
    }
    const uint32_t n = (uint32_t)st.st_size;
    uint8_t* const s = calloc(n + 64u, 1u);
    if (read(fd, s + 32u, n) != (ssize_t)n)
    {
        return 2;
    }
    const uint8_t* const a = s + 32u;
    enum { KMAX = 16 };
    Ent* t[KMAX + 1];
    for (uint32_t k = 0u; k <= KMAX; k += 1u)
    {
        t[k] = calloc(1u << HB, sizeof(Ent));
    }
    uint64_t hit = 0u;
    uint64_t hitk[KMAX + 1] = {0};
    uint64_t usek[KMAX + 1] = {0};
    uint64_t hit_fixed[KMAX + 1] = {0};
    for (uint32_t i = 0u; i < n; i += 1u)
    {
        uint32_t h[KMAX + 1];
        uint64_t x = 0x9E3779B97F4A7C15u;
        for (uint32_t k = 0u; k <= KMAX; k += 1u)
        {
            if (k != 0u)
            {
                x = (x ^ (i >= k ? a[i - k] + 1u : 0u)) * 0xD6E8FEB86659FD93u;
                x ^= x >> 32;
            }
            h[k] = (uint32_t)(x >> 20);
        }
        int best = -1;
        for (int k = KMAX; k >= 0; k -= 1)
        {
            const Ent* const e = &t[k][h[k] & ((1u << HB) - 1u)];
            const bool live = e->tag == (h[k] | 1u) && e->conf != 0u;
            hit_fixed[k] += live && e->last == a[i];
            if (best < 0 && live && (e->conf >= 2u || k <= 2))
            {
                best = k;
            }
        }
        if (best < 0)
        {
            best = 0;
        }
        {
            const Ent* const e = &t[best][h[best] & ((1u << HB) - 1u)];
            usek[best] += 1u;
            if (e->last == a[i] && e->conf != 0u)
            {
                hit += 1u;
                hitk[best] += 1u;
            }
        }
        for (int k = KMAX; k >= 0; k -= 1)
        {
            Ent* const e = &t[k][h[k] & ((1u << HB) - 1u)];
            if (e->tag != (h[k] | 1u))
            {
                *e = (Ent){ .tag = h[k] | 1u, .last = a[i], .conf = 1u };
            }
            else if (e->last == a[i])
            {
                e->conf = e->conf < 7u ? (uint8_t)(e->conf + 1u) : 7u;
            }
            else if (e->conf > 1u)
            {
                e->conf -= 1u;
            }
            else
            {
                e->last = a[i];
                e->conf = 1u;
            }
        }
    }
    printf("%s: ops %u, online longest-context accuracy %.3f (miss %.3f/op); fixed order k accuracy:", argv[1], n, (double)hit / n, 1.0 - (double)hit / n);
    for (uint32_t k = 0u; k <= KMAX; k += 2u)
    {
        printf(" %u:%.3f", k, (double)hit_fixed[k] / n);
    }
    printf("\n");
    return 0;
}
