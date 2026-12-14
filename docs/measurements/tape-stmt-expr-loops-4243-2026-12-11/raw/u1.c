long run(long x)
{
    return ({ long t = 0; for (long i = 0; i + i++ < x;) t++; t; });
}
