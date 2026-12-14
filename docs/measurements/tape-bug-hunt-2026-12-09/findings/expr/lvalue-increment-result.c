int g(int a)
{
    ++a = 5;
    return a;
}
int *h(int *q)
{
    return &++*q;
}
void k(int x)
{
    (++x)++;
    --x += 1;
}
