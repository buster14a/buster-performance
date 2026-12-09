/* A floating, long double or 128-bit integer value stored to a bit-field is converted to int first, whatever the
   field's declared type: values outside int's range are stored wrong. */
#include <stdio.h>
struct A { unsigned m : 32; } a;
struct D { long m : 40; } d;
struct E { unsigned long m : 33; } e;
struct G { unsigned long m : 64; } g;
volatile double v3e9 = 3e9, v1e18 = 1e18;
volatile __int128 w = 0x1234567890;
int main(void)
{
    a.m = v3e9;   printf("1 %lx\n", (unsigned long)a.m);   /* b2d05e00 */
    d.m = v3e9;   printf("2 %lx\n", (unsigned long)d.m);   /* b2d05e00 */
    e.m = 3e9;    printf("3 %lx\n", (unsigned long)e.m);   /* b2d05e00: a constant too */
    g.m = v1e18;  printf("4 %lx\n", (unsigned long)g.m);   /* de0b6b3a7640000 */
    d.m = w;      printf("5 %lx\n", (unsigned long)d.m);   /* 1234567890 */
    d.m = 1; d.m += v3e9; printf("6 %lx\n", (unsigned long)d.m); /* b2d05e01 */
    struct D l = { v3e9 }; printf("7 %lx\n", (unsigned long)l.m); /* b2d05e00 */
    return 0;
}
