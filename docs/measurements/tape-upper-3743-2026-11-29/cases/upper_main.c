#include <stdio.h>
long h(long u, long v) { return u * 3 - v; }
typedef long (*F)(long, long, int, unsigned, int);
long v1(long, long, int, unsigned, int); long v2(long, long, int, unsigned, int); long v3(long, long, int, unsigned, int);
long v4(long, long, int, unsigned, int); long v5(long, long, int, unsigned, int); long v6(long, long, int, unsigned, int);
long v7(long, long, int, unsigned, int); long v8(long, long, int, unsigned, int); long v9(long, long, int, unsigned, int);
long v10(long, long, int, unsigned, int); long v11(long, long, int, unsigned, int); long v12(long, long, int, unsigned, int);
long v13(long, long, int, unsigned, int); long v14(long, long, int, unsigned, int); long v15(long, long, int, unsigned, int);
long v16(long, long, int, unsigned, int);
int main(void)
{
    F f[16] = { v1, v2, v3, v4, v5, v6, v7, v8, v9, v10, v11, v12, v13, v14, v15, v16 };
    for (int n = 0; n < 16; n += 1)
    {
        printf("v%d %ld %ld %ld\n", n + 1, f[n](-1000003, -13, -9, 3000000000u, -5), f[n](3, -5, 12345, 7, -77), f[n](-2000000001, 1000000000, 4, 4000000001u, 99));
    }
    return 0;
}
