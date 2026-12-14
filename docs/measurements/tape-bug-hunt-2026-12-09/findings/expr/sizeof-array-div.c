int ga[4];
unsigned long f(void)
{
    return sizeof(ga) / sizeof(short);
}
unsigned long g(int x)
{
    int a[x];
    return sizeof(a) / sizeof(short);
}
