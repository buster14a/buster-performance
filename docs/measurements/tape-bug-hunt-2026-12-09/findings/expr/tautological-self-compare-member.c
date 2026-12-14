struct S { int a; };
enum E { E0, E1 };
int ga[4];
int f(struct S *p)
{
    return p->a == p->a;
}
int g(int *a, int i)
{
    return a[i] != a[i];
}
int h(void)
{
    return ga[0] == ga[0];
}
int k(void)
{
    return E0 == E0;
}
