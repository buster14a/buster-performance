static int calls;
static int f(void) { ++calls; return 3; }
static int a[3] = { 17, 23, 42 };
int g(int n, ...)
{
    _Alignas(64) AUTO p = (int (*)[f()])a;
    if ((unsigned long)&p % 64) return 1;
    if (p != (void *)a) return 2;
    if (sizeof *p != 12) return 3;
    if (calls != n) return 4;
    return (*p)[2] != 42;
}
