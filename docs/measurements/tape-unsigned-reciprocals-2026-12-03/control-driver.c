#include <stdint.h>
#include <stdio.h>
unsigned long control(unsigned long, unsigned long, long);
int main(void)
{
    uint64_t state = UINT64_C(0x1322573aac631343), sum = 0;
    for (unsigned i = 0; i < 1048576; ++i) {
        state ^= state << 13;
        state ^= state >> 7;
        state ^= state << 17;
        unsigned long d = ((state >> 43) | 1);
        long s = (long)(state ^ (state << 3));
        unsigned long expected = state / d + state % d + state / 1024 + state % 128
            + (unsigned long)(s / 37) + (unsigned long)(s % 17);
        unsigned long result = control(state, d, s);
        if (expected != result) { return 1; }
        sum += result;
    }
    printf("1048576 control calls, checksum=%016llx\n", (unsigned long long)sum);
    return 0;
}
