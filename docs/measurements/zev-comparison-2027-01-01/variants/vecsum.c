#include "common.h"
static int64_t sum_passes(const int64_t *values, size_t n, int64_t passes) {
    int64_t sum = 0;
#if V
    v4 a = {0}, b = {0}, c = {0}, d = {0};
#endif
    for (int64_t pass = 0; pass < passes; pass++) {
        size_t i = 0;
#if V
        LOOP(i < n, a += *(v4 *)(values + i); b += *(v4 *)(values + i + 4); c += *(v4 *)(values + i + 8); d += *(v4 *)(values + i + 12); i += 16;)
#else
#if F
        _Foreach (size_t q = 0; q < n; q++) { sum += values[q]; }
#else
        LOOP(i < n, sum += values[i]; i++;)
#endif
#endif
    }
#if V
    a += b; c += d; a += c; sum = a[0] + a[1] + a[2] + a[3];
#endif
    return sum;
}
int main(void) {
    const size_t n = 1000000;
    int64_t *values = (int64_t *)malloc(n * sizeof(int64_t));
    if (!values) return 1;
    size_t i = 0;
    LOOP(i < n, int64_t t = (int64_t)i * 17 + 3; values[i] = REM997(t); i++;)
    printf("%lld\n", (long long)sum_passes(values, n, 500));
    free(values);
    return 0;
}
