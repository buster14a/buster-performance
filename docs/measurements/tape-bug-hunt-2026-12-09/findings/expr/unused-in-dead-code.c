int p(int) __attribute__((pure));
int g(void) __attribute__((warn_unused_result));
void f(void)
{
    return;
    g();
}
void h(void)
{
    if (0)
    {
        g();
    }
}
void k(void)
{
    for (;; g())
    {
        break;
    }
}
void m(void)
{
    for (;; p(1))
    {
        break;
    }
}
void n(int c)
{
    do
    {
        break;
        c == 1;
    } while (c);
}
