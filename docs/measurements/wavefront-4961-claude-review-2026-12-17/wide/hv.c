#include <stdio.h>
struct M;
long v01_int_index(const int *p, int i); long v02_uint_index(const int *p, unsigned i); long v03_long_index(const int *p, long i);
long v04_big_stride(const struct M *s, int i); long v05_plus_int(const int *p, int i); long v06_compound(const int *p, int i);
long v07_double(const double *p, int i); long v08_minus_int(const int *p, int i); long v09_short_mul(const int *p, short i);
long v10_ptrdiff(const char *a, const char *b); long v11_ptrdiff_int(const int *a, const int *b);
int main(void)
{
    static int x[4];
    const void *p = &x[0];
    printf("v01_int_index  %ld\n", v01_int_index(p, 536870912 - 1 + 1));
    printf("v01_int_index- %ld\n", v01_int_index(p, -536870913));
    printf("v02_uint_index %ld\n", v02_uint_index(p, 3000000000u));
    printf("v03_long_index %ld\n", v03_long_index(p, 4294967296L));
    printf("v04_big_stride %ld\n", v04_big_stride(p, 4096));
    printf("v05_plus_int   %ld\n", v05_plus_int(p, 536870912));
    printf("v06_compound   %ld\n", v06_compound(p, 536870912));
    printf("v07_double     %ld\n", v07_double(p, 268435456));
    printf("v08_minus_int  %ld\n", v08_minus_int(p, 536870912));
    printf("v09_short_mul  %ld\n", v09_short_mul(p, 16384));
    printf("v10_ptrdiff    %ld\n", v10_ptrdiff((const char *)p + 3000000000L, p));
    printf("v11_ptrdiff_i  %ld\n", v11_ptrdiff_int((const int *)((const char *)p + 12000000000L), p));
    return 0;
}
