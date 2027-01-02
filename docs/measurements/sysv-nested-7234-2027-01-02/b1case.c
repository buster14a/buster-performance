typedef struct { _Alignas(64) long data[16]; } S;
typedef struct { long data[8]; } __attribute__((aligned(32))) P;
__attribute__((noinline)) S make(long k)
{
    S s = { { k } };
    s.data[15] = k + 17;
    return s;
}
__attribute__((noinline)) P part(long k)
{
    P p = { { k } };
    p.data[7] = k + 31;
    return p;
}
__attribute__((noinline)) S middle(long seed, S (*fp)(long))
{
    S x = fp(seed);
    P y = part(seed + 47);
    S z = make(x.data[15] + y.data[7]);
    return z;
}
int main(void)
{
    S out = middle(3, make);
    return out.data[0] != 101 || out.data[15] != 118;
}
