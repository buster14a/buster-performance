#include <stdio.h>
static int a[4096]; static int grid[64 * 64];
__attribute__((noinline)) int inv(const int *p, int n, const int *k) { int s = 0; for (int i = 0; i < n; i++) s += p[i] + *k * 3; return s; }
__attribute__((noinline)) void scale(int *restrict p, int n, int k) { for (int i = 0; i < n; i++) p[i] += k * 7 + (k >> 2); }
__attribute__((noinline)) long sumgrid(const int *g, int w, int h) { long s = 0; for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) s += g[y * w + x]; return s; }
struct list { int n; int *v; int bias; };
__attribute__((noinline)) int total(const struct list *l) { int s = 0; for (int i = 0; i < l->n; i++) s += l->v[i] + l->bias; return s; }
int main(void) { int k = 5; unsigned s = 0; struct list l = { 4096, a, 3 }; for (int i = 0; i < 4096; i++) a[i] = grid[i] = i * 7; for (int r = 0; r < 5000; r++) { s += inv(a, 4096, &k); scale(a, 4096, r); s += sumgrid(grid, 64, 64); s += total(&l); } printf("%u\n", s); return 0; }
