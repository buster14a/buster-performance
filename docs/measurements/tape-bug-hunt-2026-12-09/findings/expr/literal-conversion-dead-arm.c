int x = 1 ? 0 : 1.5;
char f(void)
{
    return 0 ? 2.5 : 1;
}
void g(void)
{
    _Bool x = 1 ? 1 : 5;
    (void)x;
}
void h(void)
{
    int x = 0 && 1 << 40;
    (void)x;
}
