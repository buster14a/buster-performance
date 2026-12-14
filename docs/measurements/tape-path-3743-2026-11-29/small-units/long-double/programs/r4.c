union both { long double f; long double g[1]; };
extern union both elsewhere(long);
long run(long x)
{
    return (long)elsewhere(x).g[0];
}
