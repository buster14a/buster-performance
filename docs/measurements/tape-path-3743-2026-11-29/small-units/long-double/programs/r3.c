struct wrapped { long double v; };
static struct wrapped make(long x) { struct wrapped w = { x }; return w; }
long run(long x)
{
    return (long)make(x).v;
}
