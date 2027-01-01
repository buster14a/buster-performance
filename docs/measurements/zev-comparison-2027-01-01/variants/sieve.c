#include "common.h"
static uint64_t sieve(size_t n) {
    uint8_t *composite = (uint8_t *)calloc(n, 1);
    if (!composite) return 0;
    size_t p = 2;
    LOOP(p * p < n, if (composite[p] == 0) { size_t j = p * p; LOOP(j < n, composite[j] = 1; j += p;) } p++;)
    uint64_t count = 0, sum = 0;
    size_t i = 2;
#if B /* if-conversion */
    LOOP(i < n, uint64_t z = composite[i] == 0; count += z; sum += i & (0 - z); i++;)
#else
    LOOP(i < n, if (composite[i] == 0) { count += 1; sum += i; } i++;)
#endif
    free(composite);
    return count ^ sum;
}
int main(void) { printf("%llu\n", (unsigned long long)sieve(50000000)); return 0; }
