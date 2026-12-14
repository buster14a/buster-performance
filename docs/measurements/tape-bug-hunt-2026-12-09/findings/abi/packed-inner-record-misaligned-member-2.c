#include <stdio.h>
struct __attribute__((packed)) PD { double m0; };
union __attribute__((packed, aligned(4))) PU { double m0; };
struct A { unsigned short a : 16, b : 3; struct PD m1; char m2[4]; };   /* m1.m0, a double, at offset 3 */
struct B { signed char a : 8, b : 8; union PU m1; float m2; };          /* m1.m0, a double, at offset 4 */
long fa(struct A x, long y);
long fb(struct B x, long y);
#ifdef CALLEE
long fa(struct A x, long y) { return (long)x.m1.m0 + x.a + x.b + x.m2[3] + y; }
long fb(struct B x, long y) { return (long)x.m1.m0 + x.a + x.b + (long)x.m2 + y; }
#endif
#ifdef CALLER
int main(void)
{
    struct A a = { 1, 2, { 3.0 }, { 4, 5, 6, 7 } };
    struct B b = { 1, 2, { 3.0 }, 4.0f };
    printf("%zu %zu %ld %ld\n", sizeof a, sizeof b, fa(a, 100), fb(b, 100));
    return 0;
}
#endif
