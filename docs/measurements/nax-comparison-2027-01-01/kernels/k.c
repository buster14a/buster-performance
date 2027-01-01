#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
typedef int32_t i32; typedef uint32_t u32; typedef int64_t i64; typedef uint64_t u64; typedef double f64; typedef uint8_t u8;
typedef struct { f64 x, y, z, vx, vy, vz, mass; } body_t;
#define NI __attribute__((noinline))
NI i32 fib(i32 n) { if (n < 2) return n; return fib(n - 1) + fib(n - 2); }
NI u32 digits(u32 n) { u32 s = 0; for (u32 i = 0; i < n; i += 1) { u32 x = i; while (x != 0) { s += x % 10; x = x / 10; } } return s; }
NI i64 maxsum(i32 *a, i32 n, i32 rounds) { i64 s = 0; for (i32 r = 0; r < rounds; r += 1) { i32 m = 0; for (i32 i = 0; i < n; i += 1) { i32 v = a[i] ^ r; if (v > m) m = v; } s += m; } return s; }
NI i32 scale(i32 *a, i32 *k, i32 n, i32 rounds, i32 w) { i32 s = 0; for (i32 r = 0; r < rounds; r += 1) for (i32 i = 0; i < n; i += 1) s += a[i] * *k + (w * 3 + (w >> 2)); return s; }
NI i32 common(i32 *a, i32 n, i32 rounds) { i32 s = 0; for (i32 r = 0; r < rounds; r += 1) for (i32 i = 1; i < n; i += 1) s += ((a[i] + a[i - 1]) * (a[i] + a[i - 1])) ^ (a[i] + a[i - 1]); return s; }
NI void matmul(f64 *a, f64 *b, f64 *c, i32 n) { for (i32 i = 0; i < n; i += 1) for (i32 j = 0; j < n; j += 1) { f64 s = 0.0; for (i32 k = 0; k < n; k += 1) s += a[i * n + k] * b[k * n + j]; c[i * n + j] = s; } }
NI i32 sieve(u8 *f, i32 n) { for (i32 i = 0; i < n; i += 1) f[i] = 1; i32 c = 0; for (i32 i = 2; i < n; i += 1) if (f[i] != 0) { c += 1; for (i32 j = i + i; j < n; j += i) f[j] = 0; } return c; }
NI u64 collatz(u64 n) { u64 best = 0; for (u64 i = 1; i < n; i += 1) { u64 x = i, c = 0; while (x != 1) { if ((x & 1) != 0) x = x * 3 + 1; else x = x >> 1; c += 1; } if (c > best) best = c; } return best; }
NI u32 fnv(u8 *p, i32 n, i32 rounds) { u32 h = 2166136261u; for (i32 r = 0; r < rounds; r += 1) for (i32 i = 0; i < n; i += 1) h = (h ^ p[i]) * 16777619u; return h; }
NI void sort(i32 *a, i32 n) { for (i32 i = 1; i < n; i += 1) { i32 v = a[i], j = i - 1; while (j >= 0 && a[j] > v) { a[j + 1] = a[j]; j -= 1; } a[j + 1] = v; } }
NI void advance(body_t *b, i32 n, f64 dt) {
    for (i32 i = 0; i < n; i += 1) for (i32 j = i + 1; j < n; j += 1) {
        f64 dx = b[i].x - b[j].x, dy = b[i].y - b[j].y, dz = b[i].z - b[j].z;
        f64 d2 = dx * dx + dy * dy + dz * dz + 0.01, mag = dt / (d2 * d2);
        b[i].vx -= dx * b[j].mass * mag; b[i].vy -= dy * b[j].mass * mag; b[i].vz -= dz * b[j].mass * mag;
        b[j].vx += dx * b[i].mass * mag; b[j].vy += dy * b[i].mass * mag; b[j].vz += dz * b[i].mass * mag; }
    for (i32 i = 0; i < n; i += 1) { b[i].x += dt * b[i].vx; b[i].y += dt * b[i].vy; b[i].z += dt * b[i].vz; } }
static void fill(i32 *a, i32 n) { u32 s = 12345; for (i32 i = 0; i < n; i += 1) { s = s * 1103515245u + 12345u; a[i] = (i32)((s >> 8) & 0xffff); } }
int main(void) {
    i32 k = atoi(getenv("K")); i32 *a = malloc(4000000); fill(a, 4096);
    if (k == 0) printf("%d\n", fib(38));
    if (k == 1) printf("%u\n", digits(12000000));
    if (k == 2) printf("%lld\n", (long long)maxsum(a, 4096, 60000));
    if (k == 3) { i32 w = 7; printf("%d\n", scale(a, &w, 4096, 60000, a[1])); }
    if (k == 4) printf("%d\n", common(a, 4096, 40000));
    if (k == 5) { f64 *m = malloc(300 * 300 * 8 * 3); for (i32 i = 0; i < 180000; i += 1) m[i] = (i % 97); matmul(m, m + 90000, m + 180000, 300); matmul(m, m + 90000, m + 180000, 300); printf("%f\n", m[180005]); }
    if (k == 6) { u8 *f = malloc(1000000); i32 t = 0; for (i32 i = 0; i < 60; i += 1) t += sieve(f, 1000000); printf("%d\n", t); }
    if (k == 7) printf("%llu\n", (unsigned long long)collatz(1200000));
    if (k == 8) printf("%u\n", fnv((u8 *)a, 16384, 20000));
    if (k == 9) { i32 *q = malloc(160000); fill(q, 40000); sort(q, 40000); printf("%d\n", q[20000]); }
    if (k == 10) { body_t *b = malloc(64 * 56); for (i32 i = 0; i < 64; i += 1) { b[i].x = (i % 7); b[i].y = (i % 11); b[i].z = (i % 13); b[i].vx = 0; b[i].vy = 0; b[i].vz = 0; b[i].mass = (1 + i % 3); } for (i32 i = 0; i < 30000; i += 1) advance(b, 64, 0.0001); printf("%f\n", b[3].x); }
    return 0; }
