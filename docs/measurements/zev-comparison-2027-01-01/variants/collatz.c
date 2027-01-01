#include "common.h"
static int64_t collatz_steps(int64_t start) {
    int64_t n = start, steps = 0;
#if B
    LOOP(n != 1, int64_t e = HALF(n); int64_t o = n * 3 + 1; int64_t m = -(n & 1); n = (o & m) | (e & ~m); steps += 1;)
#else
    LOOP(n != 1, if (EVEN(n)) { n = HALF(n); } else { n = n * 3 + 1; } steps += 1;)
#endif
    return steps;
}
int main(void) {
    int64_t total = 0, i = 1;
    LOOP(i <= 1000000LL, total += collatz_steps(i); i++;)
    printf("%lld\n", (long long)total);
    return 0;
}
