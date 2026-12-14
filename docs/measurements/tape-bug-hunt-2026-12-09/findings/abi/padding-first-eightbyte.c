// Records of 16 bytes whose first eightbyte holds only unnamed bit-fields (padding: class NO_CLASS) and whose second
// eightbyte holds data. clang and the full pipeline pass and return only the second eightbyte, in the first free
// register of its class (%xmm0 / %rdi, result in %xmm0 / %rax); the tape path passes these records in memory and
// returns an INTEGER one in %rax:%rdx with the data in %rdx.
#include <stdio.h>
struct A { long : 64; double d; }; struct E { long : 64; long l; }; struct G { int : 32; int : 32; double d; }; struct O { char : 8; double d; };
struct B { double d; long : 64; };   /* padding second: right everywhere */
long fa(struct A s, long x, double y); long fe(struct E s, long x, double y); long fg(struct G s, long x, double y); long fo(struct O s, long x, double y); long fb(struct B s, long x, double y);
struct E re(long x); struct A ra(long x);
#ifdef CALLER
int main(void)
{
    struct A a = { 1.5 }; struct E e = { 5 }; struct G g = { 7.5 }; struct O o = { 21.5 }; struct B b = { 2.5 };
    printf("%ld %ld %ld %ld %ld ", fa(a, 1000, 0.5), fe(e, 1000, 0.5), fg(g, 1000, 0.5), fo(o, 1000, 0.5), fb(b, 1000, 0.5));
    e = re(4); a = ra(1); printf("%ld %g\n", e.l, a.d);
    return 0;
}
#endif
#ifdef CALLEE
long fa(struct A s, long x, double y) { return s.d * 2 + x + y * 2; }
long fe(struct E s, long x, double y) { return s.l * 2 + x + y * 2; }
long fg(struct G s, long x, double y) { return s.d * 2 + x + y * 2; }
long fo(struct O s, long x, double y) { return s.d * 2 + x + y * 2; }
long fb(struct B s, long x, double y) { return s.d * 2 + x + y * 2; }
struct E re(long x) { struct E r = { x }; return r; }
struct A ra(long x) { struct A r = { x + 0.5 }; return r; }
#endif
