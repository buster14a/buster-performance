int f(int a, int b)
{
    (a = b) = 7;
    return a;
}
int *g(int *q)
{
    return &(*q += 1);
}
void h(int x, int y)
{
    (x = y)++;
    ++(x -= y);
}
