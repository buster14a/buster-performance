#include "common.h"
static void shorten(int64_t *d, size_t n) {
    for (size_t k = 0; k < n; k++) {
        for (size_t i = 0; i < n; i++) {
            int64_t first = d[i * n + k];
            size_t j = 0;
#if V
            int64_t *row = d + i * n, *via = d + k * n;
            v4 f = {first, first, first, first};
            LOOP(j < n, v4 t = f + *(v4 *)(via + j); v4 o = *(v4 *)(row + j); v4 m = t < o; *(v4 *)(row + j) = (t & m) | (o & ~m); j += 4;)
#elif F
            int64_t *row = d + i * n, *via = d + k * n;
            if (i != k) { _Foreach (size_t q = 0; q < n; q++) { int64_t through = first + via[q]; if (through < row[q]) { row[q] = through; } } }
            else { LOOP(j < n, int64_t through = first + via[j]; if (through < row[j]) { row[j] = through; } j++;) }
#elif C
            int64_t *row = d + i * n, *via = d + k * n;
            LOOP(j < n, int64_t through = first + via[j]; if (through < row[j]) { row[j] = through; } j++;)
#elif E /* common subexpressions only, nothing leaves the loop */
            LOOP(j < n, int64_t through = first + d[k * n + j]; size_t at = i * n + j; if (through < d[at]) { d[at] = through; } j++;)
#else
            LOOP(j < n, int64_t through = first + d[k * n + j]; if (through < d[i * n + j]) { d[i * n + j] = through; } j++;)
#endif
        }
    }
}
int main(void) {
    const size_t n = 700;
    const size_t total_cells = n * n;
    int64_t *d = (int64_t *)malloc(total_cells * sizeof(int64_t));
    if (!d) return 1;
    int64_t state = 42;
    for (size_t i = 0; i < total_cells; i++) {
        state = (state * 1103515245LL + 12345LL) & 2147483647LL;
        d[i] = REM10000(state) + 1;
    }
    for (size_t i = 0; i < n; i++) d[i * n + i] = 0;
    shorten(d, n);
    int64_t total = 0;
    for (size_t i = 0; i < total_cells; i++) total += d[i];
    printf("%lld\n", (long long)total);
    free(d);
    return 0;
}
