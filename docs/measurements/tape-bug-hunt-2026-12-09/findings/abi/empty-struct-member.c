// A struct of 16 bytes or fewer that has an empty struct (or an array of them) as a member: the tape path passes
// it in memory; clang, gcc and the full pipeline class it by its other members (registers).
#include <stdio.h>
struct E {};
struct S { int m0; struct E m1; float m2; double m3; };
struct T { struct E e; long a; };
struct U { long a; struct E e; };
struct V { double a; struct E e[2]; };
int f(struct S p); int g(struct T p); int h(struct U p); int k(struct V p); struct U m(long x);
#ifdef CALLER
int main(void)
{
    struct S a = { 7, {}, 2.5f, 3.5 }; struct T t; t.a = 5; struct U u; u.a = 6; struct V v; v.a = 4.5;
    printf("%d %d %d %d %ld\n", f(a), g(t), h(u), k(v), m(8).a);
    return 0;
}
#endif
#ifdef CALLEE
int f(struct S p) { return (p.m0 == 7) + 2 * (p.m2 == 2.5f) + 4 * (p.m3 == 3.5); }
int g(struct T p) { return p.a; }
int h(struct U p) { return p.a; }
int k(struct V p) { return p.a * 2; }
struct U m(long x) { struct U u; u.a = x; return u; }
#endif
