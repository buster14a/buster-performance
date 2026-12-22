// Qualified parameters, repeated declarations and vector calls in one unit (#5994 with #6008). qual_b.c has the other sides.
#include "qual.h"
int main(void)
{
    const I4 a = { 1, 2, 3, 4 };
    const I4u u = { 9, 8, 7, 6 };
    const I8 w = { 1, 2, 3, 4, 5, 6, 7, 8 };
    struct { char c; I8u v; } far = { 1, { 8, 7, 6, 5, 4, 3, 2, 1 } };
    int n = 5;
    const char* s = "text";
    const char* const* const ps = &s;
    show(plain(&n, s, ps, 7));
    show(mixed(&n, a, s, w, &n, ps));
    show(mixed(&n, u, s, far.v, &n, ps));
    show(mixed(&n, a * 2, s, w + far.v, &n, ps));
    show(many(&n, a, a, a, a, a, a, a, a, a, u, 3, 4, 5, 6, 7, far.v, 8, w));
    I4 r = returns(a, &n, ps);
    show(r[0] + r[1] * 3 + r[2] * 5 + r[3] * 7);
    I4 (*pr)(I4, const int* restrict, const char* const*) = returns;
    r = pr(u, &n, ps) + inside(a, &n, ps);
    show(r[0] + r[1] * 3 + r[2] * 5 + r[3] * 7);
    show(KIND(plain) * 1000 + KIND(mixed) * 100 + KIND(returns) * 10 + KIND(inside));
    return 0;
}
