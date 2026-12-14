/* A signed bit-field of at most 32 bits read from an 8-byte storage unit is left sign-extended to 64 bits in its
   register; converted to unsigned int and then widened, the copies of the sign stay. */
#include <stdio.h>
struct B { unsigned long pre : 1; int m : 32; } b = { 1, -5 };
struct H { unsigned long pre : 33; int m : 20; } h = { 1, -5 };
volatile int one = 1;
int main(void)
{
    unsigned long r;
    r = (unsigned)b.m;        printf("1 %lx\n", r);   /* fffffffb */
    r = (unsigned)h.m;        printf("2 %lx\n", r);   /* fffffffb */
    r = b.m * 1u;             printf("3 %lx\n", r);   /* fffffffb */
    r = one ? b.m : 1u;       printf("4 %lx\n", r);   /* fffffffb */
    double d = (unsigned)b.m; printf("5 %.1f\n", d);  /* 4294967291.0 */
    unsigned long a[2] = { 11, 22 };
    unsigned long *p = a - 4294967291UL;
    printf("6 %d\n", &p[(unsigned)b.m] == a);         /* 1 */
    return 0;
}
