long run(long x)
{
    return ({ long t = 0; for (long i = 0; i < x; i = i++ + 1) t++; t; });
}
