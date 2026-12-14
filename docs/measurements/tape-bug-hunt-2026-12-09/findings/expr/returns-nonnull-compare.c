int *r(void) __attribute__((returns_nonnull));
int f(void)
{
    return r() == 0;
}
int g(void)
{
    if (r())
    {
        return 1;
    }
    return 0;
}
