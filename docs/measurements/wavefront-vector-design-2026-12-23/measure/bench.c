// bench ROUNDS: each kernel and arm once a round, in a new random order. Prints round, kernel, arm and user cycles. `bench check` compares results.
#define _GNU_SOURCE
#include <linux/perf_event.h>
#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/syscall.h>
#include <unistd.h>
typedef void Kernel(void* out, const void* x, size_t n, const void* constants, void* sum, const void* y);
typedef void Tile(float* restrict out, const float* restrict a, const float* restrict b, size_t n);
#define EACH_ARM(X, k, w) X(k, w, sse) X(k, w, vex) X(k, w, vz) X(k, w, up)
#define EACH(X) EACH_ARM(X, axpy, 512) EACH_ARM(X, dot, 512) EACH_ARM(X, poly, 512) EACH_ARM(X, mix, 512) \
                EACH_ARM(X, axpy, 256) EACH_ARM(X, dot, 256) EACH_ARM(X, poly, 256) EACH_ARM(X, mix, 256)
#define DECLARE(k, w, a) Kernel k##_##w##_##a;
EACH(DECLARE)
Tile tile_0, tile_16, tile_32, tile_48;
typedef struct Row { const char* kernel; const char* arm; Kernel* fn; Tile* tile; int calls; } Row;
#define ROW(k, w, a) { #k #w, #a, k##_##w##_##a, NULL, 64 },
// `late` is the planted slower arm: the VEX arm's code, called 104 times for 100.
#define LATE(k, w) { #k #w, "even", k##_##w##_vex, NULL, 200 }, { #k #w, "late", k##_##w##_vex, NULL, 208 },
static const Row rows[] = { EACH(ROW) LATE(axpy, 512) LATE(dot, 512) LATE(poly, 512) LATE(mix, 512)
    { "tile", "0", NULL, tile_0, 200 }, { "tile", "16", NULL, tile_16, 200 }, { "tile", "32", NULL, tile_32, 200 }, { "tile", "48", NULL, tile_48, 200 } };
enum { ROWS = sizeof(rows) / sizeof(rows[0]), TURNS = 256 };
static _Alignas(4096) uint8_t x[65536], y[65536], out[65536];
static const _Alignas(64) struct { double d[4]; float f[4]; } constants = { { 1.25, 0.5, -0.75, 0.125 }, { 1.0009765625f } };
static const float scale = 0.7f;
static float sum[2];
// A call's lengths: 32 to 95 elements, each once, so that every scalar rest from none to a register less one comes up equally often.
static void run(const Row* r, int calls)
{
    if (r->tile != NULL) { for (int i = 0; i < calls; i++) { r->tile((float*)out, (const float*)y, (const float*)x, TURNS / 4); } return; }
    const int mix = r->kernel[0] == 'm', single = r->kernel[0] == 'a' || r->kernel[0] == 'd';
    for (int i = 0; i < calls; i++)
    {
        if (mix) { r->fn(out, x, TURNS, &constants, sum, y); }
        else { for (size_t n = 32; n < 96; n++) { r->fn(out, x + 64, n, single ? (const void*)&scale : (const void*)&constants, sum, y + 64); } }
    }
}
static void fill(const Row* r)
{
    uint32_t s = 1;
    const int doubles = r->kernel[0] == 'p';
    for (int i = 0; i < 16384; i++) { s = s * 1664525u + 1013904223u; const float v = (float)(s >> 20) / 4096.0f; ((float*)x)[i] = v; }
    for (int i = 0; i < 8192; i++) { s = s * 1664525u + 1013904223u; const double v = (double)(s >> 20) / 4096.0; ((double*)y)[i] = v; if (doubles) { ((double*)x)[i] = v; } }
    if (r->tile != NULL || r->kernel[0] == 'd' || r->kernel[0] == 'a') { for (int i = 0; i < 16384; i++) { s = s * 1664525u + 1013904223u; ((float*)y)[i] = (float)(s >> 20) / 4096.0f; } }
    memset(out, 0, sizeof(out)); memset(sum, 0, sizeof(sum));
}
// What a kernel should give, by scalar C, for the last length of a call. The sums may round differently.
static int right(const Row* r)
{
    int bad = 0; const char k = r->kernel[0]; const float* xf = (const float*)(x + 64); const float* yf = (const float*)(y + 64);
    fill(r);
    if (r->tile != NULL)
    {
        run(r, 1);
        for (int i = 0; i < 12; i++) { for (int j = 0; j < 48; j++) { float s = 0; for (int t = 0; t < TURNS / 4; t++) { s = fmaf(((float*)y)[12 * t + i], ((float*)x)[48 * t + j], s); } bad += s != ((float*)out)[48 * i + j]; } }
    }
    else if (k == 'm')
    {
        run(r, 1); double s = constants.d[2]; const int bytes = r->kernel[3] == '5' ? 128 : 64; const float f = constants.f[0]; float want[1024] = { 0 };
        for (int t = 0; t < TURNS; t++) { for (int b = 0; b < bytes / 4; b++) { const int at = (t * bytes % 2048) / 4 + b; want[at] = ((float*)x)[at] * f; } s += ((double*)y)[t + 1] * constants.d[1]; bad += ((double*)(out + 4096))[t] != ((double*)y)[t] * constants.d[1]; }
        bad += memcmp(want, out, sizeof(want)) != 0; double got; memcpy(&got, sum, 8); bad += got != s;
    }
    else
    {
        for (size_t n = 32; n < 96; n++)
        {
            memset(out, 0, 1024); if (k == 'a') { for (int i = 0; i < 128; i++) { ((float*)out)[i] = 0.375f; } } r->fn(out, x + 64, n, k == 'p' ? (const void*)&constants : (const void*)&scale, sum, y + 64); double s = 0;
            for (size_t i = 0; i < 100; i++)
            {
                if (k == 'a') { bad += ((float*)out)[i] != (i < n ? xf[i] * scale + 0.375f : 0.375f); }
                if (k == 'p') { const double v = ((const double*)(x + 64))[i]; const double* d = constants.d; bad += ((double*)out)[i] != (i < n ? ((d[3] * v + d[2]) * v + d[1]) * v + d[0] : 0.0); }
                if (k == 'd' && i < n) { s += (double)xf[i] * yf[i]; }
            }
            bad += k == 'd' && fabs(s - sum[0]) > 1e-4 * s;
        }
    }
    return bad == 0;
}
int main(int argc, char** argv)
{
    if (argc > 1 && strcmp(argv[1], "check") == 0)
    {
        int bad = 0; for (int i = 0; i < ROWS; i++) { const int ok = right(&rows[i]); bad += !ok; if (!ok) { printf("%s %s is wrong\n", rows[i].kernel, rows[i].arm); } }
        printf("%d rows, %d wrong\n", (int)ROWS, bad); return bad != 0;
    }
    const int rounds = argc > 1 ? atoi(argv[1]) : 25; uint32_t s = argc > 2 ? (uint32_t)atoi(argv[2]) : 1; int order[ROWS];
    struct perf_event_attr a; memset(&a, 0, sizeof(a)); a.size = sizeof(a); a.type = PERF_TYPE_HARDWARE; a.config = PERF_COUNT_HW_CPU_CYCLES; a.exclude_kernel = 1; a.exclude_hv = 1;
    const int fd = (int)syscall(SYS_perf_event_open, &a, 0, -1, -1, 0);
    if (fd < 0) { perror("perf_event_open"); return 1; }
    for (int i = 0; i < ROWS; i++) { order[i] = i; }
    for (int t = 0; t < rounds; t++)
    {
        for (int i = ROWS - 1; i > 0; i--) { s = s * 1664525u + 1013904223u; const int j = (int)((s >> 8) % (uint32_t)(i + 1)); const int v = order[i]; order[i] = order[j]; order[j] = v; }
        for (int i = 0; i < ROWS; i++)
        {
            const Row* r = &rows[order[i]]; uint64_t c0 = 0, c1 = 0;
            fill(r); run(r, r->calls / 4 + 1); // the predictor and the caches learn the row
            __asm__ volatile("vzeroupper" ::: "xmm0");
            (void)!read(fd, &c0, 8); run(r, r->calls); (void)!read(fd, &c1, 8);
            printf("%d\t%s\t%s\t%.1f\n", t, r->kernel, r->arm, (double)(c1 - c0) / (r->arm[0] == 'l' ? 200 : r->calls));
        }
    }
    return 0;
}
