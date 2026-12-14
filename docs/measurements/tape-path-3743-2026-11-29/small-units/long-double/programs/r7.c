union mixed { long double f; float g; };
static long take(union mixed u) { return (long)u.g; }
long run(long x)
{
    union mixed u;
    u.g = x;
    return take(u);
}
