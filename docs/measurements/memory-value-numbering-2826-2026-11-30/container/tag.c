struct TV { long v; unsigned char tt; };
#define l_likely(x) __builtin_expect(((x) != 0), 1)
int g(struct TV *a, struct TV *b);
long f(struct TV *a, struct TV *b, struct TV *r)
{
    if (l_likely(a->tt == 3) && l_likely(b->tt == 3))
    {
        r->v = a->v + b->v;
        r->tt = 3;
        return 0;
    }
    if (a->tt == 0x13 && b->tt == 0x13)
    {
        return 1;
    }
    return g(a, b);
}
