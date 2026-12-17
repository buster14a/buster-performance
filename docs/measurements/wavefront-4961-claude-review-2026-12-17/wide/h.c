#include <stdio.h>
struct M; struct S24; struct B;
long d01_fits(const int *p); long d02_subscript(const int *p); long d03_plus(const int *p);
long d04_reversed(const int *p); long d05_bigstride(const struct M *s); long d06_row(const int (*p)[1024]);
long d07_field(const struct S24 *p); long d08_long_suffix(const int *p); long d09_wide_literal(const int *p);
long d10_compound(const int *p); long d11_member(const struct B *s);
unsigned long z12_sizeof_array(void); unsigned long z13_sizeof_struct(void); long d16_minus(const int *p);
int main(void)
{
    static int x[4];
    const void *p = &x[0];
    printf("d01_fits          %ld\n", d01_fits(p));
    printf("d02_subscript     %ld\n", d02_subscript(p));
    printf("d03_plus          %ld\n", d03_plus(p));
    printf("d04_reversed      %ld\n", d04_reversed(p));
    printf("d05_bigstride     %ld\n", d05_bigstride(p));
    printf("d06_row           %ld\n", d06_row(p));
    printf("d07_field         %ld\n", d07_field(p));
    printf("d08_long_suffix   %ld\n", d08_long_suffix(p));
    printf("d09_wide_literal  %ld\n", d09_wide_literal(p));
    printf("d10_compound      %ld\n", d10_compound(p));
    printf("d11_member        %ld\n", d11_member(p));
    printf("z12_sizeof_array  %lu\n", z12_sizeof_array());
    printf("z13_sizeof_struct %lu\n", z13_sizeof_struct());
    printf("d16_minus         %ld\n", d16_minus(p));
    return 0;
}
