#include <stdio.h>
long h(long u, long v) { return u * 3 - v; }
long u1(long, long); long u2(long, long); long u3(long, long); long u4(long, long); long u5(long, long);
long u6(long, long); long u7(long, long); long u8(long, long); long u9(long, long); long u10(long, long);
long u11(long, long); long u12(long, long); long u13(long, long); long u14(long, long); long u15(long, long);
long u16(long, long); long u17(long, long); long u18(long, long); long u19(long, long); long u20(long, long);
int main(void)
{
    long (*const f[20])(long, long) = { u1, u2, u3, u4, u5, u6, u7, u8, u9, u10, u11, u12, u13, u14, u15, u16, u17, u18, u19, u20 };
    const long args[3][2] = { { 3, -5 }, { -5, 3 }, { -1000003, 77 } };
    for (int k = 0; k < 20; k += 1)
    {
        printf("u%d", k + 1);
        for (int j = 0; j < 3; j += 1)
        {
            printf(" %ld", f[k](args[j][0], args[j][1]));
        }
        printf("\n");
    }
    return 0;
}
