// How much does fusing frequent op sequences into one handler cut dispatches and mispredicts? Greedy pair merging over
// op streams, trained on some streams and measured on one, with the online longest-context predictor of entropy.c.
// usage: bpe MERGES TEST.ops TRAIN.ops...
#include <fcntl.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define HB 22u
typedef struct Ent
{
    uint32_t tag;
    uint16_t last;
    uint16_t conf;
} Ent;

static uint16_t* load(const char* path, uint32_t* n)
{
    struct stat st;
    const int fd = open(path, O_RDONLY);
    if (fd < 0 || fstat(fd, &st) != 0)
    {
        exit(2);
    }
    uint8_t* const b = malloc((size_t)st.st_size);
    *n = (uint32_t)read(fd, b, (size_t)st.st_size);
    uint16_t* const o = malloc(((size_t)*n + 64u) * 2u);
    for (uint32_t i = 0u; i < *n; i += 1u)
    {
        o[i] = b[i];
    }
    free(b);
    close(fd);
    return o;
}

static uint32_t merge(uint16_t* s, uint32_t n, uint16_t a, uint16_t b, uint16_t to)
{
    uint32_t k = 0u;
    for (uint32_t i = 0u; i < n;)
    {
        if (i + 1u < n && s[i] == a && s[i + 1u] == b)
        {
            s[k++] = to;
            i += 2u;
        }
        else
        {
            s[k++] = s[i++];
        }
    }
    return k;
}

static double miss(const uint16_t* s, uint32_t n)
{
    enum { KMAX = 12 };
    static Ent* t[KMAX + 1];
    uint16_t* const a = calloc((size_t)n + 64u, 2u);
    memcpy(a + 32, s, (size_t)n * 2u);
    for (uint32_t k = 0u; k <= KMAX; k += 1u)
    {
        t[k] = t[k] == NULL ? malloc(sizeof(Ent) << HB) : t[k];
        memset(t[k], 0, sizeof(Ent) << HB);
    }
    uint64_t hit = 0u;
    const uint16_t* const v = a + 32;
    for (uint32_t i = 0u; i < n; i += 1u)
    {
        uint32_t h[KMAX + 1];
        uint64_t x = 0x9E3779B97F4A7C15u;
        int best = 0;
        for (uint32_t k = 0u; k <= KMAX; k += 1u)
        {
            if (k != 0u)
            {
                x = (x ^ (i >= k ? v[(ptrdiff_t)i - (ptrdiff_t)k] + 1u : 0u)) * 0xD6E8FEB86659FD93u;
                x ^= x >> 32;
            }
            h[k] = (uint32_t)(x >> 20);
            const Ent* const e = &t[k][h[k] & ((1u << HB) - 1u)];
            best = e->tag == (h[k] | 1u) && e->conf != 0u && (e->conf >= 2u || k <= 2u) ? (int)k : best;
        }
        const Ent* const be = &t[best][h[best] & ((1u << HB) - 1u)];
        hit += be->last == v[i] && be->conf != 0u;
        for (int k = KMAX; k >= 0; k -= 1)
        {
            Ent* const e = &t[k][h[k] & ((1u << HB) - 1u)];
            if (e->tag != (h[k] | 1u))
            {
                *e = (Ent){ .tag = h[k] | 1u, .last = v[i], .conf = 1u };
            }
            else if (e->last == v[i])
            {
                e->conf = e->conf < 7u ? (uint16_t)(e->conf + 1u) : 7u;
            }
            else if (e->conf > 1u)
            {
                e->conf -= 1u;
            }
            else
            {
                e->last = v[i];
                e->conf = 1u;
            }
        }
    }
    free(a);
    return 1.0 - (double)hit / (double)n;
}

int main(int argc, char** argv)
{
    const uint32_t merges = (uint32_t)atoi(argv[1]);
    uint32_t nt = 0u;
    uint16_t* const test = load(argv[2], &nt);
    const uint32_t ops = nt;
    uint32_t nr[16];
    uint16_t* tr[16];
    const uint32_t ntr = (uint32_t)argc - 3u;
    for (uint32_t i = 0u; i < ntr; i += 1u)
    {
        tr[i] = load(argv[3 + i], &nr[i]);
    }
    printf("%s ops %u\n  handlers  dispatches/op  miss/dispatch  misses/op\n", argv[2], ops);
    static uint32_t cnt[1024][1024];
    uint32_t next = 64u;
    for (uint32_t m = 0u; m <= merges; m += 1u)
    {
        if (m == 0u || m == 8u || m == 16u || m == 32u || m == 64u || m == 128u || m == 256u || m == 512u)
        {
            const double x = miss(test, nt);
            printf("  43+%-4u   %.3f          %.3f          %.3f\n", m, (double)nt / ops, x, x * nt / ops);
        }
        memset(cnt, 0, sizeof(cnt));
        uint32_t ba = 0u;
        uint32_t bb = 0u;
        for (uint32_t k = 0u; k < ntr; k += 1u)
        {
            for (uint32_t i = 0u; i + 1u < nr[k]; i += 1u)
            {
                const uint32_t a = tr[k][i];
                const uint32_t b = tr[k][i + 1u];
                cnt[a][b] += 1u;
                if (cnt[a][b] > cnt[ba][bb])
                {
                    ba = a;
                    bb = b;
                }
            }
        }
        for (uint32_t k = 0u; k < ntr; k += 1u)
        {
            nr[k] = merge(tr[k], nr[k], (uint16_t)ba, (uint16_t)bb, (uint16_t)next);
        }
        nt = merge(test, nt, (uint16_t)ba, (uint16_t)bb, (uint16_t)next);
        next += 1u;
    }
    return 0;
}
