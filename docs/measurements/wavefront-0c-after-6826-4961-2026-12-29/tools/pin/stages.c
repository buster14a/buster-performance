// stages SYMS TRACE UNITFN LOWERFN WRITEFN: 32 KiB 8-way L1I misses of a batch as it runs, and with groups of K files that go through the stages together
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static uint32_t S[64][8]; static uint64_t miss;
static void touch(uint32_t a, uint32_t e) { for (uint32_t l = a >> 6; l <= e >> 6; l++) { uint32_t* s = S[l & 63]; int j = 0; while (j < 7 && s[j] != l) j++; if (s[j] != l) miss++; for (; j > 0; j--) s[j] = s[j - 1]; s[0] = l; } }
static uint32_t addr(const char* syms, const char* nm) { FILE* f = fopen(syms, "r"); uint32_t a, s; char n[300]; while (fscanf(f, "%x %x %299s", &a, &s, n) == 3) if (!strcmp(n, nm)) { fclose(f); return a; } fprintf(stderr, "no %s\n", nm); exit(1); }
int main(int c, char** v)
{
    const uint32_t U = addr(v[1], v[3]), L = addr(v[1], v[4]), X = addr(v[1], v[5]); FILE* f = fopen(v[2], "r"); fseek(f, 0, SEEK_END); size_t n = (size_t)ftell(f) / 8; rewind(f); uint32_t* w = malloc(n * 8); if (fread(w, 8, n, f) != n) return 1;
    static size_t at[4][5000]; int k = 0, st = -1; // at[stage][file]: where it starts
    for (size_t i = 0; i < n; i++) { const uint32_t a = w[2 * i] + 0x400000u; w[2 * i] = a; if (a == U) { if (k) { for (int s = st + 1; s < 3; s++) at[s][k - 1] = i; } at[0][k++] = i; st = 0; } else if (k && st == 0 && a == L) { at[1][k - 1] = i; st = 1; } else if (k && st == 1 && a == X) { at[2][k - 1] = i; st = 2; } }
    for (int s = st + 1; s < 3; s++) at[s][k - 1] = n; at[0][k] = n; double p[3] = { 0 }; for (int i = 0; i < k; i++) { p[0] += at[1][i] - at[0][i]; p[1] += at[2][i] - at[1][i]; p[2] += at[0][i + 1] - at[2][i]; }
    printf("%d files, %zu pieces: %.0f%% before lowering, %.0f%% lowering, %.0f%% writing\n", k, n, 100 * p[0] / n, 100 * p[1] / n, 100 * p[2] / n);
    for (int g = 1; g <= 256; g *= 4) { memset(S, 0, sizeof S); miss = 0; for (size_t i = 0; i < at[0][0]; i++) touch(w[2 * i], w[2 * i] + w[2 * i + 1] - 1); uint64_t by[3] = { 0 }; for (int b = 0; b < k; b += g) for (int s = 0; s < 3; s++) { const uint64_t m0 = miss; for (int j = b; j < b + g && j < k; j++) { const size_t e = s < 2 ? at[s + 1][j] : at[0][j + 1]; for (size_t i = at[s][j]; i < e; i++) touch(w[2 * i], w[2 * i] + w[2 * i + 1] - 1); } by[s] += miss - m0; }
        printf("groups of %3d: %.1fK misses (%.1f, %.1f, %.1f)\n", g, miss / 1e3, by[0] / 1e3, by[1] / 1e3, by[2] / 1e3); }
}
