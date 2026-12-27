int printf(const char *, ...);
static int dispatch(int x, int y, int flip)
{
    static void *t[4] = { [3] = &&both, [1] = &&second, [0] = &&first };
    int v = x + 17;
    if ((x && (y || x > 2)) == (flip != 0)) v = 2*x + y;
    if (flip && (x == y || x == 3)) goto both;
    if ((x || y) && !(x && y)) v += 5;
    if (flip && x > 1) t[0] = &&both;
    if (!t[x & 3]) return -1;
    goto *t[x & 3];
first:
    return v - 4;
second:
    return v + 10;
both:
    return v + 42;
}
int main(void)
{
    for (int i = 0; i < 128; i++) printf("%d\n",dispatch(i&7,(i>>3)&7,i>>6));
    return 0;
}
