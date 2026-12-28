typedef unsigned long long U;
typedef long long S;

static __attribute__((always_inline)) U whole(U n, U size)
{
    return n - n % size;
}

static __attribute__((always_inline)) S mod(S n, S size)
{
    return n % size;
}

U clip(U n)
{
    return whole(n, 1);
}

U mod1(U n)
{
    return n % 1;
}

U div1(U n)
{
    return n / 1;
}

S smod1(S n)
{
    return mod(n, 1);
}

S smod257(S n)
{
    return mod(n, 257);
}

U udiv1(U n)
{
    return n / 1u;
}

U variable(U n, U size)
{
    return whole(n, size);
}
