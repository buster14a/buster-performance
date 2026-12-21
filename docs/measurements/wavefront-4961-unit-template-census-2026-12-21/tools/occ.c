// Occurrence-index analysis of the 14 December body-shapes unit dump (buster#4961).
// Input: units_sqlite.txt, one line a unit in source order:
//   class ticks tokens mops single_stmt top_ctrl class_string
// A shape is (class, class_string): the token kinds with each identifier's binding class.
// Output: how unit cost depends on how many times the unit's shape occurred before it.
// Build: clang -O2 -Wall -Wextra -Werror occ.c -o occ -lm
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_UNITS 100000u
#define TAB_CAP (1u << 18)
#define BUCKETS 10u
#define DECILES 10u

typedef struct Unit Unit;
struct Unit
{
    uint64_t key;
    uint32_t ticks;
    uint32_t tokens;
    uint32_t mops;
    uint32_t shape;
    uint32_t occ; // 1 for a shape's first unit
    uint8_t trivial;
};

typedef struct Shape Shape;
struct Shape
{
    uint64_t key;
    uint32_t count;
    uint32_t seen;
    uint64_t ticks;
    uint32_t tokens;
    uint32_t med;
    uint32_t first_unit;
    uint32_t used;
};

static Unit units[MAX_UNITS];
static Shape shapes[TAB_CAP];
static uint32_t scratch[MAX_UNITS];

static uint64_t hash_str(const char* a, const char* b)
{
    uint64_t h = UINT64_C(0xcbf29ce484222325);
    for (const char* p = a; *p != 0; p += 1)
    {
        h = (h ^ (uint8_t)*p) * UINT64_C(0x100000001b3);
    }
    h = (h ^ 0xffu) * UINT64_C(0x100000001b3);
    for (const char* p = b; *p != 0; p += 1)
    {
        h = (h ^ (uint8_t)*p) * UINT64_C(0x100000001b3);
    }
    return h | 1u;
}

static uint32_t shape_slot(uint64_t key)
{
    uint32_t i = (uint32_t)(key >> 20) & (TAB_CAP - 1u);
    while (shapes[i].used != 0u && shapes[i].key != key)
    {
        i = (i + 1u) & (TAB_CAP - 1u);
    }
    return i;
}

static uint32_t bucket_of(uint32_t occ)
{
    uint32_t b = 9u;
    if (occ <= 5u) b = occ - 1u;
    else if (occ <= 8u) b = 5u;
    else if (occ <= 16u) b = 6u;
    else if (occ <= 32u) b = 7u;
    else if (occ <= 64u) b = 8u;
    return b;
}

static int cmp_u32(const void* a, const void* b)
{
    const uint32_t x = *(const uint32_t*)a;
    const uint32_t y = *(const uint32_t*)b;
    return (x > y) - (x < y);
}

int main(int argc, char** argv)
{
    int rc = 1;
    FILE* f = argc > 1 ? fopen(argv[1], "r") : NULL;
    if (f != NULL)
    {
        static const char* const bname[BUCKETS] = {"1", "2", "3", "4", "5", "6-8", "9-16", "17-32", "33-64", "65+"};
        char line[65536];
        uint32_t n = 0u;
        while (n < MAX_UNITS && fgets(line, sizeof(line), f) != NULL)
        {
            char cls[64];
            unsigned ticks = 0u, tokens = 0u, mops = 0u, ss = 0u, tc = 0u;
            int off = 0;
            if (sscanf(line, "%63s %u %u %u %u %u %n", cls, &ticks, &tokens, &mops, &ss, &tc, &off) >= 6)
            {
                char* s = line + off;
                s[strcspn(s, "\n")] = 0;
                Unit* u = &units[n];
                u->key = hash_str(cls, s);
                u->ticks = ticks;
                u->tokens = tokens;
                u->mops = mops;
                u->trivial = (uint8_t)(strcmp(cls, "rbrace") == 0 || strcmp(cls, "semi") == 0 || strcmp(cls, "lbrace") == 0 ||
                                       strcmp(cls, "break") == 0 || strcmp(cls, "continue") == 0 || strcmp(cls, "else") == 0 ||
                                       strcmp(s, "((y)(k));") == 0);
                const uint32_t si = shape_slot(u->key);
                if (shapes[si].used == 0u)
                {
                    shapes[si].used = 1u;
                    shapes[si].key = u->key;
                    shapes[si].first_unit = n;
                }
                shapes[si].count += 1u;
                shapes[si].ticks += ticks;
                shapes[si].tokens = tokens;
                u->shape = si;
                u->occ = shapes[si].count;
                n += 1u;
            }
        }
        fclose(f);

        // Each shape's median ticks.
        for (uint32_t si = 0u; si < TAB_CAP; si += 1u)
        {
            shapes[si].seen = 0u;
        }
        uint32_t nshapes = 0u;
        for (uint32_t si = 0u; si < TAB_CAP; si += 1u)
        {
            if (shapes[si].used != 0u)
            {
                nshapes += 1u;
                uint32_t m = 0u;
                for (uint32_t i = shapes[si].first_unit; i < n && m < shapes[si].count; i += 1u)
                {
                    if (units[i].shape == si)
                    {
                        scratch[m] = units[i].ticks;
                        m += 1u;
                    }
                }
                qsort(scratch, m, sizeof(uint32_t), cmp_u32);
                shapes[si].med = scratch[m / 2u];
            }
        }

        uint64_t tot_ticks = 0u, tot_tok = 0u, nt_ticks = 0u, nt_tok = 0u, nt_units = 0u;
        uint64_t b_units[BUCKETS] = {0}, b_tok[BUCKETS] = {0}, b_ticks[BUCKETS] = {0};
        // Within-shape curves over shapes with >= 65 units, and with 6..64 units.
        double f_num[BUCKETS] = {0}, f_den[BUCKETS] = {0};
        double m_num[BUCKETS] = {0}, m_den[BUCKETS] = {0};
        // The same frequent shapes, by the unit's place in the file (a control for the engine's own warm-up).
        double d_num[DECILES] = {0}, d_den[DECILES] = {0};
        // Late first occurrences: shapes first seen in the file's second half, against frequent shapes' units there.
        double late_first_num = 0.0, late_first_den = 0.0;
        for (uint32_t i = 0u; i < n; i += 1u)
        {
            const Unit* u = &units[i];
            const Shape* s = &shapes[u->shape];
            tot_ticks += u->ticks;
            tot_tok += u->tokens;
            if (u->trivial == 0u)
            {
                const uint32_t b = bucket_of(u->occ);
                nt_ticks += u->ticks;
                nt_tok += u->tokens;
                nt_units += 1u;
                b_units[b] += 1u;
                b_tok[b] += u->tokens;
                b_ticks[b] += u->ticks;
                if (s->count >= 65u && s->med > 0u)
                {
                    f_num[b] += (double)u->ticks;
                    f_den[b] += (double)s->med;
                    const uint32_t d = (uint32_t)((uint64_t)i * DECILES / n);
                    if (u->occ > 64u)
                    {
                        d_num[d] += (double)u->ticks;
                        d_den[d] += (double)s->med;
                    }
                }
                else if (s->count >= 6u && s->med > 0u)
                {
                    m_num[b] += (double)u->ticks;
                    m_den[b] += (double)s->med;
                }
            }
        }
        printf("units %u, shapes %u, ticks %llu, tokens %llu\n", n, nshapes, (unsigned long long)tot_ticks, (unsigned long long)tot_tok);
        printf("non-trivial units %llu (%.1f%% of ticks, %.1f%% of tokens)\n\n", (unsigned long long)nt_units,
               100.0 * (double)nt_ticks / (double)tot_ticks, 100.0 * (double)nt_tok / (double)tot_tok);

        printf("A. Non-trivial units by how many units of the same shape came before (occurrence index)\n");
        printf("%-7s %8s %8s %8s %8s %10s %10s\n", "index", "units", "%units", "%tokens", "%ticks", "ticks/tok", "ticks/unit");
        double cum = 0.0;
        for (uint32_t b = 0u; b < BUCKETS; b += 1u)
        {
            cum += 100.0 * (double)b_ticks[b] / (double)nt_ticks;
            printf("%-7s %8llu %7.1f%% %7.1f%% %7.1f%% %10.1f %10.1f   cum %.1f%%\n", bname[b], (unsigned long long)b_units[b],
                   100.0 * (double)b_units[b] / (double)nt_units, 100.0 * (double)b_tok[b] / (double)nt_tok,
                   100.0 * (double)b_ticks[b] / (double)nt_ticks, b_tok[b] ? (double)b_ticks[b] / (double)b_tok[b] : 0.0,
                   b_units[b] ? (double)b_ticks[b] / (double)b_units[b] : 0.0, cum);
        }

        printf("\nB. Within-shape cost by occurrence index: sum of ticks over sum of the shape's median ticks\n");
        printf("%-7s %22s %22s\n", "index", "shapes with >=65 units", "shapes with 6..64 units");
        for (uint32_t b = 0u; b < BUCKETS; b += 1u)
        {
            printf("%-7s %22.3f %22.3f\n", bname[b], f_den[b] > 0.0 ? f_num[b] / f_den[b] : NAN, m_den[b] > 0.0 ? m_num[b] / m_den[b] : NAN);
        }

        printf("\nC. Control: frequent shapes' units past their 64th occurrence, by tenth of the file\n");
        for (uint32_t d = 0u; d < DECILES; d += 1u)
        {
            printf("tenth %u: %.3f\n", d + 1u, d_den[d] > 0.0 ? d_num[d] / d_den[d] : NAN);
        }

        // D. Rare shapes: ticks a token of first occurrences by tenth of the file (is a first occurrence dear because it is first, or early?)
        printf("\nD. First occurrences (index 1, non-trivial) by tenth of the file: ticks a token; and index >= 6 units there\n");
        {
            double fo_t[DECILES] = {0}, fo_k[DECILES] = {0}, hi_t[DECILES] = {0}, hi_k[DECILES] = {0};
            for (uint32_t i = 0u; i < n; i += 1u)
            {
                const Unit* u = &units[i];
                if (u->trivial == 0u)
                {
                    const uint32_t d = (uint32_t)((uint64_t)i * DECILES / n);
                    if (u->occ == 1u)
                    {
                        fo_t[d] += u->ticks;
                        fo_k[d] += u->tokens;
                    }
                    else if (u->occ >= 6u)
                    {
                        hi_t[d] += u->ticks;
                        hi_k[d] += u->tokens;
                    }
                }
            }
            for (uint32_t d = 0u; d < DECILES; d += 1u)
            {
                printf("tenth %u: first %.1f ticks/tok (%.0f tok), index>=6 %.1f ticks/tok (%.0f tok)\n", d + 1u,
                       fo_k[d] > 0.0 ? fo_t[d] / fo_k[d] : NAN, fo_k[d], hi_k[d] > 0.0 ? hi_t[d] / hi_k[d] : NAN, hi_k[d]);
            }
        }

        // E. Same token count, different occurrence index: ticks a token by length bucket.
        printf("\nE. Ticks a token by unit length and occurrence index (non-trivial units)\n");
        {
            static const char* const lname[5] = {"1-4", "5-8", "9-16", "17-32", "33+"};
            double t[5][3] = {{0}}, k[5][3] = {{0}};
            for (uint32_t i = 0u; i < n; i += 1u)
            {
                const Unit* u = &units[i];
                if (u->trivial == 0u)
                {
                    const uint32_t l = u->tokens <= 4u ? 0u : u->tokens <= 8u ? 1u : u->tokens <= 16u ? 2u : u->tokens <= 32u ? 3u : 4u;
                    const uint32_t o = u->occ == 1u ? 0u : u->occ <= 5u ? 1u : 2u;
                    t[l][o] += u->ticks;
                    k[l][o] += u->tokens;
                }
            }
            printf("%-6s %14s %14s %14s %10s %10s %10s\n", "tokens", "index 1", "index 2-5", "index 6+", "%tok i1", "%tok 2-5", "%tok 6+");
            for (uint32_t l = 0u; l < 5u; l += 1u)
            {
                const double kt = k[l][0] + k[l][1] + k[l][2];
                printf("%-6s %14.1f %14.1f %14.1f %9.1f%% %9.1f%% %9.1f%%\n", lname[l], k[l][0] > 0.0 ? t[l][0] / k[l][0] : NAN,
                       k[l][1] > 0.0 ? t[l][1] / k[l][1] : NAN, k[l][2] > 0.0 ? t[l][2] / k[l][2] : NAN, 100.0 * k[l][0] / kt,
                       100.0 * k[l][1] / kt, 100.0 * k[l][2] / kt);
            }
        }
        (void)late_first_num;
        (void)late_first_den;
        rc = 0;
    }
    else
    {
        fprintf(stderr, "usage: occ units_sqlite.txt\n");
    }
    return rc;
}
