static int x;
static long v = 1 || &x;
static int w = 0 && &x;
static struct { unsigned b : 1; } s = { (0 && &x) };
long run(long a)
{
    return a + v + w + s.b + x;
}
