struct T { int a; };
long run(long x)
{
    long r = (long)sizeof(struct T);
    {
        struct T { char c; };
        r += (long)sizeof(struct T) * 10;
        {
            struct T { long d; };
            r += (long)sizeof(struct T) * 100;
        }
        r += (long)sizeof(struct T) * 1000;
    }
    r += (long)sizeof(struct T) * 10000;
    {
        struct T { short s, t, u; };
        r += (long)sizeof(struct T) * 100000;
    }
    return r + x * 0;
}
