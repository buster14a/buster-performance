int printf(const char*, ...);
// A writable static table of labels: a change made in one call must be seen by the next.
static int f(int i, int change)
{
    static void* t[2] = { &&a, &&b };
    if (change)
    {
        t[0] = &&b;
    }
    goto *t[i];
a:
    return 1;
b:
    return 2;
}
int main(void)
{
    int x = f(0, 0);
    int y = f(0, 1);
    int z = f(0, 0);
    printf("%d %d %d\n", x, y, z);
    return 0;
}
