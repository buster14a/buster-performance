long f(void)
{
    int x = 0;
    return (long)&x;
}
char *g(int n)
{
    char b[n];
    return b;
}
int *h(void)
{
    int x = 0;
    return (int *)(long)&x;
}
