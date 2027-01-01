#include <stdio.h>
#include <stdlib.h>
static int a[4096];
__attribute__((noinline)) int most(const int *p, int n) { int m = 0; for (int i = 0; i < n; i++) if (p[i] > m) m = p[i]; return m; }
__attribute__((noinline)) int clampsum(const int *p, int n) { int s = 0; for (int i = 0; i < n; i++) { int x = p[i]; if (x > 900000000) x = 900000000; else if (x < 300000000) x = 300000000; s += x >> 8; } return s; }
__attribute__((noinline)) int bsearch_(const int *p, int n, int k) { int lo = 0, hi = n; while (lo < hi) { int m = (lo + hi) / 2; if (p[m] < k) lo = m + 1; else hi = m; } return lo; }
int cmp(const void *x, const void *y) { int a = *(const int *)x, b = *(const int *)y; return a < b ? -1 : a > b; }
int main(void) { unsigned s = 0; for (int i = 0; i < 4096; i++) a[i] = rand(); for (int r = 0; r < 2000; r++) { s += most(a, 4096 - r); s += clampsum(a, 4096 - r); } qsort(a, 4096, 4, cmp); for (int r = 0; r < 300000; r++) s += bsearch_(a, 4096, rand()); printf("%u\n", s); return 0; }
