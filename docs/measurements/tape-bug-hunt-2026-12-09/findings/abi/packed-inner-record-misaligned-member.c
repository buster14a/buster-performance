// A record of 16 bytes or fewer whose member is a packed (or #pragma pack'ed) record placed where that inner
// record's own members are off their types' alignment: clang, gcc and the full pipeline pass the outer record in
// MEMORY (the psABI's "unaligned fields"; clang's classify recurses with the member's offset); the tape path passes
// it in registers.
#include <stdio.h>
#pragma pack(push, 2)
struct S0 { unsigned m0; };
#pragma pack(pop)
struct __attribute__((packed)) N { int a; };
struct S9 { short a, b, c; struct S0 m1; };      // m1.m0, an unsigned, at offset 6
struct X { char c; struct N n; };                // n.a, an int, at offset 1
struct Y { short s; struct N n; long l; };       // n.a at offset 2
struct OK { int i; struct N n; };                // n.a at offset 4: aligned, registers everywhere
struct S9 g(long a); long h(struct S9 a, long b); long k(struct X a, long b); long m(struct Y a, long b); long n(struct OK a, long b);
#ifdef CALLER
int main(void)
{
    struct S9 q = g(6); struct X x; x.c = 1; x.n.a = 2; struct Y y; y.s = 3; y.n.a = 4; y.l = 5; struct OK o; o.i = 6; o.n.a = 7;
    printf("%d %u ", q.a, q.m1.m0);
    q.a = 1;
    printf("%ld %ld %ld %ld\n", h(q, 9), k(x, 4), m(y, 5), n(o, 6));
    return 0;
}
#endif
#ifdef CALLEE
struct S9 g(long a) { struct S9 r; r.a = a; r.b = r.c = 0; r.m1.m0 = a + 1; return r; }
long h(struct S9 a, long b) { return a.a + b; }
long k(struct X a, long b) { return a.c + a.n.a + b; }
long m(struct Y a, long b) { return a.s + a.n.a + a.l + b; }
long n(struct OK a, long b) { return a.i + a.n.a + b; }
#endif
