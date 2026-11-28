#include "kernels.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

int main(void)
{
    enum { COUNT = 640, ORIGIN = 240 };
    uint8_t actual[COUNT], expected[COUNT];
    int32_t ai[COUNT], ei[COUNT];
    unsigned checks = 0;
    for (int n = 0; n <= 128; ++n) {
        const int offsets[] = {-n-1, -n, 1-n, -17, -4, -1, 0, 1, 3, 16, n-1, n, n+1};
        for (size_t a = 0; a < sizeof(offsets) / sizeof(*offsets); ++a) {
            for (size_t b = 0; b < sizeof(offsets) / sizeof(*offsets); ++b) {
                int left = ORIGIN + offsets[a], right = ORIGIN + offsets[b];
                for (int j = 0; j < COUNT; ++j) {
                    expected[j] = actual[j] = (uint8_t)((j*87+19) ^ (j/3));
                    ei[j] = ai[j] = j*90977-3141519;
                }
                for (int j = 0; j < n; ++j) {
                    expected[ORIGIN+j] = (expected[left+j]*119u + expected[right+j]*137u) >> 8;
                    ei[ORIGIN+j] = (int32_t)((uint32_t)ei[left+j] + (uint32_t)ei[right+j]);
                }
                k_blend_u8(actual+ORIGIN, actual+left, actual+right, 119, n);
                k_add_i32(ai+ORIGIN, ai+left, ai+right, n);
                if (memcmp(actual, expected, sizeof(actual)) || memcmp(ai, ei, sizeof(ai))) {
                    fprintf(stderr,"mismatch at n=%d a=%d b=%d\n",n,offsets[a],offsets[b]);
                    return 1;
                }
                checks += 2;
            }
        }
    }
    printf("%u overlap cases passed\n", checks);
    return 0;
}
