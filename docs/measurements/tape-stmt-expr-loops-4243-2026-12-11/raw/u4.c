long run(long x)
{
    return ({ long t = 0; while (t + t++ < x) t++; t; });
}
