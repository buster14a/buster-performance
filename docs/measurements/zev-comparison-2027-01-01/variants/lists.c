#include "common.h"
int main(void) {
    const int64_t n = 1000000;
    int64_t total = 0;
    for (int64_t round = 0; round < 500; round++) {
        int64_t *values = (int64_t *)malloc((size_t)n * sizeof(int64_t));
        if (!values) return 1;
        int64_t i = 0;
        LOOP(i < n, int64_t t = i * 17 + round; values[i] = REM997(t); i++;)
        int64_t sum = 0, k = 0;
#if V
        v4 a = {0}, b = {0}, c = {0}, d = {0};
        LOOP(k < n, a += *(v4 *)(values + k); b += *(v4 *)(values + k + 4); c += *(v4 *)(values + k + 8); d += *(v4 *)(values + k + 12); k += 16;)
        a += b; c += d; a += c; sum = a[0] + a[1] + a[2] + a[3];
#else
#if F
        _Foreach (int64_t q = 0; q < n; q++) { sum += values[q]; }
#else
        LOOP(k < n, sum += values[k]; k++;)
#endif
#endif
        total += sum;
        free(values);
    }
    printf("%lld\n", (long long)total);
    return 0;
}
